#pragma once
#include <toolpath/CamPathProducer.h>
#include <core/cam_surface.h>
#include <core/tolerances.h>
#include <pipeline/SourceGeometry.h>
#include <ui/DocumentController.h>
#include "g4_path_fixtures.h"
#include <cmath>

namespace ltc::g4test {
struct ProducerInput {
    CamPart part;
    std::vector<CamLayer> layers = defaultCamLayers();
    std::vector<SourceCurveChain> curves;
};
inline ProducerInput captured(DocumentController &c) {
    const auto file=c.captureProject();
    const auto curves=sourceCurveSnapshot(c.doc().library[0],c.layerProject().parts[0]);
    EXPECT_TRUE(curves.isOk());
    return {file.project.parts[0],file.project.layers,curves.isOk()?curves.value():std::vector<SourceCurveChain>{}};
}
inline ProducerInput single(CamProfile profile=roundProfile()) {
    ProducerInput in; in.part.id="part-A"; in.part.profile=profile;
    in.part.contours={{{"part-A",1,"loop"},ContourKind::Hole,layerId(1),true}};
    in.curves={{{"part-A",1,"loop"},{{"source:1","",SourceLine2D{{10,10},{20,10}}}},std::nullopt}};
    return in;
}
inline auto produce(const ProducerInput &in) {return produceCamPaths(in.part,in.layers,in.curves,7);}
inline ProducerInput wave1aInput(const PartDrawSpec &spec) {
    auto source=buildParametricSource(spec);
    ProducerInput in;in.part.id="wave1a";in.part.profile=spec.camProfile();
    LayerPart binding;binding.id=in.part.id;binding.epoch=in.part.topologyEpoch;
    for(const auto &f:source.features.features) {
        const auto id=std::to_string(f.id);const auto kind=f.isEndCut()?ContourKind::Cutoff:ContourKind::Hole;
        const auto end=f.isEndCut()?(f.axialPosition<source.profile.length/2?CutoffEnd::Start:CutoffEnd::End):CutoffEnd::Unknown;
        in.part.contours.push_back({{in.part.id,in.part.topologyEpoch,id},kind,layerId(1),true,f.isClosed,false,end});
        binding.contours.push_back({id,kind,layerId(1),f.isClosed,false,end});
    }
    source.id=in.part.id;qualifySourceCurves(source,binding,std::nullopt);
    const auto snapshot=sourceCurveSnapshot(source,binding);
    if(snapshot.isErr())throw LayerError(snapshot.error().message);
    in.curves=snapshot.value();return in;
}
inline SurfaceNode start(const ChartCurve &c) {return std::visit([](const auto &p){return p.start;},c);}
inline SurfaceNode end(const ChartCurve &c) {return std::visit([](const auto &p){return p.end;},c);}
inline ChartPoint at(const ChartCurve &c,double t) {
    return std::visit([&](const auto &p)->ChartPoint {
        if constexpr(requires {p.center;}) {
            const double a=p.sweepDeg*t*std::acos(-1.)/180;
            const double x=p.start.chart.xMm-p.center.xMm,s=p.start.chart.sMm-p.center.sMm;
            return {p.center.xMm+x*std::cos(a)-s*std::sin(a),p.center.sMm+x*std::sin(a)+s*std::cos(a)};
        } else return {p.start.chart.xMm+(p.end.chart.xMm-p.start.chart.xMm)*t,
                       p.start.chart.sMm+(p.end.chart.sMm-p.start.chart.sMm)*t};
    },c);
}
inline double pathLength(const CamContourPath &path) {
    double length=0;
    for(const auto &s:path.segments)length+=std::visit([](const auto &p) {
        if constexpr(requires {p.radiusMm;})return p.radiusMm*std::abs(p.sweepDeg)*std::acos(-1.)/180;
        else return std::hypot(p.end.chart.xMm-p.start.chart.xMm,p.end.chart.sMm-p.start.chart.sMm);
    },s.curve);
    return length;
}
} // namespace ltc::g4test
