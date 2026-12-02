#include <gtest/gtest.h>
#include <ui/ViewTools.h>
#include <ui/DocumentController.h>
#include <ui/MainWindow.h>
#include <ui/RibbonToolbar.h>
#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QDir>
#include <QUuid>
#include <io/QtAtomicFileStore.h>

TEST(ViewPseudo, Wave2BNestSessionIsIsolatedAndNewProjectClearsIt) {
  ltc::DocumentController a,b;QString error;
  ASSERT_TRUE(a.createCircle(50,100,2));ASSERT_TRUE(a.autoNest(ltc::NestScope::All,{},500,2,0,&error));
  ASSERT_TRUE(a.nestSessionSettings().has_value());EXPECT_FALSE(b.nestSessionSettings());
  ASSERT_TRUE(a.newProject(true,&error));EXPECT_FALSE(a.nestSessionSettings());
}
TEST(ViewPseudo, Wave2BAutoMergeFiveClosedProfilesPseudoHistoryAndG4Guard) {
  for(auto type:{ltc::ProfileType::Round,ltc::ProfileType::Square,ltc::ProfileType::Rectangular,ltc::ProfileType::Ellipse,ltc::ProfileType::Stadium}) {
    ltc::DocumentController c;QString error;ltc::PartDrawSpec s;s.profile.type=type;s.profile.outerRadius=25;s.profile.width=80;s.profile.height=40;s.profile.wallThickness=2;s.profile.length=120;
    if(type==ltc::ProfileType::Square)s.profile.height=80;if(type==ltc::ProfileType::Stadium)s.profile.cornerRadius=20;
    ASSERT_TRUE(c.createStandardPart(s,&error))<<error.toStdString();const auto part=c.layerWorkspace().partId;
    ASSERT_TRUE(c.setPartDemand(part,3));ASSERT_TRUE(c.createManualStock(part,500,2,0,&error));const auto rid=c.layerProject().results.back().id;
    for(int i=0;i<3;++i)ASSERT_TRUE(c.placeManualResult(rid,part,&error));c.setLayerResultContext(rid);
    const auto items=c.layerProject().results.back().placementItems;
    ASSERT_TRUE(c.flipManualPlacement(rid,items[1].id,&error));
    ltc::AutoMergeRequest request;const auto revision=c.layerProject().contentRevision;
    ASSERT_TRUE(c.applyAutoMerge(request,&error))<<error.toStdString();EXPECT_EQ(c.layerProject().contentRevision,revision+1);
    EXPECT_EQ(ltc::queryViewSelection(ltc::inspectView(c),ltc::ViewFilter{{},true}),
      (std::set<std::string>{items[0].id+"/2",items[1].id+"/2",items[1].id+"/1",items[2].id+"/1"}));
    const auto before=c.layerProject();EXPECT_FALSE(c.applyAutoMerge(request,&error));EXPECT_TRUE(error.contains("exist merged parts"));EXPECT_EQ(c.layerProject(),before);
    EXPECT_FALSE(c.prepareJobExport(ltc::ResultScope::Current,QString::fromStdString(rid),{},&error));EXPECT_TRUE(error.contains("Grouped Result export is unsupported"))<<error.toStdString();
    ASSERT_TRUE(c.undo(&error));EXPECT_TRUE(c.layerProject().results.back().mergeGroups.empty());ASSERT_TRUE(c.redo(&error));EXPECT_EQ(c.layerProject().results.back().mergeGroups.size(),1u);
  }
}

namespace {
using namespace ltc;

ViewInventory inventory() {
  ViewInventory out;
  ViewContour ordinary;
  ordinary.key = "outer/start";
  ordinary.kind = ContourKind::Cutoff;
  ordinary.layer = layerId(1);
  ordinary.boundary.points = {{0, 0, 0}, {1, 0, 0}};
  ViewContour pseudoA = ordinary;
  pseudoA.key = "p1/end";
  pseudoA.pseudo = true;
  ViewContour pseudoB = ordinary;
  pseudoB.key = "p2/start";
  pseudoB.pseudo = true;
  ViewContour hole = ordinary;
  hole.key = "p1/hole";
  hole.kind = ContourKind::Hole;
  out.contours = {ordinary, pseudoA, pseudoB, hole};
  return out;
}
}

TEST(ViewPseudo, DedicatedPseudoFilterSelectsOnlyQualifiedInternalRefs) {
  const auto view = inventory();
  ViewFilter filter;
  filter.pseudo = true;
  EXPECT_EQ(queryViewSelection(view, filter),
            (std::set<std::string>{"p1/end", "p2/start"}));
}

