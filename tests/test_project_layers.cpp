#include <core/project_layers.h>
#include <core/layer_preview.h>
#include <core/result_workflow.h>
#include <core/cam_surface.h>
#include <core/cam_part.h>
#include <gtest/gtest.h>
#include <limits>
#include <numbers>
#include <cmath>

using namespace ltc;
namespace {
LayerProject fixture() {
  LayerProject p;
  p.parts = {{"pA",
              1,
              0,
              {{"c1", ContourKind::Cutoff, layerId(1)},
               {"c2", ContourKind::Hole, layerId(2)},
               {"c3", ContourKind::Mark, layerId(8)}}},
             {"pB", 1, 0, {{"c1", ContourKind::Hole, layerId(2)}}}};
  p.results = {{"rA", {"pA"}, true, {"v1/c1", "v1/c2"}, 1, {}},
               {"rB", {"pA", "pB"}, false, {"v2/c1", "v3/c1"}, 2, {}}};
  return p;
}
LayerWorkspace workspace() {
  LayerWorkspace w;
  w.partId = "pA";
  w.selected = {{"pA", 1, "c1"}};
  return w;
}
} // namespace

TEST(ProjectLayers, AssignedLayerPreviewResolvesOnlyOneLayerAndNeverUsesLegacyDefaults) {
  auto p = fixture();
  auto result = resolveAssignedLayerPreview(p, p.parts[0], {"c1"});
  EXPECT_FALSE(result.available);
  EXPECT_EQ(result.layerId, layerId(1));
  EXPECT_NE(result.reason.find("Not set"), std::string::npos);
  auto d = editLayers(p, workspace());
  d.layers[0].feed = "1200"; d.layers[0].power = "800"; d.layers[0].pierce = "0";
  applyLayers(p, workspace(), d);
  result = resolveAssignedLayerPreview(p, p.parts[0], {"c1"});
  EXPECT_FALSE(result.available);
  EXPECT_NE(result.reason.find("capability not verified"), std::string::npos);
  result = resolveAssignedLayerPreview(p, p.parts[0], {"c1"}, {true, false});
  EXPECT_TRUE(result.available);
  EXPECT_DOUBLE_EQ(*result.feedMmMin, 1200.0);
  EXPECT_DOUBLE_EQ(*result.powerW, 800.0);
  EXPECT_DOUBLE_EQ(*result.pierceMs, 0.0);
  result = resolveAssignedLayerPreview(p, p.parts[0], {"c1", "c2"}, {true, true});
  EXPECT_FALSE(result.available);
  EXPECT_NE(result.reason.find("multiple assigned layers"), std::string::npos);
}

TEST(ProjectLayers, EngravePreviewRejectsPierceAndRequiresItsOwnCapability) {
  auto p = fixture();
  auto d = editLayers(p, workspace());
  d.layers[7].feed = "500"; d.layers[7].power = "100"; d.layers[7].pierce = "1";
  EXPECT_THROW(applyLayers(p, workspace(), d), LayerError);
  d = editLayers(p, workspace());
  d.layers[7].feed = "500"; d.layers[7].power = "100";
  applyLayers(p, workspace(), d);
  auto result = resolveAssignedLayerPreview(p, p.parts[0], {"c3"}, {true, false});
  EXPECT_FALSE(result.available);
  EXPECT_NE(result.reason.find("capability not verified"), std::string::npos);
  result = resolveAssignedLayerPreview(p, p.parts[0], {"c3"}, {false, true});
  EXPECT_TRUE(result.available);
  EXPECT_FALSE(result.pierceMs.has_value());
}

TEST(ProjectLayers, ResultWorkflowGuardsStaleLockedAndEmptyActionsWithoutMutation) {
  auto p = fixture();
  auto fresh = checkResultAction(p, "rB", ResultAction::Export);
  EXPECT_TRUE(fresh.allowed);
  EXPECT_TRUE(checkResultAction(p, "rB", ResultAction::Playback).allowed);
  EXPECT_FALSE(checkResultAction(p, "rA", ResultAction::Nest).allowed); // rA is locked
  p.results[1].stale.insert("LayerAssignmentChanged");
  const auto before = p;
  for (const auto action : {ResultAction::Nest, ResultAction::Sort,
                            ResultAction::Export, ResultAction::Playback}) {
    const auto state = checkResultAction(p, "rB", action);
    EXPECT_FALSE(state.allowed);
    EXPECT_NE(state.reason.find("stale"), std::string::npos);
  }
  EXPECT_EQ(p, before);
  EXPECT_FALSE(checkResultAction(p, "missing", ResultAction::Export).allowed);
  p.results[1].stale.clear(); p.results[1].placements=0; p.results[1].order.clear();
  EXPECT_FALSE(checkResultAction(p, "rB", ResultAction::Export).allowed);
  EXPECT_FALSE(checkResultAction(p, "rB", ResultAction::Playback).allowed);
}

TEST(ProjectLayers, ResultExportSummaryIsScopedAndReadOnly) {
  auto p = fixture();
  std::string error;
  auto current = buildResultExportSummary(p, ResultScope::Current, "rB", {}, &error);
  ASSERT_TRUE(current.has_value()) << error;
  EXPECT_EQ(current->resultIds, (std::vector<std::string>{"rB"}));
  EXPECT_EQ(current->placements, 2);
  EXPECT_EQ(current->order, (std::vector<std::string>{"v2/c1", "v3/c1"}));
  const auto before = p;
  auto all = buildResultExportSummary(p, ResultScope::All, {}, {}, &error);
  ASSERT_TRUE(all.has_value()) << error;
  EXPECT_EQ(all->resultIds, (std::vector<std::string>{"rA", "rB"}));
  EXPECT_EQ(p, before);

  p.results[1].stale.insert("DemandChanged");
  const auto staleBefore = p;
  EXPECT_FALSE(buildResultExportSummary(p, ResultScope::Current, "rB", {}, &error));
  EXPECT_NE(error.find("stale"), std::string::npos);
  EXPECT_EQ(p, staleBefore); // stale rejection must not mutate the project
}

