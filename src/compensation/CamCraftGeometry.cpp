#include "CamCraftGeometry.h"
#include <core/cam_surface.h>
#include <algorithm>
#include <cmath>
#include <numbers>

namespace ltc::craftdetail {
CamPathError error(CamPathIssue code,const char *message) {return {code,"/craft",message};}
Vec2 rotate(Vec2 p,double a) {return {p.x*std::cos(a)-p.y*std::sin(a),p.x*std::sin(a)+p.y*std::cos(a)};}
double length(const ChartCurve &curve) {
    return std::visit([](const auto &c) {
        if constexpr(requires {c.radiusMm;})return c.radiusMm*std::abs(c.sweepDeg)*std::numbers::pi/180;
        else return (xy(c.end.chart)-xy(c.start.chart)).length();
    },curve);
}
double length(const CamContourPath &path) {double out=0;for(const auto &s:path.segments)out+=length(s.curve);return out;}
Vec2 point(const ChartCurve &curve,double t) {
    return std::visit([&](const auto &c)->Vec2 {
        if(t<=0)return xy(c.start.chart);if(t>=1)return xy(c.end.chart);
        if constexpr(requires {c.center;})return xy(c.center)+rotate(xy(c.start.chart)-xy(c.center),c.sweepDeg*t*std::numbers::pi/180);
        else return xy(c.start.chart)+(xy(c.end.chart)-xy(c.start.chart))*t;
    },curve);
}
Vec2 tangent(const ChartCurve &curve,double t) {
    if(const auto *arc=std::get_if<ChartArc>(&curve))return left(point(curve,t)-xy(arc->center)).normalized()*(arc->sweepDeg>0?1:-1);
    return (point(curve,1)-point(curve,0)).normalized();
}
double area(const CamContourPath &path) {
    double twice=0;
    for(const auto &s:path.segments) {
        const auto a=point(s.curve,0),b=point(s.curve,1);twice+=cross(a,b);
        if(const auto *arc=std::get_if<ChartArc>(&s.curve)) {
            const double angle=arc->sweepDeg*std::numbers::pi/180;
            twice+=arc->radiusMm*arc->radiusMm*(angle-std::sin(angle));
        }
    }
    return twice/2;
}
Vec2 closureDelta(const CamContourPath &p) {return point(p.segments.back().curve,1)-point(p.segments.front().curve,0);}
double cutoffScrapSign(const CamPart &part,const CamContourPath &path) {
    const auto found=std::find_if(part.contours.begin(),part.contours.end(),[&](const auto &c){return c.ref==path.contour;});
    if(found!=part.contours.end() && found->cutoffEnd!=CutoffEnd::Unknown)
        return found->cutoffEnd==CutoffEnd::Start?-1.:1.;
    const auto node=camdetail::first(path.segments.front().curve);
    const auto xyz=evaluateCamSurface(part.profile,node.chart,node.face).value().position;
    const auto ends=camEndBounds(part.profile,xyz.y,xyz.z);
    return std::abs(xyz.x-ends.first)<std::abs(xyz.x-ends.second)?-1.:1.;
}
CamPathSegment slice(const CamProfile &profile,const CamPathSegment &s,double a,double b) {
    auto out=s;
    std::visit([&](auto &c) {
        const auto from=point(s.curve,a),to=point(s.curve,b);
        c.start.chart=chart(from);c.end.chart=chart(to);
        c.start.normalLocal=evaluateCamSurface(profile,c.start.chart,c.start.face).value().normal;
        c.end.normalLocal=evaluateCamSurface(profile,c.end.chart,c.end.face).value().normal;
        if constexpr(requires {c.sweepDeg;})c.sweepDeg*=b-a;
    },out.curve);
    return out;
}
Segments rebuild(const CamProfile &p,const CamPathSegment &s,const SourceCurve &source) {
    return camdetail::splitPrimitive(p,source,s.role,s.approximationBoundMm,camdetail::first(s.curve).face);
}
namespace {
void translate(CamPathSegment &s,Vec2 delta) {
    std::visit([&](auto &v) {
        v.start.chart=chart(xy(v.start.chart)+delta);v.end.chart=chart(xy(v.end.chart)+delta);
        if constexpr(requires {v.center;})v.center=chart(xy(v.center)+delta);
    },s.curve);
}
}
Check rotateStart(const CamProfile &profile,CamContourPath &path,double arclength) {
    const double total=length(path);if(!std::isfinite(arclength)||total<=tol::coincident)return Check::err(error(CamPathIssue::InvalidGeometry,"Invalid start arclength"));
    arclength=std::fmod(arclength,total);if(arclength<0)arclength+=total;
    if(arclength<=tol::coincident)return Check::ok(true);
    std::vector<CamPathSegment> before,after;double pos=0;const auto delta=closureDelta(path);
    for(const auto &s:path.segments) {
        const double n=length(s.curve),end=pos+n;
        if(end<=arclength+tol::coincident)before.push_back(s);
        else if(pos>=arclength-tol::coincident)after.push_back(s);
        else {const double t=(arclength-pos)/n;before.push_back(slice(profile,s,0,t));after.push_back(slice(profile,s,t,1));}
        pos=end;
    }
    if(after.size()+before.size()>budget)return Check::err(error(CamPathIssue::LimitExceeded,"Start split exceeds path budget"));
    for(auto &s:before){translate(s,delta);after.push_back(std::move(s));}path.segments=std::move(after);
    return Check::ok(true);
}
Check move(const CamPart &part,CamContourPath &path,ContourKind kind,const MoveIntent &intent) {
    if(!std::isfinite(intent.dxMm)||!std::isfinite(intent.dyMm))
        return Check::err(error(CamPathIssue::InvalidGeometry,"Nonfinite hole move"));
    if(intent.dxMm==0 && intent.dyMm==0)return Check::ok(true);
    const auto srcContour=std::find_if(part.contours.begin(),part.contours.end(),
        [&](const auto &c){return c.ref==path.contour;});
    const bool allowOpenHole=srcContour!=part.contours.end()&&srcContour->openCut;
    if(kind!=ContourKind::Hole || (!path.closed && !allowOpenHole))
        return Check::err(error(CamPathIssue::InvalidGeometry,"Move requires a closed hole"));
    auto out=path;out.segments.clear();
    for(const auto &segment:path.segments) {
        SourceCurve source;source.sourceKey=segment.sourceKey;
        const auto delta=Vec2{intent.dxMm,intent.dyMm};
        if(const auto *a=std::get_if<ChartArc>(&segment.curve))
            source.geometry=SourceArc2D{point(segment.curve,0)+delta,point(segment.curve,1)+delta,xy(a->center)+delta,a->radiusMm,a->sweepDeg};
        else source.geometry=SourceLine2D{point(segment.curve,0)+delta,point(segment.curve,1)+delta};
        if(camIsOpenProfile(part.profile))source.face=camdetail::first(segment.curve).face;
        auto pieces=camdetail::splitPrimitive(part.profile,source,segment.role,segment.approximationBoundMm);
        if(pieces.isErr())return Check::err(pieces.error());
        std::vector<double> fractions{0,1};
        if(const auto *a=std::get_if<ChartArc>(&segment.curve)) {
            const double theta=std::atan2(a->start.chart.sMm-a->center.sMm,a->start.chart.xMm-a->center.xMm);
            const double sweep=a->sweepDeg*std::numbers::pi/180;
            for(int k=-6;k<=6;++k){const double t=(k*std::numbers::pi/2-theta)/sweep;if(t>0&&t<1)fractions.push_back(t);}
        }
        const auto face=camdetail::first(segment.curve).face;
        for(double t:fractions) {
            const auto v=point(segment.curve,t)+delta;
            if(v.x<tol::coincident || v.x>axialEnvelopeMaxMm(part.profile)-tol::coincident)
                return Check::err(error(CamPathIssue::InvalidGeometry,"Moved hole exceeds axial stock bounds"));
            if(camIsOpenProfile(part.profile)) {
                const auto domain=face?camOpenFaceInterval(part.profile,*face):std::nullopt;
                if(!domain || v.y<=domain->first+tol::coincident || v.y>=domain->second-tol::coincident)
                    return Check::err(error(CamPathIssue::InvalidGeometry,"Moved hole crosses free flange edge or face root"));
            }
        }
        if(pieces.value().size()>budget-out.segments.size())return Check::err(error(CamPathIssue::LimitExceeded,"Moved hole exceeds segment budget"));
        for(auto &s:pieces.takeValue())out.segments.push_back(std::move(s));
    }
    for(auto &v:out.innerWallProjection){v.x+=intent.dxMm;v.y+=intent.dyMm;}
    path=std::move(out);return Check::ok(true);
}
} // namespace ltc::craftdetail