TEST(ViewPseudo, EmptyTypeFilterStillIncludesBothOrdinaryAndPseudo) {
  const auto view = inventory();
  ViewFilter filter;
  EXPECT_EQ(queryViewSelection(view, filter),
            (std::set<std::string>{"outer/start", "p1/end", "p1/hole", "p2/start"}));
}

TEST(ViewPseudo, PseudoAndCutoffAreDisjointTypeChoices) {
  const auto view = inventory();
  ViewFilter filter;
  filter.types.insert(ContourKind::Cutoff);
  EXPECT_EQ(queryViewSelection(view, filter), (std::set<std::string>{"outer/start"}));
  filter.types.clear();
  filter.pseudo = true;
  EXPECT_EQ(queryViewSelection(view, filter),
            (std::set<std::string>{"p1/end", "p2/start"}));
}

TEST(ViewPseudo, ControllerMergePublishesQualifiedViewRefsAndUndoRedo) {
  ltc::DocumentController controller;
  QString error;
  ASSERT_TRUE(controller.createCircle(50, 100, 2, &error)) << error.toStdString();
  const auto part = controller.layerWorkspace().partId;
  ASSERT_TRUE(controller.setPartDemand(part, 2));
  ASSERT_TRUE(controller.createManualStock(part, 500, 2, 0, &error)) << error.toStdString();
  const auto result = controller.layerProject().results.back().id;
  ASSERT_TRUE(controller.placeManualResult(result, part, &error)) << error.toStdString();
  ASSERT_TRUE(controller.placeManualResult(result, part, &error)) << error.toStdString();
  controller.setLayerResultContext(result);
  // Commit replaces the project atomically; keep an owned pre-commit snapshot.
  const auto items = controller.layerProject().results.back().placementItems;
  ASSERT_EQ(items.size(), 2u);
  auto draft = controller.prepareManualMerge(result, {items[0].id, items[1].id}, &error);
  ASSERT_TRUE(draft.has_value()) << error.toStdString();
  const auto revision = controller.layerProject().contentRevision;
  ASSERT_TRUE(controller.commitManualMerge(*draft, &error)) << error.toStdString();
  EXPECT_EQ(controller.layerProject().contentRevision, revision + 1);
  auto view = inspectView(controller);
  ASSERT_TRUE(view.available()) << view.unavailable.toStdString();
  const auto pseudoSelection = queryViewSelection(view, ViewFilter{ {}, true });
  EXPECT_EQ(pseudoSelection,
            (std::set<std::string>{items[0].id + "/2", items[1].id + "/1"}));
  QString exportSummary, exportError;
  EXPECT_FALSE(controller.buildResultExportSummary(
      ResultScope::Current, QString::fromStdString(result), {}, &exportSummary, &exportError));
  EXPECT_TRUE(exportError.contains("Grouped Result export is unsupported"))
      << exportError.toStdString();
  ASSERT_TRUE(controller.undo(&error)) << error.toStdString();
  EXPECT_EQ(controller.layerProject().contentRevision,revision+2);
  EXPECT_TRUE(controller.layerProject().results.back().mergeGroups.empty());
  ASSERT_TRUE(controller.redo(&error)) << error.toStdString();
  EXPECT_EQ(controller.layerProject().contentRevision,revision+3);
  EXPECT_EQ(controller.layerProject().results.back().mergeGroups.size(), 1u);
}

