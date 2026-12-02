#include <gtest/gtest.h>
#include <core/result_workflow.h>
#include <core/project_layers.h>
#include <limits>

namespace {
using namespace ltc;

LayerPart source(const std::string &id) {
  LayerPart part;
  part.id = id;
  part.epoch = 3;
  part.sectionKey = "round-50x2";
  part.contours = {
      {"start", ContourKind::Cutoff, layerId(1), true, true, CutoffEnd::Start},
      {"end", ContourKind::Cutoff, layerId(1), true, true, CutoffEnd::End},
      {"hole", ContourKind::Hole, layerId(2), true, true, CutoffEnd::Unknown},
  };
  return part;
}

LayerProject mergeProject() {
  LayerProject project;
  project.generation = 7;
  project.contentRevision = 11;
  project.parts = {source("A"), source("B"), source("C")};

  LayerResult result;
  result.id = "result-1";
  result.sectionPartId = "A";
  result.partIds = {"A", "B", "C"};
  result.order = {"placement-1/start", "placement-1/end", "placement-1/hole",
                  "placement-2/start", "placement-2/end", "placement-2/hole",
                  "placement-3/start", "placement-3/end", "placement-3/hole"};
  result.placements = 3;
  result.stock = ResultStock{"Stock", 1, 500, 2, 0, 304};
  result.placementItems = {
      {"placement-1", "A", {"start", "end", "hole"}, 100, 0, 0},
      {"placement-2", "B", {"start", "end", "hole"}, 100, 102, 0},
      {"placement-3", "C", {"start", "end", "hole"}, 100, 204, 0},
  };
  project.results.push_back(std::move(result));
  return project;
}
}

TEST(ResultMergeProducer, BuildsOrderedInternalPseudoBoundaryRefsAtomically) {
  auto project = mergeProject();
  const auto before = project;
  std::string error;
  const auto draft = ltc::prepareManualMerge(project, "result-1",
                                              {"placement-1", "placement-2"}, &error);
  ASSERT_TRUE(draft.has_value()) << error;
  EXPECT_EQ(draft->token.generation, 7u);
  EXPECT_EQ(draft->token.revision, 11u);
  EXPECT_EQ(draft->group.placementIds,
            (std::vector<std::string>{"placement-1", "placement-2"}));
  ASSERT_EQ(draft->group.internalCutoffs.size(), 2u);
  EXPECT_EQ(draft->group.internalCutoffs[0].placementId, "placement-1");
  EXPECT_EQ(draft->group.internalCutoffs[0].contour.localId, "end");
  EXPECT_EQ(draft->group.internalCutoffs[1].placementId, "placement-2");
  EXPECT_EQ(draft->group.internalCutoffs[1].contour.localId, "start");
  EXPECT_TRUE(project == before);

  ASSERT_TRUE(ltc::commitManualMerge(project, *draft, &error)) << error;
  EXPECT_EQ(project.contentRevision, 12u);
  ASSERT_EQ(project.results.front().mergeGroups.size(), 1u);
  EXPECT_TRUE(ltc::validateMergeGroups(project, project.results.front(), &error)) << error;
}

TEST(ResultMergeProducer, RejectsInvalidRangeAndExistingMembersWithoutMutation) {
  auto project = mergeProject();
  std::string error;
  ASSERT_TRUE(ltc::commitManualMerge(
      project, *ltc::prepareManualMerge(project, "result-1",
                                         {"placement-1", "placement-2"}, &error),
      &error)) << error;
  const auto before = project;
  EXPECT_FALSE(ltc::prepareManualMerge(project, "result-1",
                                       {"placement-2", "placement-3"}, &error));
  EXPECT_EQ(project, before);

  auto fresh = mergeProject();
  const auto unchanged = fresh;
  EXPECT_FALSE(ltc::prepareManualMerge(fresh, "result-1",
                                       {"placement-1", "placement-3"}, &error));
  EXPECT_EQ(fresh, unchanged);

  fresh.results.front().locked = true;
  const auto locked = fresh;
  EXPECT_FALSE(ltc::prepareManualMerge(fresh, "result-1",
                                       {"placement-1", "placement-2"}, &error));
  EXPECT_EQ(fresh, locked);
}

TEST(ResultMergeProducer, CommitRejectsLateTokenWithoutMutation) {
  auto project = mergeProject();
  std::string error;
  const auto draft = ltc::prepareManualMerge(project, "result-1",
                                              {"placement-1", "placement-2"}, &error);
  ASSERT_TRUE(draft.has_value()) << error;
  ++project.contentRevision;
  const auto before = project;
  EXPECT_FALSE(ltc::commitManualMerge(project, *draft, &error));
  EXPECT_EQ(project, before);
}

TEST(ResultMergeProducer, GroupedResultExportIsRejectedWithoutChangingProject) {
  auto project = mergeProject();
  std::string error;
  const auto draft = ltc::prepareManualMerge(project, "result-1",
                                              {"placement-1", "placement-2"}, &error);
  ASSERT_TRUE(draft.has_value()) << error;
  ASSERT_TRUE(ltc::commitManualMerge(project, *draft, &error)) << error;
  const auto before = project;
  const auto summary = ltc::buildResultExportSummary(
      project, ltc::ResultScope::Current, "result-1", {}, &error);
  EXPECT_FALSE(summary.has_value());
  EXPECT_NE(error.find("Grouped Result export is unsupported"), std::string::npos);
  EXPECT_EQ(project, before);
}

