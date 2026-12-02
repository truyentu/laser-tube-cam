#include <ui/DocumentController.h>
#include <gtest/gtest.h>

using namespace ltc;
namespace {
void shared(DocumentController &c) {
  QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error))<<error.toStdString();
  ASSERT_TRUE(c.createCircle(100,200,2,&error))<<error.toStdString();
  ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error))<<error.toStdString();
}
}
TEST(ReportsUi, ControllerReturnsDetachedAllResultSnapshotWithoutMutation) {
  DocumentController c;shared(c);const auto before=c.layerProject();
  const auto workspace=c.layerWorkspace();const bool dirty=c.isDirty();
  const auto report=c.reportSnapshot();
  ASSERT_EQ(report.status,ReportStatus::Ready)<<report.reason;
  EXPECT_NEAR(report.spanMm,302,.001);EXPECT_NEAR(report.remnantMm,5698,.001);
  EXPECT_EQ(report.stockCount,1);EXPECT_EQ(report.partCount,2);
  EXPECT_EQ(c.layerProject(),before);EXPECT_EQ(c.isDirty(),dirty);
  EXPECT_EQ(c.layerWorkspace().partId,workspace.partId);
  EXPECT_EQ(c.layerWorkspace().resultId,workspace.resultId);
  EXPECT_EQ(c.layerWorkspace().selected,workspace.selected);
  ASSERT_TRUE(c.setPartDemand(workspace.partId,2));
  EXPECT_EQ(c.reportSnapshot().status,ReportStatus::Stale);
  EXPECT_EQ(report.status,ReportStatus::Ready);EXPECT_EQ(report.partCount,2);
}
TEST(ReportsUi, ControllerBusyAndEmptyNeverReturnNumericalReport) {
  DocumentController c;
  EXPECT_EQ(c.reportSnapshot().status,ReportStatus::Empty);
  shared(c);c.setPlaybackBusy(true);
  const auto busy=c.reportSnapshot();EXPECT_EQ(busy.status,ReportStatus::Busy);
  EXPECT_TRUE(busy.rows.empty());c.setPlaybackBusy(false);
  EXPECT_EQ(c.reportSnapshot().status,ReportStatus::Ready);
}
TEST(ReportsUi, CurrentSourceContextAndFreshLocksDoNotFilterScope) {
  DocumentController c;shared(c);QString error;
  const auto result=c.layerProject().results[0].id;
  ASSERT_TRUE(c.setResultLocked(result,true,&error))<<error.toStdString();
  c.setLayerPartContext();
  const auto r=c.reportSnapshot();ASSERT_EQ(r.status,ReportStatus::Ready)<<r.reason;
  EXPECT_EQ(r.stockCount,1);EXPECT_EQ(r.partCount,2);
  EXPECT_TRUE(c.layerProject().results[0].locked);
  EXPECT_FALSE(c.layerWorkspace().resultContext);
}
