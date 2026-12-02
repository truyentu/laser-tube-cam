#include <gtest/gtest.h>
#include <core/document_state.h>
#include "r5_authoring_fixture.h"
#include <limits>
#include <type_traits>

using namespace ltc;

TEST(R5Authoring, InvalidContentNeverReplacesLiveProject) {
  DocumentState state(test::authoringProject());
  const auto before = state.project();
  const auto token = state.token();
  auto invalid = before;
  invalid.parts[0].contours[0].layerId = "missing";
  EXPECT_THROW(state.commitContent(invalid, token), CamProjectError);
  EXPECT_EQ(state.project(), before);
  EXPECT_EQ(state.token(), token);
  EXPECT_FALSE(state.isDirty());
}

TEST(R5Authoring, ContentCommitRejectsStaleTokenAndRecognizesNoOp) {
  DocumentState state(test::authoringProject());
  static_assert(std::is_const_v<std::remove_reference_t<decltype(state.project())>>);
  const auto initial = state.token();
  EXPECT_TRUE(state.commitContent(state.project(), initial));
  EXPECT_EQ(state.token(), initial);
  auto edited = state.project();
  edited.notes = "operator note";
  EXPECT_TRUE(state.commitContent(edited, initial));
  EXPECT_EQ(state.contentRevision(), initial.contentRevision + 1);
  EXPECT_TRUE(state.isDirty());
  EXPECT_FALSE(state.commitContent(test::authoringProject(), initial));
  EXPECT_EQ(state.project(), edited);
  EXPECT_FALSE(state.commitSave(initial));
  EXPECT_TRUE(state.commitSave(state.token()));
}

TEST(R5Authoring, ExhaustedCountersLeaveContentAndDirtyStateUntouched) {
  constexpr auto max = (std::numeric_limits<std::uint64_t>::max)();
  DocumentState state(test::authoringProject(), {max, max, max});
  const auto before = state.project();
  const auto token = state.token();
  auto edited = before;
  edited.notes = "overflow";
  EXPECT_THROW(state.commitContent(edited, token), DocumentStateError);
  EXPECT_THROW(state.markContentChanged(), DocumentStateError);
  EXPECT_THROW(state.newProject(), DocumentStateError);
  EXPECT_THROW(state.openProject(CamProject{}), DocumentStateError);
  EXPECT_EQ(state.project(), before);
  EXPECT_EQ(state.token(), token);
  EXPECT_FALSE(state.isDirty());
}

TEST(R5Authoring, ProfileRecipeAndSourceReferencesAreValidated) {
  auto source = test::authoringProject();
  ASSERT_NO_THROW(validateCamProject(source));
  for (auto member : {&CamProfile::lengthMm, &CamProfile::wallMm, &CamProfile::diameterMm}) {
    auto invalid = source;
    invalid.parts[0].profile.*member = 0;
    EXPECT_THROW(validateCamProject(invalid), CamProjectError);
  }
  auto invalid = source;
  invalid.parts[0].profile.wallMm = 30;
  EXPECT_THROW(validateCamProject(invalid), CamProjectError);
  invalid = source;
  invalid.parts[0].source.kind = CamSourceKind::Step;
  EXPECT_THROW(validateCamProject(invalid), CamProjectError);
  invalid = source;
  invalid.layers.pop_back();
  EXPECT_THROW(validateCamProject(invalid), CamProjectError);
}

TEST(R5Authoring, CraftAndPlacementOrderUseQualifiedTopologyIdentity) {
  const auto source = test::authoringProject();
  auto invalid = source;
  invalid.parts[0].craft.epoch = 2;
  EXPECT_THROW(validateCamProject(invalid), CamProjectError);
  invalid = source;
  invalid.results[0].order[0].contour.epoch = 2;
  EXPECT_THROW(validateCamProject(invalid), CamProjectError);
  invalid = source;
  invalid.results[0].order[0].placementId = "missing";
  EXPECT_THROW(validateCamProject(invalid), CamProjectError);
  invalid = source;
  invalid.results[0].order.pop_back();
  EXPECT_THROW(validateCamProject(invalid), CamProjectError);
  invalid = source;
  invalid.results[0].placementItems[0].offsetMm = -1;
  EXPECT_THROW(validateCamProject(invalid), CamProjectError);
  invalid = source;
  invalid.results[0].stock->repeats = 0;
  EXPECT_THROW(validateCamProject(invalid), CamProjectError);
}

TEST(R5Authoring, StaleStampRetainsOldTopologyWithoutRebindingToCurrentContour) {
  auto project = test::authoringProject();
  auto &part = project.parts[0];
  part.topologyEpoch = 2;
  part.craft.epoch = 2;
  for (auto &contour : part.contours) contour.ref.epoch = 2;
  EXPECT_THROW(validateCamProject(project), CamProjectError);
  project.results[0].staleReasons = {"GeometryChanged"};
  EXPECT_NO_THROW(validateCamProject(project));
  EXPECT_EQ(project.results[0].order[0].contour.epoch, 1u);
}

TEST(R5Authoring, StableAllocatorSkipsExistingIdsAndDoesNotWrap) {
  auto project = test::authoringProject();
  project.parts[0].id = "part-1";
  EXPECT_EQ(allocateCamId(project, "part"), "part-2");
  EXPECT_EQ(allocateCamId(project, "part"), "part-3");
  project.nextStableId = (std::numeric_limits<std::uint64_t>::max)();
  const auto before = project.nextStableId;
  EXPECT_THROW(allocateCamId(project, "part"), CamProjectError);
  EXPECT_EQ(project.nextStableId, before);
}

TEST(R5Authoring, StaleGeometryKeepsCapturedStockSection) {
  auto project = test::authoringProject();
  project.parts[0].profile.diameterMm = 80;
  project.parts[0].sectionKey = "circle-80-2";
  ++project.parts[0].geometryRevision;
  project.results[0].staleReasons = {"GeometryChanged"};
  EXPECT_NO_THROW(validateCamProject(project));
  EXPECT_EQ(project.results[0].sectionKey, "circle-60-2");
}

TEST(R5Authoring, NonFiniteInactiveCraftValuesCannotEnterDocument) {
  auto project = test::authoringProject();
  auto &lead = *project.parts[0].craft.contours["hole-1"].lead;
  lead.in.type = LeadType::None;
  lead.in.radius = std::numeric_limits<double>::quiet_NaN();
  EXPECT_THROW(validateCamProject(project), CamProjectError);
}

TEST(R5Authoring, PlacementSpanAndGapMustMatchResultStockAccounting) {
  auto project = test::authoringProject();
  project.results[0].stock->usedSpanMm = 301;
  EXPECT_THROW(validateCamProject(project), CamProjectError);
  project = test::authoringProject();
  project.results[0].placementItems[0].offsetMm = 10;
  EXPECT_THROW(validateCamProject(project), CamProjectError);
}