TEST(ProjectLayers, ResultPlaybackPlanRequiresFreshNonEmptyResult) {
  auto p = fixture();
  std::string error;
  auto plan = buildResultPlaybackPlan(p, "rB", &error);
  ASSERT_TRUE(plan.has_value()) << error;
  EXPECT_EQ(plan->resultId, "rB");
  EXPECT_EQ(plan->contourIds, (std::vector<std::string>{"v2/c1", "v3/c1"}));
  p.results[1].stale.insert("LayerAssignmentChanged");
  EXPECT_FALSE(buildResultPlaybackPlan(p, "rB", &error));
  EXPECT_NE(error.find("stale"), std::string::npos);
}

TEST(ProjectLayers, EmptyResultCannotBeSortedOrCommittedAsNoOp) {
  auto p = fixture();
  p.results[1].placements = 0;
  p.results[1].order.clear();
  const auto before = p;
  EXPECT_FALSE(checkResultAction(p, "rB", ResultAction::Sort).allowed);
  std::string error;
  EXPECT_FALSE(applyManualSort(p, "rB", {}, &error));
  EXPECT_FALSE(error.empty());
  EXPECT_EQ(p, before);
}

TEST(ProjectLayers, InvalidResultStockBlocksReadOnlyActionsAtomically) {
  auto p=fixture();
  p.results[1].stock=ResultStock{"Cut stock",3,6000,2,10,202};
  EXPECT_TRUE(checkResultAction(p,"rB",ResultAction::Export).allowed);
  for(int field=0;field<6;++field) {
    auto broken=p;
    auto &stock=*broken.results[1].stock;
    if(field==0)stock.repeats=0;
    if(field==1)stock.lengthMm=0;
    if(field==2)stock.gapMm=-1;
    if(field==3)stock.reservedTailMm=6000;
    if(field==4)stock.usedSpanMm=5991;
    if(field==5)stock.usedSpanMm=std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(checkResultAction(broken,"rB",ResultAction::Export).allowed)<<field;
    const auto before=broken.results[1].order;
    std::string error;
    EXPECT_FALSE(buildResultExportSummary(broken,ResultScope::All,{}, {},&error))<<field;
    EXPECT_EQ(broken.results[1].order,before);
  }
}

TEST(ProjectLayers, ManualSortIsAtomicPermutationOnlyAndPreservesLockedOrStaleResults) {
  auto p = fixture();
  const auto original = p;
  std::string error;
  EXPECT_TRUE(applyManualSort(p, "rB", {"v3/c1", "v2/c1"}, &error)) << error;
  EXPECT_EQ(p.results[1].order, (std::vector<std::string>{"v3/c1", "v2/c1"}));
  EXPECT_EQ(p.contentRevision, 1u);
  auto before = p;
  EXPECT_FALSE(applyManualSort(p, "rB", {"v3/c1"}, &error));
  EXPECT_FALSE(error.empty()); EXPECT_EQ(p, before);
  EXPECT_FALSE(applyManualSort(p, "rB", {"v3/c1", "v2/c1", "extra"}, &error));
  EXPECT_EQ(p, before);
  p.results[1].stale.insert("LayerAssignmentChanged"); before = p;
  EXPECT_FALSE(applyManualSort(p, "rB", {"v2/c1", "v3/c1"}, &error));
  EXPECT_EQ(p, before);
  EXPECT_FALSE(applyManualSort(p, "rA", {"v1/c2", "v1/c1"}, &error));
  EXPECT_EQ(p.results[0], original.results[0]);
}

