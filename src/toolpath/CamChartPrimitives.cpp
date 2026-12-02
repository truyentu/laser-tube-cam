#include "CamPathBuilder.h"
#include <core/cam_surface.h>
#include <core/cam_path_validation.h>
#include <core/tolerances.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <utility>

namespace ltc::camdetail {
namespace {
constexpr double pi=std::numbers::pi;
using Primitive=std::variant<SourceLine2D,SourceArc2D>;
using Fractions=Result<std::vector<double>,CamPathError>;
Vec2 point(const Primitive &curve,double t) {
    return std::visit([&](const auto &c)->Vec2 {
        if(t<=0)return c.start;if(t>=1)return c.end;
        if constexpr(requires {c.center;}) {
            const double a=c.sweepDeg*t*pi/180;const auto v=c.start-c.center;
            return {c.center.x+v.x*std::cos(a)-v.y*std::sin(a),c.center.y+v.x*std::sin(a)+v.y*std::cos(a)};
        } else return c.start+(c.end-c.start)*t;
    },curve);
}
Check validPrimitive(const Primitive &curve) {
    return std::visit([](const auto &c)->Check {
        for(double v:{c.start.x,c.start.y,c.end.x,c.end.y})
            if(!std::isfinite(v))return Check::err(error(CamPathIssue::InvalidGeometry,"Nonfinite source endpoint"));
        if constexpr(requires {c.radiusMm;}) {
            if(!std::isfinite(c.center.x)||!std::isfinite(c.center.y)||!std::isfinite(c.radiusMm)||
               !std::isfinite(c.sweepDeg)||c.radiusMm<=0||std::abs(c.sweepDeg)<=tol::angleDeg||std::abs(c.sweepDeg)>360)
                return Check::err(error(CamPathIssue::InvalidArc,"Invalid source arc fields"));
            const double a=(c.start-c.center).length(),b=(c.end-c.center).length();
            if(a<=0||b<=0||!std::isfinite(a)||!std::isfinite(b)||
               std::abs(a-c.radiusMm)>tol::roundTrip||std::abs(b-c.radiusMm)>tol::roundTrip)
                return Check::err(error(CamPathIssue::InvalidArc,"Arc endpoint radius mismatch"));
            const double angle=c.sweepDeg*pi/180;const auto v=c.start-c.center;
            const Vec2 end{c.center.x+v.x*std::cos(angle)-v.y*std::sin(angle),c.center.y+v.x*std::sin(angle)+v.y*std::cos(angle)};
            if((end-c.end).length()>tol::roundTrip)return Check::err(error(CamPathIssue::InvalidArc,"Arc signed sweep mismatch"));
        } else if((c.end-c.start).length()<=tol::coincident)
            return Check::err(error(CamPathIssue::InvalidGeometry,"Degenerate source line"));
        return Check::ok(true);
    },curve);
}
void angleFraction(const SourceArc2D &arc,double angle,std::vector<double> &out) {
    const double start=std::atan2(arc.start.y-arc.center.y,arc.start.x-arc.center.x);
    const double sweep=arc.sweepDeg*pi/180;
    for(int turn=-2;turn<=2;++turn) {
        const double t=(angle+turn*2*pi-start)/sweep;
        if(t>0&&t<1)out.push_back(t);
    }
}
std::pair<double,double> range(const Primitive &curve) {
    const auto a=point(curve,0),b=point(curve,1);double low=std::min(a.y,b.y),high=std::max(a.y,b.y);
    if(const auto arc=std::get_if<SourceArc2D>(&curve)) {
        for(double angle:{-pi/2,pi/2}) {
            std::vector<double> roots;angleFraction(*arc,angle,roots);
            if(!roots.empty()) {const double s=arc->center.y+arc->radiusMm*std::sin(angle);low=std::min(low,s);high=std::max(high,s);}
        }
    }
    return {low,high};
}
void intersection(const Primitive &curve,double s,std::vector<double> &out) {
    if(const auto line=std::get_if<SourceLine2D>(&curve)) {
        const double ds=line->end.y-line->start.y;
        if(std::abs(ds)>0) {const double t=(s-line->start.y)/ds;if(t>0&&t<1)out.push_back(t);}
    } else {
        const auto &arc=std::get<SourceArc2D>(curve);const double v=(s-arc.center.y)/arc.radiusMm;
        if(std::abs(v)>1)return;
        const double a=std::asin(v);angleFraction(arc,a,out);angleFraction(arc,pi-a,out);
    }
}
Fractions splitFractions(const CamProfile &p,const Primitive &curve) {
    std::vector<double> cuts{0,1};const auto [low,high]=range(curve);const double per=perimeter(p);
    if(!std::isfinite(low)||!std::isfinite(high)||std::max(std::abs(low/per),std::abs(high/per))>windingBudget)
        return Fractions::err(error(CamPathIssue::LimitExceeded,"Chart winding capacity exceeded"));
    if(const auto arc=std::get_if<SourceArc2D>(&curve);arc&&arc->sweepDeg<=-360)cuts.push_back(.5);
    if(camIsOpenProfile(p)) {
        if(camIsAngleLike(p.kind))intersection(curve,p.heightMm,cuts);
        if(camIsChannelLike(p.kind))for(double s:{p.heightMm,p.heightMm+p.widthMm})intersection(curve,s,cuts);
    } else if(camHasSharpCorners(p)) {
        const double firstTurn=std::floor(low/per),lastTurn=std::floor(high/per);
        if((lastTurn-firstTurn+1)*4>segmentBudget)
            return Fractions::err(error(CamPathIssue::LimitExceeded,"Face split capacity exceeded"));
        for(double turn=firstTurn;turn<=lastTurn;++turn)
            for(double boundary:{0.,p.widthMm,p.widthMm+p.heightMm,2*p.widthMm+p.heightMm})
                intersection(curve,turn*per+boundary,cuts);
    }
    std::sort(cuts.begin(),cuts.end());
    cuts.erase(std::unique(cuts.begin(),cuts.end(),[](double a,double b){return std::abs(a-b)<=tol::angleDeg/360;}),cuts.end());
    return Fractions::ok(std::move(cuts));
}
Result<ChartCurve,CamPathError> piece(const CamProfile &p,const Primitive &curve,double a,double b,std::optional<CamFace> preferred) {
    using Out=Result<ChartCurve,CamPathError>;
    const auto from=point(curve,a),to=point(curve,b),mid=point(curve,(a+b)/2);
    const bool axial=std::holds_alternative<SourceLine2D>(curve)&&std::abs(from.y-to.y)<=tol::parallel;
    const bool corner=!camIsOpenProfile(p)&&camHasSharpCorners(p)&&axial&&evaluateCamSurface(p,{mid.x,mid.y},std::nullopt).isErr();
    const auto face=preferred && (corner||(camIsOpenProfile(p)&&(axial||camIsDisjointOpenProfile(p.kind))))?preferred:faceAt(p,mid.y);
    if(camIsOpenProfile(p)&&!preferred&&std::holds_alternative<SourceLine2D>(curve)&&std::abs(from.y-to.y)<=tol::parallel &&
       ((camIsAngleLike(p.kind)&&std::abs(mid.y-p.heightMm)<=tol::parallel)||
        (camIsChannelLike(p.kind)&&(std::abs(mid.y-p.heightMm)<=tol::parallel||std::abs(mid.y-p.heightMm-p.widthMm)<=tol::parallel))))
        return Out::err(error(CamPathIssue::InvalidNormal,"Axial line on shared open corner needs explicit side"));
    if(!camIsOpenProfile(p)&&camHasSharpCorners(p)&&axial&&!preferred) {
        const auto ambiguous=evaluateCamSurface(p,{mid.x,mid.y},std::nullopt);
        if(ambiguous.isErr())return Out::err(error(CamPathIssue::InvalidNormal,"Axial line on sharp corner needs explicit side"));
    }
    const auto start=evaluateCamSurface(p,{from.x,from.y},face),end=evaluateCamSurface(p,{to.x,to.y},face);
    if(start.isErr())return Out::err(start.error());if(end.isErr())return Out::err(end.error());
    const SurfaceNode first{{from.x,from.y},start.value().normal,face},last{{to.x,to.y},end.value().normal,face};
    ChartCurve out=ChartLine{first,last};
    if(const auto arc=std::get_if<SourceArc2D>(&curve))
        out=ChartArc{first,last,{arc->center.x,arc->center.y},arc->radiusMm,arc->sweepDeg*(b-a)};
    const auto valid=validateChartCurve(p,out);if(valid.isErr())return Out::err(valid.error());
    return Out::ok(std::move(out));
}
}
CamPathError error(CamPathIssue issue,const char *message) {return {issue,"/curves",message};}
double perimeter(const CamProfile &p) {const auto out=camProfilePerimeter(p);return out.isOk()?out.value():0;}
std::optional<CamFace> faceAt(const CamProfile &p,double s) {
    if(!camHasSharpCorners(p))return std::nullopt;
    if(camIsAngleLike(p.kind))return s<p.heightMm?CamFace::Left:CamFace::Bottom;
    if(camIsChannelLike(p.kind))return s<p.heightMm?CamFace::Left:s<p.heightMm+p.widthMm?CamFace::Top:CamFace::Right;
    if(p.kind==CamProfileKind::FlatSteel)return CamFace::Top;
    if(p.kind==CamProfileKind::TSteel)return s<p.widthMm?CamFace::Top:CamFace::Web;
    if(p.kind==CamProfileKind::HBeam)return s<p.widthMm?CamFace::Top:s<2*p.widthMm?CamFace::Bottom:CamFace::Web;
    double u=std::fmod(s,perimeter(p));if(u<0)u+=perimeter(p);
    if(u<p.widthMm)return CamFace::Bottom;if(u<p.widthMm+p.heightMm)return CamFace::Right;
    return u<2*p.widthMm+p.heightMm?CamFace::Top:CamFace::Left;
}
SurfaceNode first(const ChartCurve &c) {return std::visit([](const auto &p){return p.start;},c);}
SurfaceNode last(const ChartCurve &c) {return std::visit([](const auto &p){return p.end;},c);}
Segments splitPrimitive(const CamProfile &p,const SourceCurve &source,CamPathRole role,std::optional<double> bound,std::optional<CamFace> preferred) {
    if(std::holds_alternative<SourceEdge3D>(source.geometry))
        return Segments::err(error(CamPathIssue::UnsupportedProducer,"XYZ edge needs source projection"));
    Primitive curve=SourceLine2D{};
    if(const auto line=std::get_if<SourceLine2D>(&source.geometry))curve=*line;else curve=std::get<SourceArc2D>(source.geometry);
    const auto valid=validPrimitive(curve);if(valid.isErr())return Segments::err(valid.error());
    const auto cuts=splitFractions(p,curve);if(cuts.isErr())return Segments::err(cuts.error());
    std::vector<CamPathSegment> out;
    for(std::size_t i=1;i<cuts.value().size();++i) {
        const auto part=piece(p,curve,cuts.value()[i-1],cuts.value()[i],source.face?source.face:preferred);if(part.isErr())return Segments::err(part.error());
        out.push_back({part.value(),role,source.sourceKey,bound});
    }
    return Segments::ok(std::move(out));
}
} // namespace ltc::camdetail
