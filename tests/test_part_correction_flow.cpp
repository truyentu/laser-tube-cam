#include <QApplication>
#include <gtest/gtest.h>
#include <ui/DocumentController.h>
#include <ui/PartCorrectionFlow.h>

using namespace ltc;

TEST(PartCorrectionFlow, CapturesPartContextAndReportsUnavailableProducer) {
  DocumentController controller; QString error;
  ASSERT_TRUE(controller.createCircle(50, 200, 2, &error));
  PartCorrectionFlow flow(controller);
  ASSERT_TRUE(flow.begin(PartCorrectionOperation::DrawText, &error));
  EXPECT_EQ(flow.context().partId, controller.layerWorkspace().partId);
  EXPECT_FALSE(flow.availability().enabled);
  EXPECT_NE(flow.availability().reason.indexOf("surface"), -1);
  EXPECT_FALSE(flow.commit(&error));
  EXPECT_NE(error.toLower().indexOf("unavailable"), -1);
}

TEST(PartCorrectionCommit, RejectsStaleContextWithoutMutation) {
  DocumentController controller; QString error;
  ASSERT_TRUE(controller.createCircle(50, 200, 2, &error));
  const auto context = controller.capturePartCorrectionContext();
  auto candidate = controller.doc();
  candidate.layerProject.contentRevision = context.revision;
  controller.markDirty();
  const auto before = controller.captureProject().project;
  EXPECT_FALSE(controller.commitPartCorrection(context, std::move(candidate), {context.partId}, &error));
  EXPECT_NE(error.indexOf("Context changed"), -1);
  EXPECT_EQ(controller.captureProject().project, before);
}

TEST(PartCorrectionCommit, ChangedCandidateInvalidatesAffectedResultsOnce) {
  DocumentController controller; QString error;
  ASSERT_TRUE(controller.createCircle(50, 200, 2, &error));
  ASSERT_TRUE(controller.autoNest(NestScope::All, {}, 6000, 2, 0, &error));
  const auto context = controller.capturePartCorrectionContext();
  auto candidate = controller.doc();
  ASSERT_FALSE(candidate.features.features.empty());
  candidate.features.features.front().enabled = !candidate.features.features.front().enabled;
  ASSERT_FALSE(candidate.library.empty());
  ASSERT_FALSE(candidate.library.front().features.features.empty());
  candidate.library.front().features.features.front().enabled =
      candidate.features.features.front().enabled;
  EXPECT_TRUE(controller.commitPartCorrection(context, std::move(candidate), {context.partId}, &error));
  EXPECT_EQ(controller.layerProject().contentRevision, context.revision + 1);
  EXPECT_TRUE(controller.layerProject().results.front().stale.contains("PartCorrectionChanged"));
  EXPECT_TRUE(controller.layerPreviewBlocked());
}

TEST(PartCorrectionCommit, NoOpCandidatePreservesRevisionAndProject) {
  DocumentController controller; QString error;
  ASSERT_TRUE(controller.createCircle(50, 200, 2, &error));
  const auto context = controller.capturePartCorrectionContext();
  const auto before = controller.captureProject().project;
  EXPECT_TRUE(controller.commitPartCorrection(context, controller.doc(), {context.partId}, &error));
  EXPECT_EQ(controller.layerProject().contentRevision, context.revision);
  EXPECT_EQ(controller.captureProject().project, before);
}

TEST(PartCorrectionCommit, LockedAffectedResultRejectsWithoutMutation) {
  DocumentController controller; QString error;
  ASSERT_TRUE(controller.createCircle(50, 200, 2, &error));
  ASSERT_TRUE(controller.autoNest(NestScope::All, {}, 6000, 2, 0, &error));
  const auto resultId = controller.layerProject().results.front().id;
  ASSERT_TRUE(controller.setResultLocked(resultId, true, &error));
  const auto context = controller.capturePartCorrectionContext();
  auto candidate = controller.doc();
  ASSERT_FALSE(candidate.library.empty());
  ASSERT_FALSE(candidate.library.front().features.features.empty());
  candidate.library.front().features.features.front().enabled =
      !candidate.library.front().features.features.front().enabled;
  const auto before = controller.captureProject().project;
  EXPECT_FALSE(controller.commitPartCorrection(context, std::move(candidate), {context.partId}, &error));
  EXPECT_NE(error.toLower().indexOf("locked"), -1);
  EXPECT_EQ(controller.captureProject().project, before);
}
