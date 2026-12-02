#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <gtest/gtest.h>
#include <ui/dialogs/ImportDialog.h>
#include <ui/DocumentController.h>
#include <core/part_draw_spec.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/IPartBuilder.h>
#include <geometry/occt/OcctTubeAnalyzer.h>
#include <STEPControl_Writer.hxx>

using namespace ltc;

namespace {
QPushButton *button(ImportDialog &dialog,const char *name,const QString &text) {
  if(auto *found=dialog.findChild<QPushButton*>(name))return found;
  for(auto *found:dialog.findChildren<QPushButton*>())if(found->text()==text)return found;
  return nullptr;
}
QString roundHoleFixture() {
  const auto path=QFileInfo("debug_output/qt-workflow-v1-20261113/fixtures/round-hole.step").absoluteFilePath();
  if(QFileInfo::exists(path))return path;
  if(!QDir().mkpath(QFileInfo(path).absolutePath()))return {};
  PartDrawSpec spec;spec.profile.outerRadius=25;spec.profile.wallThickness=2;spec.profile.length=200;
  HoleSpec hole;hole.x=100;hole.a=90;hole.diameter=10;spec.holes.push_back(hole);
  auto builder=GeometryFactory::createPartBuilder();OcctTubeAnalyzer analyzer;
  auto built=builder->buildInto(spec,analyzer);if(!built.isOk())return {};
  STEPControl_Writer writer;
  if(writer.Transfer(analyzer.getNormalizedShape(),STEPControl_AsIs)!=IFSelect_RetDone)return {};
  if(writer.Write(path.toStdString().c_str())!=IFSelect_RetDone)return {};
  return path;
}
}

TEST(ImportUi, ApprovedHierarchyKeepsFileActionsLeftAndOptionsUnderPreview) {
  ImportDialog dialog;
  dialog.show(); QApplication::processEvents();
  auto *files=dialog.findChild<QTreeWidget*>("importFileList");
  auto *footer=dialog.findChild<QWidget*>("importFileFooter");
  auto *options=dialog.findChild<QGroupBox*>("importOptions");
  auto *preview=dialog.findChild<QWidget*>("importPreviewPanel");
  ASSERT_NE(files,nullptr); ASSERT_NE(footer,nullptr);
  ASSERT_NE(options,nullptr); ASSERT_NE(preview,nullptr);
  const auto origin=[&](QWidget *widget){return widget->mapTo(&dialog,QPoint());};
  EXPECT_GT(origin(preview).x(),dialog.width()/2);
  EXPECT_LT(origin(footer).x()+footer->width(),origin(preview).x());
  EXPECT_GE(origin(options).x(),origin(preview).x());
  EXPECT_GT(origin(options).y(),dialog.height()*3/4);
  EXPECT_EQ(files->columnCount(),2);
  const auto *open=dialog.findChild<QPushButton*>("importOpen");
  const auto *cancel=dialog.findChild<QPushButton*>("importCancel");
  ASSERT_NE(open,nullptr);ASSERT_NE(cancel,nullptr);
  EXPECT_EQ(open->parentWidget(),footer);EXPECT_EQ(cancel->parentWidget(),footer);
  EXPECT_LT(open->geometry().y(),cancel->geometry().y());
  auto *toggle=dialog.findChild<QCheckBox*>("importPreview");ASSERT_NE(toggle,nullptr);
  const auto bounds=preview->geometry();
  toggle->setChecked(false);QApplication::processEvents();
  EXPECT_EQ(preview->geometry(),bounds);
  toggle->setChecked(true);QApplication::processEvents();
  EXPECT_EQ(preview->geometry(),bounds);
}
TEST(ImportUi, Wave1AManualAxisCyclesPreviewAndCommitsRoundedSection) {
  QTemporaryDir dir;PartDrawSpec spec;spec.profile.type=ProfileType::Rectangular;
  spec.profile.width=90;spec.profile.height=50;spec.profile.cornerRadius=5;spec.profile.length=200;spec.profile.wallThickness=2;
  spec.holes={{HoleSpec::Round,100,0,12,0,0,true}};
  auto builder=GeometryFactory::createPartBuilder();OcctTubeAnalyzer analyzer;
  ASSERT_TRUE(builder->buildInto(spec,analyzer).isOk());STEPControl_Writer writer;
  ASSERT_EQ(writer.Transfer(analyzer.getNormalizedShape(),STEPControl_AsIs),IFSelect_RetDone);
  const auto path=dir.filePath("rounded.step");ASSERT_EQ(writer.Write(path.toStdString().c_str()),IFSelect_RetDone);
  DocumentController c;ImportDialog dialog;dialog.show();QApplication::processEvents();
  dialog.setCommitHandler([&]{c.importStep(dialog.selectedFilePath(),dialog.options());return c.doc().library.empty()?QString("Import failed"):QString();});
  ASSERT_TRUE(QMetaObject::invokeMethod(&dialog,"onFileSelected",Qt::DirectConnection,Q_ARG(QString,path)));
  auto *manual=dialog.findChild<QRadioButton*>("importManualAxis");ASSERT_NE(manual,nullptr);ASSERT_TRUE(manual->isEnabled());manual->click();
  auto *previous=dialog.findChild<QPushButton*>("importManualPrevious"),*next=dialog.findChild<QPushButton*>("importManualNext");
  ASSERT_NE(previous,nullptr);ASSERT_NE(next,nullptr);ASSERT_TRUE(next->isEnabled());
  const int initial=dialog.options().manualAxisIndex;next->click();EXPECT_NE(dialog.options().manualAxisIndex,initial);
  previous->click();EXPECT_EQ(dialog.options().manualAxisIndex,initial);
  for(auto *box:dialog.findChildren<QCheckBox*>())if(box->text().contains("section steel"))EXPECT_TRUE(box->isEnabled());
  dialog.findChild<QPushButton*>("importOpen")->click();ASSERT_EQ(c.doc().library.size(),1u);
  EXPECT_EQ(c.doc().profile.type,ProfileType::Rectangular);EXPECT_NEAR(c.doc().profile.cornerRadius,5,1e-6);
  EXPECT_EQ(c.doc().library[0].acceptedAsset->options.extensionDirection,ImportOptions::ExtensionDirection::Manual);
}