TEST(ProjectLayers, StableEightAndProtectedIntents) {
  auto p = fixture();
  auto w = workspace();
  ASSERT_EQ(p.layers.size(), 8u);
  EXPECT_EQ(p.layers.front().id, "layer-01");
  EXPECT_EQ(p.layers.back().intent, LayerIntent::Engrave);
  auto d = editLayers(p, w);
  d.layers[0].intent = LayerIntent::Engrave;
  EXPECT_THROW(applyLayers(p, w, d), LayerError);
  EXPECT_EQ(p.contentRevision, 0u);
  d = editLayers(p, w);
  d.layers[7].intent = LayerIntent::Cut;
  EXPECT_THROW(applyLayers(p, w, d), LayerError);
}
TEST(ProjectLayers, InvalidLaterRowRejectsWholeCatalogue) {
  auto p = fixture();
  auto w = workspace();
  auto before = p;
  auto d = editLayers(p, w);
  d.layers[0].name = "renamed";
  d.layers[6].feed = "1,200";
  EXPECT_THROW(applyLayers(p, w, d), LayerError);
  EXPECT_EQ(p, before);
  d = editLayers(p, w);
  d.layers[2].id = layerId(1);
  EXPECT_THROW(applyLayers(p, w, d), LayerError);
  EXPECT_EQ(p, before);
}
TEST(ProjectLayers, MetadataOnlyAndNoOpKeepCraftAndResults) {
  auto p = fixture();
  auto w = workspace();
  auto results = p.results;
  auto d = editLayers(p, w);
  d.layers[1].name = "  Fine cut  ";
  d.layers[1].color = "#aabbcc";
  auto impact = applyLayers(p, w, d);
  EXPECT_EQ(impact.changed, 1u);
  EXPECT_EQ(impact.parts, 0u);
  EXPECT_EQ(p.contentRevision, 1u);
  EXPECT_EQ(p.parts[0].craftRevision, 0u);
  EXPECT_EQ(p.layers[1].name, "Fine cut");
  EXPECT_EQ(p.layers[1].color, "#AABBCC");
  EXPECT_EQ(p.results, results);
  auto noOp = applyLayers(p, w, editLayers(p, w));
  EXPECT_EQ(noOp.changed, 0u);
  EXPECT_EQ(p.contentRevision, 1u);
}
TEST(ProjectLayers, NameLengthUsesTrimmedUnicodeCodepoints) {
  auto p = fixture();
  const auto w = workspace();
  std::string forty;
  for (int i = 0; i < 40; ++i) forty += "\xF0\x9F\x94\xA7";
  auto d = editLayers(p, w);
  d.layers[2].name = "   " + forty + "   ";
  ASSERT_NO_THROW(applyLayers(p, w, d));
  EXPECT_EQ(p.layers[2].name, forty);
  EXPECT_EQ(p.contentRevision, 1u);
  EXPECT_EQ(p.parts, fixture().parts);
  EXPECT_EQ(p.results, fixture().results);
  const auto before = p;
  for (const auto& bad : {forty + "x", std::string("   "),
                         std::string("\tvalid"), std::string("valid\n")}) {
    d = editLayers(p, w);
    d.layers[2].name = bad;
    EXPECT_THROW(applyLayers(p, w, d), LayerError);
    EXPECT_EQ(p, before);
  }
}
TEST(ProjectLayers, MalformedUtf8NamesRejectWholeTransaction) {
  auto p = fixture();
  const auto w = workspace();
  const auto before = p;
  // Overlong three/four-byte forms, invalid leader, surrogate, out of range,
  // lone continuation, truncated sequence and a Unicode C1 control.
  for (const auto& bad : {"\xE0\x80\xA1", "\xF0\x80\x80\xA1",
                          "\xF8\x80\x80\xA1", "\xED\xA0\x80",
                          "\xF4\x90\x80\x80", "\x80", "\xE2\x82",
                          "\xC2\x85"}) {
    auto d = editLayers(p, w);
    d.layers[0].name = "Must not commit";
    d.layers[6].name = bad;
    EXPECT_THROW(applyLayers(p, w, d), LayerError) << bad;
    EXPECT_EQ(p, before);
  }
}
TEST(ProjectLayers, ProcessEditsDeduplicatePartRevisionsAndRetainSnapshots) {
  auto p = fixture();
  auto w = workspace();
  auto old = p;
  auto d = editLayers(p, w);
  d.layers[0].feed = "1200";
  d.layers[1].power = "500";
  auto impact = applyLayers(p, w, d);
  EXPECT_EQ(impact.parts, 2u);
  EXPECT_EQ(impact.results, 2u);
  EXPECT_EQ(impact.locked, 1u);
  EXPECT_EQ(p.parts[0].craftRevision, 1u);
  EXPECT_EQ(p.parts[1].craftRevision, 1u);
  EXPECT_EQ(p.contentRevision, 1u);
  for (size_t i = 0; i < p.results.size(); ++i) {
    EXPECT_EQ(p.results[i].order, old.results[i].order);
    EXPECT_EQ(p.results[i].locked, old.results[i].locked);
    EXPECT_EQ(p.results[i].placements, old.results[i].placements);
    EXPECT_TRUE(p.results[i].stale.contains("LayerSuggestionsChanged"));
  }
}
TEST(ProjectLayers, UnusedLayerAndOptionalNumbers) {
  auto p = fixture();
  auto w = workspace();
  auto d = editLayers(p, w);
  d.layers[6].feed = "1.2e3";
  d.layers[6].power = "500";
  d.layers[6].pierce = "0";
  EXPECT_EQ(applyLayers(p, w, d).parts, 0u);
  EXPECT_DOUBLE_EQ(*p.layers[6].suggested.pierceMs, 0.0);
  EXPECT_FALSE(p.layers[0].suggested.pierceMs.has_value());
  EXPECT_FALSE(previewReady(p.layers[6]));
  for (const auto &bad : {"NaN", "Inf", "1e", "0", "-1", "12abc", "1,2"}) {
    d = editLayers(p, w);
    d.layers[3].feed = bad;
    EXPECT_THROW(applyLayers(p, w, d), LayerError) << bad;
  }
  d = editLayers(p, w);
  d.layers[7].pierce = "0";
  EXPECT_THROW(applyLayers(p, w, d), LayerError);
  d = editLayers(p, w);
  d.layers[2].feed = "100";
  setLayerIntent(d, 2, LayerIntent::Engrave);
  EXPECT_TRUE(d.layers[2].feed.empty());
  EXPECT_TRUE(d.layers[2].pierce.empty());
}
TEST(ProjectLayers, ContextAndBusyRejectWithoutMutation) {
  auto p = fixture();
  auto w = workspace();
  auto d = editLayers(p, w);
  d.layers[1].name = "x";
  w.selected.clear();
  EXPECT_THROW(applyLayers(p, w, d), LayerError);
  w = workspace();
  w.busy = true;
  EXPECT_THROW(applyLayers(p, w, d), LayerError);
  EXPECT_EQ(p.contentRevision, 0u);
}
TEST(ProjectLayers, CombinedMetadataIntentSuggestionsDeduplicateReasons) {
  auto p = fixture();
  p.results.push_back({"rC",{"unused"},false,{"snapshot"},3,{}});
  auto w = workspace();
  const auto old = p;
  auto d = editLayers(p,w);
  d.layers[0].name = "Metadata and suggestions";
  d.layers[0].color = "#abcdef";
  d.layers[0].feed = "1200";
  setLayerIntent(d,1,LayerIntent::Engrave);
  d.layers[1].power = "500";
  const auto preview = previewLayers(p,w,d);
  EXPECT_EQ(p,old);
  EXPECT_EQ(preview.affectedParts,(std::set<std::string>{"pA","pB"}));
  EXPECT_EQ(preview.parts,2u);
  EXPECT_EQ(preview.results,2u);
  EXPECT_EQ(preview.locked,1u);
  applyLayers(p,w,d);
  EXPECT_EQ(p.contentRevision,1u);
  for (size_t i=0;i<2;++i) {
    EXPECT_EQ(p.parts[i].craftRevision,1u);
    EXPECT_EQ(p.parts[i].contours,old.parts[i].contours);
    EXPECT_EQ(p.results[i].stale,(std::set<std::string>{"LayerIntentChanged","LayerSuggestionsChanged"}));
    EXPECT_EQ(p.results[i].locked,old.results[i].locked);
    EXPECT_EQ(p.results[i].order,old.results[i].order);
    EXPECT_EQ(p.results[i].placements,old.results[i].placements);
  }
  EXPECT_EQ(p.results[2],old.results[2]);
  auto after = p;
  EXPECT_EQ(applyLayers(p,w,editLayers(p,w)).changed,0u);
  EXPECT_EQ(p,after);
}
TEST(ProjectLayers, EveryNumericFieldRejectsMalformedInputAtomically) {
  auto p = fixture();
  const auto w = workspace();
  const auto before = p;
  for (int field=0;field<3;++field) {
    for (const auto& bad : {"NaN","Infinity","1,200","12mm","1e","-1","1e9999"}) {
      auto d = editLayers(p,w);
      d.layers[0].name = "Must not commit";
      auto& value = field==0?d.layers[3].feed:field==1?d.layers[3].power:d.layers[3].pierce;
      value = bad;
      EXPECT_THROW(applyLayers(p,w,d),LayerError) << field << ": " << bad;
      EXPECT_EQ(p,before);
    }
    auto d=editLayers(p,w);
    auto& value = field==0?d.layers[3].feed:field==1?d.layers[3].power:d.layers[3].pierce;
    value="0";
    if(field<2) {
      EXPECT_THROW(applyLayers(p,w,d),LayerError);
      EXPECT_EQ(p,before);
    } else {
      EXPECT_NO_THROW(applyLayers(p,w,d));
      ASSERT_TRUE(p.layers[3].suggested.pierceMs);
      EXPECT_DOUBLE_EQ(*p.layers[3].suggested.pierceMs,0.0);
      EXPECT_FALSE(p.layers[3].suggested.feedMmMin);
      EXPECT_EQ(p.parts,before.parts);
      EXPECT_EQ(p.results,before.results);
    }
  }
}
TEST(LayerAssign, CapturedGenerationRevisionAndContextRejectAtomically) {
  for(int mutation=0;mutation<5;++mutation) {
    auto p=fixture();auto w=workspace();auto d=assignLayers(p,w);
    d.target=layerId(2);
    if(mutation==0)++p.generation;
    if(mutation==1)++p.contentRevision;
    if(mutation==2)w.partId="pB";
    if(mutation==3)w.selected.clear();
    if(mutation==4)w.busy=true;
    const auto before=p;
    EXPECT_THROW(applyAssign(p,w,d),LayerError);
    EXPECT_EQ(p,before);
  }
}
TEST(ProjectLayers, InvalidColorIntentAndRawControlsNeverPartiallyCommit) {
  auto p=fixture();const auto w=workspace();const auto before=p;
  for(const auto& color:{"#fff","#11223344","112233","#GG0000"," #AABBCC"}) {
    auto d=editLayers(p,w);d.layers[0].name="Pending";d.layers[6].color=color;
    EXPECT_THROW(applyLayers(p,w,d),LayerError);EXPECT_EQ(p,before);
  }
  auto d=editLayers(p,w);d.layers[3].intent=static_cast<LayerIntent>(99);
  EXPECT_THROW(applyLayers(p,w,d),LayerError);EXPECT_EQ(p,before);
  d=editLayers(p,w);d.layers[3].name=std::string("ok\0bad",6);
  EXPECT_THROW(applyLayers(p,w,d),LayerError);EXPECT_EQ(p,before);
  // Duplicate visible labels and colors are allowed; stable IDs distinguish them.
  d=editLayers(p,w);d.layers[3].name=p.layers[0].name;d.layers[3].color=p.layers[0].color;
  EXPECT_NO_THROW(applyLayers(p,w,d));
  EXPECT_NE(p.layers[3].id,p.layers[0].id);
  EXPECT_EQ(p.parts,before.parts);EXPECT_EQ(p.results,before.results);
}
TEST(LayerAssign, EmptyFilterAndMissingPartCannotMutateProject) {
  auto p=fixture();auto w=workspace();const auto before=p;
  auto d=assignLayers(p,w);d.filter=ContourKind::Hole;d.target=layerId(3);
  EXPECT_EQ(previewAssign(p,w,d).matched,0u);
  EXPECT_EQ(applyAssign(p,w,d).changed,0u);EXPECT_EQ(p,before);
  d.filter=static_cast<ContourKind>(99);
  EXPECT_THROW(applyAssign(p,w,d),LayerError);EXPECT_EQ(p,before);
  w.partId="missing";
  EXPECT_THROW(assignLayers(p,w),LayerError);EXPECT_EQ(p,before);
}
TEST(LayerAssign, MixedCountsFilterNoOpAndScopedIdentity) {
  auto p = fixture();
  auto w = workspace();
  auto d = assignLayers(p, w);
  d.all = true;
  d.target = layerId(2);
  auto preview = previewAssign(p, w, d);
  EXPECT_EQ(preview.matched, 3u);
  EXPECT_EQ(preview.changed, 2u);
  EXPECT_EQ(preview.before, "Mixed");
  auto before = p.results;
  auto impact = applyAssign(p, w, d);
  EXPECT_EQ(impact.changed, 2u);
  EXPECT_EQ(p.parts[0].craftRevision, 1u);
  EXPECT_EQ(p.parts[1].craftRevision, 0u);
  EXPECT_EQ(p.parts[1].contours[0].layerId, layerId(2));
  EXPECT_EQ(p.results[0].order, before[0].order);
  EXPECT_TRUE(p.results[0].locked);
  d = assignLayers(p, w);
  d.all = true;
  d.target = layerId(2);
  EXPECT_EQ(applyAssign(p, w, d).changed, 0u);
  EXPECT_EQ(p.contentRevision, 1u);
  d = assignLayers(p, w);
  d.all = true;
  d.filter = ContourKind::Hole;
  d.target = layerId(3);
  EXPECT_EQ(previewAssign(p, w, d).matched, 1u);
  applyAssign(p, w, d);
  EXPECT_EQ(p.parts[0].contours[0].layerId, layerId(2));
  EXPECT_EQ(p.parts[0].contours[1].layerId, layerId(3));
}
TEST(LayerAssign, ForeignStaleUnknownAndResultContextsAreAtomic) {
  auto p = fixture();
  auto w = workspace();
  auto old = p;
  auto d = assignLayers(p, w);
  d.target = layerId(2);
  d.refs.push_back({"pB", 1, "c1"});
  EXPECT_THROW(applyAssign(p, w, d), LayerError);
  EXPECT_EQ(p, old);
  d = assignLayers(p, w);
  d.refs[0].epoch = 2;
  EXPECT_THROW(applyAssign(p, w, d), LayerError);
  d = assignLayers(p, w);
  d.target = "layer-99";
  EXPECT_THROW(applyAssign(p, w, d), LayerError);
  d = assignLayers(p, w);
  p.parts[0].epoch++;
  EXPECT_THROW(applyAssign(p, w, d), LayerError);
  w.resultContext = true;
  EXPECT_THROW(assignLayers(p, w), LayerError);
}
TEST(LayerAssign, EmptySelectionDuplicateRefsAndViewAreHarmless) {
  auto p = fixture();
  auto w = workspace();
  w.selected.clear();
  auto d = assignLayers(p, w);
  EXPECT_EQ(previewAssign(p, w, d).matched, 0u);
  EXPECT_EQ(applyAssign(p, w, d).changed, 0u);
  w = workspace();
  d = assignLayers(p, w);
  d.refs.push_back(d.refs[0]);
  d.target = layerId(2);
  EXPECT_EQ(applyAssign(p, w, d).changed, 1u);
  EXPECT_EQ(p.parts[0].craftRevision, 1u);
  auto old = p;
  w.activeLayerId = layerId(8);
  EXPECT_EQ(p, old);
  EXPECT_NE((ContourRef{"pA", 1, "c1"}), (ContourRef{"pB", 1, "c1"}));
}

