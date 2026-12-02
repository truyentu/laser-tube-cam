#pragma once
#include <core/project_layers.h>
#include <core/tube_profile.h>
#include <QString>
#include <array>

namespace ltc {
// Opt-in review data, transcribed from the registry-selected R02 model.js.
// IDs remain integer strings in the document/selection bridge. cN is a display
// alias only; no import, geometry recognition, solver or persistence is claimed.
struct LayerReviewPart {
    QString id, name;
    int demand;
    bool checked;
};
struct LayerReviewResult {
    QString id, name;
    int repeats, stockMm, spanMm;
};
struct LayerReviewFixture {
    TubeProfile profile;
    LayerProject project;
    std::array<LayerReviewPart, 2> parts;
    std::array<LayerReviewResult, 3> results;
};
inline LayerReviewFixture layerReviewFixture() {
    LayerReviewFixture f;
    f.profile.type=ProfileType::Round;
    f.profile.outerRadius=50; f.profile.wallThickness=2; f.profile.length=100;
    f.parts={{{"pA",QStringLiteral("Circle D100 · t2 · L100"),3,true},
              {"pB",QStringLiteral("Tube D60 · t2 · L150"),2,false}}};
    f.results={{{"rA",QStringLiteral("Circle D100 · Nest 1"),1,6000,100},
                {"rB",QStringLiteral("Circle D100 · Nest 2"),1,6000,202},
                {"rC",QStringLiteral("Tube D60 · Nest 1"),1,6000,302}}};
    f.project.parts={{"pA",1,0,{{"1",ContourKind::Cutoff,layerId(1)},
        {"2",ContourKind::Hole,layerId(2)},{"3",ContourKind::Mark,layerId(8)}}},
        {"pB",1,0,{{"1",ContourKind::Cutoff,layerId(2)},{"2",ContourKind::Hole,layerId(2)}}}};
    f.project.results={{"rA",{"pA"},true,{"1","2","3"},1,{}},
        {"rB",{"pA"},false,{"1","2","3"},2,{}},
        {"rC",{"pB"},false,{"1","2"},2,{}}};
    for(size_t i=0;i<f.results.size();++i) {
        const auto &r=f.results[i];
        f.project.results[i].stock=ResultStock{r.name.toStdString(),r.repeats,
            static_cast<double>(r.stockMm),2,0,static_cast<double>(r.spanMm)};
    }
    return f;
}
} // namespace ltc
