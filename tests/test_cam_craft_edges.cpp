#include "g4_craft_fixtures.h"
#include <limits>
using namespace ltc;
using namespace ltc::g4crafttest;

TEST(CamCraft, SmoothCircleIsNotAVertex) {
    auto f=circle();auto l=lead(LeadType::None);l.holePosition=true;l.holeSide=3;intent(f).lead=l;
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isErr());EXPECT_NE(r.error().path.find("loop"),std::string::npos);
}
TEST(CamCraft, DisabledAnglePriorityCanPlaceCutoff) {
    auto f=cutoff();StartIntent s;s.enabled={false,false,false,false};s.angle=0;intent(f).start=s;
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());EXPECT_NEAR(start(r.value()).sMm,25*std::numbers::pi/2,tol::roundTrip);
}
TEST(CamCraft, FullClockwiseCircleStartKeepsLengthAndSweep) {
    auto f=fixture({SourceArc2D{{40,30},{40,30},{30,30},10,-360}});StartIntent s;s.method=StartMethod::Priority;s.priority={StartPriority::Far,StartPriority::Near,StartPriority::LongSide,StartPriority::MaxZ};intent(f).start=s;
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());valid(r.value());double sweep=0;
    for(const auto &v:r.value().paths[0].segments){const auto *a=std::get_if<ChartArc>(&v.curve);ASSERT_NE(a,nullptr);sweep+=a->sweepDeg;}
    EXPECT_NEAR(sweep,-360,tol::angleDeg);EXPECT_NEAR(roleLength(r.value(),CamPathRole::Cut),20*std::numbers::pi,tol::roundTrip);
}
TEST(CamCraft, LineArcOffsetRetainsExactDistanceAndRadius) {
    auto f=fixture({SourceLine2D{{30,20},{30,40}},SourceArc2D{{30,40},{30,20},{30,30},10,180}});
    intent(f).compensation=CompensationIntent{1,CompensationSide::Outward};
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk())<<r.error().message;valid(r.value());
    const auto *line=std::get_if<ChartLine>(&r.value().paths[0].segments[0].curve);ASSERT_NE(line,nullptr);
    EXPECT_NEAR(line->start.chart.xMm,31,tol::roundTrip);
    const auto *arc=std::get_if<ChartArc>(&r.value().paths[0].segments[1].curve);ASSERT_NE(arc,nullptr);EXPECT_NEAR(arc->radiusMm,11,tol::roundTrip);
    EXPECT_GT(std::abs(arc->sweepDeg),180);
}
TEST(CamCraft, SelfCrossingSourceRejectsOffset) {
    auto f=fixture({SourceLine2D{{20,20},{40,40}},SourceLine2D{{40,40},{20,40}},SourceLine2D{{20,40},{40,20}},SourceLine2D{{40,20},{20,20}}});
    intent(f).compensation=CompensationIntent{1,CompensationSide::Outward};EXPECT_TRUE(applyCamCraft(f.part,f.raw).isErr());
}
TEST(CamCraft, ArcJointsKeepExactSweepAndGapLength) {
    auto f=circle();MicrojointIntent m;m.width=.5;m.count=7;m.moveStart=true;intent(f).microjoint=m;
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());valid(r.value());double sweep=0;
    for(const auto &v:r.value().paths[0].segments){const auto *a=std::get_if<ChartArc>(&v.curve);ASSERT_NE(a,nullptr);sweep+=a->sweepDeg;}
    EXPECT_NEAR(sweep,360,tol::angleDeg);EXPECT_NEAR(roleLength(r.value(),CamPathRole::MicrojointGap),3.5,tol::roundTrip);
}
TEST(CamCraft, SharpRectangleCombinedCraftResplitsFaces) {
    auto f=fixture({SourceLine2D{{20,50},{40,50}},SourceLine2D{{40,50},{40,70}},SourceLine2D{{40,70},{20,70}},SourceLine2D{{20,70},{20,50}}},ContourKind::Hole,rectangleProfile());
    intent(f).compensation=CompensationIntent{2,CompensationSide::Outward};intent(f).lead=lead(LeadType::Arc);
    intent(f).microjoint=MicrojointIntent{};const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk())<<r.error().message;valid(r.value());
    EXPECT_NEAR(roleLength(r.value(),CamPathRole::Cut)+roleLength(r.value(),CamPathRole::MicrojointGap),96,tol::roundTrip);
    std::set<CamFace> faces;for(const auto &s:r.value().paths[0].segments)faces.insert(*first(s.curve).face);EXPECT_EQ(faces.size(),2u);
}
TEST(CamCraft, JointSplitNeverSilentlyLosesShortSpan) {
    auto f=fixture({SourceLine2D{{20,20},{29.5005,20}},SourceLine2D{{29.5005,20},{45,20}},SourceLine2D{{45,20},{45,45}},SourceLine2D{{45,45},{20,45}},SourceLine2D{{20,45},{20,20}}});
    MicrojointIntent m;m.moveStart=false;intent(f).microjoint=m;const auto r=applyCamCraft(f.part,f.raw);
    if(r.isOk())EXPECT_NEAR(roleLength(r.value(),CamPathRole::Cut)+roleLength(r.value(),CamPathRole::MicrojointGap),100,tol::parallel);
    else EXPECT_EQ(r.error().code,CamPathIssue::InvalidGeometry);
}
TEST(CamCraft, RejectsClosedFlagLieAndStampInventoryMismatch) {
    auto f=fixture({SourceLine2D{{20,20},{40,20}}},ContourKind::Hole,roundProfile(),true);
    f.raw.paths[0].closed=true;intent(f).start=StartIntent{};EXPECT_TRUE(applyCamCraft(f.part,f.raw).isErr());
    auto h=square();h.raw.stamp.contourIds={"other"};EXPECT_TRUE(applyCamCraft(h.part,h.raw).isErr());
}
TEST(CamCraft, AvoidCornerStillHoldsAfterMoveStart) {
    auto f=square(25);StartIntent s;s.method=StartMethod::Priority;s.avoidCorner=true;s.avoidVertex=true;intent(f).start=s;
    MicrojointIntent m;m.count=2;m.width=1;intent(f).microjoint=m;
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());valid(r.value());
    const auto p=start(r.value());
    EXPECT_FALSE((std::abs(p.xMm-20)<s.accuracy||std::abs(p.xMm-45)<s.accuracy)&&
                 (std::abs(p.sMm-20)<s.accuracy||std::abs(p.sMm-45)<s.accuracy));
}
TEST(CamCraft, LayerAndWholeCandidateRemainAtomicOnFailure) {
    auto f=square();intent(f).lead=lead();f.raw.paths[0].layerId=layerId(2);
    EXPECT_TRUE(applyCamCraft(f.part,f.raw).isErr());EXPECT_EQ(f.raw.paths[0].segments.size(),4u);
    EXPECT_EQ(f.raw.paths[0].segments[0].role,CamPathRole::Cut);
}
TEST(CamCraft, JointStartAdjustmentPreservesAvoidance) {
    auto f=square(25);StartIntent s;s.method=StartMethod::Priority;s.avoidCorner=true;s.avoidVertex=true;intent(f).start=s;
    MicrojointIntent m;m.count=3;m.width=49.6-100./3;intent(f).microjoint=m;
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());const auto p=start(r.value());
    EXPECT_FALSE((std::abs(p.xMm-20)<s.accuracy||std::abs(p.xMm-45)<s.accuracy)&&
                 (std::abs(p.sMm-20)<s.accuracy||std::abs(p.sMm-45)<s.accuracy));
}
TEST(CamCraft, RejectsLeadOnBoundaryOrAcrossCutContour) {
    auto f=square();intent(f).lead=lead();EXPECT_TRUE(applyCamCraft(f.part,f.raw).isErr());
    auto c=circle();auto l=lead();l.in.length=25;intent(c).lead=l;
    EXPECT_TRUE(applyCamCraft(c.part,c.raw).isErr());
}
TEST(CamCraft, StartCandidateWorkIsBounded) {
    auto f=square();const auto loop=f.raw.paths[0].segments;
    for(int i=1;i<2050;++i)f.raw.paths[0].segments.insert(f.raw.paths[0].segments.end(),loop.begin(),loop.end());
    intent(f).start=StartIntent{};const auto r=applyCamCraft(f.part,f.raw);
    ASSERT_TRUE(r.isErr());EXPECT_EQ(r.error().code,CamPathIssue::LimitExceeded);
}
