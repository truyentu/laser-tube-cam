#include "OcctClosedRecognition.h"
#ifdef LTC_HAS_OCCT
#include <BRepAdaptor_Surface.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <Adaptor3d_Curve.hxx>
#include <BRepBndLib.hxx>
#include <BRepClass3d_SolidClassifier.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <Bnd_Box.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Elips.hxx>
#include <Precision.hxx>
#include <core/cam_surface.h>
#include <core/tolerances.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

namespace ltc {
std::optional<TubeInfo> recognizeOcctClosedSection(const TopoDS_Shape &shape, bool onlyOuterWall) {
    if(shape.IsNull())return {};
    Bnd_Box box;box.SetGap(0);BRepBndLib::AddOptimal(shape,box,false,false);
    if(box.IsVoid())return {};
    double xmin,ymin,zmin,xmax,ymax,zmax;box.Get(xmin,ymin,zmin,xmax,ymax,zmax);
    TubeProfile p;p.width=zmax-zmin;p.height=ymax-ymin;p.length=xmax-xmin;
    if(p.width<=tol::gapClose || p.height<=tol::gapClose || p.length<=tol::gapClose)return {};
    bool centeredCylinder=false;double radius=0,fillet=0,ellipseA=0,ellipseB=0;
    for(TopExp_Explorer e(shape,TopAbs_FACE);e.More();e.Next()) {
        BRepAdaptor_Surface s(TopoDS::Face(e.Current()));
        if(s.GetType()==GeomAbs_SurfaceOfExtrusion && std::abs(s.Direction().X())>1-tol::parallel) {
            const auto basis=s.BasisCurve();
            if(basis->GetType()==GeomAbs_Ellipse) {
                const auto ellipse=basis->Ellipse();
                if(ellipse.MajorRadius()>ellipseA){ellipseA=ellipse.MajorRadius();ellipseB=ellipse.MinorRadius();}
            }
        }
        if(s.GetType()!=GeomAbs_Cylinder)continue;
        auto c=s.Cylinder();if(std::abs(c.Axis().Direction().X())<1-tol::parallel)continue;
        if(std::hypot(c.Axis().Location().Y(),c.Axis().Location().Z())<tol::gapClose) {
            centeredCylinder=true;radius=std::max(radius,c.Radius());
        } else fillet=std::max(fillet,c.Radius());
    }
    for(TopExp_Explorer e(shape,TopAbs_EDGE);e.More();e.Next()) {
        BRepAdaptor_Curve c(TopoDS::Edge(e.Current()));if(c.GetType()!=GeomAbs_Ellipse)continue;
        const auto ellipse=c.Ellipse();if(std::abs(ellipse.Axis().Direction().X())<1-tol::parallel)continue;
        if(ellipse.MajorRadius()>ellipseA){ellipseA=ellipse.MajorRadius();ellipseB=ellipse.MinorRadius();}
    }
    if(centeredCylinder && std::abs(p.width-2*radius)<tol::gapClose && std::abs(p.height-2*radius)<tol::gapClose) {
        p.type=ProfileType::Round;p.outerRadius=radius;
    } else if(ellipseA>0 && std::abs(p.width-2*ellipseA)<tol::gapClose && std::abs(p.height-2*ellipseB)<tol::gapClose) {
        p.type=ProfileType::Ellipse;
    } else {
        p.cornerRadius=fillet;
        p.type=fillet>0 && p.width>p.height && std::abs(2*fillet-p.height)<tol::gapClose?ProfileType::Stadium:
            std::abs(p.width-p.height)<tol::gapClose?ProfileType::Square:ProfileType::Rectangular;
        if(fillet>std::min(p.width,p.height)/2+tol::gapClose)return {};
    }
    // Establish the wall from actual solid membership along exact outer normals.
    // A solid bar has no inner transition before the center and is rejected unless onlyOuterWall is requested.
    p.wallThickness=std::min(p.width,p.height)/8;
    auto cp=camProfileFor(p);const auto perimeter=camProfilePerimeter(cp);if(perimeter.isErr())return {};
    const bool sharp=camHasSharpCorners(cp);
    const std::array<double,4> midpoints{cp.widthMm/2,cp.widthMm+cp.heightMm/2,
        cp.widthMm+cp.heightMm+cp.widthMm/2,2*cp.widthMm+cp.heightMm+cp.heightMm/2};
    const int probes=sharp?4:32;
    if(onlyOuterWall) {
        int outerHits=0;
        for(int i=0;i<probes;++i) {
            const double s=sharp?midpoints[i]:(i+.37)/32*perimeter.value();std::optional<CamFace> face;
            if(sharp)face=s<cp.widthMm?CamFace::Bottom:s<cp.widthMm+cp.heightMm?CamFace::Right:s<2*cp.widthMm+cp.heightMm?CamFace::Top:CamFace::Left;
            auto surface=evaluateCamStockSurface(cp,{xmin+p.length*.47,s},face);if(surface.isErr())return {};
            auto point=surface.value().position;
            for(double station:{.47,.23,.79}) {
                point.x=xmin+p.length*station;
                BRepExtrema_DistShapeShape distance(BRepBuilderAPI_MakeVertex(gp_Pnt(point.x,point.y,point.z)).Vertex(),shape);
                if(distance.IsDone() && distance.Value()<=tol::gapClose) { ++outerHits; break; }
            }
        }
        if(outerHits<(sharp?4:24))return {};
        p.wallThickness=std::max(tol::coincident*10,std::min(1.0,std::min(p.width,p.height)*0.1));
        TubeInfo info;info.profileType=p.type;info.width=p.width;info.height=p.height;
        info.cornerRadius=p.cornerRadius;info.length=p.length;info.wallThickness=p.wallThickness;
        info.mainCylinder.radius=p.outerRadius;info.mainCylinder.axis={1,0,0};
        info.startPoint={xmin,0,0};info.endPoint={xmax,0,0};return info;
    }
    std::vector<TopoDS_Shape> solidList;
    for(TopExp_Explorer se(shape,TopAbs_SOLID);se.More();se.Next())solidList.push_back(se.Current());
    if(solidList.empty())solidList.push_back(shape);
    std::vector<std::unique_ptr<BRepClass3d_SolidClassifier>> classifiers;
    classifiers.reserve(solidList.size());
    for(const auto &sol:solidList)classifiers.push_back(std::make_unique<BRepClass3d_SolidClassifier>(sol));
    auto inside=[&](const Vec3 &v){
        const gp_Pnt pt(v.x,v.y,v.z);
        for(auto &cls:classifiers){cls->Perform(pt,Precision::Confusion());if(cls->State()==TopAbs_IN)return true;}
        return false;
    };
    std::vector<double> walls;
    for(int i=0;i<probes;++i) {
        const double s=sharp?midpoints[i]:(i+.37)/32*perimeter.value();std::optional<CamFace> face;
        if(camHasSharpCorners(cp))face=s<cp.widthMm?CamFace::Bottom:s<cp.widthMm+cp.heightMm?CamFace::Right:s<2*cp.widthMm+cp.heightMm?CamFace::Top:CamFace::Left;
        auto surface=evaluateCamStockSurface(cp,{xmin+p.length*.47,s},face);if(surface.isErr())return {};
        auto point=surface.value().position;const auto n=surface.value().normal;
        bool stationFound=false;
        for(double station:{.47,.23,.79}) {
            point.x=xmin+p.length*station;
            BRepExtrema_DistShapeShape distance(BRepBuilderAPI_MakeVertex(gp_Pnt(point.x,point.y,point.z)).Vertex(),shape);
            if(distance.IsDone() && distance.Value()<=tol::gapClose && inside(point-n*(tol::coincident*2))) {
                stationFound=true;break;
            }
        }
        if(!stationFound)continue; // ADV-04: a radial hole is not an open section.
        double lo=tol::coincident*2,hi=std::min(p.width,p.height)/2;
        if(!inside(point-n*lo))continue;
        bool crossed=false;
        for(int step=1;step<=64;++step) {
            const double t=hi*step/64;
            if(t<=lo)continue;
            if(!inside(point-n*t)){hi=t;crossed=true;break;}lo=t;
        }
        if(!crossed)return {};
        for(int j=0;j<40;++j){const double mid=(lo+hi)/2;if(inside(point-n*mid))lo=mid;else hi=mid;}
        walls.push_back((lo+hi)/2);
    }
    if(walls.size()<static_cast<std::size_t>(sharp?4:24))return {};
    const auto [low,high]=std::minmax_element(walls.begin(),walls.end());
    if(*high-*low>tol::gapClose || *low<=tol::coincident)return {};
    p.wallThickness=(*low+*high)/2;
    TubeInfo info;info.profileType=p.type;info.width=p.width;info.height=p.height;
    info.cornerRadius=p.cornerRadius;info.length=p.length;info.wallThickness=p.wallThickness;
    info.mainCylinder.radius=p.outerRadius;info.mainCylinder.axis={1,0,0};
    info.startPoint={xmin,0,0};info.endPoint={xmax,0,0};return info;
}
}
#endif
