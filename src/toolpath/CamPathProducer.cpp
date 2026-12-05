#include "CamPathProducer.h"
#include "CamPathBuilder.h"
#include <core/cam_surface.h>
#include <core/tolerances.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <iterator>
#include <utility>
#include <limits>

namespace ltc {
namespace {
using namespace camdetail;
using Output=Result<CamSourcePaths,CamPathError>;
bool digestValid(const std::optional<std::string> &d) {
    return d&&d->size()==64&&std::all_of(d->begin(),d->end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');});
}
Check inventory(const CamPart &part,const std::vector<CamLayer> &layers,const std::vector<SourceCurveChain> &curves) {
    if(part.id.empty()||!part.topologyEpoch||part.demand<=0)
        return Check::err(error(CamPathIssue::InvalidIdentity,"Invalid source identity or demand"));
    if(layers.size()!=8)return Check::err(error(CamPathIssue::InvalidIdentity,"Expected fixed eight-layer catalogue"));
    if(part.contours.size()>segmentBudget||curves.size()>segmentBudget)
        return Check::err(error(CamPathIssue::LimitExceeded,"Source contour capacity exceeded"));
    std::set<std::string> layerIds,ids,chainIds;
    for(const auto &layer:layers)
        if(layer.id.empty()||!layerIds.insert(layer.id).second||(layer.intent!=LayerIntent::Cut&&layer.intent!=LayerIntent::Engrave))
            return Check::err(error(CamPathIssue::InvalidIdentity,"Invalid or duplicate process layer"));
    for(const auto &contour:part.contours)
        if(contour.ref.partId!=part.id||contour.ref.epoch!=part.topologyEpoch||contour.ref.localId.empty()||
           !ids.insert(contour.ref.localId).second||!layerIds.contains(contour.layerId))
            return Check::err(error(CamPathIssue::InvalidIdentity,"Invalid qualified contour or assigned layer"));
    std::optional<std::string> digest;
    for(const auto &chain:curves) {
        if(chain.contour.partId!=part.id||chain.contour.epoch!=part.topologyEpoch||!ids.contains(chain.contour.localId)||
           !chainIds.insert(chain.contour.localId).second)
            return Check::err(error(CamPathIssue::InvalidIdentity,"Mixed, stale or duplicate source contour"));
        const bool imported=part.source.kind!=CamSourceKind::Parametric;
        if((imported&&!digestValid(chain.sourceDigest))||(!imported&&chain.sourceDigest)||
           (digest&&digest!=chain.sourceDigest))
            return Check::err(error(CamPathIssue::InvalidIdentity,"Invalid or mixed source digest"));
        digest=chain.sourceDigest;
    }
    return Check::ok(true);
}
Check continuity(const CamProfile &p,const CamContour &contour,CamContourPath &path) {
    if(path.segments.empty())return Check::err(error(CamPathIssue::MissingPath,"Enabled contour has no actual path"));
    for(std::size_t i=1;i<path.segments.size();++i) {
        const auto a=last(path.segments[i-1].curve).chart,b=first(path.segments[i].curve).chart;
        if(std::hypot(a.xMm-b.xMm,a.sMm-b.sMm)>tol::roundTrip)
            return Check::err(error(CamPathIssue::InvalidGeometry,"Discontinuous source contour cannot be linked"));
    }
    const auto a=first(path.segments.front().curve).chart,b=last(path.segments.back().curve).chart;
    path.closed=std::hypot(a.xMm-b.xMm,camIsOpenProfile(p)?b.sMm-a.sMm:std::remainder(b.sMm-a.sMm,perimeter(p)))<=tol::roundTrip;
    if(!path.closed&&path.intent==LayerIntent::Cut&&!camIsOpenProfile(p)&&!contour.openCut)
        return Check::err(error(CamPathIssue::InvalidGeometry,"Open Cut contour is unsupported"));
    if(contour.openCut&&path.closed!=contour.closed)
        return Check::err(error(CamPathIssue::InvalidGeometry,"Source closure differs from contour topology"));
    return Check::ok(true);
}
void coalesceCollinearSamples(const CamProfile &p, CamContourPath &path) {
    std::vector<CamPathSegment> out;
    for(auto &segment:path.segments) {
        auto *line=std::get_if<ChartLine>(&segment.curve);
        auto *previous=out.empty()?nullptr:std::get_if<ChartLine>(&out.back().curve);
        const bool curvedFillet = camIsOpenProfile(p) && previous && line &&
            (camSegmentTransverseCurvatureMax(p, segment.curve) > 0.0 ||
             camSegmentTransverseCurvatureMax(p, out.back().curve) > 0.0);
        if(line && previous && !curvedFillet && segment.sourceKey==out.back().sourceKey && segment.role==out.back().role &&
           previous->end.face==line->start.face && previous->start.face==line->end.face &&
           segment.approximationBoundMm.has_value()==out.back().approximationBoundMm.has_value()) {
            const Vec2 a{previous->start.chart.xMm,previous->start.chart.sMm},
                b{previous->end.chart.xMm,previous->end.chart.sMm},
                c{line->end.chart.xMm,line->end.chart.sMm};
            const auto d=c-a;const double size=d.length();
            const double epsilon=64*std::numeric_limits<double>::epsilon()*std::max({1.,a.length(),b.length(),c.length()});
            const double deviation=size>0?std::abs((b.x-a.x)*d.y-(b.y-a.y)*d.x)/size:1.;
            if(deviation<=epsilon && (b-a).dot(c-b)>0) {
                previous->end=line->end;
                if(segment.approximationBoundMm)out.back().approximationBoundMm=
                    std::max(*out.back().approximationBoundMm,*segment.approximationBoundMm)+deviation;
                continue;
            }
        }
        out.push_back(std::move(segment));
    }
    path.segments=std::move(out);
}
Result<CamContourPath,CamPathError> buildPath(const CamPart &part,const CamContour &contour,
    const CamLayer &layer,const SourceCurveChain &source) {
    using Out=Result<CamContourPath,CamPathError>;
    CamContourPath out{contour.ref,contour.layerId,layer.intent};
    out.innerWallProjection=source.innerWallProjection;
    const auto role=layer.intent==LayerIntent::Cut?CamPathRole::Cut:CamPathRole::Engrave;
    if(source.curves.size()>segmentBudget)return Out::err(error(CamPathIssue::LimitExceeded,"Source primitive capacity exceeded"));
    for(const auto &curve:source.curves) {
        if(curve.sourceKey.empty())return Out::err(error(CamPathIssue::InvalidIdentity,"Source primitive key is missing"));
        const bool xyz=std::holds_alternative<SourceEdge3D>(curve.geometry);
        if((part.source.kind==CamSourceKind::Dxf&&xyz)||(part.source.kind==CamSourceKind::Step&&!xyz))
            return Out::err(error(CamPathIssue::UnsupportedProducer,"Primitive does not match actual source kind"));
        const auto previous=out.segments.empty()?std::optional<ChartPoint>{}:last(out.segments.back().curve).chart;
        auto built=xyz?projectEdge(part.profile,curve,role,previous):splitPrimitive(part.profile,curve,role);
        if(built.isErr())return Out::err(built.error());
        if(built.value().size()>segmentBudget-out.segments.size())return Out::err(error(CamPathIssue::LimitExceeded,"Contour segment capacity exceeded"));
        auto pieces=built.takeValue();out.segments.insert(out.segments.end(),std::make_move_iterator(pieces.begin()),std::make_move_iterator(pieces.end()));
    }
    coalesceCollinearSamples(part.profile, out);
    const auto valid=continuity(part.profile,contour,out);if(valid.isErr())return Out::err(valid.error());
    if(camIsOpenProfile(part.profile)&&out.closed!=contour.closed)return Out::err(error(CamPathIssue::InvalidGeometry,"Source closure differs from contour topology"));
    return Out::ok(std::move(out));
}
}
Result<CamSourcePaths,CamPathError> produceCamPaths(const CamPart &part,
    const std::vector<CamLayer> &layers,const std::vector<SourceCurveChain> &curves,std::uint64_t layerRevision) {
    using namespace camdetail;
    const auto profile=camProfilePerimeter(part.profile);
    if(profile.isErr())return Output::err(profile.error());
    if(part.source.kind!=CamSourceKind::Parametric&&part.source.kind!=CamSourceKind::Dxf&&part.source.kind!=CamSourceKind::Step)
        return Output::err(error(CamPathIssue::UnsupportedProducer,"Unknown source producer"));
    const auto valid=inventory(part,layers,curves);if(valid.isErr())return Output::err(valid.error());
    CamSourcePaths out;out.partId=part.id;out.profile=part.profile;out.layerRevision=layerRevision;
    out.producerSignature="g4-raw-chart-v1/bounded-xyz-v1";
    out.stamp={part.id,part.topologyEpoch,part.geometryRevision,part.craftRevision,part.demand,{}};
    std::map<std::string,const SourceCurveChain *> sources;
    for(const auto &source:curves) {sources.emplace(source.contour.localId,&source);if(source.sourceDigest)out.sourceDigest=source.sourceDigest;}
    std::size_t count=0;
    for(const auto &contour:part.contours) {
        out.stamp.contourIds.push_back(contour.ref.localId);if(!contour.enabled)continue;
        const auto source=sources.find(contour.ref.localId);
        if(source==sources.end())return Output::err({CamPathIssue::MissingPath,
            "/parts/"+part.id+"/contours/"+contour.ref.localId,"Enabled contour source is missing"});
        const auto layer=std::find_if(layers.begin(),layers.end(),[&](const auto &l){return l.id==contour.layerId;});
        auto path=buildPath(part,contour,*layer,*source->second);
        if(path.isErr()) {auto e=path.error();e.path="/parts/"+part.id+"/contours/"+contour.ref.localId+e.path;return Output::err(std::move(e));}
        if(path.value().segments.size()>segmentBudget-count)return Output::err(error(CamPathIssue::LimitExceeded,"Source path capacity exceeded"));
        count+=path.value().segments.size();out.paths.push_back(path.takeValue());
    }
    return Output::ok(std::move(out));
}
} // namespace ltc
