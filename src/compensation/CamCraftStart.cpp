#include "CamCraftGeometry.h"
#include <core/cam_surface.h>
#include <algorithm>
#include <cmath>
#include <numbers>
#include <limits>

namespace ltc::craftdetail {
namespace {
constexpr double pi=std::numbers::pi;
struct Candidate {double at=0,side=0;Vec2 p;double z=0;bool vertex=false;};
using Candidates=std::vector<Candidate>;
bool corner(const CamContourPath &path,std::size_t i) {
    const auto &a=path.segments[(i+path.segments.size()-1)%path.segments.size()],&b=path.segments[i];
    const bool face=camdetail::last(a.curve).face!=camdetail::first(b.curve).face;
    return face||(a.sourceKey!=b.sourceKey&&1-tangent(a.curve,1).dot(tangent(b.curve,0))>tol::parallel);
}
void add(Candidates &out,const CamProfile &p,const CamPathSegment &s,double base,double t,bool vertex=false) {
    if(t<0||t>1)return;const auto v=point(s.curve,t);
    const auto face=std::visit([](const auto &c){return c.start.face;},s.curve);
    const auto surface=evaluateCamSurface(p,chart(v),face);if(surface.isErr())return;
    out.push_back({base+t*length(s.curve),std::abs(t-.5)<=tol::parallel?length(s.curve):0,v,surface.value().position.z,vertex});
}
void atS(Candidates &out,const CamProfile &p,const CamPathSegment &s,double base,double value) {
    const auto a=point(s.curve,0),b=point(s.curve,1);
    if(const auto *arc=std::get_if<ChartArc>(&s.curve)) {
        const double y=(value-arc->center.sMm)/arc->radiusMm;if(std::abs(y)>1)return;
        const double first=std::atan2(a.y-arc->center.sMm,a.x-arc->center.xMm),sweep=arc->sweepDeg*pi/180;
        for(double angle:{std::asin(y),pi-std::asin(y)})for(int k=-2;k<=2;++k)
            add(out,p,s,base,(angle+2*k*pi-first)/sweep);
    } else if(std::abs(b.y-a.y)>tol::coincident)add(out,p,s,base,(value-a.y)/(b.y-a.y));
    else if(std::abs(value-a.y)<=tol::roundTrip)add(out,p,s,base,.5);
}
Candidates candidates(const CamProfile &p,const CamContourPath &path,double accuracy) {
    Candidates out;double base=0;const double per=camdetail::perimeter(p);
    for(std::size_t i=0;i<path.segments.size();++i) {
        const auto &s=path.segments[i];
        const double size=length(s.curve);add(out,p,s,base,0,corner(path,i));add(out,p,s,base,.5);
        if(size>4*accuracy) {add(out,p,s,base,2*accuracy/size);add(out,p,s,base,1-2*accuracy/size);}
        if(const auto *a=std::get_if<ChartArc>(&s.curve)) {
            const double start=std::atan2(a->start.chart.sMm-a->center.sMm,a->start.chart.xMm-a->center.xMm);
            for(int k=-4;k<=4;++k)add(out,p,s,base,(k*pi/2-start)/(a->sweepDeg*pi/180));
        }
        const double lo=std::min(point(s.curve,0).y,point(s.curve,1).y)-(std::holds_alternative<ChartArc>(s.curve)?2*std::get<ChartArc>(s.curve).radiusMm:0);
        const double hi=std::max(point(s.curve,0).y,point(s.curve,1).y)+(std::holds_alternative<ChartArc>(s.curve)?2*std::get<ChartArc>(s.curve).radiusMm:0);
        if(p.kind==CamProfileKind::Circle&&hi-lo<per*4) {
            const double target=p.diameterMm/2*(pi/2-p.seamAngleDeg*pi/180);
            for(double k=std::floor((lo-target)/per);k<=std::ceil((hi-target)/per);++k)atS(out,p,s,base,target+k*per);
        }
        base+=size;
    }
    return out;
}
bool legal(const CamContourPath &path,const Candidate &c,const StartIntent &s) {
    if(!s.avoidCorner&&!s.avoidVertex)return true;
    const double total=length(path);double base=0;
    for(std::size_t i=0;i<path.segments.size();++i) {
        const auto &previous=path.segments[(i+path.segments.size()-1)%path.segments.size()],&current=path.segments[i];
        const bool vertex=previous.sourceKey!=current.sourceKey||corner(path,i);
        const double d=std::abs(c.at-base),cyclic=std::min(d,total-d);
        if(cyclic<s.accuracy&&((s.avoidVertex&&vertex)||(s.avoidCorner&&corner(path,i))))return false;
        base+=length(current.curve);
    }
    return true;
}
double sectionS(const CamProfile &p,double angle) {
    const double theta=(90-angle)*pi/180;
    if(p.kind==CamProfileKind::Circle)return p.diameterMm/2*(theta-p.seamAngleDeg*pi/180);
    const double y=std::cos(theta),z=std::sin(theta),halfH=p.heightMm/2,halfW=p.widthMm/2;
    const double ty=std::abs(y)>tol::parallel?halfH/std::abs(y):std::numeric_limits<double>::infinity();
    const double tz=std::abs(z)>tol::parallel?halfW/std::abs(z):std::numeric_limits<double>::infinity();
    const double t=std::min(ty,tz),yy=y*t,zz=z*t;
    if(yy<=-halfH+tol::roundTrip)return zz+halfW;
    if(zz>=halfW-tol::roundTrip)return p.widthMm+yy+halfH;
    if(yy>=halfH-tol::roundTrip)return p.widthMm+p.heightMm+halfW-zz;
    return 2*p.widthMm+p.heightMm+halfH-yy;
}
Candidates angleCandidates(const CamProfile &p,const CamContourPath &path,double angle) {
    Candidates out;double base=0;const double target=sectionS(p,angle),per=camdetail::perimeter(p);
    for(const auto &s:path.segments) {
        double lo=std::min(point(s.curve,0).y,point(s.curve,1).y),hi=std::max(point(s.curve,0).y,point(s.curve,1).y);
        if(const auto *a=std::get_if<ChartArc>(&s.curve)){lo=a->center.sMm-a->radiusMm;hi=a->center.sMm+a->radiusMm;}
        if((hi-lo)/per>4)return {}; // bounded operation, not a scan over arbitrary winding
        for(double k=std::floor((lo-target)/per);k<=std::ceil((hi-target)/per);++k)atS(out,p,s,base,target+k*per);
        base+=length(s.curve);
    }
    return out;
}
double score(const Candidate &c,StartPriority priority) {
    switch(priority){case StartPriority::Near:return c.p.x;case StartPriority::Far:return -c.p.x;
    case StartPriority::LongSide:return -c.side;case StartPriority::MaxZ:return -c.z;}
    return 0;
}
void rank(Candidates &c,const StartIntent &s) {
    for(std::size_t i=0;i<4&&c.size()>1;++i)if(s.enabled[i]) {
        double best=std::numeric_limits<double>::infinity();for(const auto &v:c)best=std::min(best,score(v,s.priority[i]));
        std::erase_if(c,[&](const auto &v){return score(v,s.priority[i])>best+s.accuracy;});
    }
}
}
bool allowedStart(const CamContourPath &path,double at,const StartIntent &s) {
    return legal(path,Candidate{at},s);
}
void reversePath(const CamProfile &profile,CamContourPath &path) {
    std::reverse(path.segments.begin(),path.segments.end());
    for(auto &segment:path.segments)std::visit([](auto &c){std::swap(c.start,c.end);if constexpr(requires {c.sweepDeg;})c.sweepDeg=-c.sweepDeg;},segment.curve);
    std::vector<CamPathSegment> canonical;
    for(const auto &s:path.segments) {
        if(const auto *a=std::get_if<ChartArc>(&s.curve);a&&a->sweepDeg<=-360) {
            canonical.push_back(slice(profile,s,0,.5));canonical.push_back(slice(profile,s,.5,1));
        } else canonical.push_back(s);
    }
    path.segments=std::move(canonical);
}
Check reverse(const CamProfile &profile,CamContourPath &path,ContourKind kind,const ReverseIntent &intent) {
    bool flip=intent.reversed;
    if(intent.explicitWinding && *intent.explicitWinding!=WindingTarget::Toggle) {
        const double direction=kind==ContourKind::Hole?area(path):closureDelta(path).y;
        flip=(direction<0)!=(*intent.explicitWinding==WindingTarget::Clockwise);
    }
    if(flip)reversePath(profile,path);
    return Check::ok(true);
}
Check closure(const CamProfile &profile,CamContourPath &path,const StartIntent &intent) {
    if(intent.closureMode==ClosureMode::Seal)return Check::ok(true);
    const double total=length(path),n=intent.closureLengthMm;
    if(!path.closed||!std::isfinite(n)||n<=tol::coincident||n>=total-tol::coincident)
        return Check::err(error(CamPathIssue::InvalidGeometry,"Closure requires a closed loop and 0 < length < perimeter"));
    std::vector<CamPathSegment> pieces;double base=0;
    const double stop=intent.closureMode==ClosureMode::Gap?total-n:n;
    for(const auto &s:path.segments) {
        if(base>=stop)break;
        const double size=length(s.curve),take=std::min(size,stop-base);
        if(take>0)pieces.push_back(take>=size?s:slice(profile,s,0,take/size));
        base+=size;
    }
    if(intent.closureMode==ClosureMode::Gap){path.segments=std::move(pieces);path.closed=false;}
    else {
        const auto delta=closureDelta(path);
        for(auto &s:pieces) {
            std::visit([&](auto &c){c.start.chart=chart(xy(c.start.chart)+delta);c.end.chart=chart(xy(c.end.chart)+delta);if constexpr(requires {c.center;})c.center=chart(xy(c.center)+delta);},s.curve);
            path.segments.push_back(std::move(s));
        }
        path.closed=false;
    }
    return Check::ok(true);
}
Check selectStart(const CamPart &part,CamContourPath &path,ContourKind kind,const ContourCraftIntent &intent) {
    if(intent.start&&intent.start->manualPositionRatio) {
        if(path.closed)return rotateStart(part.profile,path,*intent.start->manualPositionRatio*length(path));
        if(*intent.start->manualPositionRatio>.5)reversePath(part.profile,path);
        return Check::ok(true);
    }
    if(!path.closed) {
        bool reverse=false;
        if(intent.start && intent.start->method==StartMethod::Priority)
            for(std::size_t i=0;i<4;++i)if(intent.start->enabled[i]){reverse=intent.start->priority[i]==StartPriority::Far;break;}
        if(reverse) {
            std::reverse(path.segments.begin(),path.segments.end());
            for(auto &segment:path.segments)std::visit([](auto &c){std::swap(c.start,c.end);if constexpr(requires {c.sweepDeg;})c.sweepDeg=-c.sweepDeg;},segment.curve);
        }
        return Check::ok(true);
    }
    const bool section=intent.lead&&intent.lead->sectionPosition&&kind==ContourKind::Cutoff;
    const bool hole=intent.lead&&intent.lead->holePosition&&kind==ContourKind::Hole;
    if(!intent.start&&!section&&!hole)return Check::ok(true);
    if(path.segments.size()>budget/32)
        return Check::err(error(CamPathIssue::LimitExceeded,"Start candidate work budget exceeded"));
    auto settings=intent.start.value_or(StartIntent{});
    const bool angle=section||(kind==ContourKind::Cutoff&&settings.method==StartMethod::Angle&&!hole);
    const double degrees=section?intent.lead->sectionAngle:settings.angle;
    auto choices=angle?angleCandidates(part.profile,path,degrees):candidates(part.profile,path,settings.accuracy);
    std::erase_if(choices,[&](const auto &c){return !legal(path,c,settings);});
    if(hole) {
        const auto side=intent.lead->holeSide;
        if(side==3)std::erase_if(choices,[](const auto &c){return !c.vertex;});
        else {
            const auto p=side==0?StartPriority::Near:side==1?StartPriority::Far:StartPriority::LongSide;
            double best=std::numeric_limits<double>::infinity();for(const auto &c:choices)best=std::min(best,score(c,p));
            std::erase_if(choices,[&](const auto &c){return score(c,p)>best+settings.accuracy;});
        }
    } else if(!angle)rank(choices,settings);
    if(choices.empty())return Check::err(error(CamPathIssue::InvalidGeometry,"No allowed starting/lead position"));
    const auto selected=std::min_element(choices.begin(),choices.end(),[](const auto &a,const auto &b){return a.at<b.at;});
    return rotateStart(part.profile,path,selected->at);
}
} // namespace ltc::craftdetail
