#include "g4_job_fixture.h"
#include <core/cam_job_consumer.h>
#include <core/tolerances.h>
#include <gtest/gtest.h>
using namespace ltc;
using namespace ltc::g4jobtest;

TEST(CamJob, Wave2BFlipThenRotatePreservesVerticalUnitNormals) {
    auto f=fixture();
    for(auto &p:f.project.results[0].placementItems){p.flipZ=true;p.rotationDeg=180;}
    const auto j=assemble(f); ASSERT_TRUE(j.isOk()) << j.error().message;
    const auto v=evaluateCamJob(j.value(),10000); ASSERT_TRUE(v.isOk());
    EXPECT_NEAR(v.value().front().position.x,592,1e-9);
    EXPECT_NEAR(v.value().front().normal.y,1,1e-9);
    for(const auto &point:v.value()) {EXPECT_LT(std::abs(point.normal.x),1e-9);EXPECT_NEAR(point.normal.length(),1,1e-6);}
}

TEST(CamJob, Wave1BOpenSectionSymmetryAndPositiveNormalAngle) {
    for(auto kind:{CamProfileKind::Angle,CamProfileKind::Channel,CamProfileKind::HBeam}) {
        auto f=fixture();auto &part=f.project.parts[0];
        auto &p=part.profile;p={};p.kind=kind;p.widthMm=100;p.heightMm=100;p.wallMm=8;p.webThicknessMm=6;p.lengthMm=300;
        part.contours[0].closed=false;part.contours[0].cutoffEnd=CutoffEnd::Start;
        f.paths[0].profile=p;auto &path=f.paths[0].paths[0];path.closed=false;
        const auto face=kind==CamProfileKind::HBeam?CamFace::Top:CamFace::Left;
        path.segments={{ChartLine{node(p,10,10,face),node(p,10,20,face)},CamPathRole::Cut,"open",{}}};
        for(auto &placement:f.project.results[0].placementItems)placement.rotationDeg=180;
        auto halfTurn=assemble(f);
        EXPECT_EQ(halfTurn.isOk(),kind==CamProfileKind::HBeam);
        if(kind==CamProfileKind::HBeam) {
            ASSERT_TRUE(halfTurn.isOk());auto v=evaluateCamJob(halfTurn.value(),10000);ASSERT_TRUE(v.isOk());
            EXPECT_NEAR(v.value().front().aDeg,180,1e-9);EXPECT_NEAR(v.value().front().normal.y,-1,1e-9);
        }
        for(auto &placement:f.project.results[0].placementItems)placement.rotationDeg=360;
        auto fullTurn=assemble(f);ASSERT_TRUE(fullTurn.isOk());
        auto v=evaluateCamJob(fullTurn.value(),10000);ASSERT_TRUE(v.isOk());
        EXPECT_NEAR(v.value().front().aDeg,kind==CamProfileKind::HBeam?360:270,1e-9);
        for(auto &placement:f.project.results[0].placementItems){placement.rotationDeg=0;placement.flipZ=true;}
        auto flipped=assemble(f);
        EXPECT_EQ(flipped.isOk(),kind==CamProfileKind::HBeam);
        if(kind!=CamProfileKind::HBeam) {ASSERT_TRUE(flipped.isErr());EXPECT_EQ(flipped.error().code,CamPathIssue::UnsupportedProducer);EXPECT_NE(flipped.error().path.find("/flipZ"),std::string::npos);}
    }
}

TEST(CamJob, Wave1AEllipseRotationUsesPositiveChartWinding) {
    auto f=fixture(); auto &p=f.project.parts[0].profile;
    p.kind=CamProfileKind::Ellipse; p.widthMm=60; p.heightMm=40; p.diameterMm=0;
    f.paths[0].profile=p;
    auto &path=f.paths[0].paths[0]; path.closed=false; path.intent=LayerIntent::Engrave;
    f.project.layers[7].intent=LayerIntent::Engrave;
    f.project.parts[0].contours[0].layerId=layerId(8); path.layerId=layerId(8);
    path.segments={{ChartLine{node(p,10,0),node(p,20,0)},CamPathRole::Engrave,"line",{}}};
    for(auto &placement:f.project.results[0].placementItems)placement.rotationDeg=180;
    auto j=assemble(f); ASSERT_TRUE(j.isOk()) << j.error().message;
    auto v=evaluateCamJob(j.value(),10000); ASSERT_TRUE(v.isOk());
    EXPECT_NEAR(v.value()[0].aDeg,180,1e-9);
    EXPECT_NEAR(v.value()[0].normal.y,-1,1e-9);
}

