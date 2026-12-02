#include "g4_craft_fixtures.h"
#include "g4_producer_fixtures.h"
#include <compensation/CamCraftGeometry.h>
using namespace ltc;
using namespace ltc::g4crafttest;
namespace {
Fixture rectangleHole() {
    return fixture({SourceLine2D{{20,20},{32,20}},SourceLine2D{{32,20},{32,40}},
                    SourceLine2D{{32,40},{20,40}},SourceLine2D{{20,40},{20,20}}});
}
}
TEST(CamCraftWave2A, ReverseAndExplicitWindingAreDeterministic) {
    auto f=rectangleHole();const auto original=craftdetail::area(f.raw.paths[0]);
    applyCraftReverse(intent(f),ReverseIntent{true,{}});
    auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());EXPECT_NEAR(craftdetail::area(r.value().paths[0]),-original,1e-9);
    applyCraftReverse(intent(f),ReverseIntent{true,{}});
    auto q=applyCamCraft(f.part,f.raw);ASSERT_TRUE(q.isOk());EXPECT_NEAR(craftdetail::area(q.value().paths[0]),original,1e-9);
    for(auto target:{WindingTarget::Clockwise,WindingTarget::CounterClockwise}) {
        intent(f).reverse=ReverseIntent{false,target};auto a=applyCamCraft(f.part,f.raw);ASSERT_TRUE(a.isOk());
        EXPECT_EQ(craftdetail::area(a.value().paths[0])<0,target==WindingTarget::Clockwise);valid(a.value());
    }
}
TEST(CamCraftWave2A, ManualStartGapOvercutSealHaveExactLength) {
    auto f=rectangleHole();StartIntent s;s.manualPositionRatio=.25;
    for(auto mode:{ClosureMode::Gap,ClosureMode::Overcut,ClosureMode::Seal}) {
        s.closureMode=mode;s.closureLengthMm=mode==ClosureMode::Seal?0:5;intent(f).start=s;
        auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk())<<r.error().message;
        EXPECT_NEAR(roleLength(r.value(),CamPathRole::Cut),mode==ClosureMode::Gap?59:mode==ClosureMode::Overcut?69:64,1e-8);
        EXPECT_EQ(r.value().paths[0].closed,mode==ClosureMode::Seal);
        EXPECT_NEAR(start(r.value()).xMm,32,1e-8);EXPECT_NEAR(start(r.value()).sMm,24,1e-8);valid(r.value());
    }
    s.closureMode=ClosureMode::Gap;s.closureLengthMm=64;intent(f).start=s;
    EXPECT_TRUE(applyCamCraft(f.part,f.raw).isErr());
}
TEST(CamCraftWave2A, ManualJointsCombineWithBatchAndWrapAtSeam) {
    auto f=rectangleHole();MicrojointIntent m;m.batchEnabled=false;
    m.manualJoints={{.25,4,false},{.6,4,false}};intent(f).microjoint=m;
    auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk())<<r.error().message;
    EXPECT_NEAR(roleLength(r.value(),CamPathRole::MicrojointGap),8,1e-8);
    EXPECT_NEAR(roleLength(r.value(),CamPathRole::Cut),56,1e-8);valid(r.value());
    m.manualJoints={{.01,4,false}};intent(f).microjoint=m;
    r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk())<<r.error().message;
    EXPECT_NEAR(roleLength(r.value(),CamPathRole::MicrojointGap),4,1e-8);valid(r.value());
    m.manualJoints.push_back({.02,4,false});intent(f).microjoint=m;EXPECT_TRUE(applyCamCraft(f.part,f.raw).isErr());
    m.batchEnabled=true;m.count=2;m.width=1;m.moveStart=false;m.manualJoints={{.5,2,false}};intent(f).microjoint=m;
    r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk())<<r.error().message;
    EXPECT_NEAR(roleLength(r.value(),CamPathRole::MicrojointGap),4,1e-8);
}
TEST(CamCraftWave2A, GapAndOvercutLeadsUseClosedWasteReference) {
    for(auto mode:{ClosureMode::Gap,ClosureMode::Overcut}) {
        auto f=rectangleHole();auto s=sideStart();s.closureMode=mode;s.closureLengthMm=5;intent(f).start=s;
        LeadIntent l;l.in.length=l.out.length=2;intent(f).lead=l;
        auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk())<<r.error().message;
        EXPECT_FALSE(r.value().paths[0].closed);valid(r.value());
        intent(f).lead->in.length=25;
        EXPECT_TRUE(applyCamCraft(f.part,f.raw).isErr());
    }
    for(auto mode:{ClosureMode::Gap,ClosureMode::Overcut}) {
        auto f=cutoff();StartIntent s;s.closureMode=mode;s.closureLengthMm=5;intent(f).start=s;
        LeadIntent l;l.in.length=l.out.length=2;intent(f).lead=l;
        const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk())<<r.error().message;
        EXPECT_FALSE(r.value().paths[0].closed);valid(r.value());
    }
}
TEST(CamCraftWave2A, OuterInnerFlipsStraightAndArcBothEndsAtSameAttachment) {
    for(auto type:{LeadType::Straight,LeadType::Arc})for(double degrees:{45.,90.}) {
        auto f=rectangleHole();intent(f).start=sideStart();LeadIntent l;l.in.type=l.out.type=type;
        l.in.angle=l.out.angle=degrees;l.in.length=l.out.length=2;l.in.radius=l.out.radius=1;
        intent(f).lead=l;const auto a=applyCamCraft(f.part,f.raw);ASSERT_TRUE(a.isOk())<<a.error().message;
        intent(f).lead->outerInnerFlip=true;const auto b=applyCamCraft(f.part,f.raw);ASSERT_TRUE(b.isOk())<<b.error().message;
        const auto attach=std::find_if(a.value().paths[0].segments.begin(),a.value().paths[0].segments.end(),[](auto &s){return s.role==CamPathRole::Cut;});
        const auto p=craftdetail::point(attach->curve,0),t=craftdetail::tangent(attach->curve,0),n=craftdetail::left(t);
        const auto ai=craftdetail::xy(start(a.value())),bi=craftdetail::xy(start(b.value()));
        EXPECT_NEAR((ai+bi-p*2).dot(n),0,1e-8);EXPECT_NEAR((ai-bi).dot(t),0,1e-8);
        EXPECT_LT((ai-p).dot(n)*(bi-p).dot(n),0);
        const auto ao=craftdetail::xy(last(a.value().paths[0].segments.back().curve).chart),bo=craftdetail::xy(last(b.value().paths[0].segments.back().curve).chart);
        EXPECT_NEAR((ao+bo-p*2).dot(n),0,1e-8);EXPECT_NEAR((ao-bo).dot(t),0,1e-8);
        valid(b.value());
    }
}
TEST(CamCraftWave2A, ReverseFullCircleKeepsCanonicalArcs) {
    auto f=circle();intent(f).reverse=ReverseIntent{true,{}};
    const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk())<<r.error().message;
    EXPECT_LT(craftdetail::area(r.value().paths[0]),0);valid(r.value());
}
TEST(CamCraftWave2A, OpenSteelOutsidePlateAndReverseKeepVerticalNormals) {
    for(auto kind:{ProfileType::Angle,ProfileType::Channel}) {
        PartDrawSpec s;s.profile.type=kind;s.profile.width=80;s.profile.height=kind==ProfileType::Angle?60:40;
        s.profile.wallThickness=4;s.profile.length=200;auto in=g4test::wave1aInput(s);
        const auto raw=g4test::produce(in);ASSERT_TRUE(raw.isOk());
        for(const auto &c:in.part.contours) {
            LeadIntent l;l.in.type=l.out.type=LeadType::None;l.outsidePlateInMm=l.outsidePlateOutMm=3;
            in.part.craft.contours[c.ref.localId].lead=l;
            in.part.craft.contours[c.ref.localId].reverse=ReverseIntent{true,{}};
        }
        auto out=applyCamCraft(in.part,raw.value());ASSERT_TRUE(out.isOk())<<out.error().message;
        for(const auto &p:out.value().paths) {
            EXPECT_FALSE(p.closed);EXPECT_EQ(p.segments.front().role,CamPathRole::LeadIn);EXPECT_EQ(p.segments.back().role,CamPathRole::LeadOut);
            EXPECT_NEAR(length(p.segments.front().curve),3,1e-8);EXPECT_NEAR(length(p.segments.back().curve),3,1e-8);
            for(const auto &seg:p.segments)for(auto n:{first(seg.curve),last(seg.curve)}){EXPECT_DOUBLE_EQ(n.normalLocal.x,0);EXPECT_NEAR(n.normalLocal.length(),1,1e-9);}
        }
    }
}
