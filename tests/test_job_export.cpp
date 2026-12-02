#include <core/job_preview.h>
#include <core/document_state.h>
#include <gtest/gtest.h>
#include "r5_authoring_fixture.h"
using namespace ltc;
namespace {
template<class F> void issue(F f,JobPreviewIssue expected) {
  try {f();FAIL()<<"Expected guarded job preview failure";}
  catch(const JobPreviewError &e){EXPECT_EQ(e.issue,expected)<<e.what();}
}
CamProject fixture() {
  auto p=test::authoringProject();auto b=p.results[0];b.id="result-b";p.results.push_back(b);return p;
}
}
TEST(JobExport, CurrentCheckedAndAllAreIndependentAndDeterministic) {
  const auto p=fixture();
  const auto current=buildJobPreview(p,JobPreviewScope::Current,"result-b",{"result-a"});
  ASSERT_EQ(current.results.size(),1u);EXPECT_EQ(current.results[0].id,"result-b");
  const auto checked=buildJobPreview(p,JobPreviewScope::Checked,"result-b",{"result-a","result-a"});
  ASSERT_EQ(checked.results.size(),1u);EXPECT_EQ(checked.results[0].id,"result-a");
  const auto all=buildJobPreview(p,JobPreviewScope::All,"missing",{});
  ASSERT_EQ(all.results.size(),2u);EXPECT_EQ(all.results[0].id,"result-a");EXPECT_EQ(all.results[1].id,"result-b");
}
TEST(JobExport, EmptyNoCurrentNoCheckedAndUnknownIdentitiesReject) {
  const auto p=fixture();
  issue([&]{buildJobPreview(p,JobPreviewScope::Current,"",{});},JobPreviewIssue::NoCurrentResult);
  issue([&]{buildJobPreview(p,JobPreviewScope::Checked,"result-a",{});},JobPreviewIssue::NoCheckedResults);
  issue([&]{buildJobPreview(CamProject{},JobPreviewScope::All,"",{});},JobPreviewIssue::EmptyResults);
  issue([&]{buildJobPreview(p,JobPreviewScope::Checked,"",{"missing"});},JobPreviewIssue::InvalidResult);
}
TEST(JobExport, StaleSelectedResultRejectsButUnselectedStaleDoesNotLeakIntoCurrent) {
  auto p=fixture();p.results[0].staleReasons={"GeometryChanged"};
  issue([&]{buildJobPreview(p,JobPreviewScope::All,"result-b",{});},JobPreviewIssue::StaleResults);
  const auto preview=buildJobPreview(p,JobPreviewScope::Current,"result-b",{});
  ASSERT_EQ(preview.results.size(),1u);EXPECT_EQ(preview.results[0].id,"result-b");
}
TEST(JobExport, MissingSourceAndUncapturedInputCannotCreatePreview) {
  auto p=fixture();p.parts.clear();
  issue([&]{buildJobPreview(p,JobPreviewScope::Current,"result-a",{});},JobPreviewIssue::MissingSource);
  p=fixture();p.results[0].inputStamps.clear();
  issue([&]{buildJobPreview(p,JobPreviewScope::Current,"result-a",{});},JobPreviewIssue::InvalidResult);
}
TEST(JobExport, DetachedProvenancePreservesPlacementOffsetsOrderRepeatsAndDoesNotCleanState) {
  auto p=fixture();auto &r=p.results[0];auto second=r.placementItems[0];
  second.id="placement-2";second.offsetMm=302;r.placementItems.push_back(second);r.stock->usedSpanMm=602;
  auto order=r.order;for(auto entry:order){entry.placementId=second.id;r.order.push_back(entry);}
  DocumentState state(p);state.markContentChanged();const auto token=state.token();
  auto preview=buildJobPreview(state.project(),JobPreviewScope::Current,"result-a",{});
  EXPECT_EQ(preview.results[0],p.results[0]);EXPECT_EQ(preview.results[0].stock->repeats,3);
  EXPECT_DOUBLE_EQ(preview.results[0].placementItems[1].offsetMm,302);
  ASSERT_EQ(preview.sources.size(),1u);EXPECT_EQ(preview.sources[0].craft,p.parts[0].craft);
  EXPECT_EQ(preview.sources[0].contours,p.parts[0].contours);EXPECT_EQ(preview.layers,p.layers);
  preview.results[0].placementItems[1].offsetMm=999;
  EXPECT_EQ(state.project(),p);EXPECT_EQ(state.token(),token);EXPECT_TRUE(state.isDirty());
}
TEST(JobExport, ProductionGateCannotBeEnabledByAReviewDto) {
  issue([]{requireProductionJobCapabilities();},JobPreviewIssue::RequiredCapabilityMissing);
}
