#include <QApplication>
#include <QMenu>
#include <QStringList>
#include <gtest/gtest.h>
#include <ui/MainWindow.h>
#include <ui/PartCorrectionFlow.h>
#include <ui/RibbonToolbar.h>
#include <ui/dialogs/PartCorrectionDialogs.h>

using namespace ltc;

TEST(PartCorrectionUi, MenusExposeTubeKitEntriesAndUnavailableTooltips) {
  MainWindow window; window.resize(1366, 768); window.show(); QApplication::processEvents();
  auto *ribbon = window.findChild<RibbonToolbar*>(); ASSERT_NE(ribbon, nullptr);
  const QStringList section{"R corner adjust.", "Mirror", "Rotate section", "Re-rotate"};
  const QStringList curve{"Quick set special toolpath", "Draw text", "Drawing wrapping line",
      "Curve segment", "Merge connecting line", "Break up the curve", "Split long hole", "Replace as line"};
  const QStringList collision{"Auto anti-collision", "Manual modify contour vector"};
  for (const auto &id : {QStringLiteral("tool-section"), QStringLiteral("tool-curve"), QStringLiteral("tool-collision")})
    ASSERT_NE(ribbon->action(id)->menu(), nullptr);
  auto names = [](QMenu *menu) { QStringList out; for (auto *a : menu->actions()) out << a->text(); return out; };
  EXPECT_EQ(names(ribbon->action("tool-section")->menu()), section);
  EXPECT_EQ(names(ribbon->action("tool-curve")->menu()), curve);
  EXPECT_EQ(names(ribbon->action("tool-collision")->menu()), collision);
  ASSERT_NE(ribbon->action("pc-draw-text"), nullptr);
  EXPECT_FALSE(ribbon->action("pc-draw-text")->isEnabled());
  EXPECT_NE(ribbon->action("pc-draw-text")->toolTip().toLower().indexOf("surface"), -1);
}

TEST(PartCorrectionUi, DrawTextDestinationMatchesNativeControlsAndDisabledReason) {
  DocumentController controller; QString error;
  ASSERT_TRUE(controller.createCircle(50, 200, 2, &error));
  PartCorrectionFlow flow(controller);
  ASSERT_TRUE(flow.begin(PartCorrectionOperation::DrawText, &error));
  PartCorrectionDialog dialog(flow, PartCorrectionOperation::DrawText);
  EXPECT_NE(dialog.findChild<QWidget*>("pcFont"), nullptr);
  EXPECT_NE(dialog.findChild<QWidget*>("pcText"), nullptr);
  EXPECT_NE(dialog.findChild<QWidget*>("pcHeight"), nullptr);
  EXPECT_NE(dialog.findChild<QWidget*>("pcLayer"), nullptr);
  EXPECT_NE(dialog.findChild<QWidget*>("pcRotate90"), nullptr);
  EXPECT_NE(dialog.findChild<QWidget*>("pcDisrupt"), nullptr);
  auto *confirm = dialog.findChild<QPushButton*>("pcConfirm");
  ASSERT_NE(confirm, nullptr);
  EXPECT_FALSE(confirm->isEnabled());
  EXPECT_NE(dialog.findChild<QLabel*>("pcCapabilityReason"), nullptr);
}

TEST(PartCorrectionUi, SplitLongHoleShowsScopeAndProcessLossWarning) {
  DocumentController controller; QString error;
  ASSERT_TRUE(controller.createCircle(50, 200, 2, &error));
  PartCorrectionFlow flow(controller);
  ASSERT_TRUE(flow.begin(PartCorrectionOperation::SplitLongHole, &error));
  PartCorrectionDialog dialog(flow, PartCorrectionOperation::SplitLongHole);
  for (const auto &name : {"pcScope", "pcSelection", "pcEqualParts", "pcMaxLength",
                           "pcSegmentLength", "pcTolerance", "pcProcessLossWarning"})
    EXPECT_NE(dialog.findChild<QWidget*>(name), nullptr) << name;
}