TEST(CamJob, ConsumerOffsetExactlyOnce) {
    auto f=fixture(); const auto job=assemble(f); ASSERT_TRUE(job.isOk());
    const auto points=evaluateCamJob(job.value(),10000); ASSERT_TRUE(points.isOk());
    ASSERT_FALSE(points.value().empty()); EXPECT_NEAR(points.value()[0].position.x,312,tol::roundTrip);
    EXPECT_EQ(points.value()[0].placementId,"p1");
    secondSource(f); const auto two=assemble(f); ASSERT_TRUE(two.isOk());
    auto distinct=evaluateCamJob(two.value(),10000); ASSERT_TRUE(distinct.isOk());
    EXPECT_EQ(distinct.value()[0].contour.partId,"part-b");
    EXPECT_NEAR(distinct.value()[0].position.x,322,tol::roundTrip);
}
TEST(CamJob, RotationTransformsNormal) {
    const auto j=assemble(fixture()); ASSERT_TRUE(j.isOk());
    const auto v=evaluateCamJob(j.value(),10000); ASSERT_TRUE(v.isOk());
    const auto &p=v.value()[0]; EXPECT_NEAR(p.normal.y,0,tol::parallel);
    EXPECT_NEAR(p.normal.z,1,tol::parallel); EXPECT_NEAR(p.position.z,25,tol::roundTrip);
    EXPECT_NEAR(p.aDeg,90,tol::angleDeg);
}
TEST(CamJob, RepeatsSeparateStock) {
    auto f=fixture(); auto b=f.project.results[0]; b.id="result-b"; f.project.results.push_back(b);
    const auto j=assemble(f); ASSERT_TRUE(j.isOk()); const auto v=evaluateCamJob(j.value(),10000);
    ASSERT_TRUE(v.isOk()); std::vector<std::string> groups;
    for(const auto &p:v.value()) {
        auto key=p.resultId+":"+std::to_string(p.repeatIndex)+":"+p.placementId;
        if(groups.empty()||groups.back()!=key)groups.push_back(key);
        EXPECT_NEAR(p.position.x,p.placementId=="p1"?312:10,tol::roundTrip);
    }
    EXPECT_EQ(groups,(std::vector<std::string>{"result-a:0:p1","result-a:0:p0","result-a:1:p1","result-a:1:p0",
        "result-b:0:p1","result-b:0:p0","result-b:1:p1","result-b:1:p0"}));
}
TEST(CamJob, RectangleSymmetry) {
    for(bool square:{false,true}) {
        auto f=fixture(); auto &p=f.project.parts[0].profile;
        p.kind=square?CamProfileKind::Square:CamProfileKind::Rectangle;
        p.widthMm=60; p.heightMm=square?60:40; p.diameterMm=0; f.paths[0].profile=p;
        auto &path=f.paths[0].paths[0]; path.closed=false; path.intent=LayerIntent::Engrave;
        f.project.layers[7].intent=LayerIntent::Engrave;
        f.project.parts[0].contours[0].layerId=layerId(8);
        path.layerId=layerId(8);
        path.segments={{ChartLine{node(p,10,10,CamFace::Bottom),node(p,20,10,CamFace::Bottom)},CamPathRole::Engrave,"line",{}}};
        for(auto &placement:f.project.results[0].placementItems)placement.rotationDeg=180;
        auto j=assemble(f); ASSERT_TRUE(j.isOk()) << j.error().message; auto v=evaluateCamJob(j.value(),10000);
        ASSERT_TRUE(v.isOk()); EXPECT_NEAR(v.value()[0].normal.y,1,tol::parallel);
        for(auto &placement:f.project.results[0].placementItems)placement.rotationDeg=90;
        EXPECT_EQ(assemble(f).isOk(),square);
        for(auto &placement:f.project.results[0].placementItems)placement.rotationDeg=45;
        EXPECT_TRUE(assemble(f).isErr());
    }
}
TEST(CamJob, StockPathBounds) {
    auto f=fixture(); auto &s=f.paths[0].paths[0].segments[0]; const auto p=f.paths[0].profile;
    s.curve=ChartLine{node(p,-1,0),node(p,-1,20)}; EXPECT_TRUE(assemble(f).isErr());
    s.role=CamPathRole::LeadIn; EXPECT_TRUE(assemble(f).isErr());
    s.curve=ChartLine{node(p,599,0),node(p,599,20)}; EXPECT_TRUE(assemble(f).isErr());
    // Endpoints x=1 are in stock; the major arc interior reaches x=-9.
    s.curve=ChartArc{node(p,1,20),node(p,1,0),{1,10},10,180};
    EXPECT_TRUE(assemble(f).isErr());
}
TEST(CamJob, ExpansionBudget) {
    auto f=fixture(); auto j=assemble(f); ASSERT_TRUE(j.isOk());
    EXPECT_TRUE(evaluateCamJob(j.value(),0).isErr());
    EXPECT_TRUE(evaluateCamJob(j.value(),4).isErr());
    auto many=j.value(); many.results[0].stock->repeats=1000000000;
    auto out=evaluateCamJob(many,1000000); ASSERT_TRUE(out.isErr());
    EXPECT_EQ(out.error().code,CamPathIssue::LimitExceeded);
}
TEST(CamJob, SamplingBoundsAndWinding) {
    auto f=fixture(); auto &s=f.paths[0].paths[0].segments[0]; const auto p=f.paths[0].profile;
    s.curve=ChartArc{node(p,20,0),node(p,20,0),{10,0},10,360};
    auto j=assemble(f); ASSERT_TRUE(j.isOk()); const auto v=evaluateCamJob(j.value(),10000);
    ASSERT_TRUE(v.isOk()); const auto &points=v.value();
    for(std::size_t i=1;i<points.size();++i) {
        if(points[i].placementId!=points[i-1].placementId||points[i].repeatIndex!=points[i-1].repeatIndex)continue;
        EXPECT_LE((points[i].position-points[i-1].position).length(),tol::maxSegment);
    }
    EXPECT_TRUE(std::holds_alternative<ChartArc>(j.value().paths[0].paths[0].segments[0].curve));
}
