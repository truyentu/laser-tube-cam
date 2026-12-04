#include "CamPathBuilder.h"
#include <core/cam_surface.h>
#include <core/tolerances.h>
#include <core/tube_profile.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <iterator>
#include <utility>

namespace ltc::camdetail {
namespace {
using Point=Result<ChartPoint,CamPathError>;
Point chartPoint(const CamProfile &p,Vec3 v,std::optional<CamFace> preferred={}) {
    if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z))
        return Point::err(error(CamPathIssue::InvalidGeometry,"Nonfinite source edge point"));
    double s=0;
    if(camIsOpenProfile(p)) {
        double best=1e100;
        for(auto face:{CamFace::Left,CamFace::Right,CamFace::Top,CamFace::Bottom,CamFace::Web}) {
            if(preferred&&face!=*preferred)continue;
            const auto interval=camOpenFaceInterval(p,face);if(!interval)continue;
            double candidate=0;
            if(camIsAngleLike(p.kind))candidate=face==CamFace::Left?p.heightMm/2-v.y:p.heightMm+v.z+p.widthMm/2;
            else if(camIsChannelLike(p.kind))candidate=face==CamFace::Left?v.y+p.heightMm/2:face==CamFace::Top?p.heightMm+v.z+p.widthMm/2:1.5*p.heightMm+p.widthMm-v.y;
            else if(p.kind==CamProfileKind::FlatSteel)candidate=v.z+p.widthMm/2;
            else if(p.kind==CamProfileKind::TSteel)candidate=face==CamFace::Top?v.z+p.widthMm/2:p.widthMm+v.y+p.heightMm/2;
            else candidate=face==CamFace::Top?v.z+p.widthMm/2:face==CamFace::Bottom?1.5*p.widthMm-v.z:2*p.widthMm+v.y+(p.heightMm-2*p.wallMm)/2;
            if(candidate<interval.value().first-tol::roundTrip||candidate>interval.value().second+tol::roundTrip)continue;
            const auto value=evaluateCamSurface(p,{v.x,candidate},face);if(value.isErr())continue;
            const double distance=(value.value().position-v).length();if(distance<best){best=distance;s=candidate;}
        }
        if(best>tol::roundTrip)return Point::err(error(CamPathIssue::InvalidGeometry,"Source edge is not on an open mold face"));
        return Point::ok({v.x,s});
    } else if(p.kind==CamProfileKind::Circle) {
        const double radius=p.diameterMm/2;
        const double radial=std::hypot(v.y,v.z);
        // Axis points have no angular direction, even for sub-tolerance stock.
        if(radial<=0||std::abs(radial-radius)>std::min(tol::roundTrip,radius/2))
            return Point::err(error(CamPathIssue::InvalidGeometry,"Source edge is not on the outer Round surface"));
        s=(std::atan2(v.z,v.y)-p.seamAngleDeg*std::numbers::pi/180)*radius;
    } else if(!camHasSharpCorners(p)) {
        TubeProfile tube;tube.type=p.kind==CamProfileKind::Ellipse?ProfileType::Ellipse:
            p.kind==CamProfileKind::Stadium?ProfileType::Stadium:p.kind==CamProfileKind::Square?ProfileType::Square:ProfileType::Rectangular;
        tube.width=p.widthMm;tube.height=p.heightMm;tube.cornerRadius=p.cornerRadiusMm;
        tube.length=p.lengthMm;tube.wallThickness=p.wallMm;
        auto mapper=GeometryFactory::createSurfaceMapper();mapper->setTubeProfile(tube);
        s=mapper->to2D(v).y;
        const auto surface=evaluateCamSurface(p,{v.x,s},std::nullopt);
        if(surface.isErr() || (surface.value().position-v).length()>tol::roundTrip)
            return Point::err({CamPathIssue::InvalidGeometry,"/curves","Source edge is not on the outer closed surface at ("+
                std::to_string(v.x)+","+std::to_string(v.y)+","+std::to_string(v.z)+") s="+std::to_string(s)});
    } else {
        const double w=p.widthMm,h=p.heightMm;
        const std::array<double,4> distances{std::abs(v.y+h/2),std::abs(v.z-w/2),std::abs(v.y-h/2),std::abs(v.z+w/2)};
        const std::array<double,4> coords{v.z+w/2,w+v.y+h/2,w+h+w/2-v.z,2*w+h+h/2-v.y};
        const auto chosen=std::min_element(distances.begin(),distances.end());
        if(*chosen>tol::roundTrip||std::abs(v.y)>h/2+tol::roundTrip||std::abs(v.z)>w/2+tol::roundTrip)
            return Point::err(error(CamPathIssue::InvalidGeometry,"Source edge is not on the outer Rectangle surface"));
        s=coords[static_cast<std::size_t>(chosen-distances.begin())];
    }
    s=std::fmod(s,perimeter(p));if(s<0)s+=perimeter(p);
    return Point::ok({v.x,s});
}
Check validEdge(const SourceEdge3D &e,double quality) {
    if(e.samples.size()<2||e.parameters.size()!=e.samples.size()||e.curveKind.empty()||
       !std::isfinite(e.approximationBoundMm)||e.approximationBoundMm<=0||e.approximationBoundMm>quality)
        return Check::err(error(CamPathIssue::InvalidGeometry,"Missing actual edge sampling parameters or approximation bound"));
    if(e.samples.size()>segmentBudget)return Check::err(error(CamPathIssue::LimitExceeded,"Source edge exceeds sample capacity"));
    const double direction=e.parameters.back()>e.parameters.front()?1:-1;
    for(std::size_t i=0;i<e.parameters.size();++i) {
        if(!std::isfinite(e.parameters[i])||(i&&direction*(e.parameters[i]-e.parameters[i-1])<=0))
            return Check::err(error(CamPathIssue::InvalidGeometry,"Source parameters must be finite and strictly oriented"));
        if(i&&(e.samples[i]-e.samples[i-1]).length()>tol::maxSegment+tol::roundTrip)
            return Check::err(error(CamPathIssue::InvalidGeometry,"Source sample spacing exceeds segment bound"));
    }
    return Check::ok(true);
}
double projectionBound(const CamProfile &p,const std::vector<CamPathSegment> &pieces,
                       Vec3 a,Vec3 b,ChartPoint from,ChartPoint to) {
    double maximum=0;const double dx=to.xMm-from.xMm,ds=to.sMm-from.sMm;
    double maxCurv = camTransverseCurvatureMax(p);
    for(const auto &piece:pieces) {
        maxCurv = std::max(maxCurv, camSegmentTransverseCurvatureMax(p, piece.curve));
        for(const auto node:{first(piece.curve),last(piece.curve)}) {
            const double t=std::abs(dx)>std::abs(ds)?(node.chart.xMm-from.xMm)/dx:(node.chart.sMm-from.sMm)/ds;
            const auto position=evaluateCamSurface(p,node.chart,node.face).value().position;
            maximum=std::max(maximum,(position-(a+(b-a)*t)).length());
        }
    }
    // Linear interpolation error <= sup|f''|/8 for the cylinder YZ law (and H/T Web R-fillet).
    maximum+=ds*ds*maxCurv/8;
    return maximum;
}
Segments span(const CamProfile &p,const SourceCurve &source,CamPathRole role,
              Vec3 a,Vec3 b,ChartPoint from,ChartPoint to,double sourceBound,double quality) {
    SourceCurve projected{source.sourceKey,source.layer,SourceLine2D{{from.xMm,from.sMm},{to.xMm,to.sMm}},source.face};
    if(std::hypot(to.xMm-from.xMm,to.sMm-from.sMm)<=tol::coincident)
        return Segments::err({CamPathIssue::InvalidGeometry,"/curves","Projected CAD sample span is too short: "+source.sourceKey+" xyz="+std::to_string((b-a).length())+" chart="+std::to_string(std::hypot(to.xMm-from.xMm,to.sMm-from.sMm))});
    auto split=splitPrimitive(p,projected,role);if(split.isErr())return split;
    const double bound=sourceBound+projectionBound(p,split.value(),a,b,from,to);
    if(!std::isfinite(bound)||bound>quality)
        return Segments::err(error(CamPathIssue::InvalidGeometry,"XYZ chart approximation exceeds the error budget"));
    auto pieces=split.takeValue();for(auto &piece:pieces)piece.approximationBoundMm=bound;
    return Segments::ok(std::move(pieces));
}
}
Segments projectEdge(const CamProfile &p,const SourceCurve &source,CamPathRole role,std::optional<ChartPoint> previous) {
    const auto &edge=std::get<SourceEdge3D>(source.geometry);
    const double quality=role==CamPathRole::Engrave?tol::chordEngrave:tol::chordCut;
    const auto valid=validEdge(edge,quality);if(valid.isErr())return Segments::err(valid.error());
    if(p.kind==CamProfileKind::Circle&&edge.approximationBoundMm>=p.diameterMm/2)
        return Segments::err(error(CamPathIssue::InvalidGeometry,"Source sampling cannot establish angular winding"));
    const auto initial=chartPoint(p,edge.samples.front(),source.face);if(initial.isErr())return Segments::err(initial.error());
    auto from=initial.value();const double per=perimeter(p);
    if(previous&&!camIsOpenProfile(p))from.sMm+=std::round((previous->sMm-from.sMm)/per)*per;
    std::vector<CamPathSegment> out;
    for(std::size_t i=1;i<edge.samples.size();++i) {
        const auto projected=chartPoint(p,edge.samples[i],source.face);if(projected.isErr())return Segments::err(projected.error());
        auto to=projected.value();const double ds=camIsOpenProfile(p)?to.sMm-from.sMm:std::remainder(to.sMm-from.sMm,per);
        if(!camIsOpenProfile(p)&&std::abs(std::abs(ds/per)-.5)<=tol::angleDeg/360)
            return Segments::err(error(CamPathIssue::InvalidGeometry,"Ambiguous source edge seam jump"));
        to.sMm=from.sMm+ds;
        auto built=span(p,source,role,edge.samples[i-1],edge.samples[i],from,to,edge.approximationBoundMm,quality);
        if(built.isErr())return built;
        if(built.value().size()>segmentBudget-out.size())return Segments::err(error(CamPathIssue::LimitExceeded,"Projected edge capacity exceeded"));
        auto pieces=built.takeValue();out.insert(out.end(),std::make_move_iterator(pieces.begin()),std::make_move_iterator(pieces.end()));
        from=to;
    }
    return Segments::ok(std::move(out));
}
} // namespace ltc::camdetail
