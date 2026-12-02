#include "CamCraftGeometry.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <limits>
#include <core/cam_surface.h>

namespace ltc::craftdetail {
namespace {
ChartCurve shifted(ChartCurve curve,double s) {
    std::visit([&](auto &c){c.start.chart.sMm+=s;c.end.chart.sMm+=s;if constexpr(requires {c.center;})c.center.sMm+=s;},curve);
    return curve;
}
bool inside(const CamContourPath &path,Vec2 p) {
    int crossings=0;
    for(const auto &s:path.segments) {
        const auto a=point(s.curve,0),b=point(s.curve,1);
        if(const auto *arc=std::get_if<ChartArc>(&s.curve)) {
            const double y=(p.y-arc->center.sMm)/arc->radiusMm;if(std::abs(y)>=1)continue;
            const double start=std::atan2(a.y-arc->center.sMm,a.x-arc->center.xMm),sweep=arc->sweepDeg*std::numbers::pi/180;
            for(double angle:{std::asin(y),std::numbers::pi-std::asin(y)})for(int k=-2;k<=2;++k) {
                const double t=(angle+k*2*std::numbers::pi-start)/sweep;
                if(t<0||t>1)continue;const double dy=std::cos(angle)*sweep;
                if((t<=0&&dy<0)||(t>=1&&dy>0))continue;
                if(arc->center.xMm+arc->radiusMm*std::cos(angle)>p.x)++crossings;
            }
        } else if((a.y>p.y)!=(b.y>p.y)) {
            const double x=a.x+(b.x-a.x)*(p.y-a.y)/(b.y-a.y);if(x>p.x)++crossings;
        }
    }
    return crossings%2!=0;
}
bool sameSupport(const ChartCurve &a,const ChartCurve &b) {
    const auto *aa=std::get_if<ChartArc>(&a),*ab=std::get_if<ChartArc>(&b);
    const double eps=64*std::numeric_limits<double>::epsilon();
    const double scale=std::max({1.,point(a,0).length(),point(b,0).length()});
    if(aa&&ab)return (xy(aa->center)-xy(ab->center)).length()<=eps*scale&&std::abs(aa->radiusMm-ab->radiusMm)<=eps*scale;
    if(aa||ab)return false;
    return std::abs(cross(tangent(a,0),tangent(b,0)))<=eps&&std::abs(cross(point(b,0)-point(a,0),tangent(a,0)))<=eps*scale;
}
bool periodicScrapMidpoint(const CamProfile &profile,const CamContourPath &path,const SurfaceNode &node,Vec2 attach,Vec2 mid) {
    const auto surface=evaluateCamSurface(profile,chart(attach),node.face);
    if(surface.isErr())return false;
    const auto xyz=surface.value().position;
    const auto ends=camEndBounds(profile,xyz.y,xyz.z);
    const double scrap=std::abs(attach.x-ends.first)<std::abs(attach.x-ends.second)?-1.:1.;
    const double perimeter=camdetail::perimeter(profile);
    // Compare with the compensated cutoff itself in the same periodic chart.
    // A ray parallel to X intersects a valid cutoff exactly once per turn.
    std::optional<double> boundary;
    for(const auto &segment:path.segments) {
        const auto a=point(segment.curve,0),b=point(segment.curve,1);
        const double winding=std::round((mid.y-(a.y+b.y)/2)/perimeter);
        const double s=mid.y-winding*perimeter;
        if(s<std::min(a.y,b.y)-tol::roundTrip || s>std::max(a.y,b.y)+tol::roundTrip)continue;
        if(!std::holds_alternative<ChartLine>(segment.curve) || std::abs(b.y-a.y)<=tol::parallel)return false;
        const double x=a.x+(b.x-a.x)*std::clamp((s-a.y)/(b.y-a.y),0.,1.);
        if(boundary && std::abs(*boundary-x)>tol::roundTrip)return false;
        boundary=x;
    }
    return boundary && scrap*(mid.x-*boundary)>=-tol::roundTrip;
}
std::optional<Vec2> obstruction(const ChartCurve &lead,const ChartCurve &body,Vec2 attach,double perimeter) {
    auto hits=intersections(lead,body);
    // Only coincident supports need overlap witnesses. Nearby tangent points
    // are not intersections merely because they lie within geometry tolerance.
    if(sameSupport(lead,body))for(auto p:{point(lead,0),point(lead,1),point(lead,.5),point(body,0),point(body,1),point(body,.5)})
        if(contains(lead,p)&&contains(body,p))hits.push_back(p);
    for(auto p:hits)if(contains(lead,p)&&contains(body,p)&&
        std::hypot(p.x-attach.x,std::remainder(p.y-attach.y,perimeter))>tol::roundTrip)return p;
    return std::nullopt;
}
}
Check validateLeads(const CamProfile &profile,const CamContourPath &path,ContourKind kind,const std::vector<CamPathSegment> &leads,bool in,bool flipped,const CamContourPath *closedReference) {
    const auto &reference=closedReference?*closedReference:path;
    if(leads.empty())return Check::ok(true);
    if(path.segments.size()>4096||leads.size()>4096||path.segments.size()*leads.size()>budget)
        return Check::err(error(CamPathIssue::LimitExceeded,"Lead intersection budget exceeded"));
    const auto attach=point(in?path.segments.front().curve:path.segments.back().curve,in?0:1);
    const double per=camdetail::perimeter(profile);const bool open=camIsOpenProfile(profile);
    const bool periodic=reference.closed&&closureDelta(reference).length()>tol::roundTrip;
    for(const auto &lead:leads) {
        for(const auto &body:reference.segments) {
            const double winding=open?0:std::round((point(lead.curve,.5).y-point(body.curve,.5).y)/per);
            for(int k=open?0:-1;k<=(open?0:1);++k)if(const auto hit=obstruction(lead.curve,shifted(body.curve,(winding+k)*per),attach,open?std::numeric_limits<double>::infinity():per))
                return Check::err({CamPathIssue::InvalidGeometry,"/craft/lead","Lead intersects "+body.sourceKey+" at ("+
                    std::to_string(hit->x)+","+std::to_string(hit->y)+"); attachment=("+std::to_string(attach.x)+","+std::to_string(attach.y)+")"});
        }
        if(reference.closed&&!periodic&&inside(reference,point(lead.curve,.5))!=((kind==ContourKind::Hole)!=flipped))
            return Check::err({CamPathIssue::InvalidGeometry,"/craft/lead","Lead lies in retained material; midpoint=("+
                std::to_string(point(lead.curve,.5).x)+","+std::to_string(point(lead.curve,.5).y)+"), area="+std::to_string(area(path))+", kind="+std::to_string(static_cast<int>(kind))});
        const auto node=in?camdetail::first(path.segments.front().curve):camdetail::last(path.segments.back().curve);
        if(!reference.closed&&kind==ContourKind::Cutoff) {
            const auto mid=point(lead.curve,.5),a=point(in?path.segments.front().curve:path.segments.back().curve,0),b=point(in?path.segments.front().curve:path.segments.back().curve,1);
            if(std::abs(b.y-a.y)<=tol::parallel)return Check::err(error(CamPathIssue::InvalidGeometry,"Open cutoff has no transverse span"));
            const double boundary=a.x+(b.x-a.x)*(mid.y-a.y)/(b.y-a.y);
            const auto xyz=evaluateCamSurface(profile,node.chart,node.face).value().position;
            const auto ends=camEndBounds(profile,xyz.y,xyz.z);const double scrap=std::abs(attach.x-ends.first)<std::abs(attach.x-ends.second)?-1.:1.;
            if(scrap*(flipped?-1:1)*(mid.x-boundary)<-tol::roundTrip)return Check::err(error(CamPathIssue::InvalidGeometry,"Open lead enters retained material"));
        }
        if(periodic && !flipped && (kind!=ContourKind::Cutoff || !periodicScrapMidpoint(profile,reference,node,attach,point(lead.curve,.5))))
            return Check::err(error(CamPathIssue::InvalidGeometry,"Periodic cutoff lead midpoint lies in retained material or has ambiguous scrap side"));
    }
    return Check::ok(true);
}
} // namespace ltc::craftdetail
