#include "g4_craft_fixtures.h"
using namespace ltc;
using namespace ltc::g4crafttest;

TEST(CamCraftWave2A, MoveRebuildsNormalsAndRejectsAxialOverflow) {
    auto f=square(); intent(f).move=MoveIntent{3,6};
    auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());
    EXPECT_NEAR(start(r.value()).xMm,23,1e-9);EXPECT_NEAR(start(r.value()).sMm,26,1e-9);
    EXPECT_NEAR(roleLength(r.value(),CamPathRole::Cut),80,1e-9);valid(r.value());
    for(const auto &s:r.value().paths[0].segments) {
        EXPECT_LT(std::abs(first(s.curve).normalLocal.x),1e-9);
        EXPECT_NEAR(first(s.curve).normalLocal.length(),1,1e-9);
    }
    intent(f).move=MoveIntent{200,0};
    EXPECT_TRUE(applyCamCraft(f.part,f.raw).isErr());
}
TEST(CamCraftWave2A, RoundOutwardOffsetHasFourExactTangentArcs) {
    auto f=square();intent(f).compensation=CompensationIntent{2,CompensationSide::Outward};
    intent(f).compensation->corner=CompensationCorner::Round;
    auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk())<<r.error().message;
    int arcs=0;for(const auto &s:r.value().paths[0].segments)if(auto a=std::get_if<ChartArc>(&s.curve)) {
        ++arcs;EXPECT_NEAR(a->radiusMm,2,1e-9);EXPECT_NEAR(std::abs(a->sweepDeg),90,1e-9);
    }
    EXPECT_EQ(arcs,4);EXPECT_NEAR(roleLength(r.value(),CamPathRole::Cut),80+4*std::numbers::pi,1e-6);
    valid(r.value());
}

