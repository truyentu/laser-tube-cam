#include <QApplication>
#include <QLineEdit>
#include <QLabel>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <gtest/gtest.h>
#include <io/ProjectFile.h>
#include <ui/DocumentController.h>
#include <ui/dialogs/BasicCraftDialogs.h>
using namespace ltc;
TEST(CraftUi, DialogStagesInvalidCancelAndSameValueApply) {
  DocumentController c;QString error;ASSERT_TRUE(c.createCircle(100,100,2,&error));
  c.selectAllFeatures();const auto before=c.captureSnapshot();
  {
    BasicCraftDialog dialog(c,CraftOperation::Compensation,nullptr);dialog.show();QApplication::processEvents();
    auto *distance=dialog.findChild<QLineEdit*>("craftDistance");ASSERT_NE(distance,nullptr);
    distance->setText("-1");dialog.findChild<QPushButton*>("craftApply")->click();
    EXPECT_TRUE(dialog.isVisible());EXPECT_TRUE(dialog.findChild<QLabel*>("craftError")->isVisible());
    EXPECT_EQ(c.layerProject(),before.document.layerProject);
    distance->setText("0.25");dialog.findChild<QPushButton*>("craftCancel")->click();
    EXPECT_EQ(c.layerProject(),before.document.layerProject);EXPECT_TRUE(c.doc().library[0].craft.contours.empty());
  }
  {
    BasicCraftDialog dialog(c,CraftOperation::Compensation,nullptr);dialog.show();QApplication::processEvents();
    dialog.findChild<QLineEdit*>("craftDistance")->setText("0.25");dialog.findChild<QPushButton*>("craftApply")->click();
    EXPECT_EQ(dialog.result(),QDialog::Accepted);EXPECT_EQ(c.doc().library[0].craft.contours.size(),2u);
  }
  const auto applied=c.captureSnapshot();
  BasicCraftDialog reopened(c,CraftOperation::Compensation,nullptr);
  EXPECT_EQ(reopened.findChild<QLineEdit*>("craftDistance")->text(),"0.25");
  reopened.findChild<QPushButton*>("craftApply")->click();EXPECT_EQ(c.layerProject(),applied.document.layerProject);
}
TEST(CraftUi, ConditionalFieldsAndNoSelectionError) {
  DocumentController c;QString error;ASSERT_TRUE(c.createCircle(100,100,2,&error));
  BasicCraftDialog start(c,CraftOperation::Start,nullptr);start.show();QApplication::processEvents();
  ASSERT_NE(start.findChild<QLineEdit*>("craftAccuracy"),nullptr);
  start.findChild<QPushButton*>("craftApply")->click();EXPECT_TRUE(start.isVisible());
  EXPECT_TRUE(start.findChild<QLabel*>("craftError")->text().contains("Select at least one"));start.reject();
  c.selectAllFeatures();
  BasicCraftDialog lead(c,CraftOperation::Lead,nullptr);lead.show();QApplication::processEvents();
  auto *type=lead.findChild<QComboBox*>("craftInType");ASSERT_NE(type,nullptr);
  EXPECT_FALSE(lead.findChild<QLineEdit*>("craftInRadius")->isVisible());
  type->setCurrentIndex(2);EXPECT_TRUE(lead.findChild<QLineEdit*>("craftInRadius")->isVisible());
  lead.findChild<QLineEdit*>("craftInRadius")->setText("0");lead.findChild<QPushButton*>("craftApply")->click();
  EXPECT_TRUE(lead.isVisible());EXPECT_TRUE(c.doc().library[0].craft.contours.empty());lead.reject();
  BasicCraftDialog micro(c,CraftOperation::Microjoint,nullptr);micro.show();QApplication::processEvents();
  EXPECT_FALSE(micro.findChild<QLineEdit*>("craftInterval")->isVisible());
  micro.findChild<QComboBox*>("craftJointMethod")->setCurrentIndex(1);
  EXPECT_TRUE(micro.findChild<QLineEdit*>("craftInterval")->isVisible());
  EXPECT_FALSE(micro.findChild<QLineEdit*>("craftCount")->isVisible());
  EXPECT_FALSE(micro.findChild<QLineEdit*>("craftMinimum")->isEnabled());
  micro.findChild<QComboBox*>("craftRange")->setCurrentIndex(3);
  EXPECT_TRUE(micro.findChild<QLineEdit*>("craftMinimum")->isEnabled());micro.reject();
}

TEST(CraftUi, RejectedDialogApplyAndCancelKeepPriorValidSceneAndRevisions) {
  DocumentController c;
  auto& profile=c.docMutable().profile;
  profile.outerRadius=25;profile.length=200;profile.wallThickness=2;
  const auto imported=c.prepareDxf("tests/fixtures/ltcp/cv-hole-mark.dxf");
  ASSERT_TRUE(imported.success);
  LayerImportOptions mapping;mapping.recognize=true;
  mapping.targets={{"CUT",layerId(2)},{"MARK",layerId(8)}};
  QString error;ASSERT_TRUE(c.commitImport(imported,mapping,&error))<<error.toStdString();
  ASSERT_TRUE(c.compileCamPaths(c.layerWorkspace().partId,&error))<<error.toStdString();
  const auto scene=c.camPathPresentation().scene;ASSERT_TRUE(scene);
  const auto bytes=io::encodeProject(c.captureProject());
  const auto clock=c.layerProject();const auto dirty=c.isDirty();const auto path=c.projectFilename();
  BasicCraftDialog dialog(c,CraftOperation::Microjoint,nullptr);
  dialog.show();QApplication::processEvents();
  dialog.findChild<QComboBox*>("craftScope")->setCurrentIndex(1);
  dialog.findChild<QLineEdit*>("craftCount")->setText("1.5");
  dialog.findChild<QPushButton*>("craftApply")->click();
  ASSERT_TRUE(dialog.isVisible());
  EXPECT_EQ(dialog.findChild<QLabel*>("craftError")->text(),"Joint count must be a positive integer");
  EXPECT_EQ(c.camPathPresentation().scene,scene);
  EXPECT_EQ(io::encodeProject(c.captureProject()),bytes);EXPECT_EQ(c.layerProject(),clock);
  EXPECT_EQ(c.isDirty(),dirty);EXPECT_EQ(c.projectFilename(),path);
  dialog.findChild<QPushButton*>("craftCancel")->click();
  EXPECT_EQ(dialog.result(),QDialog::Rejected);EXPECT_FALSE(dialog.isVisible());
  EXPECT_EQ(c.camPathPresentation().scene,scene);
  EXPECT_EQ(io::encodeProject(c.captureProject()),bytes);EXPECT_EQ(c.layerProject(),clock);
  EXPECT_EQ(c.isDirty(),dirty);EXPECT_EQ(c.projectFilename(),path);
}
