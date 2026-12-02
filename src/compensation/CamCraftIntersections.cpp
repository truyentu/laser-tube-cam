#include "CamCraftGeometry.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace ltc::craftdetail {
namespace {
std::vector<Vec2> lineCircle(const ChartCurve &line,const ChartArc &arc) {
    const auto p=point(line,0),d=tangent(line,0),v=p-xy(arc.center);
    const double b=v.dot(d),c=v.lengthSq()-arc.radiusMm*arc.radiusMm,disc=b*b-c;
    if(disc < -tol::roundTrip*tol::roundTrip)return {};
    const double root=std::sqrt(std::max(0.,disc));return {p+d*(-b-root),p+d*(-b+root)};
}
std::vector<Vec2> circles(const ChartArc &a,const ChartArc &b) {
    const auto c=xy(a.center),v=xy(b.center)-c;const double d=v.length();
    if(d<=tol::coincident||d>a.radiusMm+b.radiusMm+tol::coincident||d<std::abs(a.radiusMm-b.radiusMm)-tol::coincident)return {};
    const double x=(a.radiusMm*a.radiusMm-b.radiusMm*b.radiusMm+d*d)/(2*d);
    const double h2=a.radiusMm*a.radiusMm-x*x;if(h2 < -tol::roundTrip*tol::roundTrip)return {};
    const auto p=c+v*(x/d),n=left(v)*(std::sqrt(std::max(0.,h2))/d);return {p+n,p-n};
}
}
std::vector<Vec2> intersections(const ChartCurve &a,const ChartCurve &b) {
    const auto *aa=std::get_if<ChartArc>(&a),*ab=std::get_if<ChartArc>(&b);
    if(aa&&ab)return circles(*aa,*ab);
    if(aa)return lineCircle(b,*aa);if(ab)return lineCircle(a,*ab);
    const auto p=point(a,0),q=point(b,0),u=tangent(a,0),v=tangent(b,0);const double det=cross(u,v);
    if(std::abs(det)<=tol::parallel)return {};
    return {p+u*(cross(q-p,v)/det)};
}
bool contains(const ChartCurve &curve,Vec2 p) {
    const auto a=point(curve,0),b=point(curve,1);
    if(const auto *arc=std::get_if<ChartArc>(&curve)) {
        if(std::abs((p-xy(arc->center)).length()-arc->radiusMm)>tol::roundTrip)return false;
        if(std::abs(arc->sweepDeg)>=360-tol::angleDeg)return true;
        const double sign=arc->sweepDeg>0?1:-1;
        double angle=sign*std::atan2(cross(a-xy(arc->center),p-xy(arc->center)),(a-xy(arc->center)).dot(p-xy(arc->center)));
        if(angle< -tol::angleDeg*std::numbers::pi/180)angle+=2*std::numbers::pi;
        return angle<=std::abs(arc->sweepDeg)*std::numbers::pi/180+tol::angleDeg*std::numbers::pi/180;
    }
    const auto d=(b-a).normalized();const double t=(p-a).dot(d);
    return std::abs(cross(p-a,d))<=tol::coincident&&t>=-tol::coincident&&t<=(b-a).length()+tol::coincident;
}
Check validateSimple(const CamContourPath &path) {
    // Bounded pairwise validation. No unchecked quadratic work on sampled CAD.
    if(path.segments.size()>4096)return Check::err(error(CamPathIssue::LimitExceeded,"Simple-offset intersection budget exceeded"));
    for(std::size_t i=0;i<path.segments.size();++i)for(std::size_t j=i+1;j<path.segments.size();++j) {
        const auto &a=path.segments[i].curve,&b=path.segments[j].curve;
        const bool adjacent=j==i+1||(i==0&&j+1==path.segments.size());
        auto hits=intersections(a,b);
        for(auto p:{point(a,0),point(a,1),point(b,0),point(b,1)})if(contains(a,p)&&contains(b,p))hits.push_back(p);
        for(const auto p:hits)if(contains(a,p)&&contains(b,p)) {
            const bool endpointA=(p-point(a,0)).length()<=tol::coincident||(p-point(a,1)).length()<=tol::coincident;
            const bool endpointB=(p-point(b,0)).length()<=tol::coincident||(p-point(b,1)).length()<=tol::coincident;
            if(!adjacent||!endpointA||!endpointB)return Check::err(error(CamPathIssue::InvalidGeometry,"Self-intersecting or overlapping contour"));
        }
    }
    return Check::ok(true);
}
} // namespace ltc::craftdetail