TEST(ResultWorkflow, PerSectionStockUsesEachRequestedSectionLength) {
  LayerProject p;
  p.parts = {
      {"pA", 1, 0, {{"c1", ContourKind::Cutoff, layerId(1)}}},
      {"pB", 1, 0, {{"c1", ContourKind::Cutoff, layerId(1)}}}};
  NestRequest request;
  request.stockLengthMm = 6000;
  request.gapMm = 2;
  request.reservedTailMm = 0;
  request.parts = {
      {"pA", "A", 100, 70, true, 6000},
      {"pB", "B", 100, 70, true, 3000}};

  std::string error;
  ASSERT_TRUE(buildAutoNest(p, request, &error)) << error;
  ASSERT_EQ(p.results.size(), 4u); // full patterns and partial stock stay separate
  int totalA=0,totalB=0,stocksA=0,stocksB=0;
  for(const auto &result:p.results) {
    const bool a=result.partIds.front()=="pA";
    EXPECT_DOUBLE_EQ(result.stock->lengthMm,a?6000:3000);
    (a?totalA:totalB)+=result.placements*result.stock->repeats;
    (a?stocksA:stocksB)+=result.stock->repeats;
  }
  EXPECT_EQ(totalA,70);EXPECT_EQ(totalB,70);
  EXPECT_EQ(stocksA,2);EXPECT_EQ(stocksB,3);
}

