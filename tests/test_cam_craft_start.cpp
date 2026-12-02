#include "g4_craft_fixtures.h"
#include <limits>
using namespace ltc;
using namespace ltc::g4crafttest;

TEST(CamCraft, NoIntentAndLastAppliedAreRaw) {
    auto f=square();CraftRequest history;history.settings=lead();f.part.craft.lastApplied[CraftOperation::Lead]=history;
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());
    EXPECT_EQ(r.value().producerSignature,f.raw.producerSignature);
    EXPECT_EQ(r.value().paths[0].segments.size(),4);EXPECT_NEAR(roleLength(r.value(),CamPathRole::Cut),80,tol::roundTrip);
    EXPECT_EQ(r.value().paths[0].contour,f.raw.paths[0].contour);
}
TEST(CamCraft, StartAnglePriorityDeterministic) {
    auto f=cutoff();StartIntent s;s.angle=90;intent(f).start=s;
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());EXPECT_NEAR(start(r.value()).sMm,0,tol::roundTrip);
    s.angle=0;intent(f).start=s;const auto a=applyCamCraft(f.part,f.raw);ASSERT_TRUE(a.isOk());
    EXPECT_NEAR(start(a.value()).sMm,25*std::numbers::pi/2,tol::roundTrip);
    auto h=square();s.method=StartMethod::Priority;s.enabled={true,false,false,false};intent(h).start=s;
    const auto p=applyCamCraft(h.part,h.raw),q=applyCamCraft(h.part,h.raw);ASSERT_TRUE(p.isOk());ASSERT_TRUE(q.isOk());
    EXPECT_NEAR(start(p.value()).xMm,20,tol::roundTrip);EXPECT_NEAR(start(p.value()).sMm,start(q.value()).sMm,tol::roundTrip);
}
TEST(CamCraft, PriorityOrderEnabledAndMaxZ) {
    auto f=square();StartIntent s;s.method=StartMethod::Priority;s.priority={StartPriority::Far,StartPriority::Near,StartPriority::LongSide,StartPriority::MaxZ};
    intent(f).start=s;const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());EXPECT_NEAR(start(r.value()).xMm,40,tol::roundTrip);
    s.priority={StartPriority::MaxZ,StartPriority::Near,StartPriority::Far,StartPriority::LongSide};intent(f).start=s;
    const auto z=applyCamCraft(f.part,f.raw);ASSERT_TRUE(z.isOk());EXPECT_NEAR(start(z.value()).sMm,25*std::numbers::pi/2,tol::roundTrip);
}
TEST(CamCraft, AvoidCorner) {
    auto f=square();StartIntent s;s.method=StartMethod::Priority;s.avoidCorner=true;s.avoidVertex=true;
    intent(f).start=s;const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());
    const auto p=start(r.value());EXPECT_NEAR(p.xMm,20,tol::roundTrip);EXPECT_GT(p.sMm,20+s.accuracy-tol::roundTrip);
    EXPECT_LT(p.sMm,40-s.accuracy+tol::roundTrip);EXPECT_NEAR(roleLength(r.value(),CamPathRole::Cut),80,tol::roundTrip);
}
TEST(CamCraft, HoleIgnoresSectionAngleAndUsesPriority) {
    auto f=square();StartIntent s;s.angle=300;s.priority={StartPriority::Far,StartPriority::Near,StartPriority::LongSide,StartPriority::MaxZ};
    intent(f).start=s;const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());EXPECT_NEAR(start(r.value()).xMm,40,tol::roundTrip);
}
TEST(CamCraft, LeadPlacementOverridesStart) {
    auto f=cutoff();auto l=lead(LeadType::None);l.sectionPosition=true;l.sectionAngle=180;intent(f).lead=l;
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());EXPECT_NEAR(start(r.value()).sMm,75*std::numbers::pi/2,tol::roundTrip);
    auto h=square();l.sectionPosition=false;l.holePosition=true;l.holeSide=1;intent(h).lead=l;
    const auto q=applyCamCraft(h.part,h.raw);ASSERT_TRUE(q.isOk());EXPECT_NEAR(start(q.value()).xMm,40,tol::roundTrip);
}
TEST(CamCraft, RectangleSectionRayAndNormals) {
    auto f=cutoff(0,rectangleProfile());auto l=lead(LeadType::None);l.sectionPosition=true;l.sectionAngle=0;intent(f).lead=l;
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());EXPECT_NEAR(start(r.value()).sMm,80,tol::roundTrip);valid(r.value());
    EXPECT_NEAR(roleLength(r.value(),CamPathRole::Cut),200,tol::roundTrip);
}
TEST(CamCraft, RejectsUnsupportedOpenCraft) {
    auto f=fixture({SourceLine2D{{20,20},{40,20}}},ContourKind::Mark,roundProfile(),true);intent(f).start=StartIntent{};
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isErr());EXPECT_EQ(r.error().code,CamPathIssue::UnsupportedProducer);
    EXPECT_NE(r.error().path.find("loop"),std::string::npos);
}
TEST(CamCraft, RejectsStaleIdentityAndDoubleApplication) {
    auto f=square();intent(f).start=StartIntent{};f.raw.stamp.geometryRevision++;
    EXPECT_TRUE(applyCamCraft(f.part,f.raw).isErr());f.raw.stamp.geometryRevision--;
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());EXPECT_TRUE(applyCamCraft(f.part,r.value()).isErr());
    f.raw.paths[0].contour.partId="other";EXPECT_TRUE(applyCamCraft(f.part,f.raw).isErr());
}
TEST(CamCraft, RejectsInvalidIntent) {
    auto f=square();StartIntent s;s.accuracy=std::numeric_limits<double>::quiet_NaN();intent(f).start=s;
    EXPECT_TRUE(applyCamCraft(f.part,f.raw).isErr());s.accuracy=.1;s.priority[1]=s.priority[0];intent(f).start=s;
    EXPECT_TRUE(applyCamCraft(f.part,f.raw).isErr());
}