TEST(CamCraft, StraightLeadLength) {
    auto f=square();intent(f).start=sideStart();intent(f).lead=lead();const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk())<<r.error().message;
    EXPECT_NEAR(roleLength(r.value(),CamPathRole::LeadIn),3,tol::roundTrip);EXPECT_NEAR(roleLength(r.value(),CamPathRole::LeadOut),0,tol::roundTrip);
    EXPECT_NEAR(roleLength(r.value(),CamPathRole::Cut),80,tol::roundTrip);valid(r.value());
    const auto p=start(r.value());EXPECT_NEAR(p.xMm,30,tol::roundTrip);EXPECT_NEAR(p.sMm,23,tol::roundTrip);
}
TEST(CamCraft, ArcLeadHasRadiusTangent) {
    auto f=square();intent(f).start=sideStart();intent(f).lead=lead(LeadType::Arc);const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk())<<r.error().message;valid(r.value());
    const auto &v=r.value().paths[0].segments;ASSERT_GE(v.size(),6);ASSERT_TRUE(std::holds_alternative<ChartArc>(v[1].curve));
    const auto &arc=std::get<ChartArc>(v[1].curve);EXPECT_NEAR(arc.radiusMm,3,tol::roundTrip);
    EXPECT_NEAR(length(v[1].curve),3*std::numbers::pi/2,tol::roundTrip);
    const Vec2 radial{arc.end.chart.xMm-arc.center.xMm,arc.end.chart.sMm-arc.center.sMm};
    const Vec2 t=Vec2{-radial.y,radial.x}.normalized()*(arc.sweepDeg>0?1:-1);EXPECT_NEAR(t.dot({1,0}),1,tol::parallel);
    EXPECT_NEAR(length(v[0].curve),3,tol::roundTrip);
}
TEST(CamCraft, IndependentLeadOutAndZeroLength) {
    auto f=square();intent(f).start=sideStart();auto l=lead();l.in.length=0;l.out.type=LeadType::Arc;l.out.angle=90;intent(f).lead=l;
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());EXPECT_NEAR(roleLength(r.value(),CamPathRole::LeadIn),0,tol::roundTrip);
    EXPECT_NEAR(roleLength(r.value(),CamPathRole::LeadOut),3+3*std::numbers::pi/2,tol::roundTrip);valid(r.value());
}
TEST(CamCraft, CompensateHoleVsOuter) {
    for(bool reverse:{false,true}) {
        auto f=square(20,reverse);intent(f).compensation=CompensationIntent{1,CompensationSide::Automatic};
        const auto h=applyCamCraft(f.part,f.raw);ASSERT_TRUE(h.isOk());EXPECT_NEAR(roleLength(h.value(),CamPathRole::Cut),72,tol::roundTrip);
        intent(f).compensation->side=CompensationSide::Outward;const auto o=applyCamCraft(f.part,f.raw);ASSERT_TRUE(o.isOk());
        EXPECT_NEAR(roleLength(o.value(),CamPathRole::Cut),88,tol::roundTrip);
        double lo=100,hi=-100;for(const auto &s:o.value().paths[0].segments){const auto p=first(s.curve).chart;lo=std::min(lo,p.xMm);hi=std::max(hi,p.xMm);}
        EXPECT_NEAR(hi-lo,22,tol::roundTrip);valid(o.value());
    }
}
TEST(CamCraft, CircleOffsetPreservesArc) {
    auto f=circle();intent(f).compensation=CompensationIntent{1,CompensationSide::Inward};
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());valid(r.value());
    const auto *a=std::get_if<ChartArc>(&r.value().paths[0].segments[0].curve);ASSERT_NE(a,nullptr);EXPECT_NEAR(a->radiusMm,9,tol::roundTrip);
    EXPECT_NEAR(roleLength(r.value(),CamPathRole::Cut),18*std::numbers::pi,tol::roundTrip);
}
TEST(CamCraft, PeriodicCutoffOffsetsWasteSide) {
    for(double x:{0.,200.}) {
        auto f=cutoff(x);intent(f).compensation=CompensationIntent{1,CompensationSide::Automatic};
        const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());EXPECT_NEAR(start(r.value()).xMm,x+(x<100?-1:1),tol::roundTrip);
    }
}
TEST(CamCraft, ZeroDistanceNoOp) {
    auto f=square();intent(f).compensation=CompensationIntent{};const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());
    EXPECT_NEAR(start(r.value()).xMm,start(f.raw).xMm,tol::roundTrip);EXPECT_NEAR(roleLength(r.value(),CamPathRole::Cut),80,tol::roundTrip);
}
TEST(CamCraft, CountAndIntervalJointLength) {
    auto f=square(25);MicrojointIntent m;m.moveStart=false;intent(f).microjoint=m;
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());valid(r.value());
    EXPECT_NEAR(roleLength(r.value(),CamPathRole::MicrojointGap),5,tol::roundTrip);EXPECT_NEAR(roleLength(r.value(),CamPathRole::Cut),95,tol::roundTrip);
    m.method=JointMethod::Interval;m.interval=20;intent(f).microjoint=m;const auto q=applyCamCraft(f.part,f.raw);ASSERT_TRUE(q.isOk());
    EXPECT_NEAR(roleLength(q.value(),CamPathRole::MicrojointGap),5,tol::roundTrip);
}
TEST(CamCraft, RangeAndMoveStart) {
    auto f=square(25);MicrojointIntent m;m.range=PathRange::Below;m.minimum=100;intent(f).microjoint=m;
    const auto n=applyCamCraft(f.part,f.raw);ASSERT_TRUE(n.isOk());EXPECT_NEAR(roleLength(n.value(),CamPathRole::MicrojointGap),0,tol::roundTrip);
    m.range=PathRange::Between;m.maximum=100;intent(f).microjoint=m;const auto y=applyCamCraft(f.part,f.raw);ASSERT_TRUE(y.isOk());
    EXPECT_NEAR(start(y.value()).xMm,30.5,tol::roundTrip);EXPECT_EQ(y.value().paths[0].segments[0].role,CamPathRole::Cut);
    EXPECT_NEAR(roleLength(y.value(),CamPathRole::MicrojointGap),5,tol::roundTrip);
}
TEST(CamCraft, CombinedOrderAndProvenance) {
    auto f=square(25);intent(f).compensation=CompensationIntent{1,CompensationSide::Outward};intent(f).microjoint=MicrojointIntent{};intent(f).lead=lead();
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());valid(r.value());
    EXPECT_NEAR(roleLength(r.value(),CamPathRole::Cut)+roleLength(r.value(),CamPathRole::MicrojointGap),108,tol::roundTrip);
    EXPECT_NEAR(roleLength(r.value(),CamPathRole::MicrojointGap),5,tol::roundTrip);EXPECT_NEAR(roleLength(r.value(),CamPathRole::LeadIn),3,tol::roundTrip);
    EXPECT_EQ(r.value().paths[0].contour,f.raw.paths[0].contour);EXPECT_EQ(r.value().layerRevision,7);
}
TEST(CamCraft, RejectsCollapsedOffset) {
    auto f=square();intent(f).compensation=CompensationIntent{11,CompensationSide::Inward};EXPECT_TRUE(applyCamCraft(f.part,f.raw).isErr());
    auto c=circle();intent(c).compensation=CompensationIntent{10,CompensationSide::Inward};EXPECT_TRUE(applyCamCraft(c.part,c.raw).isErr());
}
TEST(CamCraft, RejectsOverlappingGapsAndEngraveKerf) {
    auto f=square(25);MicrojointIntent m;m.width=20;intent(f).microjoint=m;EXPECT_TRUE(applyCamCraft(f.part,f.raw).isErr());
    intent(f).microjoint.reset();intent(f).compensation=CompensationIntent{1,CompensationSide::Inward};f.raw.paths[0].intent=LayerIntent::Engrave;
    for(auto &s:f.raw.paths[0].segments)s.role=CamPathRole::Engrave;EXPECT_TRUE(applyCamCraft(f.part,f.raw).isErr());
}