TEST(ResultWorkflow, ManualPlacementMoveRemoveRotatePreservesStableIdentity) {
  LayerProject p;
  p.parts = {{"pA", 1, 0,
              {{"c1", ContourKind::Cutoff, layerId(1)},
               {"c2", ContourKind::Hole, layerId(2)}}}};
  std::string error;
  ASSERT_TRUE(createManualStock(p, "pA", "S1", 6000, 2, 0, &error)) << error;
  ASSERT_EQ(p.results.size(), 1u);
  const std::string resultId = p.results.front().id;
  ASSERT_TRUE(placeManualResult(p, resultId, "pA", 100, {"c1", "c2"}, &error)) << error;
  ASSERT_TRUE(placeManualResult(p, resultId, "pA", 100, {"c1", "c2"}, &error)) << error;
  ASSERT_EQ(p.results.front().placementItems.size(), 2u);
  const auto firstId = p.results.front().placementItems[0].id;
  const auto secondId = p.results.front().placementItems[1].id;
  EXPECT_DOUBLE_EQ(p.results.front().stock->usedSpanMm, 202);

  ASSERT_TRUE(moveManualPlacement(p, resultId, secondId, -1, &error)) << error;
  EXPECT_EQ(p.results.front().placementItems[0].id, secondId);
  EXPECT_EQ(p.results.front().placementItems[1].id, firstId);
  ASSERT_TRUE(rotateManualPlacement(p, resultId, secondId, 90, &error)) << error;
  EXPECT_DOUBLE_EQ(p.results.front().placementItems[0].rotationDeg, 90);

  ASSERT_TRUE(removeManualPlacement(p, resultId, firstId, &error)) << error;
  ASSERT_EQ(p.results.front().placementItems.size(), 1u);
  EXPECT_EQ(p.results.front().placementItems.front().id, secondId);
  EXPECT_EQ(p.results.front().placements, 1);
  EXPECT_EQ(p.results.front().partIds, std::vector<std::string>({"pA"}));
  EXPECT_DOUBLE_EQ(p.results.front().stock->usedSpanMm, 100);
}

TEST(ResultWorkflow, PlacementReorderRebuildsOffsetsAndNeverReusesSurvivingId) {
  LayerProject p; p.parts={{"p",1,0,{{"c",ContourKind::Cutoff,layerId(1)}}}};
  std::string error;
  ASSERT_TRUE(createManualStock(p,"p","Stock",1000,2,0,&error));
  const auto id=p.results[0].id;
  ASSERT_TRUE(placeManualResult(p,id,"p",100,{"c"},&error));
  ASSERT_TRUE(placeManualResult(p,id,"p",150,{"c"},&error));
  const auto first=p.results[0].placementItems[0].id;
  const auto second=p.results[0].placementItems[1].id;
  ASSERT_TRUE(moveManualPlacement(p,id,second,-1,&error));
  EXPECT_DOUBLE_EQ(p.results[0].placementItems[0].offsetMm,0);
  EXPECT_DOUBLE_EQ(p.results[0].placementItems[1].offsetMm,152);
  ASSERT_TRUE(removeManualPlacement(p,id,first,&error));
  ASSERT_TRUE(placeManualResult(p,id,"p",100,{"c"},&error));
  EXPECT_NE(p.results[0].placementItems[1].id,second);
  const auto before=p;
  EXPECT_FALSE(moveManualPlacement(p,id,second,-1,&error)); EXPECT_EQ(p,before);
  p.results[0].locked=true;
  ASSERT_TRUE(removeManualPlacement(p,id,second,&error)); EXPECT_TRUE(p.results[0].locked);
}