TEST(ViewPseudo, ActualSelectActionAndAdvancedUseThreeMemberQualifiedGroup) {
  MainWindow window;
  auto* controller = window.findChild<DocumentController*>();
  auto* ribbon = window.findChild<RibbonToolbar*>();
  auto* scope = window.findChild<QLabel*>("playbackScope");
  ASSERT_NE(controller, nullptr); ASSERT_NE(ribbon, nullptr); ASSERT_NE(scope, nullptr);
  QString error;
  ASSERT_TRUE(controller->createCircle(50, 100, 2, &error));
  const auto part = controller->layerWorkspace().partId;
  ASSERT_TRUE(controller->setPartDemand(part, 4));
  ASSERT_TRUE(controller->createManualStock(part, 1000, 2, 0, &error));
  const auto result = controller->layerProject().results.back().id;
  for (int i = 0; i < 4; ++i) ASSERT_TRUE(controller->placeManualResult(result, part, &error));
  const auto items = controller->layerProject().results.back().placementItems;
  ASSERT_TRUE(controller->rotateManualPlacement(result, items[1].id, 90, &error));
  controller->setLayerResultContext(result);
  const auto draft = controller->prepareManualMerge(result, {items[0].id, items[1].id, items[2].id}, &error);
  ASSERT_TRUE(draft) << error.toStdString();
  ASSERT_TRUE(controller->commitManualMerge(*draft, &error)) << error.toStdString();
  const auto before = controller->captureProject().project;
  const auto inventory = inspectView(*controller);
  EXPECT_EQ(queryViewSelection(inventory, ViewFilter{{},true}),
    (std::set<std::string>{items[0].id+"/2", items[1].id+"/1", items[1].id+"/2", items[2].id+"/1"}));
  auto* pseudo = ribbon->action("select-pseudo");
  ASSERT_TRUE(pseudo->isEnabled());
  pseudo->trigger();
  EXPECT_TRUE(scope->text().contains("Selected 4 / 8")) << scope->text().toStdString();
  ribbon->action("select-cutoff")->trigger();
  EXPECT_TRUE(scope->text().contains("Selected 4 / 8"));
  const auto openAdvanced = [&]() {
    ribbon->action("select-advanced")->trigger();
    return window.findChild<QDialog*>("viewAdvancedDialog");
  };
  auto* dialog = openAdvanced(); ASSERT_NE(dialog, nullptr);
  dialog->findChild<QCheckBox*>("type-1")->setChecked(true);
  dialog->findChild<QCheckBox*>("filter-layer-1")->setChecked(true);
  dialog->findChild<QRadioButton*>("range-2")->setChecked(true);
  dialog->findChild<QLineEdit*>("filter-min")->setText("150");
  dialog->findChild<QLineEdit*>("filter-max")->setText("160");
  dialog->findChild<QRadioButton*>("filter-keep")->setChecked(true);
  EXPECT_TRUE(dialog->findChild<QLabel*>("advanced-preview")->text().contains("Selected: 8"));
  dialog->findChild<QPushButton*>("advanced-confirm")->click();
  EXPECT_TRUE(scope->text().contains("Selected 8 / 8"));
  delete dialog;
  dialog = openAdvanced(); ASSERT_NE(dialog, nullptr);
  dialog->findChild<QCheckBox*>("type-1")->setChecked(true);
  dialog->findChild<QRadioButton*>("range-3")->setChecked(true);
  dialog->findChild<QPushButton*>("advanced-cancel")->click();
  EXPECT_TRUE(scope->text().contains("Selected 8 / 8"));
  delete dialog;
  dialog = openAdvanced(); ASSERT_NE(dialog, nullptr);
  dialog->findChild<QCheckBox*>("type-1")->setChecked(true);
  dialog->findChild<QCheckBox*>("filter-layer-8")->setChecked(true);
  dialog->findChild<QRadioButton*>("range-3")->setChecked(true);
  dialog->findChild<QPushButton*>("advanced-confirm")->click();
  EXPECT_TRUE(scope->text().startsWith("All 8")) << scope->text().toStdString();
  delete dialog;
  EXPECT_EQ(controller->captureProject().project, before);
  dialog = openAdvanced(); ASSERT_NE(dialog, nullptr);
  ASSERT_TRUE(controller->setPartDemand(part, 5));
  dialog->findChild<QPushButton*>("advanced-confirm")->click();
  EXPECT_FALSE(dialog->findChild<QLabel*>("advanced-error")->text().isEmpty());
  EXPECT_FALSE(pseudo->isEnabled());
  delete dialog;
}

TEST(ViewPseudo, DedicatedActionOnValidNoMatchClearsSelectionWithoutEditingPart) {
  MainWindow window;
  auto* controller = window.findChild<DocumentController*>();
  auto* ribbon = window.findChild<RibbonToolbar*>();
  ASSERT_TRUE(controller->createCircle(50, 100, 2));
  controller->selectAllFeatures();
  const auto before = controller->captureProject().project;
  ASSERT_TRUE(ribbon->action("select-pseudo")->isEnabled());
  ribbon->action("select-pseudo")->trigger();
  EXPECT_TRUE(controller->selectedFeatureIds().empty());
  EXPECT_EQ(controller->captureProject().project, before);
}

