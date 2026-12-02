#pragma once
#include <core/cam_job_assembly.h>
#include <core/cam_surface.h>
#include <cmath>
#include <numbers>

namespace ltc::g4jobtest {
struct Fixture { CamProject project; std::vector<CamSourcePaths> paths; };
inline SurfaceNode node(const CamProfile &p, double x, double s,
                        std::optional<CamFace> face = {}) {
    const auto v = evaluateCamSurface(p, {x,s}, face);
    return {{x,s},v.value().normal,face};
}
inline Fixture fixture() {
    Fixture f; CamPart p; p.id="part-a"; p.profile.diameterMm=50;
    p.profile.lengthMm=300; p.profile.wallMm=2; p.sectionKey="circle-50-2";
    p.contours={{{p.id,1,"1"},ContourKind::Cutoff,layerId(1),true}};
    f.project.parts={p};
    CamInputStamp stamp{p.id,1,0,0,1,{"1"}};
    CamResult r; r.id="result-a"; r.partIds={p.id}; r.sectionPartId=p.id;
    r.sectionKey=p.sectionKey; r.engineSignature="bounded-v1"; r.inputStamps={stamp};
    r.stock=ResultStock{"Stock",2,1000,2,100,602};
    r.placementItems={{"p0",p.id,{"1"},300,0,90},{"p1",p.id,{"1"},300,302,90}};
    r.order={{"p1",p.contours[0].ref},{"p0",p.contours[0].ref}};
    f.project.results={r};
    CamContourPath path{p.contours[0].ref,layerId(1),LayerIntent::Cut,true,
        {{ChartLine{node(p.profile,10,0),node(p.profile,10,50*std::numbers::pi)},
          CamPathRole::Cut,"source:1",{}}}};
    f.paths={{p.id,stamp,0,"g4-raw-chart-v1/bounded-xyz-v1",p.profile,{path},{}}};
    return f;
}
inline auto assemble(const Fixture &f) {
    return assembleCamJob(f.project,JobPreviewScope::All,"",{},f.paths);
}
inline void secondSource(Fixture &f) {
    auto p=f.project.parts[0]; p.id="part-b"; p.contours[0].ref.partId=p.id;
    f.project.parts.push_back(p);
    auto paths=f.paths[0]; paths.partId=p.id; paths.stamp.partId=p.id;
    paths.paths[0].contour.partId=p.id;
    paths.paths[0].segments[0].curve=ChartLine{node(p.profile,20,0),node(p.profile,20,50*std::numbers::pi)};
    f.paths.push_back(paths);
    auto &r=f.project.results[0]; r.partIds.push_back(p.id); r.inputStamps.push_back(paths.stamp);
    r.placementItems[1].partId=p.id; r.order[0].contour.partId=p.id;
}
} // namespace ltc::g4jobtest