TEST(ResultWorkflow, AutoNestSeparatesPartialPatternAndSubtractsRetainedLockedDemand) {
  LayerProject p; p.parts={{"p",1,0,{{"c",ContourKind::Cutoff,layerId(1)}}}};
  NestRequest request; request.stockLengthMm=1000; request.gapMm=0;
  request.parts={{"p","Part",300,8,true,1000}};
  std::string error;
  ASSERT_TRUE(buildAutoNest(p,request,&error))<<error;
  ASSERT_EQ(p.results.size(),2u);
  EXPECT_EQ(p.results[0].placements,3); EXPECT_EQ(p.results[0].stock->repeats,2);
  EXPECT_EQ(p.results[1].placements,2); EXPECT_EQ(p.results[1].stock->repeats,1);
  EXPECT_EQ(p.results[0].placementItems.size(),3u);
  p.results[1].locked=true;
  ASSERT_TRUE(buildAutoNest(p,request,&error))<<error;
  ASSERT_EQ(p.results.size(),2u);
  EXPECT_TRUE(p.results[0].locked);
  EXPECT_EQ(p.results[1].placements*p.results[1].stock->repeats,6);
  p.results[0].stale.insert("DemandChanged"); const auto before=p;
  EXPECT_FALSE(buildAutoNest(p,request,&error)); EXPECT_EQ(p,before);
}

TEST(ResultWorkflow, CorruptPlacementAccountingCannotBeEditedOrExported) {
  LayerProject p;p.parts={{"p",1,0,{{"c",ContourKind::Cutoff,layerId(1)}}}};
  std::string error;ASSERT_TRUE(createManualStock(p,"p","Stock",1000,2,0,&error));
  const auto id=p.results[0].id;
  ASSERT_TRUE(placeManualResult(p,id,"p",100,{"c"},&error));
  p.results[0].placementItems[0].offsetMm=90;const auto before=p;
  EXPECT_FALSE(checkResultAction(p,id,ResultAction::Export).allowed);
  EXPECT_FALSE(rotateManualPlacement(p,id,p.results[0].placementItems[0].id,90,&error));
  EXPECT_EQ(p,before);
}