TEST(ImportUi, Wave1BProfileSteelPreviewManualAndCommitForThreeSections) {
  for(auto kind:{ProfileType::Angle,ProfileType::Channel,ProfileType::HBeam}) {
    QTemporaryDir dir;PartDrawSpec s;s.profile.type=kind;s.profile.width=100;s.profile.height=80;s.profile.wallThickness=8;s.profile.webThickness=6;s.profile.cornerRadius=4;s.profile.length=250;
    auto builder=GeometryFactory::createPartBuilder();OcctTubeAnalyzer analyzer;ASSERT_TRUE(builder->buildInto(s,analyzer).isOk());
    STEPControl_Writer writer;ASSERT_EQ(writer.Transfer(analyzer.getNormalizedShape(),STEPControl_AsIs),IFSelect_RetDone);auto path=dir.filePath("steel.step");ASSERT_EQ(writer.Write(path.toStdString().c_str()),IFSelect_RetDone);
    DocumentController c;ImportDialog dialog;dialog.show();QApplication::processEvents();
    auto *flag=dialog.findChild<QCheckBox*>("importProfileSteel");ASSERT_NE(flag,nullptr);ASSERT_TRUE(flag->isEnabled());
    ASSERT_TRUE(QMetaObject::invokeMethod(&dialog,"onFileSelected",Qt::DirectConnection,Q_ARG(QString,path)));
    EXPECT_FALSE(dialog.findChild<QLabel*>("importSourceError")->isHidden());flag->setChecked(true);
    dialog.findChild<QRadioButton*>("importManualAxis")->click();dialog.findChild<QPushButton*>("importManualNext")->click();dialog.findChild<QPushButton*>("importManualPrevious")->click();
    EXPECT_TRUE(dialog.findChild<QLabel*>("importSourceError")->isHidden());
    dialog.setCommitHandler([&]{c.importStep(path,dialog.options());return c.doc().library.empty()?QString("failed"):QString();});
    dialog.findChild<QPushButton*>("importOpen")->click();ASSERT_EQ(c.doc().library.size(),1u);EXPECT_TRUE(c.doc().profile.isOpenProfile());
  }
}

