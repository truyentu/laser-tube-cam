#pragma once
#include "g4_path_fixtures.h"
#include <algorithm>
#include <core/source_curve.h>
#include <core/tolerances.h>
#include <compensation/CamCraftProducer.h>
#include <core/cam_path_validation.h>
#include <gtest/gtest.h>

namespace ltc::g4crafttest {
using namespace g4test;
using SourceCurveGeometry=decltype(SourceCurve::geometry);
struct Fixture { CamPart part; CamSourcePaths raw; };
inline Fixture fixture(std::vector<SourceCurveGeometry> curves, ContourKind kind=ContourKind::Hole,
                       CamProfile profile=roundProfile(), bool engrave=false) {
    Fixture f; f.part.id="part-A"; f.part.profile=profile;
    f.part.contours={{{"part-A",1,"loop"},kind,layerId(1),true}};
    SourceCurveChain chain; chain.contour=f.part.contours[0].ref;
    for(auto &curve:curves)chain.curves.push_back({"entity:"+std::to_string(chain.curves.size()),"",curve});
    auto layers=defaultCamLayers(); if(engrave)layers[0].intent=LayerIntent::Engrave;
    const auto result=produceCamPaths(f.part,layers,{chain},7); EXPECT_TRUE(result.isOk());
    if(result.isOk())f.raw=result.value();return f;
}
inline Fixture square(double size=20, bool reverse=false, CamProfile profile=roundProfile()) {
    std::vector<Vec2> p{{20,20},{20+size,20},{20+size,20+size},{20,20+size}};
    if(reverse)std::reverse(p.begin(),p.end());
    std::vector<SourceCurveGeometry> curves;
    for(std::size_t i=0;i<p.size();++i)curves.push_back(SourceLine2D{p[i],p[(i+1)%p.size()]});
    return fixture(curves,ContourKind::Hole,profile);
}
inline Fixture circle() {
    return fixture({SourceArc2D{{40,30},{40,30},{30,30},10,360}});
}
inline Fixture cutoff(double x=0, CamProfile profile=roundProfile()) {
    const double per=profile.kind==CamProfileKind::Circle?profile.diameterMm*std::numbers::pi:2*(profile.widthMm+profile.heightMm);
    return fixture({SourceLine2D{{x,0},{x,per}}},ContourKind::Cutoff,profile);
}
inline ContourCraftIntent &intent(Fixture &f) {return f.part.craft.contours["loop"];}
inline double length(const ChartCurve &c) {
    return std::visit([](const auto &v){
        if constexpr(requires {v.radiusMm;})return v.radiusMm*std::abs(v.sweepDeg)*std::numbers::pi/180;
        else return std::hypot(v.end.chart.xMm-v.start.chart.xMm,v.end.chart.sMm-v.start.chart.sMm);
    },c);
}
inline SurfaceNode first(const ChartCurve &c) {return std::visit([](const auto &v){return v.start;},c);}
inline SurfaceNode last(const ChartCurve &c) {return std::visit([](const auto &v){return v.end;},c);}
inline double roleLength(const CamSourcePaths &v,CamPathRole role) {
    double sum=0;for(const auto &s:v.paths[0].segments)if(s.role==role)sum+=length(s.curve);return sum;
}
inline ChartPoint start(const CamSourcePaths &v) {return first(v.paths[0].segments[0].curve).chart;}
inline void valid(const CamSourcePaths &v) {
    for(const auto &p:v.paths)for(const auto &s:p.segments) {
        EXPECT_TRUE(validateChartCurve(v.profile,s.curve).isOk());EXPECT_FALSE(s.sourceKey.empty());
    }
}
inline LeadIntent lead(LeadType type=LeadType::Straight) {
    LeadIntent v;v.in.type=type;v.out.type=LeadType::None;return v;
}
inline StartIntent sideStart() {
    StartIntent s;s.method=StartMethod::Priority;
    s.priority={StartPriority::LongSide,StartPriority::Near,StartPriority::Far,StartPriority::MaxZ};return s;
}
} // namespace ltc::g4crafttest
