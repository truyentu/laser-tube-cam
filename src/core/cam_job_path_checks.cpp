#include "cam_job_checks.h"
#include <core/cam_path_validation.h>
#include <core/cam_surface.h>
#include <core/tolerances.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <set>

namespace ltc::jobdetail {
namespace {
Check fail(CamPathIssue code,const std::string &path,const char *message) {
    return Check::err({code,path,message});
}
Check checkSegments(const CamProfile &profile,const CamContourPath &path,std::size_t &budget) {
    if(path.segments.empty())return fail(CamPathIssue::MissingPath,"/segments","Empty contour path");
    for(std::size_t i=0;i<path.segments.size();++i) {
        const auto &s=path.segments[i]; const auto field="/segments/"+std::to_string(i);
        const auto cost=std::holds_alternative<ChartArc>(s.curve)?3u:2u;
        if(cost>expansionLimit-budget)return fail(CamPathIssue::LimitExceeded,"/segments","Path control point budget exceeded");
        budget+=cost;
        if(s.sourceKey.empty())return fail(CamPathIssue::InvalidIdentity,field+"/sourceKey","Missing primitive provenance");
        if(s.role<CamPathRole::Cut||s.role>CamPathRole::MicrojointGap||
           (path.intent==LayerIntent::Engrave&&s.role!=CamPathRole::Engrave)||
           (path.intent==LayerIntent::Cut&&s.role==CamPathRole::Engrave))
            return fail(CamPathIssue::InvalidIdentity,field+"/role","Role differs from assigned process intent");
        const auto chord=path.intent==LayerIntent::Cut?tol::chordCut:tol::chordEngrave;
        if(s.approximationBoundMm&&(!std::isfinite(*s.approximationBoundMm)||*s.approximationBoundMm<0||*s.approximationBoundMm>chord))
            return fail(CamPathIssue::InvalidGeometry,field+"/approximationBoundMm","Invalid source approximation bound");
        const auto v=validateChartCurve(profile,s.curve);
        if(v.isErr()){auto e=v.error();e.path=field+e.path;return Check::err(std::move(e));}
    }
    return Check::ok(true);
}
bool hasCraft(const JobSourceProvenance &c, const CamSourcePaths &paths) {
    return std::any_of(c.craft.contours.begin(),c.craft.contours.end(),[&](const auto &entry){
        const auto &i=entry.second;
        return hasAnyCraftIntent(i)&&std::any_of(paths.paths.begin(),paths.paths.end(),
            [&](const auto &path){return path.contour.localId==entry.first&&path.intent==LayerIntent::Cut;});
    });
}
Check checkPaths(const CamJob &job,const CamJobSource &source,const CamSourcePaths &paths,std::size_t &budget) {
    const auto &c=source.captured;
    std::map<ContourRef,const CamContour *> enabled;
    for(const auto &contour:c.contours)if(contour.enabled)enabled.emplace(contour.ref,&contour);
    std::set<ContourRef> seen;
    for(std::size_t i=0;i<paths.paths.size();++i) {
        const auto &p=paths.paths[i]; const auto field="/paths/"+std::to_string(i);
        const auto contour=enabled.find(p.contour);
        const auto layer=std::find_if(job.layers.begin(),job.layers.end(),[&](const auto &l){return l.id==p.layerId;});
        if(contour==enabled.end()||!seen.insert(p.contour).second||contour->second->layerId!=p.layerId||
           layer==job.layers.end()||p.intent!=layer->intent)
            return fail(CamPathIssue::InvalidIdentity,field,"Invalid qualified path, binding or process intent");
        const auto craft=c.craft.contours.find(p.contour.localId);
        const bool openClosure=craft!=c.craft.contours.end()&&
            ((craft->second.start&&craft->second.start->closureMode!=ClosureMode::Seal)||
             craft->second.bridge.has_value()||
             (craft->second.flycut&&craft->second.flycut->kind==FlycutKind::SquareHole));
        const bool openCutoff=camIsOpenProfile(paths.profile)&&contour->second->kind==ContourKind::Cutoff;
        if(p.intent==LayerIntent::Cut && (p.closed!=(contour->second->closed&&!openClosure)||(openCutoff&&p.closed)))
            return fail(CamPathIssue::InvalidGeometry,field+"/closed","Path topology differs from section/contour topology");
        const auto v=checkSegments(paths.profile,p,budget);
        if(v.isErr()){auto e=v.error();e.path=field+e.path;return Check::err(std::move(e));}
    }
    if(seen.size()!=enabled.size())return fail(CamPathIssue::MissingPath,"/paths","Enabled contour is missing a path");
    if(paths.producerSignature!=(hasCraft(c,paths)?"g4-craft-chart-v1":"g4-raw-chart-v1/bounded-xyz-v1"))
        return fail(CamPathIssue::UnsupportedProducer,"/producerSignature","Unsupported or unapplied Craft producer");
    return Check::ok(true);
}
bool onSweep(double angle,double start,double sweep) {
    double delta=std::fmod(sweep>0?angle-start:start-angle,2*std::numbers::pi);
    if(delta<0)delta+=2*std::numbers::pi;
    return delta<=std::abs(sweep)+tol::angleDeg*std::numbers::pi/180;
}
std::pair<double,double> xBounds(const ChartCurve &curve) {
    return std::visit([](const auto &c) {
        double lo=std::min(c.start.chart.xMm,c.end.chart.xMm),hi=std::max(c.start.chart.xMm,c.end.chart.xMm);
        if constexpr(requires {c.radiusMm;}) {
            const auto a=std::atan2(c.start.chart.sMm-c.center.sMm,c.start.chart.xMm-c.center.xMm);
            const auto sweep=c.sweepDeg*std::numbers::pi/180;
            if(onSweep(0,a,sweep))hi=std::max(hi,c.center.xMm+c.radiusMm);
            if(onSweep(std::numbers::pi,a,sweep))lo=std::min(lo,c.center.xMm-c.radiusMm);
        }
        return std::pair{lo,hi};
    },curve);
}
Check checkPlacement(const CamResult &r,const ResultPlacement &placement,const CamJobSource &source,
                     const CamSourcePaths &paths) {
    const auto &p=source.captured.profile;
    if(placement.flipZ&&!canFlipPlacementZ(p.kind))
        return fail(CamPathIssue::UnsupportedProducer,"/flipZ","Flip is not a supported section symmetry");
    const double symmetry=p.kind==CamProfileKind::Square?90.:
        (!canFlipPlacementZ(p.kind))?360.:180.;
    if(p.kind!=CamProfileKind::Circle&&std::abs(std::remainder(placement.rotationDeg,symmetry))>tol::angleDeg)
        return fail(CamPathIssue::UnsupportedProducer,"/rotationDeg","Rotation is not a supported section symmetry");
    std::set<std::string> expected,actual(placement.contourIds.begin(),placement.contourIds.end());
    for(const auto &c:source.captured.contours)if(c.enabled)expected.insert(c.ref.localId);
    for(const auto &id:actual)if(!expected.contains(id))
        return fail(CamPathIssue::InvalidIdentity,"/contourIds","Placement references a disabled or unknown contour");
    if(actual.empty())return fail(CamPathIssue::InvalidIdentity,"/contourIds","Placement has no contour");
    for(const auto &path:paths.paths)if(actual.contains(path.contour.localId))for(const auto &segment:path.segments) {
        const auto [lo,hi]=xBounds(segment.curve);
        const double lower=(placement.flipZ?placement.lengthMm-hi:lo)+placement.offsetMm,
            upper=(placement.flipZ?placement.lengthMm-lo:hi)+placement.offsetMm;
        if(!std::isfinite(lower)||!std::isfinite(upper)||lower < -tol::roundTrip||
            upper>r.stock->lengthMm-r.stock->reservedTailMm+tol::roundTrip)
            return fail(CamPathIssue::InvalidGeometry,"/stock","Complete path including leads exceeds usable stock bounds");
    }
    return Check::ok(true);
}
}
Check checkSourcePaths(const CamJob &job) {
    std::set<PartId> seen; std::size_t budget=0;
    for(std::size_t i=0;i<job.paths.size();++i) {
        const auto &p=job.paths[i]; const auto field="/job/paths/"+std::to_string(i);
        const auto source=std::find_if(job.sources.begin(),job.sources.end(),[&](const auto &s){return s.captured.partId==p.partId;});
        if(source==job.sources.end()||!seen.insert(p.partId).second)
            return fail(CamPathIssue::InvalidIdentity,"/job/paths","Duplicate or unreferenced source paths");
        const auto &c=source->captured;
        if(p.stamp.partId!=c.partId||p.stamp.topologyEpoch!=c.topologyEpoch||p.stamp.geometryRevision!=c.geometryRevision||
           p.stamp.craftRevision!=c.craftRevision||p.layerRevision!=job.layerRevision||p.profile!=c.profile||
           p.sourceDigest!=source->sourceDigest||p.stamp.demand<=0)
            return fail(CamPathIssue::StaleInput,field+"/stamp","Path snapshot differs from captured source");
        for(const auto &r:job.results)for(const auto &stamp:r.inputStamps)
            if(stamp.partId==p.partId&&stamp!=p.stamp)
                return fail(CamPathIssue::StaleInput,field+"/stamp","Path input differs from result");
        if(source->kind==CamSourceKind::Step&&camProfilePerimeter(p.profile).isErr())
            return fail(CamPathIssue::UnsupportedProducer,"/job/sources/"+std::to_string(source-job.sources.begin())+"/kind","STEP section is unsupported");
        const auto v=checkPaths(job,*source,p,budget);
        if(v.isErr()){auto e=v.error();e.path=field+e.path;return Check::err(std::move(e));}
    }
    return Check::ok(true);
}
Check checkResultPaths(const CamJob &job) {
    std::map<PartId,const CamJobSource *> sources;
    std::map<PartId,const CamSourcePaths *> paths;
    for(const auto &s:job.sources)sources.emplace(s.captured.partId,&s);
    for(const auto &p:job.paths)paths.emplace(p.partId,&p);
    for(std::size_t i=0;i<job.results.size();++i)for(std::size_t n=0;n<job.results[i].placementItems.size();++n) {
        const auto &r=job.results[i]; const auto &p=r.placementItems[n];
        const auto v=checkPlacement(r,p,*sources.at(p.partId),*paths.at(p.partId));
        if(v.isErr()) {
            auto e=v.error(); const auto field="/job/results/"+std::to_string(i);
            e.path=e.path=="/stock"?field+"/stock":field+"/placements/"+std::to_string(n)+e.path;
            return Check::err(std::move(e));
        }
    }
    return Check::ok(true);
}
} // namespace ltc::jobdetail
