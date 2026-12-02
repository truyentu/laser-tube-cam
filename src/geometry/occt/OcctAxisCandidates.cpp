#include "OcctTubeAnalyzer.h"
#ifdef LTC_HAS_OCCT
#include <BRepAdaptor_Surface.hxx>
#include <BRepBndLib.hxx>
#include <BRepGProp.hxx>
#include <Bnd_OBB.hxx>
#include <GProp_GProps.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Pln.hxx>
#include <core/tolerances.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <tuple>

namespace ltc {
std::vector<Vec3> OcctTubeAnalyzer::candidateAxes() const {
    const auto &shape=originalShape_.IsNull()?shape_:originalShape_;
    if(shape.IsNull())return {};
    struct Candidate { Vec3 axis;double score; };std::vector<Candidate> choices;
    auto add=[&](Vec3 v,double score) {
        const double len=v.length();if(len<=tol::parallel)return;v=v/len;
        if(v.x<-tol::parallel || (std::abs(v.x)<=tol::parallel && (v.y<-tol::parallel || (std::abs(v.y)<=tol::parallel && v.z<0))))v=v*-1;
        for(auto &c:choices)if(std::abs(c.axis.dot(v))>1-tol::parallel){c.score+=score;return;}
        choices.push_back({v,score});
    };
    std::vector<std::pair<Vec3,double>> planes;
    for(TopExp_Explorer e(shape,TopAbs_FACE);e.More();e.Next()) {
        const auto face=TopoDS::Face(e.Current());BRepAdaptor_Surface s(face);
        GProp_GProps mass;BRepGProp::SurfaceProperties(face,mass);const double weight=mass.Mass();
        if(s.GetType()==GeomAbs_Cylinder) {auto d=s.Cylinder().Axis().Direction();add({d.X(),d.Y(),d.Z()},weight);}
        if(s.GetType()==GeomAbs_SurfaceOfExtrusion) {auto d=s.Direction();add({d.X(),d.Y(),d.Z()},weight);}
        if(s.GetType()==GeomAbs_Plane) {auto d=s.Plane().Axis().Direction();planes.push_back({{d.X(),d.Y(),d.Z()},weight});}
    }
    for(std::size_t i=0;i<planes.size();++i)for(std::size_t j=0;j<i;++j)
        add(planes[i].first.cross(planes[j].first),std::min(planes[i].second,planes[j].second));
    Bnd_OBB box;BRepBndLib::AddOBB(shape,box,false,true,false);
    if(!box.IsVoid()) {
        for(auto item:{std::pair{box.XDirection(),box.XHSize()},std::pair{box.YDirection(),box.YHSize()},std::pair{box.ZDirection(),box.ZHSize()}})
            add({item.first.X(),item.first.Y(),item.first.Z()},item.second);
    }
    add({1,0,0},0);add({0,1,0},0);add({0,0,1},0);
    std::sort(choices.begin(),choices.end(),[](const auto &a,const auto &b){
        if(a.score!=b.score)return a.score>b.score;
        return std::tie(a.axis.x,a.axis.y,a.axis.z)<std::tie(b.axis.x,b.axis.y,b.axis.z);
    });
    std::vector<Vec3> out;for(const auto &c:choices)out.push_back(c.axis);return out;
}
void OcctTubeAnalyzer::setManualAxisIndex(int index) {
    manualAxisIndex_=index;axisHint_=0;
    if(!originalShape_.IsNull())shape_=originalShape_;
    normalized_=false;indexed_=false;classified_=false;faceClasses_.clear();
}
}
#else
namespace ltc {
std::vector<Vec3> OcctTubeAnalyzer::candidateAxes() const {return {{1,0,0},{0,1,0},{0,0,1}};}
void OcctTubeAnalyzer::setManualAxisIndex(int) {}
}
#endif
