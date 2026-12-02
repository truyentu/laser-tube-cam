#include "OcctSectionWires.h"
#ifdef LTC_HAS_OCCT
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <gp_Pln.hxx>
#include <GC_MakeArcOfCircle.hxx>
#include <Geom_Ellipse.hxx>
#include <Geom_OffsetCurve.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <GeomConvert_ApproxCurve.hxx>
#include <gp_Circ.hxx>
#include <gp_Elips.hxx>
#include <gp_Ax2.hxx>
#include <core/tolerances.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace ltc {
TopoDS_Wire occtOpenSectionWire(const TubeProfile &p,double x) {
    using Point=std::pair<double,double>;
    const double w=p.width/2,h=p.height/2,
        d=p.type==ProfileType::FlatSteel?(p.wallThickness>0?p.wallThickness:p.height):p.wallThickness,
        d2=(p.webThickness>0?p.webThickness:d),
        v=d2/2,
        r=p.cornerRadius,
        r2=p.tipRadius;
    std::vector<Point> points;
    std::vector<double> explicitRadii;
    if(p.type==ProfileType::Angle) {
        points={{-h,-w},{-h,w},{-h+d,w},{-h+d,-w+d},{h,-w+d},{h,-w}};
    } else if(p.type==ProfileType::HotRolledAngle) {
        points={{-h,-w},{-h,w},{-h+d,w},{-h+d,-w+d},{h,-w+d},{h,-w}};
        explicitRadii={0,0,r2,r,r2,0};
    } else if(p.type==ProfileType::Channel) {
        points={{-h,-w},{h,-w},{h,w},{-h,w},{-h,w-d},{h-d,w-d},{h-d,-w+d},{-h,-w+d}};
    } else if(p.type==ProfileType::HotRolledChannel) {
        const double clearSpan=std::max(1.0, p.height - d2);
        const double maxHalfDelta=std::max(0.0, d - std::max(0.1, r2) - 1e-3);
        const double halfDelta=std::clamp(0.5 * p.flangeSlope * clearSpan, 0.0, maxHalfDelta);
        const double dTip=std::max(0.1, d - halfDelta);
        const double dRoot=d + halfDelta;
        points={{-h,-w},{h,-w},{h,w},{-h,w},{-h,w-dTip},{h-d2,w-dRoot},{h-d2,-w+dRoot},{-h,-w+dTip}};
        explicitRadii={0,0,0,0,r2,r,r,r2};
    } else if(p.type==ProfileType::FlatSteel) {
        points={{-h,-w},{h,-w},{h,w},{-h,w}};
        explicitRadii={0,0,0,0};
    } else if(p.type==ProfileType::CSteel) {
        const double b=p.flangeLength;
        points={{-h,-w+b},{-h,-w},{h,-w},{h,w},{-h,w},{-h,w-b},
                {-h+d,w-b},{-h+d,w-d},{h-d,w-d},{h-d,-w+d},{-h+d,-w+d},{-h+d,-w+b}};
    } else if(p.type==ProfileType::TSteel) {
        points={{h-d,-w},{h,-w},{h,w},{h-d,w},{h-d,v},{-h,v},{-h,-v},{h-d,-v}};
    } else if(p.type==ProfileType::HBeam) {
        points={{-h,-w},{-h,w},{-h+d,w},{-h+d,v},{h-d,v},{h-d,w},
                {h,w},{h,-w},{h-d,-w},{h-d,-v},{-h+d,-v},{-h+d,-w}};
    } else throw std::invalid_argument("Not an open steel section");

    double area2=0;
    for(std::size_t i=0;i<points.size();++i){const auto a=points[i],b=points[(i+1)%points.size()];area2+=a.first*b.second-a.second*b.first;}
    std::vector<gp_Pnt> before,after,middle;
    std::vector<bool> rounded;
    for(std::size_t i=0;i<points.size();++i) {
        const auto [y,z]=points[i];
        const auto a=points[(i+points.size()-1)%points.size()],b=points[(i+1)%points.size()];
        const double al=std::hypot(a.first-y,a.second-z),bl=std::hypot(b.first-y,b.second-z);
        const double upY=(a.first-y)/al,upZ=(a.second-z)/al;
        const double unY=(b.first-y)/bl,unZ=(b.second-z)/bl;
        const double ay=-upY,az=-upZ,by=unY,bz=unZ;
        const double rv=!explicitRadii.empty()?explicitRadii[i]:(((ay*bz-az*by)*area2<0)?r:0.0);
        const double cosTheta=std::clamp(upY*unY+upZ*unZ,-1.0,1.0);
        const double halfTheta=0.5*std::acos(cosTheta);
        const double bisLen=std::hypot(upY+unY,upZ+unZ);
        const bool fillet=rv>tol::coincident/100 && halfTheta>1e-4 && bisLen>1e-6 &&
            (rv/std::tan(halfTheta)) < 0.48*std::min(al,bl);
        rounded.push_back(fillet);
        if(fillet) {
            const double t=rv/std::tan(halfTheta);
            const double bisY=(upY+unY)/bisLen,bisZ=(upZ+unZ)/bisLen;
            const double cDist=rv/std::sin(halfTheta);
            const double cy=y+cDist*bisY,cz=z+cDist*bisZ;
            before.emplace_back(x,y+t*upY,z+t*upZ);
            after.emplace_back(x,y+t*unY,z+t*unZ);
            middle.emplace_back(x,cy-rv*bisY,cz-rv*bisZ);
        } else {
            before.emplace_back(x,y,z);
            after.emplace_back(x,y,z);
            middle.emplace_back(x,y,z);
        }
    }
    BRepBuilderAPI_MakeWire wire;
    for(std::size_t i=0;i<points.size();++i) {
        if(rounded[i])wire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(before[i],middle[i],after[i]).Value()));
        const auto &end=before[(i+1)%points.size()];
        if(after[i].Distance(end)>tol::coincident/100)wire.Add(BRepBuilderAPI_MakeEdge(after[i],end));
    }
    if(!wire.IsDone())throw std::runtime_error("Open-section material wire construction failed");
    auto result=wire.Wire();if(area2<0)result.Reverse();return result;
}
TopoDS_Face occtSectionFace(const TubeProfile &p,double x) {
    const auto outer=occtSectionWire(p,x);
    BRepBuilderAPI_MakeFace section(gp_Pln(gp_Pnt(x,0,0),gp_Dir(1,0,0)),outer);
    if(!p.isOpenProfile()){auto inner=occtSectionWire(p,x,p.wallThickness);inner.Reverse();section.Add(inner);}
    if(!section.IsDone())throw std::runtime_error("Section face construction failed");
    return section.Face();
}
TopoDS_Wire occtSectionWire(const TubeProfile &p,double x,double inset) {
    if(p.isOpenProfile()) {
        if(inset!=0)throw std::invalid_argument("Open-section material polygon has no hollow offset wire");
        return occtOpenSectionWire(p,x);
    }
    const gp_Ax2 axis(gp_Pnt(x,0,0),gp_Dir(1,0,0),gp_Dir(0,1,0));
    if(p.isRound())return BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Circ(axis,p.outerRadius-inset)));
    if(p.type==ProfileType::Ellipse) {
        const double a=p.width/2,b=p.height/2;
        if(inset>=b*b/a)throw std::runtime_error("Ellipse inward wall offset develops a cusp");
        Handle(Geom_Curve) curve=new Geom_Ellipse(gp_Elips(gp_Ax2(gp_Pnt(x,0,0),gp_Dir(1,0,0),gp_Dir(0,0,1)),a,b));
        if(inset>0) {
            Handle(Geom_OffsetCurve) offset=new Geom_OffsetCurve(curve,-inset,gp_Dir(1,0,0));
            // OCCT offset direction is derived from the curve tangent and V.
            // Verify inward sense at the major-axis tip before constructing.
            if(std::hypot(offset->Value(0).Y(),offset->Value(0).Z())>a)
                offset->SetOffsetValue(inset);
            // STEP cannot serialize an offset of an elliptic extrusion in all
            // writers. Approximate only the inward wall, with a checked bound
            // far below roundTrip; the CAM outer surface remains analytic.
            BRepBuilderAPI_MakeWire inner;
            for(int i=0;i<4;++i) {
                Handle(Geom_Curve) quarter=new Geom_TrimmedCurve(offset,i*std::numbers::pi/2,(i+1)*std::numbers::pi/2);
                const double precision=tol::coincident/100000;
                GeomConvert_ApproxCurve approx(quarter,precision,GeomAbs_C2,128,12);
                if(!approx.IsDone() || approx.MaxError()>precision)throw std::runtime_error("Ellipse normal-offset approximation exceeded construction tolerance");
                inner.Add(BRepBuilderAPI_MakeEdge(approx.Curve()));
            }
            if(!inner.IsDone())throw std::runtime_error("Ellipse inner wall is not closed");
            return inner.Wire();
        }
        return BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(curve));
    }
    const double w=p.width/2-inset,h=p.height/2-inset;
    const double outerR=p.type==ProfileType::Stadium?p.height/2:p.cornerRadius;
    const double r=std::max(0.,outerR-inset),fw=2*(w-r),fh=2*(h-r);
    BRepBuilderAPI_MakeWire wire;
    auto line=[&](gp_Pnt a,gp_Pnt b){if(a.Distance(b)>0)wire.Add(BRepBuilderAPI_MakeEdge(a,b));};
    auto point=[&](double y,double z){return gp_Pnt(x,y,z);};
    line(point(-h,-w+r),point(-h,w-r));
    if(r>0) {
        const double d=r/std::sqrt(2.);
        wire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(point(-h,w-r),point(-h+r-d,w-r+d),point(-h+r,w)).Value()));
        if(fh>0)line(point(-h+r,w),point(h-r,w));
        wire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(point(h-r,w),point(h-r+d,w-r+d),point(h,w-r)).Value()));
        if(fw>0)line(point(h,w-r),point(h,-w+r));
        wire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(point(h,-w+r),point(h-r+d,-w+r-d),point(h-r,-w)).Value()));
        if(fh>0)line(point(h-r,-w),point(-h+r,-w));
        wire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(point(-h+r,-w),point(-h+r-d,-w+r-d),point(-h,-w+r)).Value()));
    } else {
        line(point(-h,w),point(h,w));line(point(h,w),point(h,-w));line(point(h,-w),point(-h,-w));
    }
    if(!wire.IsDone())throw std::runtime_error("Closed section wire construction failed");
    auto out=wire.Wire();out.Reverse();return out;
}
}
#endif
