#include "OcctOpenProfileRecognition.h"
#ifdef LTC_HAS_OCCT
#include "OcctSectionWires.h"
#include <core/cam_surface.h>
#include <core/tolerances.h>
#include <BRepAlgoAPI_Section.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepBndLib.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <Bnd_Box.hxx>
#include <ShapeAnalysis_FreeBounds.hxx>
#include <TopTools_HSequenceOfShape.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <gp_Ax1.hxx>
#include <gp_Pln.hxx>
#include <array>
#include <algorithm>
#include <cmath>
#include <numbers>

namespace ltc {
namespace {
struct Segment {gp_Pnt a,b;};
bool closeEnough(double a,double b){return std::abs(a-b)<=tol::coincident;}
bool sameBoundary(const TopoDS_Shape &a,const TopoDS_Shape &b) {
    for(TopExp_Explorer e(a,TopAbs_EDGE);e.More();e.Next()) {
        BRepAdaptor_Curve c(TopoDS::Edge(e.Current()));
        for(double t:{0.,.25,.5,.75,1.}) {
            const auto point=c.Value(std::lerp(c.FirstParameter(),c.LastParameter(),t));
            BRepExtrema_DistShapeShape distance(BRepBuilderAPI_MakeVertex(point).Vertex(),b);
            if(!distance.IsDone() || distance.Value()>tol::coincident)return false;
        }
    }
    return true;
}
std::optional<TubeProfile> classify(const TopoDS_Wire &wire,double x,double w,double h,double length) {
    std::vector<Segment> lines;int arcs=0;double radius=0;
    for(TopExp_Explorer e(wire,TopAbs_EDGE);e.More();e.Next()) {
        BRepAdaptor_Curve c(TopoDS::Edge(e.Current()));
        if(c.GetType()==GeomAbs_Line)lines.push_back({c.Value(c.FirstParameter()),c.Value(c.LastParameter())});
        else if(c.GetType()==GeomAbs_Circle) {
            const double r=c.Circle().Radius();if(arcs && !closeEnough(radius,r))return {};
            if(std::abs(std::abs(c.LastParameter()-c.FirstParameter())-std::numbers::pi/2)>tol::angleDeg)return {};
            radius=r;++arcs;
        } else return {};
    }
    const double halfW=w/2,halfH=h/2;
    auto fullSide=[&](bool yConstant,double value,double required) {
        double total=0;
        for(const auto &s:lines) {
            if(yConstant && closeEnough(s.a.Y(),value) && closeEnough(s.b.Y(),value))total+=std::abs(s.a.Z()-s.b.Z());
            if(!yConstant && closeEnough(s.a.Z(),value) && closeEnough(s.b.Z(),value))total+=std::abs(s.a.Y()-s.b.Y());
        }
        return closeEnough(total,required);
    };
    const bool left=fullSide(false,-halfW,h),right=fullSide(false,halfW,h),
        top=fullSide(true,halfH,w),bottom=fullSide(true,-halfH,w);
    TubeProfile p;p.width=w;p.height=h;p.length=length;p.cornerRadius=radius;
    std::vector<double> thickness;
    if(left && bottom && !top && !right && (arcs==0 || arcs==1)) {
        p.type=ProfileType::Angle;
        for(const auto &s:lines)
            if(closeEnough(s.a.Y(),halfH) && closeEnough(s.b.Y(),halfH))thickness.push_back(std::abs(s.a.Z()-s.b.Z()));
    } else if(left && top && right && !bottom && (arcs==0 || arcs==2)) {
        p.type=ProfileType::Channel;
        for(const auto &s:lines)
            if(closeEnough(s.a.Y(),-halfH) && closeEnough(s.b.Y(),-halfH))thickness.push_back(std::abs(s.a.Z()-s.b.Z()));
    } else if(top && bottom && !left && !right && (arcs==0 || arcs==4)) {
        p.type=ProfileType::HBeam;std::vector<double> web;
        for(const auto &s:lines) {
            if((closeEnough(s.a.Z(),halfW) && closeEnough(s.b.Z(),halfW)) ||
               (closeEnough(s.a.Z(),-halfW) && closeEnough(s.b.Z(),-halfW)))thickness.push_back(std::abs(s.a.Y()-s.b.Y()));
            if(closeEnough(s.a.Z(),s.b.Z()) && std::abs(s.a.Z())<halfW-tol::coincident && std::abs(s.a.Y()-s.b.Y())>tol::coincident)
                web.push_back(2*std::abs(s.a.Z()));
        }
        if(web.empty())return {};
        const auto [lo,hi]=std::minmax_element(web.begin(),web.end());if(!closeEnough(*lo,*hi))return {};
        p.webThickness=(*lo+*hi)/2;
    } else return {};
    if(thickness.empty())return {};
    const auto [lo,hi]=std::minmax_element(thickness.begin(),thickness.end());if(!closeEnough(*lo,*hi))return {};
    p.wallThickness=(*lo+*hi)/2;
    if(stockSectionKey(p).empty())return {};
    BRepBuilderAPI_MakeFace material(gp_Pln(gp_Pnt(x,0,0),gp_Dir(1,0,0)),wire);
    if(!material.IsDone() || !BRepCheck_Analyzer(material.Face()).IsValid())return {};
    const auto expected=occtSectionFace(p,x);GProp_GProps actualArea,expectedArea;
    BRepGProp::SurfaceProperties(material.Face(),actualArea);BRepGProp::SurfaceProperties(expected,expectedArea);
    if(std::abs(actualArea.Mass()-expectedArea.Mass())>tol::coincident*p.perimeter())return {};
    const auto expectedWire=occtOpenSectionWire(p,x);
    if(!sameBoundary(wire,expectedWire) || !sameBoundary(expectedWire,wire))return {};
    return p;
}
}
std::optional<TubeInfo> recognizeOcctOpenProfile(TopoDS_Shape &shape) {
    if(shape.IsNull())return {};
    for(int quarter=0;quarter<4;++quarter) {
        gp_Trsf rotation;rotation.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(1,0,0)),quarter*std::numbers::pi/2);
        const auto candidate=quarter?BRepBuilderAPI_Transform(shape,rotation,true).Shape():shape;
        Bnd_Box box;box.SetGap(0);BRepBndLib::AddOptimal(candidate,box,false,false);if(box.IsVoid())continue;
        double x0,y0,z0,x1,y1,z1;box.Get(x0,y0,z0,x1,y1,z1);
        if(x1-x0<=tol::gapClose || y1-y0<=tol::gapClose || z1-z0<=tol::gapClose)continue;
        for(double station:{.47,.23,.79}) {
            const double x=std::lerp(x0,x1,station);
            BRepAlgoAPI_Section slice(candidate,gp_Pln(gp_Pnt(x,0,0),gp_Dir(1,0,0)));
            if(!slice.IsDone())continue;
            Handle(TopTools_HSequenceOfShape) edges=new TopTools_HSequenceOfShape,wires=new TopTools_HSequenceOfShape;
            for(TopExp_Explorer e(slice.Shape(),TopAbs_EDGE);e.More();e.Next())edges->Append(e.Current());
            ShapeAnalysis_FreeBounds::ConnectEdgesToWires(edges,tol::coincident,false,wires);
            if(wires->Length()!=1)continue; // closed hollow tubes have two material boundaries
            const auto p=classify(TopoDS::Wire(wires->Value(1)),x,z1-z0,y1-y0,x1-x0);if(!p)continue;
            TubeInfo info;info.profileType=p->type;info.width=p->width;info.height=p->height;
            info.wallThickness=p->wallThickness;info.webThickness=p->webThickness;info.cornerRadius=p->cornerRadius;
            info.length=p->length;info.mainCylinder.axis={1,0,0};info.startPoint={x0,0,0};info.endPoint={x1,0,0};
            if(p->type==ProfileType::Angle && p->width<p->height-tol::coincident) {
                // ADV-W1B-03: exchanging unequal legs requires reversing X
                // as well. This is a proper rigid rotation (determinant +1),
                // never a transverse reflection that changes handedness.
                gp_Trsf flip;flip.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(0,1,1)),std::numbers::pi);
                auto canonical=BRepBuilderAPI_Transform(candidate,flip,true).Shape();
                Bnd_Box bounds;bounds.SetGap(0);BRepBndLib::AddOptimal(canonical,bounds,false,false);
                double bx0,by0,bz0,bx1,by1,bz1;bounds.Get(bx0,by0,bz0,bx1,by1,bz1);
                gp_Trsf shift;shift.SetTranslation(gp_Vec(-bx0,-(by0+by1)/2,-(bz0+bz1)/2));
                shape=BRepBuilderAPI_Transform(canonical,shift,true).Shape();
                std::swap(info.width,info.height);info.startPoint={0,0,0};info.endPoint={info.length,0,0};
            } else shape=candidate;
            return info;
        }
    }
    return {};
}
}
#endif