TEST(ImportUi, EmptyAndFailedRecognitionNeverInvokeCommitAndCancelDiscardsStaging) {
  ImportDialog dialog;
  int commits=0;dialog.setCommitHandler([&]{++commits;return QString();});
  dialog.show();QApplication::processEvents();
  auto *open=button(dialog,"importOpen","Open");
  auto *error=dialog.findChild<QLabel*>("importSourceError");
  ASSERT_NE(open,nullptr);ASSERT_NE(error,nullptr);
  open->click();EXPECT_EQ(commits,0);EXPECT_TRUE(error->isVisible());
  EXPECT_FALSE(error->text().isEmpty());
  QTemporaryDir fixture;ASSERT_TRUE(fixture.isValid());
  QFile invalid(fixture.filePath("invalid.step"));ASSERT_TRUE(invalid.open(QIODevice::WriteOnly));
  invalid.write("invalid STEP fixture\n");invalid.close();
  ASSERT_TRUE(QMetaObject::invokeMethod(&dialog,"onFileSelected",Qt::DirectConnection,Q_ARG(QString,invalid.fileName())));
  EXPECT_TRUE(error->isVisible());EXPECT_FALSE(error->text().isEmpty());
  open->click();EXPECT_EQ(commits,0);EXPECT_TRUE(dialog.isVisible());
  auto *cancel=button(dialog,"importCancel","Cancel");ASSERT_NE(cancel,nullptr);
  cancel->click();EXPECT_EQ(commits,0);EXPECT_FALSE(dialog.isVisible());
}

TEST(ImportUi, DirectoryAndFilterOperateOnRealFilesWithoutCommitting) {
  QTemporaryDir fixture;ASSERT_TRUE(fixture.isValid());
  for(const auto &name:{"round.step","notes.txt"}) {
    QFile file(fixture.filePath(name));ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write("test asset\n");
  }
  ImportDialog dialog;
  int commits=0;dialog.setCommitHandler([&]{++commits;return QString();});
  auto *directory=dialog.findChild<QLineEdit*>("importLookIn");
  auto *files=dialog.findChild<QTreeWidget*>("importFileList");
  auto *type=dialog.findChild<QComboBox*>("importFileType");
  ASSERT_NE(directory,nullptr);ASSERT_NE(files,nullptr);ASSERT_NE(type,nullptr);
  directory->setText(fixture.path());
  ASSERT_TRUE(QMetaObject::invokeMethod(directory,"returnPressed",Qt::DirectConnection));
  const auto names=[&]{QStringList result;for(int i=0;i<files->topLevelItemCount();++i)result<<files->topLevelItem(i)->text(0);return result;};
  EXPECT_TRUE(names().contains("round.step"));EXPECT_TRUE(names().contains("notes.txt"));
  type->setCurrentIndex(1);
  EXPECT_TRUE(names().contains("round.step"));EXPECT_FALSE(names().contains("notes.txt"));
  EXPECT_EQ(commits,0);EXPECT_TRUE(dialog.selectedFilePath().isEmpty());
}

TEST(ImportUi, ValidPreviewThenFailedSelectionCannotCommitThePreviousSource) {
  ImportDialog dialog;
  int commits=0;dialog.setCommitHandler([&]{++commits;return QString();});
  dialog.show();QApplication::processEvents();
  const auto select=[&](const QString &path) {
    return QMetaObject::invokeMethod(&dialog,"onFileSelected",Qt::DirectConnection,Q_ARG(QString,path));
  };
  const auto valid=roundHoleFixture();
  ASSERT_TRUE(QFileInfo::exists(valid));ASSERT_TRUE(select(valid));
  auto *error=dialog.findChild<QLabel*>("importSourceError");ASSERT_NE(error,nullptr);
  EXPECT_FALSE(error->isVisible()) << error->text().toStdString();EXPECT_EQ(commits,0);
  QTemporaryDir fixture;ASSERT_TRUE(fixture.isValid());
  QFile invalid(fixture.filePath("invalid.step"));ASSERT_TRUE(invalid.open(QIODevice::WriteOnly));
  invalid.write("invalid STEP fixture\n");invalid.close();
  ASSERT_TRUE(select(invalid.fileName()));EXPECT_TRUE(error->isVisible());
  auto *open=dialog.findChild<QPushButton*>("importOpen");ASSERT_NE(open,nullptr);
  open->click();EXPECT_EQ(commits,0);EXPECT_TRUE(dialog.isVisible());
  ASSERT_TRUE(select(valid));EXPECT_FALSE(error->isVisible()) << error->text().toStdString();
  open->click();EXPECT_EQ(commits,1);EXPECT_FALSE(dialog.isVisible());
}

