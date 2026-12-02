#include "g4_craft_fixtures.h"
#include "g4_producer_fixtures.h"
#include <toolpath/CamContourPointPicker.h>
#include <core/cam_surface.h>
#include <limits>
using namespace ltc;
using namespace ltc::g4crafttest;
TEST(CamContourPointPickerWave2A, ManualPickPreservesExistingBatchJoints) {
    ContourCraftIntent i;i.microjoint=MicrojointIntent{};i.microjoint->batchEnabled=true;
    ASSERT_TRUE(applyManualMicrojoint(i,{.3,2,false}));EXPECT_TRUE(i.microjoint->batchEnabled);
}
TEST(CamContourPointPickerWave2A, ExactLineAndArcProjectionOnCurvedAndFlatStock) {
    auto rounded=rectangleProfile();rounded.cornerRadiusMm=6;
    for(auto profile:{roundProfile(),rectangleProfile(),rounded}) {
        auto f=square(12,false,profile);
        const auto &line=f.raw.paths[0].segments[0];const auto a=first(line.curve);
        const ChartPoint p{a.chart.xMm+6,a.chart.sMm};
        const auto world=evaluateCamSurface(profile,p,a.face).value().position;
        auto hit=projectPointToCamContours(f.part,f.raw,world,1);
        ASSERT_TRUE(hit);EXPECT_EQ(hit->contour,f.part.contours[0].ref);
        EXPECT_NEAR(hit->arclengthMm,6,1e-6);EXPECT_NEAR(hit->normalizedRatio,6./48,1e-8);EXPECT_LT(hit->distance3DMm,1e-6);
    }
    auto f=circle();const auto world=evaluateCamSurface(f.part.profile,{30,40},std::nullopt).value().position;
    auto hit=projectPointToCamContours(f.part,f.raw,world,.1);ASSERT_TRUE(hit);
    EXPECT_NEAR(hit->normalizedRatio,.25,1e-7);EXPECT_LT(hit->distance3DMm,1e-6);
}
TEST(CamContourPointPickerWave2A, PreferredContourDistanceToleranceAndMarkGuards) {
    auto f=square();auto other=f.raw.paths[0];other.contour.localId="other";
    f.part.contours.push_back({other.contour,ContourKind::Hole,layerId(1),true});
    for(auto &s:other.segments)std::visit([](auto &c){c.start.chart.xMm+=1;c.end.chart.xMm+=1;},s.curve);
    f.raw.paths.push_back(other);
    const auto world=evaluateCamSurface(f.part.profile,{21,20},std::nullopt).value().position;
    auto hit=projectPointToCamContours(f.part,f.raw,world,2,other.contour);ASSERT_TRUE(hit);EXPECT_EQ(hit->contour,other.contour);
    EXPECT_FALSE(projectPointToCamContours(f.part,f.raw,world+Vec3{0,200,0},1));
    EXPECT_FALSE(projectPointToCamContours(f.part,f.raw,world,std::numeric_limits<double>::quiet_NaN()));
    for(auto &c:f.part.contours)c.kind=ContourKind::Mark;
    EXPECT_FALSE(projectPointToCamContours(f.part,f.raw,world,5));
}
TEST(CamContourPointPickerWave2A, OpenAngleFaceProjectionAndSeamAreCanonical) {
    CamProfile p;p.kind=CamProfileKind::Angle;p.widthMm=80;p.heightMm=60;p.wallMm=4;p.lengthMm=200;
    auto f=fixture({SourceLine2D{{30,10},{42,10}},SourceLine2D{{42,10},{42,30}},
                    SourceLine2D{{42,30},{30,30}},SourceLine2D{{30,30},{30,10}}},ContourKind::Hole,p);
    const auto world=evaluateCamSurface(p,{36,10},CamFace::Left).value().position;
    auto hit=projectPointToCamContours(f.part,f.raw,world,.1);ASSERT_TRUE(hit);EXPECT_NEAR(hit->arclengthMm,6,1e-6);
    auto round=circle();const auto seam=evaluateCamSurface(round.part.profile,{40,30},std::nullopt).value().position;
    hit=projectPointToCamContours(round.part,round.raw,seam,.01);ASSERT_TRUE(hit);EXPECT_NEAR(hit->normalizedRatio,0,1e-7);
}
TEST(CamContourPointPickerWave2A, OpenEndpointRatioIsCanonicalAndNearEndpointIsExact) {
    PartDrawSpec s;s.profile.type=ProfileType::Angle;s.profile.width=80;s.profile.height=60;s.profile.wallThickness=4;s.profile.length=200;
    const auto input=g4test::wave1aInput(s);const auto raw=g4test::produce(input);ASSERT_TRUE(raw.isOk());
    const auto &path=raw.value().paths.front();const auto node=last(path.segments.back().curve);
    const auto world=evaluateCamSurface(input.part.profile,node.chart,node.face).value().position;
    auto hit=projectPointToCamContours(input.part,raw.value(),world,.01,path.contour);ASSERT_TRUE(hit);
    EXPECT_LT(hit->normalizedRatio,1);EXPECT_NEAR(hit->normalizedRatio,1,1e-12);
    auto f=square();const auto p=first(f.raw.paths[0].segments[0].curve);
    const auto near=evaluateCamSurface(f.part.profile,{p.chart.xMm+1e-5,p.chart.sMm},p.face).value().position;
    hit=projectPointToCamContours(f.part,f.raw,near,1e-7);ASSERT_TRUE(hit);EXPECT_NEAR(hit->arclengthMm,1e-5,1e-7);
}
