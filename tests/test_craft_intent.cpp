#include <gtest/gtest.h>
#include <core/craft_intent.h>
#include <limits>
using namespace ltc;
namespace {
struct CraftFixture : testing::Test {
  LayerProject p; LayerWorkspace w; CraftState a,b;
  std::vector<CraftContour> contours{{"1",ContourKind::Cutoff,100.},{"2",ContourKind::Hole,40.}};
  void SetUp() override {
    p.parts={{"A",1,0,{{"1",ContourKind::Cutoff,layerId(1)},{"2",ContourKind::Hole,layerId(1)}}},
             {"B",1,0,{{"1",ContourKind::Cutoff,layerId(1)}}}};
    LayerResult mixed; mixed.id="mixed";mixed.partIds={"A","B"}; mixed.locked=true;
    LayerResult unrelated;unrelated.id="b-only";unrelated.partIds={"B"};
    p.results={mixed,unrelated};w.partId="A";w.selected={{"A",1,"1"}};
  }
};
TEST_F(CraftFixture, AllCommitsOnlyCurrentPartAndDeduplicatesLockedResultStale) {
  auto d=editCraft(p,w,a,CraftOperation::Compensation);
  std::get<CompensationIntent>(d.request.settings).distance=.1;
  const auto before=p;const auto impact=applyCraft(p,w,a,d,contours);
  EXPECT_EQ(impact.changed,2u);EXPECT_EQ(impact.parts,1u);EXPECT_EQ(impact.results,1u);EXPECT_EQ(impact.locked,1u);
  EXPECT_EQ(p.contentRevision,before.contentRevision+1);EXPECT_EQ(p.parts[0].craftRevision,1u);
  EXPECT_EQ(p.parts[1].craftRevision,0u);EXPECT_TRUE(b.contours.empty());
  EXPECT_EQ(a.contours.at("1").compensation->side,CompensationSide::Outward);
  EXPECT_EQ(a.contours.at("2").compensation->side,CompensationSide::Inward);
  EXPECT_TRUE(p.results[0].stale.contains("CraftChanged"));EXPECT_TRUE(p.results[1].stale.empty());
}
TEST_F(CraftFixture, PreviewAndIdenticalApplyDoNotMutate) {
  auto d=editCraft(p,w,a,CraftOperation::Start);const auto before=p;const auto state=a;
  EXPECT_EQ(previewCraft(p,w,a,d,contours).changed,1u);EXPECT_EQ(p,before);EXPECT_EQ(a,state);
  applyCraft(p,w,a,d,contours);const auto committed=p;const auto stored=a;
  d=editCraft(p,w,a,CraftOperation::Start);EXPECT_EQ(applyCraft(p,w,a,d,contours).changed,0u);
  EXPECT_EQ(p,committed);EXPECT_EQ(a,stored);
}
TEST_F(CraftFixture, InvalidSelectedEmptyAndNoMatchRemainAtomic) {
  auto d=editCraft(p,w,a,CraftOperation::Lead);
  std::get<LeadIntent>(d.request.settings).in.length=-1;
  const auto before=p;const auto state=a;
  EXPECT_THROW(applyCraft(p,w,a,d,contours),LayerError);
  d=editCraft(p,w,a,CraftOperation::Start);d.request.cutoff=false;d.request.hole=false;
  EXPECT_THROW(applyCraft(p,w,a,d,contours),LayerError);
  w.selected.clear();d=editCraft(p,w,a,CraftOperation::Start);
  EXPECT_THROW(applyCraft(p,w,a,d,contours),LayerError);EXPECT_EQ(p,before);EXPECT_EQ(a,state);
}

TEST_F(CraftFixture, Wave2AIntentSchemaValidatesAndClearIsSelective) {
  StartIntent start;
  start.manualPositionRatio = .25;
  start.closureMode = ClosureMode::Gap;
  start.closureLengthMm = 5;
  CompensationIntent compensation;
  compensation.corner = CompensationCorner::Round;
  compensation.allowExtended = true;
  compensation.extendedMode = ExtendedCompensationMode::MinCutting;
  compensation.distance = 0;
  LeadIntent lead;
  lead.outerInnerFlip = true;
  lead.outsidePlateInMm = 3;
  lead.outsidePlateOutMm = 4;
  MicrojointIntent joints;
  joints.batchEnabled = false;
  joints.manualJoints = {{.5, 2, true}};
  ContourCraftIntent intent;
  intent.start = start;
  intent.lead = lead;
  intent.compensation = compensation;
  intent.microjoint = joints;
  intent.reverse = ReverseIntent{true, WindingTarget::Clockwise};
  intent.move = MoveIntent{3, 5};
  EXPECT_TRUE(applyCraftClear(intent, CraftClearKind::Compensation));
  EXPECT_FALSE(intent.compensation.has_value());
  EXPECT_TRUE(intent.start && intent.lead && intent.microjoint && intent.reverse && intent.move);
  EXPECT_TRUE(applyCraftClear(intent, CraftClearKind::All));
  EXPECT_TRUE(intent == ContourCraftIntent{});
  EXPECT_FALSE(applyCraftClear(intent, CraftClearKind::All));
}

TEST_F(CraftFixture, Wave2AMoveAccumulatesAndManualHelpersAreAtomic) {
  ContourCraftIntent intent;
  EXPECT_TRUE(applyCraftMove(intent, MoveIntent{3, 0}));
  EXPECT_TRUE(applyCraftMove(intent, MoveIntent{-1, 6}));
  ASSERT_TRUE(intent.move);
  EXPECT_DOUBLE_EQ(intent.move->dxMm, 2);
  EXPECT_DOUBLE_EQ(intent.move->dyMm, 6);
  EXPECT_TRUE(applyManualStart(intent, .2, ClosureMode::Overcut, 5));
  ASSERT_TRUE(intent.start);
  EXPECT_DOUBLE_EQ(*intent.start->manualPositionRatio, .2);
  EXPECT_TRUE(applyManualMicrojoint(intent, ManualMicrojoint{.4, 3, false}));
  ASSERT_TRUE(intent.microjoint);
  EXPECT_FALSE(intent.microjoint->batchEnabled);
  EXPECT_EQ(intent.microjoint->manualJoints.size(), 1u);
  EXPECT_TRUE(applyOuterInnerFlip(intent));
  EXPECT_TRUE(intent.lead && intent.lead->outerInnerFlip);
  EXPECT_TRUE(applyCraftReverse(intent, ReverseIntent{true, WindingTarget::CounterClockwise}));
  EXPECT_TRUE(intent.reverse && intent.reverse->explicitWinding == WindingTarget::CounterClockwise);
}

TEST(CraftIntentWave2A, ClearAndToggleObeyNoOpLaw) {
  ContourCraftIntent intent;
  intent.lead = LeadIntent{};
  intent.lead->in.type = LeadType::None;
  intent.lead->out.length = 5;
  intent.lead->outsidePlateOutMm = 2;
  const auto before = intent;
  EXPECT_FALSE(applyCraftClear(intent, CraftClearKind::LeadIn));
  EXPECT_EQ(intent, before);
  EXPECT_TRUE(applyCraftClear(intent, CraftClearKind::LeadOut));
  EXPECT_FALSE(intent.lead);

  EXPECT_TRUE(applyCraftReverse(intent, ReverseIntent{true, std::nullopt}));
  ASSERT_TRUE(intent.reverse);
  EXPECT_TRUE(intent.reverse->reversed);
  EXPECT_TRUE(applyCraftReverse(intent, ReverseIntent{true, std::nullopt}));
  EXPECT_FALSE(intent.reverse);
}

TEST(CraftIntentWave2A, ClearDefaultLeadPreservesOppositeEndAndIsIdempotent) {
  for (const auto kind : {CraftClearKind::LeadIn, CraftClearKind::LeadOut}) {
    ContourCraftIntent intent;
    intent.lead = LeadIntent{};
    EXPECT_TRUE(applyCraftClear(intent, kind));
    ASSERT_TRUE(intent.lead);
    const auto &cleared = kind == CraftClearKind::LeadIn ? intent.lead->in : intent.lead->out;
    const auto &retained = kind == CraftClearKind::LeadIn ? intent.lead->out : intent.lead->in;
    EXPECT_EQ(cleared.type, LeadType::None);
    EXPECT_EQ(retained, LeadEndIntent{});
    const auto once = intent;
    EXPECT_FALSE(applyCraftClear(intent, kind));
    EXPECT_EQ(intent, once);
    EXPECT_TRUE(applyCraftClear(intent, kind == CraftClearKind::LeadIn
        ? CraftClearKind::LeadOut : CraftClearKind::LeadIn));
    EXPECT_FALSE(intent.lead);
    EXPECT_FALSE(applyCraftClear(intent, kind));
  }
}
TEST_F(CraftFixture, ContextFenceRejectsSelectionEpochRevisionResultAndBusy) {
  const auto d=editCraft(p,w,a,CraftOperation::Start);const auto original=p;const auto workspace=w;
  w.selected={{"A",1,"2"}};EXPECT_THROW(applyCraft(p,w,a,d,contours),LayerError);w=workspace;
  ++p.parts[0].epoch;EXPECT_THROW(applyCraft(p,w,a,d,contours),LayerError);p=original;
  ++p.contentRevision;EXPECT_THROW(applyCraft(p,w,a,d,contours),LayerError);p=original;
  ++p.generation;EXPECT_THROW(applyCraft(p,w,a,d,contours),LayerError);p=original;
  w.resultContext=true;EXPECT_THROW(applyCraft(p,w,a,d,contours),LayerError);w=workspace;
  w.busy=true;EXPECT_THROW(applyCraft(p,w,a,d,contours),LayerError);w=workspace;
  w.partId="B";EXPECT_THROW(applyCraft(p,w,a,d,contours),LayerError);
  EXPECT_TRUE(a.contours.empty());EXPECT_EQ(p,original);
}
TEST_F(CraftFixture, LeadIgnoresInactiveNumbersAndNormalizesNoOp) {
  auto d=editCraft(p,w,a,CraftOperation::Lead);auto &s=std::get<LeadIntent>(d.request.settings);
  s.in.type=LeadType::None;s.in.angle=std::numeric_limits<double>::quiet_NaN();s.in.length=-10;
  s.out.radius=-100;s.sectionAngle=-3;s.holeSide=-1;
  EXPECT_EQ(applyCraft(p,w,a,d,contours).changed,2u);
  d=editCraft(p,w,a,CraftOperation::Lead);auto &again=std::get<LeadIntent>(d.request.settings);
  again.in.radius=std::numeric_limits<double>::infinity();
  EXPECT_EQ(applyCraft(p,w,a,d,contours).changed,0u);
}
TEST_F(CraftFixture, PathFilterUsesContourLengthAndRejectsUnavailableAtomically) {
  auto d=editCraft(p,w,a,CraftOperation::Microjoint);d.request.all=true;
  auto &s=std::get<MicrojointIntent>(d.request.settings);s.range=PathRange::Between;s.minimum=40;s.maximum=40;
  EXPECT_EQ(applyCraft(p,w,a,d,contours).changed,1u);EXPECT_FALSE(a.contours.contains("1"));
  EXPECT_TRUE(a.contours.contains("2"));const auto before=p;const auto stored=a;
  d=editCraft(p,w,a,CraftOperation::Microjoint);d.request.all=true;
  contours[0].pathLengthMm.reset();EXPECT_THROW(applyCraft(p,w,a,d,contours),LayerError);
  EXPECT_EQ(p,before);EXPECT_EQ(a,stored);
}
TEST_F(CraftFixture, UnknownSelectionMarkAndInvalidCountNeverCreateRecords) {
  w.selected={{"A",1,"999"}};auto d=editCraft(p,w,a,CraftOperation::Start);
  EXPECT_THROW(applyCraft(p,w,a,d,contours),LayerError);
  w.selected={{"A",1,"1"}};d=editCraft(p,w,a,CraftOperation::Microjoint);
  std::get<MicrojointIntent>(d.request.settings).count=1.5;
  EXPECT_THROW(applyCraft(p,w,a,d,contours),LayerError);EXPECT_TRUE(a.contours.empty());
}
TEST_F(CraftFixture, StoredStateRejectsDanglingIdentityAndEpoch) {
  EXPECT_NO_THROW(validateCraftState(a,p.parts[0]));
  a.epoch=2;EXPECT_THROW(validateCraftState(a,p.parts[0]),LayerError);
  a.epoch=1;a.contours["missing"].start=StartIntent{};
  EXPECT_THROW(validateCraftState(a,p.parts[0]),LayerError);
}
}