TEST(ViewPseudo, RealMergedResultSurvivesDiskReopenAndStaleSave) {
  const auto directory = QString("debug_output/view-merge-disk-%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
  ASSERT_TRUE(QDir().mkpath(directory));
  const auto file = QDir(directory).absoluteFilePath("editable.ltcp");
  io::QtAtomicFileStore store;
  QString error;
  std::string result, part;
  {
    DocumentController controller;
    ASSERT_TRUE(controller.createCircle(50,100,2,&error));
    part=controller.layerWorkspace().partId;
    ASSERT_TRUE(controller.setPartDemand(part,2));
    ASSERT_TRUE(controller.createManualStock(part,500,2,0,&error));
    result=controller.layerProject().results.back().id;
    ASSERT_TRUE(controller.placeManualResult(result,part,&error));
    ASSERT_TRUE(controller.placeManualResult(result,part,&error));
    const auto items=controller.layerProject().results.back().placementItems;
    auto draft=controller.prepareManualMerge(result,{items[0].id,items[1].id},&error);
    ASSERT_TRUE(draft); ASSERT_TRUE(controller.commitManualMerge(*draft,&error));
    ASSERT_TRUE(controller.saveProject(file,store,&error)) << error.toStdString();
    ASSERT_TRUE(controller.undo(&error));
    EXPECT_EQ(controller.projectFilename(),file);
    EXPECT_TRUE(controller.isDirty());
    ASSERT_TRUE(controller.redo(&error));
    EXPECT_EQ(controller.projectFilename(),file);
    EXPECT_TRUE(controller.isDirty());
    ASSERT_TRUE(controller.saveProject(file,store,&error)) << error.toStdString();
    EXPECT_FALSE(controller.isDirty());
  }
  DocumentController reopened;
  ASSERT_TRUE(reopened.openProject(file,store,&error)) << error.toStdString();
  reopened.setLayerResultContext(result);
  EXPECT_EQ(queryViewSelection(inspectView(reopened),ViewFilter{{},true}).size(),2u);
  ASSERT_TRUE(reopened.setPartDemand(part,3));
  EXPECT_FALSE(inspectView(reopened).available());
  const auto staleFile=QDir(directory).absoluteFilePath("stale.ltcp");
  ASSERT_TRUE(reopened.saveProject(staleFile,store,&error)) << error.toStdString();
  DocumentController stale;
  ASSERT_TRUE(stale.openProject(staleFile,store,&error)) << error.toStdString();
  EXPECT_EQ(stale.layerProject().results.back().mergeGroups.size(),1u);
  stale.setLayerResultContext(result);
  EXPECT_FALSE(inspectView(stale).available());
}

TEST(ViewPseudo, UndoRedoRejectInterveningEditsAndDifferentDocument) {
  for (bool redo : {false,true}) {
    DocumentController controller; QString error;
    ASSERT_TRUE(controller.createCircle(50,100,2));
    const auto part=controller.layerWorkspace().partId;
    ASSERT_TRUE(controller.setPartDemand(part,2));
    ASSERT_TRUE(controller.createManualStock(part,500,2,0));
    const auto result=controller.layerProject().results.back().id;
    ASSERT_TRUE(controller.placeManualResult(result,part));
    ASSERT_TRUE(controller.placeManualResult(result,part));
    const auto items=controller.layerProject().results.back().placementItems;
    auto draft=controller.prepareManualMerge(result,{items[0].id,items[1].id},&error);
    ASSERT_TRUE(draft); ASSERT_TRUE(controller.commitManualMerge(*draft,&error));
    if(redo) ASSERT_TRUE(controller.undo(&error));
    ASSERT_TRUE(controller.setPartDemand(part,3));
    const auto before=controller.layerProject();
    EXPECT_FALSE(redo?controller.redo(&error):controller.undo(&error));
    EXPECT_EQ(controller.layerProject(),before);
    ASSERT_TRUE(controller.newProject(true,&error));
    const auto empty=controller.layerProject();
    EXPECT_FALSE(redo?controller.redo(&error):controller.undo(&error));
    EXPECT_EQ(controller.layerProject(),empty);
  }
}

TEST(ViewPseudo, ProducerRejectsActualNonAxialOrAngledSourceGeometry) {
  for(bool angled:{false,true}) {
    DocumentController controller; QString error;
    ASSERT_TRUE(controller.createCircle(50,100,2));
    const auto part=controller.layerWorkspace().partId;
    ASSERT_TRUE(controller.setPartDemand(part,2));
    ASSERT_TRUE(controller.createManualStock(part,500,2,0));
    const auto result=controller.layerProject().results.back().id;
    ASSERT_TRUE(controller.placeManualResult(result,part));
    ASSERT_TRUE(controller.placeManualResult(result,part));
    const auto items=controller.layerProject().results.back().placementItems;
    auto& cutoff=controller.docMutable().features.features.front();
    if(angled)cutoff.type=FeatureType::AngledEndCut;
    else cutoff.boundary3D.points.front().x+=1;
    const auto before=controller.layerProject();
    EXPECT_FALSE(controller.prepareManualMerge(result,{items[0].id,items[1].id},&error));
    EXPECT_EQ(controller.layerProject(),before);
  }
}