TEST(ImportUi, SectionWithoutSupportedCutFeaturesReportsFailureAndDoesNotCommit) {
  ImportDialog dialog;int commits=0;
  dialog.setCommitHandler([&]{++commits;return QString();});
  dialog.show();QApplication::processEvents();
  const auto path=QFileInfo("docs/approved/TK-IMPORT-001/B02-R01-P1/fixtures/straight-D50-t2-L200-X.step").absoluteFilePath();
  ASSERT_TRUE(QMetaObject::invokeMethod(&dialog,"onFileSelected",Qt::DirectConnection,Q_ARG(QString,path)));
  auto *error=dialog.findChild<QLabel*>("importSourceError");ASSERT_NE(error,nullptr);
  EXPECT_TRUE(error->isVisible());EXPECT_TRUE(error->text().contains("No cut features"));
  dialog.findChild<QPushButton*>("importOpen")->click();EXPECT_EQ(commits,0);EXPECT_TRUE(dialog.isVisible());
}

TEST(ImportUi, RealControllerAppendPreservesPriorIdentityAndCancelNeverMutates) {
  const auto valid=roundHoleFixture();
  ASSERT_TRUE(QFileInfo::exists(valid));
  DocumentController controller;QString error;
  ASSERT_TRUE(controller.createCircle(100,100,2,&error));
  const auto prior=controller.layerProject().parts.front();
  controller.setActiveViewLayer(4);
  const auto before=controller.layerProject();
  const auto stage=[&](ImportDialog &dialog) {
    return QMetaObject::invokeMethod(&dialog,"onFileSelected",Qt::DirectConnection,Q_ARG(QString,valid));
  };
  {
    ImportDialog dialog;dialog.setCommitHandler([&]{ADD_FAILURE()<<"Cancel called commit";return QString();});
    ASSERT_TRUE(stage(dialog));dialog.findChild<QPushButton*>("importCancel")->click();
    EXPECT_EQ(controller.layerProject(),before);
  }
  ImportDialog dialog;int commits=0;
  dialog.setCommitHandler([&] {
    ++commits;QString message="Import did not complete";
    auto receipt=QObject::connect(&controller,&DocumentController::importComplete,&dialog,
        [&](bool ok,const QString &result){message=ok?QString():result;});
    controller.importStep(dialog.selectedFilePath(),dialog.options());QObject::disconnect(receipt);return message;
  });
  ASSERT_TRUE(stage(dialog));dialog.findChild<QPushButton*>("importOpen")->click();
  ASSERT_EQ(commits,1);ASSERT_EQ(controller.doc().library.size(),2u);
  EXPECT_EQ(controller.layerProject().parts.front(),prior);
  EXPECT_NE(controller.doc().library.back().id,prior.id);
  EXPECT_EQ(controller.doc().library.back().demand,1);
  EXPECT_EQ(controller.layerWorkspace().activeLayerId,layerId(4));
  for(const auto &binding:controller.layerProject().parts.back().contours)EXPECT_EQ(binding.layerId,layerId(1));
  EXPECT_FALSE(controller.hasToolpaths());EXPECT_FALSE(controller.isGenerating());
  EXPECT_TRUE(controller.layerProject().results.empty());EXPECT_TRUE(controller.doc().gcode.isEmpty());
}

int main(int argc,char **argv) {
  QApplication app(argc,argv);
  ::testing::InitGoogleTest(&argc,argv);
  return RUN_ALL_TESTS();
}
