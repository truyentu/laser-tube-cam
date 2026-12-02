#include <core/report_snapshot.h>
#include <core/result_workflow.h>
#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>
#include <limits>

using namespace ltc;
namespace {
struct Fixture {
  std::vector<ReportSource> sources;
  LayerProject project;
  void source(const std::string &id, double length, int demand,
              const std::string &section = "round-100") {
    sources.push_back({id,"Circle", "profile/"+section,"Circle D100 - t2",length,demand});
    LayerPart part; part.id=id; part.sectionKey=section;
    part.contours.push_back({"1",ContourKind::Cutoff,layerId(1)});
    project.parts.push_back(part);
  }
  void row(std::vector<std::string> ids, double length=6000,
           int repeats=1, double gap=2, double tail=0) {
    LayerResult result;result.id="r"+std::to_string(project.results.size()+1);
    result.partIds=ids;result.placements=static_cast<int>(ids.size());
    if(!ids.empty())result.sectionPartId=ids.front();
    double offset=0;
    for(const auto &id:ids) {
      const auto source=std::find_if(sources.begin(),sources.end(),[&](const auto &p){return p.id==id;});
      if(!result.placementItems.empty())offset+=gap;
      const auto placement=result.id+"-p"+std::to_string(result.placementItems.size()+1);
      result.placementItems.push_back({placement,id,{"1"},source->lengthMm,offset,0});
      result.order.push_back(placement+"/1");offset+=source->lengthMm;
    }
    result.stock=ResultStock{"Nest "+std::to_string(project.results.size()+1),repeats,length,gap,tail,offset};
    project.results.push_back(result);
  }
};
}
TEST(ReportSnapshot, RealSharedNestCountsOneStockAndPreservesProject) {
  Fixture f;f.source("a",100,1);f.source("b",200,1);
  NestRequest request;request.stockLengthMm=6000;request.gapMm=2;
  request.parts={{"a","A",100,1},{"b","B",200,1}};
  std::string error;ASSERT_TRUE(buildAutoNest(f.project,request,&error))<<error;
  const auto before=f.project;
  const auto report=buildReportSnapshot(f.sources,f.project);
  ASSERT_EQ(report.status,ReportStatus::Ready)<<report.reason;
  EXPECT_EQ(report.stockCount,1);EXPECT_EQ(report.partCount,2);
  EXPECT_NEAR(report.spanMm,302,.001);EXPECT_NEAR(report.remnantMm,5698,.001);
  ASSERT_EQ(report.parts.size(),2);EXPECT_EQ(report.parts[0].placed,1);
  EXPECT_EQ(f.project,before);
}
TEST(ReportSnapshot, RepeatsMultiplyStockAndPlacedExactlyOnce) {
  Fixture f;f.source("a",100,7);f.row({"a","a"},6000,3);
  const auto r=buildReportSnapshot(f.sources,f.project);
  ASSERT_EQ(r.status,ReportStatus::Ready)<<r.reason;
  EXPECT_EQ(r.partCount,6);EXPECT_EQ(r.stockCount,3);
  EXPECT_NEAR(r.spanMm,606,.001);EXPECT_NEAR(r.remnantMm,17394,.001);
  ASSERT_EQ(r.parts.size(),1);EXPECT_EQ(r.parts[0].unplaced,1);
  ASSERT_EQ(r.rows.size(),1);EXPECT_EQ(r.rows[0].sourceCounts[0].second,2);
}
TEST(ReportSnapshot, WeightedUtilizationUsesTotalLengthsWithoutEarlyRounding) {
  Fixture f;f.source("a",100,7);f.source("b",1000,1);
  f.row({"a","a"},6000,3);f.row({"b"},2000);
  const auto r=buildReportSnapshot(f.sources,f.project);
  ASSERT_EQ(r.status,ReportStatus::Ready)<<r.reason;
  EXPECT_NEAR(r.spanMm,1606,.001);EXPECT_NEAR(r.stockLengthMm,20000,.001);
  EXPECT_NEAR(r.utilization,8.03,.001);EXPECT_EQ(r.stockCount,4);
}
TEST(ReportSnapshot, ReservedTailIsInRemnantAndSubtractedFromCapacityOnce) {
  Fixture f;f.source("a",100,1);f.row({"a"},200,1,2,50);
  const auto r=buildReportSnapshot(f.sources,f.project);
  ASSERT_EQ(r.status,ReportStatus::Ready)<<r.reason;
  EXPECT_NEAR(r.rows[0].capacityMm,150,.001);EXPECT_NEAR(r.remnantMm,100,.001);
  f.project.results[0].stock->reservedTailMm=101;
  EXPECT_EQ(buildReportSnapshot(f.sources,f.project).status,ReportStatus::Invalid);
}
TEST(ReportSnapshot, RetainedNativeFixtureReconcilesAllRowsIncludingLocked) {
  Fixture f;f.source("a",100,3);f.source("b",200,2);f.source("c",200,1,"round-80");
  f.row({"a","b","a"});f.row({"a","b"});f.row({"c"});
  f.project.results[0].locked=true;
  const auto r=buildReportSnapshot(f.sources,f.project);
  ASSERT_EQ(r.status,ReportStatus::Ready)<<r.reason;
  EXPECT_EQ(r.stockCount,3);EXPECT_EQ(r.partCount,6);
  EXPECT_NEAR(r.spanMm,906,.001);EXPECT_NEAR(r.remnantMm,17094,.001);
  EXPECT_NEAR(r.utilization,5.033333333,.001);
}
TEST(ReportSnapshot, EmptyAndAnyStaleRowHideAllNumericalData) {
  Fixture f;f.source("a",100,1);
  EXPECT_EQ(buildReportSnapshot(f.sources,f.project).status,ReportStatus::Empty);
  f.row({"a"});f.project.results[0].locked=true;
  f.project.results[0].stale.insert("SourceChanged");
  const auto r=buildReportSnapshot(f.sources,f.project);
  EXPECT_EQ(r.status,ReportStatus::Stale);EXPECT_TRUE(r.rows.empty());EXPECT_TRUE(r.parts.empty());
}
TEST(ReportSnapshot, DetachedSnapshotKeepsIdentityAndOverplacedCounts) {
  Fixture f;f.source("a",100,1);f.source("b",100,0);f.row({"a","b"});
  const auto r=buildReportSnapshot(f.sources,f.project);
  ASSERT_EQ(r.status,ReportStatus::Ready)<<r.reason;
  ASSERT_EQ(r.parts.size(),2);EXPECT_EQ(r.parts[0].source.name,r.parts[1].source.name);
  EXPECT_NE(r.parts[0].source.id,r.parts[1].source.id);
  EXPECT_EQ(r.parts[1].overplaced,1);
  f.sources[0].name="changed";f.project.results.clear();
  EXPECT_EQ(r.parts[0].source.name,"Circle");EXPECT_EQ(r.rows.size(),1);
}
TEST(ReportSnapshot, InvalidOwnershipAndProducerAccountingRejectAtomically) {
  Fixture original;original.source("a",100,2);original.row({"a","a"});
  ASSERT_EQ(buildReportSnapshot(original.sources,original.project).status,ReportStatus::Ready);
  for(int defect=0;defect<10;++defect) {
    auto f=original;
    switch(defect) {
      case 0:f.sources.push_back(f.sources[0]);break;
      case 1:f.project.results.push_back(f.project.results[0]);break;
      case 2:f.project.results[0].placementItems[0].partId="missing";break;
      case 3:f.project.results[0].stock.reset();break;
      case 4:f.project.results[0].stock->repeats=0;break;
      case 5:f.project.results[0].stock->usedSpanMm=200;break;
      case 6:f.project.results[0].placementItems[1].id=f.project.results[0].placementItems[0].id;break;
      case 7:f.project.results[0].placementItems[0].lengthMm=99;break;
      case 8:f.project.results[0].placementItems[1].offsetMm=0;break;
      case 9:f.sources[0].lengthMm=std::numeric_limits<double>::quiet_NaN();break;
    }
    const auto before=f.project;const auto r=buildReportSnapshot(f.sources,f.project);
    EXPECT_EQ(r.status,ReportStatus::Invalid)<<defect<<": "<<r.reason;
    EXPECT_TRUE(r.rows.empty())<<defect;EXPECT_EQ(f.project,before);
  }
}
TEST(ReportSnapshot, SectionKeysPreventSameLabelFromMixingInOneStock) {
  Fixture f;f.source("a",100,1,"s1");f.source("b",100,1,"s2");f.row({"a","b"});
  EXPECT_EQ(buildReportSnapshot(f.sources,f.project).status,ReportStatus::Invalid);
}
TEST(ReportSnapshot, NonfiniteAggregateLengthsDoNotEscapeAsTotals) {
  Fixture f;f.source("a",1,2);f.row({"a"},std::numeric_limits<double>::max());
  f.row({"a"},std::numeric_limits<double>::max());
  EXPECT_EQ(buildReportSnapshot(f.sources,f.project).status,ReportStatus::Invalid);
}