namespace {
LayerProject sharedFixture() {
  LayerProject p;
  p.parts={{"a",1,0,{{"c",ContourKind::Cutoff,layerId(1)}},"round/50/2"},
           {"b",1,0,{{"c",ContourKind::Cutoff,layerId(1)}},"round/50/2"},
           {"x",1,0,{{"c",ContourKind::Cutoff,layerId(1)}},"round/40/2"}};
  return p;
}
NestRequest sharedRequest() {
  NestRequest r;r.stockLengthMm=1000;r.gapMm=2;
  r.parts={{"a","A",100,2,true,1000,1},{"b","B",200,2,true,1000,1}};
  return r;
}
}
TEST(ResultWorkflow, SharedSectionMixedAccountingAndAtomicPoolConflict) {
  auto p=sharedFixture();auto request=sharedRequest();std::string error;
  const auto before=p;
  request.parts[0].stockAvailable=0;request.parts[1].stockAvailable=0;
  EXPECT_FALSE(buildAutoNest(p,request,&error));EXPECT_EQ(p,before);
  request=sharedRequest();request.parts[1].stockLengthMm=2000;
  EXPECT_FALSE(buildAutoNest(p,request,&error));EXPECT_EQ(p,before);
  request=sharedRequest();request.parts[1].stockAvailable=2;
  EXPECT_FALSE(buildAutoNest(p,request,&error));EXPECT_EQ(p,before);
  request=sharedRequest();request.parts[0].demand=8;request.parts[1].demand=2;
  // Each source fits one stock separately, but their shared total needs two.
  EXPECT_FALSE(buildAutoNest(p,request,&error));EXPECT_EQ(p,before);
  request=sharedRequest();ASSERT_TRUE(buildAutoNest(p,request,&error))<<error;
  ASSERT_EQ(p.results.size(),1u);const auto &r=p.results[0];
  EXPECT_EQ(r.partIds,(std::vector<std::string>{"a","a","b","b"}));
  EXPECT_DOUBLE_EQ(r.stock->usedSpanMm,606);EXPECT_DOUBLE_EQ(r.placementItems[2].offsetMm,204);
  EXPECT_EQ(r.order.size(),4u);EXPECT_NE(r.order[0],r.order[1]);
  EXPECT_EQ(p.contentRevision,before.contentRevision+1);
}
TEST(ResultWorkflow, Wave2BIdenticalNestIsNoOp) {
  auto p=sharedFixture();const auto request=sharedRequest();std::string error;
  ASSERT_TRUE(buildAutoNest(p,request,&error));const auto before=p;
  ASSERT_TRUE(buildAutoNest(p,request,&error));EXPECT_EQ(p,before);
}
namespace {
std::pair<LayerProject,NestRequest> wave2bNest(CamProfileKind kind=CamProfileKind::Square) {
  LayerProject p;LayerPart a;a.id="a";a.sectionKey="section";
  a.contours={{"s",ContourKind::Cutoff,layerId(1),true,true,CutoffEnd::Start},{"e",ContourKind::Cutoff,layerId(1),true,true,CutoffEnd::End}};
  if(kind==CamProfileKind::Angle||kind==CamProfileKind::Channel||kind==CamProfileKind::HBeam)for(auto &c:a.contours)c.closed=false;
  p.parts={a};CamProfile profile;profile.kind=kind;profile.widthMm=50;profile.heightMm=50;profile.diameterMm=50;profile.wallMm=2;profile.lengthMm=100;
  NestRequest r;r.stockLengthMm=6000;r.gapMm=2;r.parts={{"a","A",100,3,true}};r.profilesByPart["a"]=profile;
  return {p,r};
}
}
TEST(ResultWorkflow, Wave2BIdenticalCommonLineAndQualifiedCutoffGuard) {
  auto [p,r]=wave2bNest();std::string e;ASSERT_TRUE(buildAutoNest(p,r,&e))<<e;
  EXPECT_DOUBLE_EQ(p.results[0].stock->usedSpanMm,304);
  r.identicalCommonLine=true;ASSERT_TRUE(buildAutoNest(p,r,&e))<<e;
  const auto &result=p.results[0];EXPECT_DOUBLE_EQ(result.stock->usedSpanMm,300);
  EXPECT_TRUE(result.placementItems[1].coEdgeWithPrev);EXPECT_TRUE(result.placementItems[2].coEdgeWithPrev);
  EXPECT_DOUBLE_EQ(100*result.stock->usedSpanMm/result.stock->lengthMm,5);
  CamPart source;source.id="a";source.profile=r.profilesByPart["a"];
  source.contours={{{"a",1,"s"},ContourKind::Cutoff,layerId(1),false,true,true,CutoffEnd::Start},
                   {{"a",1,"e"},ContourKind::Cutoff,layerId(1),true,true,true,CutoffEnd::End}};
  r.sourcePartsByPart["a"]=source;r.disableZRotation=true;ASSERT_TRUE(buildAutoNest(p,r,&e));EXPECT_DOUBLE_EQ(p.results[0].stock->usedSpanMm,304);
  for(const auto &placement:p.results[0].placementItems)EXPECT_EQ(std::find(placement.contourIds.begin(),placement.contourIds.end(),"s"),placement.contourIds.end());
}
TEST(ResultWorkflow, Wave2BMiterPairFlagsAndAsymmetricSteelNeverOrient) {
  auto [p,r]=wave2bNest();r.profilesByPart["a"].endMiterDeg=45;r.parts[0].lengthMm=125;r.parts[0].demand=2;
  r.stockLengthMm=210;r.parts[0].stockAvailable=1;r.disableYRotation=true;r.disableZRotation=true;
  std::string e;const auto before=p;EXPECT_FALSE(buildAutoNest(p,r,&e));EXPECT_EQ(p,before);
  r.disableYRotation=false;r.disableZRotation=false;ASSERT_TRUE(buildAutoNest(p,r,&e))<<e;
  ASSERT_EQ(p.results.size(),1u);EXPECT_NEAR(p.results[0].stock->usedSpanMm,202,1e-9);
  EXPECT_TRUE(p.results[0].placementItems[1].flipZ);
  for(auto kind:{CamProfileKind::Angle,CamProfileKind::Channel}) {
    auto [steel,request]=wave2bNest(kind);ASSERT_TRUE(buildAutoNest(steel,request,&e));
    for(const auto &result:steel.results)for(const auto &item:result.placementItems){EXPECT_DOUBLE_EQ(item.rotationDeg,0);EXPECT_FALSE(item.flipZ);}
  }
}
TEST(ResultWorkflow, Wave2BMultiStockTailSafetyAtomicInventoryAndRetainedLengths) {
  auto [p,r]=wave2bNest(CamProfileKind::Circle);r.parts[0].lengthMm=123.468;r.profilesByPart["a"].lengthMm=123.468;
  r.reservedTailMm=10;r.stockRows={{"section",250,1},{"section",200,1}};
  const auto before=p;std::string e;EXPECT_FALSE(buildAutoNest(p,r,&e));EXPECT_EQ(p,before);
  r.stockRows[0].lengthMm=260;ASSERT_TRUE(buildAutoNest(p,r,&e))<<e;ASSERT_EQ(p.results.size(),2u);
  EXPECT_DOUBLE_EQ(p.results[0].stock->lengthMm,260);EXPECT_EQ(p.results[0].placements,2);EXPECT_EQ(p.results[1].placements,1);
  p.results[0].locked=true;const auto retained=p.results[0];
  ASSERT_TRUE(buildAutoNest(p,r,&e))<<e;EXPECT_EQ(p.results[0],retained);
}
TEST(ResultWorkflow, Wave2BManualRepeatsSymmetryAndStaleAtomicity) {
  auto [p,r]=wave2bNest();std::string e;
  ASSERT_TRUE(createManualStock(p,"a","stock",500,2,0,&e,2));const auto id=p.results[0].id;
  EXPECT_EQ(p.results[0].stock->repeats,2);ASSERT_TRUE(placeManualResult(p,id,"a",100,{"s","e"},&e));
  const auto pid=p.results[0].placementItems[0].id;
  EXPECT_DOUBLE_EQ(manualRotationStepDeg(CamProfileKind::Rectangle),180);
  ASSERT_TRUE(rotateManualPlacement(p,id,pid,90,&e,r.profilesByPart));EXPECT_DOUBLE_EQ(p.results[0].placementItems[0].rotationDeg,90);
  ASSERT_TRUE(flipManualPlacement(p,id,pid,r.profilesByPart,&e));EXPECT_TRUE(p.results[0].placementItems[0].flipZ);
  p.results[0].stale.insert("DemandChanged");const auto before=p;
  EXPECT_FALSE(removeManualPlacement(p,id,pid,&e));EXPECT_FALSE(rotateManualPlacement(p,id,pid,90,&e,r.profilesByPart));EXPECT_FALSE(flipManualPlacement(p,id,pid,r.profilesByPart,&e));EXPECT_EQ(p,before);
  for(auto kind:{CamProfileKind::Angle,CamProfileKind::Channel}) {
    p=before;p.results[0].stale.clear();auto profiles=r.profilesByPart;profiles["a"].kind=kind;
    const auto immutable=p;EXPECT_FALSE(rotateManualPlacement(p,id,pid,90,&e,profiles));EXPECT_FALSE(flipManualPlacement(p,id,pid,profiles,&e));EXPECT_EQ(p,immutable);
  }
}
TEST(ResultWorkflow, Wave2BFreeCircleUsesAnalyticMiterMatchingAngle) {
  auto [p,r]=wave2bNest(CamProfileKind::Circle);p.parts.push_back(p.parts[0]);p.parts[1].id="b";
  auto a=r.profilesByPart["a"];a.lengthMm=101;a.endMiterDeg=30;
  auto b=a;b.lengthMm=100;b.endMiterDeg=0;
  const double rad=37*std::numbers::pi/180,k=std::tan(30*std::numbers::pi/180);
  b.beginMiterDeg=std::atan(k*std::cos(rad))*180/std::numbers::pi;b.beginBevelDeg=std::atan(k*std::sin(rad))*180/std::numbers::pi;
  r.profilesByPart={{"a",a},{"b",b}};r.parts={{"a","A",axialEnvelopeMaxMm(a),1,true,205,1},{"b","B",axialEnvelopeMaxMm(b),1,true,205,1}};
  r.stockLengthMm=205;r.disableZRotation=true;std::string e;const auto before=p;
  EXPECT_FALSE(buildAutoNest(p,r,&e));EXPECT_EQ(p,before);
  r.freeCircleRotation=true;ASSERT_TRUE(buildAutoNest(p,r,&e))<<e;
  ASSERT_EQ(p.results.size(),1u);EXPECT_NEAR(p.results[0].stock->usedSpanMm,203,1e-8);
  EXPECT_NEAR(p.results[0].placementItems[1].rotationDeg,323,1e-8);
}
TEST(ResultWorkflow, SharedSectionRetainedRepeatsConsumeOnePoolAndPerSourceDemand) {
  auto p=sharedFixture();auto request=sharedRequest();request.stockLengthMm=404;
  for(auto &part:request.parts){part.stockLengthMm=404;part.stockAvailable=2;part.demand=2;}
  std::string error;ASSERT_TRUE(buildAutoNest(p,request,&error))<<error;
  ASSERT_EQ(p.results.size(),2u); // greedy first stock: 2A+1B; second: 1B
  // Use a mixed retained row with repeat2: it consumes both sources and both stocks.
  p.results.clear();ASSERT_TRUE(createManualStock(p,"a","S",1000,2,0,&error));
  const auto id=p.results[0].id;
  ASSERT_TRUE(placeManualResult(p,id,"a",100,{"c"},&error));
  ASSERT_TRUE(placeManualResult(p,id,"b",200,{"c"},&error));
  p.results[0].locked=true;p.results[0].stock->repeats=2;const auto retained=p.results[0];
  request=sharedRequest();for(auto &part:request.parts)part.stockAvailable=2;
  ASSERT_TRUE(buildAutoNest(p,request,&error))<<error;
  ASSERT_EQ(p.results.size(),1u);EXPECT_EQ(p.results[0],retained);
  request.parts[0].demand=3;const auto before=p;
  EXPECT_FALSE(buildAutoNest(p,request,&error));EXPECT_EQ(p,before);
  for(auto &part:request.parts)part.stockAvailable=3;
  ASSERT_TRUE(buildAutoNest(p,request,&error))<<error;
  ASSERT_EQ(p.results.size(),2u);EXPECT_EQ(p.results[1].partIds,(std::vector<std::string>{"a"}));
  EXPECT_EQ(p.results[0],retained);
  request.parts[0].demand=1;const auto over=p;
  EXPECT_FALSE(buildAutoNest(p,request,&error));EXPECT_EQ(p,over);
  request=sharedRequest();for(auto &part:request.parts){part.stockLengthMm=2000;part.stockAvailable=3;}
  EXPECT_FALSE(buildAutoNest(p,request,&error));EXPECT_EQ(p,over);
}
TEST(ResultWorkflow, SharedSectionManualLockStaleFitAndEmptyAnchor) {
  auto p=sharedFixture();std::string error;ASSERT_TRUE(createManualStock(p,"a","S",400,2,0,&error));
  const auto id=p.results[0].id;p.results[0].locked=true;
  ASSERT_TRUE(placeManualResult(p,id,"a",100,{"c"},&error));
  ASSERT_TRUE(placeManualResult(p,id,"b",200,{"c"},&error));
  const auto before=p;
  EXPECT_FALSE(placeManualResult(p,id,"x",1,{"c"},&error));EXPECT_EQ(p,before);
  EXPECT_FALSE(placeManualResult(p,id,"a",100,{"c"},&error));EXPECT_EQ(p,before);
  const auto first=p.results[0].placementItems[0].id,second=p.results[0].placementItems[1].id;
  ASSERT_TRUE(moveManualPlacement(p,id,second,-1,&error));EXPECT_TRUE(p.results[0].locked);
  p.results[0].stale.insert("DemandChanged");const auto stale=p;
  EXPECT_FALSE(removeManualPlacement(p,id,first,&error));EXPECT_EQ(p,stale);
  EXPECT_FALSE(placeManualResult(p,id,"a",1,{"c"},&error));EXPECT_EQ(p,stale);
  p.results[0].stale.clear();
  ASSERT_TRUE(removeManualPlacement(p,id,first,&error));ASSERT_TRUE(removeManualPlacement(p,id,second,&error));
  EXPECT_EQ(p.results[0].sectionPartId,"a");EXPECT_TRUE(p.results[0].locked);
  ASSERT_TRUE(placeManualResult(p,id,"b",200,{"c"},&error));
  EXPECT_DOUBLE_EQ(p.results[0].stock->usedSpanMm,200);
}

TEST(ResultWorkflow, MissingAnchorCannotBypassMixedSectionValidation) {
  auto p=sharedFixture();auto request=sharedRequest();std::string error;
  ASSERT_TRUE(buildAutoNest(p,request,&error))<<error;
  p.results[0].sectionPartId.clear();
  p.results[0].placementItems.back().partId="x";p.results[0].partIds.back()="x";
  const auto before=p;
  EXPECT_FALSE(checkResultAction(p,p.results[0].id,ResultAction::Export).allowed);
  EXPECT_FALSE(removeManualPlacement(p,p.results[0].id,p.results[0].placementItems[0].id,&error));
  EXPECT_EQ(p,before);
}