TEST(ResultMergeProducer, StructuralEditsCannotSplitOrInvalidateAGroup) {
  auto project = mergeProject();
  std::string error;
  ASSERT_TRUE(commitManualMerge(project, *prepareManualMerge(project, "result-1",
    {"placement-1", "placement-2"}, &error), &error));
  const auto before = project;
  EXPECT_FALSE(moveManualPlacement(project, "result-1", "placement-1", 1, &error));
  EXPECT_EQ(project, before);
  project = before;
  EXPECT_FALSE(removeManualPlacement(project, "result-1", "placement-2", &error));
  EXPECT_EQ(project, before);
  project = before;
  EXPECT_FALSE(rotateManualPlacement(project, "result-1", "placement-1", 90, &error));
  EXPECT_EQ(project, before);
  project = before;
  // Moving a non-member through a group must also reject atomically.
  EXPECT_FALSE(moveManualPlacement(project, "result-1", "placement-3", -1, &error));
  EXPECT_EQ(project, before);
}

TEST(ResultMergeProducer, RejectsMissingOrAmbiguousOuterBoundaryAsWellAsInternalJoins) {
  for (bool ambiguous : {false, true}) {
    auto project = mergeProject();
    if (ambiguous) project.parts.front().contours.front().planar = false;
    else project.parts.front().contours.front().cutoffEnd = CutoffEnd::Unknown;
    const auto before = project;
    std::string error;
    EXPECT_FALSE(prepareManualMerge(project, "result-1", {"placement-1", "placement-2"}, &error));
    EXPECT_EQ(project, before);
  }
}

TEST(ResultAutoMerge, Wave2BTailGroupDuplicateGuardAndFlippedStockBoundaries) {
  for(bool flip:{false,true}) {
    auto project=mergeProject();for(auto &p:project.results[0].placementItems)p.flipZ=flip;
    AutoMergeRequest request;std::string error;const auto revision=project.contentRevision;
    ASSERT_TRUE(applyAutoMerge(project,"result-1",request,&error))<<error;
    EXPECT_EQ(project.contentRevision,revision+1);
    const auto &group=project.results[0].mergeGroups.at(0);
    EXPECT_EQ(group.placementIds.size(),3u);ASSERT_EQ(group.internalCutoffs.size(),4u);
    EXPECT_EQ(group.internalCutoffs[0].contour.localId,flip?"start":"end");
    EXPECT_EQ(group.internalCutoffs[1].contour.localId,flip?"end":"start");
    EXPECT_TRUE(validateMergeGroups(project,project.results[0],&error))<<error;
    const auto before=project;EXPECT_FALSE(applyAutoMerge(project,"result-1",request,&error));
    EXPECT_EQ(error,"Tail merge failed: exist merged parts in tail");EXPECT_EQ(project,before);
  }
}
TEST(ResultAutoMerge, Wave2BOnlyContiguousShortPairAndAllScopeSkipsProtectedRows) {
  auto project=mergeProject();project.parts.push_back(source("D"));
  auto &r=project.results[0];r.placementItems.clear();r.partIds.clear();r.order.clear();
  double offset=0;const double lengths[]={900,150,150,900};
  for(int i=0;i<4;++i){const auto id="P"+std::to_string(i+1),part=std::string(1,'A'+i);
    r.placementItems.push_back({id,part,{"start","end","hole"},lengths[i],offset,0});
    r.partIds.push_back(part);for(const auto &c:{"start","end","hole"})r.order.push_back(id+"/"+c);offset+=lengths[i]+2;
  }
  r.placements=4;r.stock=ResultStock{"Stock",1,3000,2,0,offset-2};
  auto locked=r;locked.id="locked";locked.locked=true;auto stale=r;stale.id="stale";stale.stale.insert("DemandChanged");
  project.results.push_back(locked);project.results.push_back(stale);
  AutoMergeRequest request;request.scope=AutoMergeScope::AllResults;request.mergeInTail=false;
  std::string error;ASSERT_TRUE(applyAutoMerge(project,"",request,&error))<<error;
  ASSERT_EQ(project.results[0].mergeGroups.size(),1u);
  EXPECT_EQ(project.results[0].mergeGroups[0].placementIds,(std::vector<std::string>{"P2","P3"}));
  EXPECT_EQ(project.results[1],locked);EXPECT_EQ(project.results[2],stale);
  request.scope=AutoMergeScope::CurrentResult;const auto before=project;
  EXPECT_FALSE(applyAutoMerge(project,"locked",request,&error));EXPECT_EQ(project,before);
  EXPECT_FALSE(applyAutoMerge(project,"stale",request,&error));EXPECT_EQ(project,before);
}
TEST(ResultAutoMerge, Wave2BInvalidThresholdAndNoPairAreAtomic) {
  auto project=mergeProject();const auto before=project;AutoMergeRequest request;std::string error;
  for(double v:{0.,-1.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}) {
    request.tailThresholdMm=v;EXPECT_FALSE(applyAutoMerge(project,"result-1",request,&error));EXPECT_EQ(project,before);
  }
  request.tailThresholdMm=500;request.mergeInTail=request.mergeShortParts=false;
  EXPECT_FALSE(applyAutoMerge(project,"result-1",request,&error));EXPECT_EQ(project,before);
  EXPECT_NE(error.find("No eligible contiguous"),std::string::npos);
}