TEST(PartCorrectionUi, ManualVectorRequiresFreshDetectionAndSupportsCancel) {
  DocumentController controller; QString error;
  ASSERT_TRUE(controller.createCircle(50, 200, 2, &error));
  PartCorrectionFlow flow(controller);
  ASSERT_TRUE(flow.begin(PartCorrectionOperation::ManualContourVector, &error));
  PartCorrectionDialog dialog(flow, PartCorrectionOperation::ManualContourVector);
  auto *detect = dialog.findChild<QPushButton*>("pcDetection");
  auto *restore = dialog.findChild<QPushButton*>("pcRestoreDefault");
  auto *confirm = dialog.findChild<QPushButton*>("pcConfirm");
  auto *cancel = dialog.findChild<QPushButton*>("pcCancel");
  ASSERT_NE(detect, nullptr); ASSERT_NE(restore, nullptr); ASSERT_NE(confirm, nullptr); ASSERT_NE(cancel, nullptr);
  EXPECT_FALSE(confirm->isEnabled());
  EXPECT_TRUE(cancel->isEnabled());
}

TEST(PartCorrectionUi, SelectionModeExposesFinishAndCancel) {
  PartCorrectionSelectionStrip strip;
  EXPECT_NE(strip.findChild<QPushButton*>("pcFinish"), nullptr);
  EXPECT_NE(strip.findChild<QPushButton*>("pcCancelSelection"), nullptr);
}

TEST(PartCorrectionUi, SourcePartEnablesCorrectionMenusAndDrawTextOpensDestination) {
  MainWindow window; window.resize(1366, 768); window.show(); QApplication::processEvents();
  auto *controller = window.findChild<DocumentController*>();
  auto *ribbon = window.findChild<RibbonToolbar*>();
  ASSERT_NE(controller, nullptr); ASSERT_NE(ribbon, nullptr);
  QString error; ASSERT_TRUE(controller->createCircle(50, 200, 2, &error));
  QApplication::processEvents();
  EXPECT_TRUE(ribbon->action("tool-section")->isEnabled());
  EXPECT_TRUE(ribbon->action("tool-curve")->isEnabled());
  EXPECT_TRUE(ribbon->action("tool-collision")->isEnabled());
  EXPECT_TRUE(ribbon->action("pc-draw-text")->isEnabled());
  ribbon->action("pc-draw-text")->trigger(); QApplication::processEvents();
  auto *dialog = window.findChild<PartCorrectionDialog*>("partCorrectionDialog");
  ASSERT_NE(dialog, nullptr);
  EXPECT_FALSE(dialog->findChild<QPushButton*>("pcConfirm")->isEnabled());
  dialog->reject();
}

TEST(PartCorrectionUi, ResultContextDisablesCorrectionMenusWithReason) {
  MainWindow window; window.resize(1366, 768); window.show(); QApplication::processEvents();
  auto *controller = window.findChild<DocumentController*>();
  auto *ribbon = window.findChild<RibbonToolbar*>();
  ASSERT_NE(controller, nullptr); ASSERT_NE(ribbon, nullptr);
  QString error; ASSERT_TRUE(controller->createCircle(50, 200, 2, &error));
  ASSERT_TRUE(controller->autoNest(NestScope::All, {}, 6000, 2, 0, &error));
  controller->setLayerResultContext(controller->layerProject().results.front().id);
  QApplication::processEvents();
  EXPECT_FALSE(ribbon->action("tool-section")->isEnabled());
  EXPECT_NE(ribbon->action("tool-section")->toolTip().toLower().indexOf("result"), -1);
}

TEST(PartCorrectionUi, RotateDestinationProvidesNativePaletteControls) {
  PartCorrectionPalette palette;
  for (const auto &name : {"pcRotateLeft", "pcRotateRight", "pcDeleteSection",
                           "pcRotateCcw", "pcRotateCw", "pcReRotate", "pcPaletteClose"})
    EXPECT_NE(palette.findChild<QPushButton*>(name), nullptr) << name;
  EXPECT_NE(palette.findChild<QLabel*>("pcPaletteReason"), nullptr);
}
