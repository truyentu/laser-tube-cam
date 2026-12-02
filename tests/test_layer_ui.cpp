#include <QApplication>
#include "qt_crt_trace.h"
#include <QListWidget>
#include <QComboBox>
#include <QCheckBox>
#include <QFile>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QTemporaryDir>
#include <QToolButton>
#include <QTextDocument>
#include <QTableWidget>
#include <QMouseEvent>
#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <ui/DocumentController.h>
#include <ui/dialogs/LayerDialogs.h>
#include <ui/dialogs/StandardPartDialog.h>
#include <ui/dialogs/ProfileSteelDialog.h>
#include <ui/dialogs/ManageProcessLabelsDialog.h>
#include <ui/dialogs/ImportLayerDialog.h>
#include <ui/dialogs/ResultExportDialog.h>
#include <QTextEdit>
#include <ui/ProjectSessionFlow.h>
#include <ui/PartsListWidget.h>
#include <ui/NestingResultsWidget.h>
#include <ui/LogWidget.h>
#include <ui/PlacementStripWidget.h>
#include <ui/RibbonToolbar.h>
#include <QMenu>
#include <QTimer>
#include <QEventLoop>
#include <core/result_scene.h>
#include <io/QtAtomicFileStore.h>
#include <limits>
using namespace ltc;
TEST(Wave1BUi, ProfileWizardValidationCancelAndAtomicUndo) {
  for(int kind=0;kind<3;++kind) {
    DocumentController c;QString error;ProfileSteelDialog d(c);
    auto *profile=d.findChild<QComboBox*>("steelProfile");ASSERT_NE(profile,nullptr);profile->setCurrentIndex(kind);
    d.findChild<QLineEdit*>("steelWall")->setText("200");d.findChild<QPushButton*>("steelNext")->click();
    EXPECT_TRUE(c.doc().library.empty());EXPECT_FALSE(d.findChild<QLabel*>("steelError")->text().isEmpty());
    d.findChild<QLineEdit*>("steelWall")->setText(kind==2?"8":"5");d.findChild<QPushButton*>("steelNext")->click();
    d.findChild<QLineEdit*>("steelLength")->setText("250");d.findChild<QLineEdit*>("steelLeftAngle")->setText("30");
    d.findChild<QPushButton*>("steelNext")->click();ASSERT_EQ(c.doc().library.size(),1u);
    EXPECT_TRUE(c.doc().profile.isOpenProfile());EXPECT_EQ(c.doc().features.features.size(),kind==2?6:2);
    ASSERT_TRUE(c.undo(&error))<<error.toStdString();EXPECT_TRUE(c.doc().library.empty());
    ProfileSteelDialog cancel(c);cancel.reject();EXPECT_TRUE(c.doc().library.empty());
  }
  DocumentController c;StandardPartDialog standard(c);int profiles=0;
  for(auto *button:standard.findChildren<QPushButton*>())if(button->objectName().startsWith("profile"))++profiles;
  EXPECT_EQ(profiles,5);
}
TEST(Wave1BUi, ProcessLabelsStagingDifferentiationStaleAndUndo) {
  DocumentController c;QString error;PartDrawSpec s;s.profile.type=ProfileType::Angle;s.profile.width=80;s.profile.height=60;s.profile.wallThickness=5;s.profile.length=200;
  ASSERT_TRUE(c.createStandardPart(s,&error));ASSERT_TRUE(c.autoNest(NestScope::All,{},1000,2,0,&error));
  const auto before=c.captureProject().project;ManageProcessLabelsDialog cancel(c);
  cancel.findChild<QRadioButton*>("labelsCustom")->click();cancel.reject();EXPECT_EQ(c.captureProject().project,before);
  ASSERT_TRUE(c.applyProcessDifferentiation(&error))<<error.toStdString();EXPECT_EQ(c.doc().features.features.size(),6u);
  EXPECT_TRUE(c.layerProject().results[0].stale.contains("TopologyChanged"));
  const auto revision=c.layerProject().contentRevision;EXPECT_FALSE(c.applyProcessDifferentiation(&error));EXPECT_EQ(c.layerProject().contentRevision,revision);
  ASSERT_TRUE(c.undo(&error));EXPECT_EQ(c.captureProject().project,before);
  ManageProcessLabelsDialog confirm(c);confirm.findChild<QRadioButton*>("labelsCustom")->click();
  confirm.findChild<QLineEdit*>("labelsN")->setText("3");confirm.findChild<QPushButton*>("labelsConfirm")->click();
  EXPECT_TRUE(c.doc().processLabels.hBeamCustom);EXPECT_DOUBLE_EQ(c.doc().processLabels.hBeamCoeffN,3);
}
TEST(LayerUi, BasicCraftControllerIsolatesSourcesAndRetainsSnapshotAndRevisions) {
  DocumentController c;QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));const auto a=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createCircle(100,200,2,&error));const auto b=c.layerWorkspace().partId;
  ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error));
  ASSERT_TRUE(c.activatePart(a));c.selectAllFeatures();
  const auto before=c.captureSnapshot();const auto selection=c.selectedFeatureIds();
  auto draft=c.beginCraft(CraftOperation::Compensation);
  std::get<CompensationIntent>(draft.request.settings).distance=.2;
  EXPECT_EQ(c.previewCraftDraft(draft).changed,2u);EXPECT_EQ(c.layerProject(),before.document.layerProject);
  auto result=c.commitCraft(draft);EXPECT_EQ(result.changed,2u);
  EXPECT_EQ(c.layerProject().parts[0].craftRevision,1u);EXPECT_EQ(c.layerProject().parts[1].craftRevision,0u);
  EXPECT_EQ(c.layerProject().contentRevision,before.document.layerProject.contentRevision+1);
  EXPECT_TRUE(c.layerProject().results[0].stale.contains("CraftChanged"));
  EXPECT_TRUE(c.doc().library[1].craft.contours.empty());EXPECT_EQ(c.selectedFeatureIds(),selection);
  ASSERT_TRUE(c.retainSnapshot("craft.review.json",&error));const auto saved=c.captureSnapshot();
  EXPECT_TRUE(c.isDirty());draft=c.beginCraft(CraftOperation::Compensation);
  EXPECT_EQ(c.commitCraft(draft).changed,0u);EXPECT_TRUE(c.isDirty());
  ASSERT_TRUE(c.activatePart(b));auto lead=c.beginCraft(CraftOperation::Lead);
  EXPECT_EQ(c.commitCraft(lead).changed,2u);ASSERT_TRUE(c.activatePart(a));
  EXPECT_NEAR(std::get<CompensationIntent>(c.beginCraft(CraftOperation::Compensation).request.settings).distance,.2,1e-10);
  EXPECT_THROW(c.commitCraft(draft),LayerError);
  ASSERT_TRUE(c.openRetainedSnapshot(&error));EXPECT_EQ(c.doc().library[0].craft,saved.document.library[0].craft);
  EXPECT_TRUE(c.doc().library[1].craft.contours.empty());EXPECT_TRUE(c.isDirty());
  auto invalid=c.captureSnapshot();invalid.document.library[0].craft.contours["999"].lead=LeadIntent{};
  const auto current=c.captureSnapshot();EXPECT_FALSE(c.restoreSnapshot(invalid,&error));
  EXPECT_EQ(c.layerProject(),current.document.layerProject);EXPECT_EQ(c.doc().library[0].craft,current.document.library[0].craft);
}
TEST(LayerUi, BasicCraftControllerRejectsEmptyResultBusyAndSelectionChange) {
  DocumentController c;QString error;EXPECT_FALSE(c.canUseBasicCraft());
  EXPECT_THROW(c.beginCraft(CraftOperation::Lead),LayerError);
  ASSERT_TRUE(c.createCircle(100,100,2,&error));c.selectAllFeatures();
  auto draft=c.beginCraft(CraftOperation::Microjoint);auto before=c.captureSnapshot();
  c.clearSelection();EXPECT_THROW(c.commitCraft(draft),LayerError);
  EXPECT_EQ(c.layerProject(),before.document.layerProject);EXPECT_TRUE(c.doc().library[0].craft.contours.empty());
  c.selectAllFeatures();draft=c.beginCraft(CraftOperation::Lead);c.setPlaybackBusy(true);
  EXPECT_FALSE(c.canUseBasicCraft());EXPECT_THROW(c.commitCraft(draft),LayerError);
  c.setPlaybackBusy(false);c.setLayerResultContext("missing");
  EXPECT_FALSE(c.canUseBasicCraft());EXPECT_THROW(c.commitCraft(draft),LayerError);
}
TEST(LayerUi, BasicCraftActionsFollowSourceAvailability) {
  RibbonToolbar ribbon;
  for(const auto &id:{"tool-start","tool-lead","tool-comp","tool-micro"}) {
    auto *action=ribbon.action(id); ASSERT_NE(action,nullptr);
    EXPECT_FALSE(action->isEnabled());
  }
  ribbon.setPartAvailable(true);
  for(const auto &id:{"tool-start","tool-lead","tool-comp","tool-micro"})
    EXPECT_TRUE(ribbon.action(id)->isEnabled()) << id;
  ribbon.setPartAvailable(false);
  for(const auto &id:{"tool-start","tool-lead","tool-comp","tool-micro"})
    EXPECT_FALSE(ribbon.action(id)->isEnabled());
}
TEST(LayerUi, CenteredMenusExposeDistinctNativeCaptureTitles) {
  RibbonToolbar ribbon;
  EXPECT_EQ(ribbon.displayAction()->menu()->windowTitle(),"Display");
  EXPECT_EQ(ribbon.action("tool-view")->menu()->windowTitle(),"View");
}
TEST(LayerUi, CenteredDisplayMenuStaysOpenAfterOpeningMouseRelease) {
  QWidget owner;owner.resize(1366,768);
  RibbonToolbar ribbon(&owner);ribbon.resize(1366,105);owner.show();
  QApplication::processEvents();
  auto *button=ribbon.findChild<QToolButton*>("tool-display");ASSERT_NE(button,nullptr);
  auto *menu=ribbon.displayAction()->menu();
  const auto global=button->mapToGlobal(button->rect().center());
  bool visibleAfterRelease=false;
  QTimer::singleShot(15,[&]{
    QWidget *target=QApplication::activePopupWidget();if(!target)target=button;
    QMouseEvent release(QEvent::MouseButtonRelease,target->mapFromGlobal(global),global,
                        Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    QApplication::sendEvent(target,&release);
  });
  QTimer::singleShot(40,[&]{visibleAfterRelease=menu->isVisible();menu->close();});
  QMouseEvent press(QEvent::MouseButtonPress,button->rect().center(),global,
                     Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
  QApplication::sendEvent(button,&press);
  QEventLoop loop;QTimer::singleShot(65,&loop,&QEventLoop::quit);loop.exec();
  EXPECT_TRUE(visibleAfterRelease);
}
TEST(LayerUi, ViewMenuOffersEveryApprovedPresetAndDispatchesOnlyChosenAction) {
  RibbonToolbar ribbon; ribbon.setPartAvailable(true);
  auto *menu=ribbon.action("tool-view")->menu(); ASSERT_NE(menu,nullptr);
  const QStringList ids{"view-front","view-rear","view-left","view-right",
                        "view-top","view-bottom","view-full"};
  const QStringList labels{"Front view","Rear view","Left view","Right view",
                           "Top view","Bottom view","Full view"};
  QStringList dispatched;
  for(int i=0;i<ids.size();++i) {
    auto *action=ribbon.action(ids[i]); ASSERT_NE(action,nullptr) << ids[i].toStdString();
    EXPECT_EQ(action->text(),labels[i]); EXPECT_TRUE(menu->actions().contains(action));
    EXPECT_TRUE(action->isEnabled());
    QObject::connect(action,&QAction::triggered,[&,id=ids[i]]{dispatched<<id;});
  }
  ribbon.action("view-top")->trigger();
  EXPECT_EQ(dispatched,QStringList{"view-top"});
  menu->close(); EXPECT_EQ(dispatched,QStringList{"view-top"});
}
TEST(LayerUi, DisplayChoicesAreIndependentAndMenuCloseDoesNotToggleThem) {
  RibbonToolbar ribbon;
  auto *menu=ribbon.displayAction()->menu(); ASSERT_NE(menu,nullptr);
  auto *serial=ribbon.action("display-serial");
  auto *starts=ribbon.action("display-starts");
  auto *axes=ribbon.action("display-axes");
  ASSERT_NE(serial,nullptr);ASSERT_NE(starts,nullptr);ASSERT_NE(axes,nullptr);
  EXPECT_EQ(serial->text(),"Serial number");EXPECT_EQ(starts->text(),"Path starting");
  EXPECT_EQ(axes->text(),"Origin display coordinate system");
  for(auto *action:{serial,starts,axes}) {EXPECT_TRUE(action->isCheckable());EXPECT_TRUE(action->isChecked());}
  int toggles=0;QObject::connect(serial,&QAction::toggled,[&](bool){++toggles;});
  serial->trigger(); EXPECT_FALSE(serial->isChecked());
  EXPECT_TRUE(starts->isChecked());EXPECT_TRUE(axes->isChecked());
  menu->close();EXPECT_EQ(toggles,1);
  serial->trigger();EXPECT_TRUE(serial->isChecked());EXPECT_EQ(toggles,2);
}

TEST(ResultScene, MixedSourcesUseResultIdentityAndStockCoordinatesReadOnly) {
  DocumentController c; QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));const auto a=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createCircle(100,200,2,&error));const auto b=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createCircle(80,200,2,&error)); // unrelated active source
  ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,10,&error));
  const auto &result=c.layerProject().results.front();
  const auto before=c.captureSnapshot();
  std::string reason;const auto scene=buildResultScene(c.doc(),result.id,&reason);
  ASSERT_TRUE(scene.has_value()) << reason;
  ASSERT_EQ(scene->placements.size(),2u);
  EXPECT_EQ(scene->placements[0].partId,a);EXPECT_EQ(scene->placements[1].partId,b);
  EXPECT_DOUBLE_EQ(scene->profile.outerRadius,50);
  EXPECT_DOUBLE_EQ(scene->stock.lengthMm,6000);EXPECT_DOUBLE_EQ(scene->stock.usedSpanMm,302);
  EXPECT_DOUBLE_EQ(scene->placements[1].offsetMm,102);
  EXPECT_DOUBLE_EQ(scene->placements[1].contours[0].boundary.points[0].x,102);
  EXPECT_EQ(scene->placements[1].contours[0].id,result.placementItems[1].id+"/1");
  EXPECT_EQ(scene->placements[1].contours[0].ordinal,3);
  EXPECT_LT(scene->displayLengthMm,6000);EXPECT_GT(scene->displayLengthMm,302);
  EXPECT_EQ(c.layerProject(),before.document.layerProject);
  EXPECT_EQ(c.layerWorkspace().partId,before.currentPartId);
  EXPECT_DOUBLE_EQ(c.doc().library[1].features.features[0].boundary3D.points[0].x,0);
}
TEST(ResultScene, EmptyStockResolvesAnchorAndRepeatsAreOnePattern) {
  DocumentController c;QString error;ASSERT_TRUE(c.createCircle(100,100,2,&error));
  const auto part=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createManualStock(part,6000,2,10,&error));
  const auto id=c.layerProject().results.back().id;
  auto scene=buildResultScene(c.doc(),id);ASSERT_TRUE(scene);
  EXPECT_TRUE(scene->placements.empty());EXPECT_DOUBLE_EQ(scene->profile.outerRadius,50);
  EXPECT_DOUBLE_EQ(scene->displayLengthMm,6000);
  ASSERT_TRUE(c.setPartDemand(part,2));
  ASSERT_TRUE(c.autoNest(NestScope::All,{},150,2,0,&error));
  scene=buildResultScene(c.doc(),c.layerProject().results.back().id);ASSERT_TRUE(scene);
  EXPECT_EQ(scene->stock.repeats,2);EXPECT_EQ(scene->placements.size(),1u);
}
TEST(ResultScene, PlacementMovesRemovalAndRotationRefreshStableSourceContours) {
  DocumentController c;QString error;ASSERT_TRUE(c.createCircle(100,100,2,&error));
  ASSERT_TRUE(c.createCircle(100,200,2,&error));
  ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error));
  const auto id=c.layerProject().results[0].id;
  const auto first=c.layerProject().results[0].placementItems[0].id;
  ASSERT_TRUE(c.setResultLocked(id,true,&error));
  ASSERT_TRUE(c.moveManualPlacement(id,first,1,&error));
  auto scene=buildResultScene(c.doc(),id);ASSERT_TRUE(scene);
  EXPECT_EQ(scene->placements[1].id,first);EXPECT_DOUBLE_EQ(scene->placements[1].offsetMm,202);
  ASSERT_TRUE(c.rotateManualPlacement(id,first,90,&error));
  scene=buildResultScene(c.doc(),id);ASSERT_TRUE(scene);
  const auto &point=scene->placements[1].contours[0].boundary.points[0];
  EXPECT_NEAR(point.x,202,1e-7);EXPECT_NEAR(point.y,0,1e-7);EXPECT_NEAR(point.z,50,1e-7);
  ASSERT_TRUE(c.removeManualPlacement(id,first,&error));
  scene=buildResultScene(c.doc(),id);ASSERT_TRUE(scene);
  EXPECT_EQ(scene->placements.size(),1u);EXPECT_DOUBLE_EQ(scene->stock.usedSpanMm,200);
  EXPECT_TRUE(c.layerProject().results[0].locked);
}
TEST(ResultScene, RejectsStaleMissingOrInvalidGeometryWithoutPartialFallback) {
  DocumentController c;QString error;ASSERT_TRUE(c.createCircle(100,100,2,&error));
  ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error));
  const auto id=c.layerProject().results[0].id;const auto doc=c.doc();std::string reason;
  auto invalid=doc;invalid.layerProject.results[0].stale.insert("DemandChanged");
  EXPECT_FALSE(buildResultScene(invalid,id,&reason));EXPECT_NE(reason.find("stale"),std::string::npos);
  invalid=doc;invalid.library.clear();EXPECT_FALSE(buildResultScene(invalid,id,&reason));
  invalid=doc;invalid.library[0].features.features.clear();EXPECT_FALSE(buildResultScene(invalid,id,&reason));
  invalid=doc;invalid.library[0].features.features[0].boundary3D.points.clear();EXPECT_FALSE(buildResultScene(invalid,id,&reason));
  invalid=doc;invalid.library[0].profile.length=200;EXPECT_FALSE(buildResultScene(invalid,id,&reason));
  invalid=doc;invalid.library[0].profile.length=std::numeric_limits<double>::quiet_NaN();EXPECT_FALSE(buildResultScene(invalid,id,&reason));
  invalid=doc;invalid.library[0].profile.outerRadius=40;EXPECT_FALSE(buildResultScene(invalid,id,&reason));
  invalid=doc;invalid.layerProject.results[0].stock.reset();EXPECT_FALSE(buildResultScene(invalid,id,&reason));
  EXPECT_FALSE(buildResultScene(doc,"missing",&reason));
}
namespace {
void seed(DocumentController &c) {
  auto &p = c.docMutable().layerProject;
  p.parts = {{"pA",
              1,
              0,
              {{"1", ContourKind::Cutoff, layerId(1)},
               {"2", ContourKind::Hole, layerId(2)},
               {"3", ContourKind::Mark, layerId(8)}}}};
  CutFeature f;
  f.id = 1;
  c.docMutable().features.features = {f};
  c.setLayerPartContext();
  c.selectFeature(1);
}
template <class T> T *control(QWidget &w, const char *name) {
  return w.findChild<T *>(name);
}
} // namespace
namespace {
QString contextText(PartsListWidget &widget) {
  QString content;
  auto *context = widget.findChild<QWidget *>("currentContext");
  for (auto *label : context->findChildren<QLabel *>()) {
    QTextDocument text;
    text.setHtml(label->text());
    content += text.toPlainText() + "\n";
  }
  return content;
}
}
TEST(LayerUi, PartContextUsesSelectedLayerReadinessAndStableIdentity) {
  DocumentController c;
  seed(c);
  CutFeature second; second.id = 2;
  c.docMutable().features.features.push_back(second);
  c.selectFeature(2);
  PartsListWidget widget;
  widget.setDocument(c.doc());
  widget.setLayerContext(c.layerProject(), c.layerWorkspace());
  const auto content = contextText(widget);
  EXPECT_TRUE(content.contains("Part context · no result selected")) << content.toStdString();
  EXPECT_TRUE(content.contains("1 selected · 3 source contours"));
  EXPECT_TRUE(content.contains("1 · cutoff")); // preserve source identity
  EXPECT_TRUE(content.contains("Part pA · Craft revision 0"));
  EXPECT_TRUE(content.contains("L2 · Preview unavailable · Not set:"));
}
TEST(LayerUi, LibraryStockAndPlaceToolsRespectLiveContextGuards) {
  DocumentController c; QString error; PartsListWidget widget;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));
  const auto partId=c.layerWorkspace().partId;
  widget.setDocument(c.doc());widget.setLayerContext(c.layerProject(),c.layerWorkspace());
  auto *stock=control<QToolButton>(widget,"newManualStock");
  auto *place=control<QToolButton>(widget,"placeCheckedPart");
  ASSERT_NE(stock,nullptr); ASSERT_NE(place,nullptr);
  QString stockRoute,placeRoute;
  QObject::connect(&widget,&PartsListWidget::manualStockRequested,[&](const QString &id){stockRoute=id;});
  QObject::connect(&widget,&PartsListWidget::placeCurrentRequested,[&](const QString &id){placeRoute=id;});
  EXPECT_TRUE(stock->isEnabled()); EXPECT_FALSE(place->isEnabled());
  stock->click();EXPECT_EQ(stockRoute,QString::fromStdString(partId));
  ASSERT_TRUE(c.createManualStock(partId,6000,2,0,&error));
  c.setLayerResultContext(c.layerProject().results.back().id);
  widget.setLayerContext(c.layerProject(),c.layerWorkspace());
  EXPECT_TRUE(stock->isEnabled()); EXPECT_TRUE(place->isEnabled());
  place->click();EXPECT_EQ(placeRoute,QString::fromStdString(c.layerWorkspace().resultId));
  c.docMutable().layerProject.results[0].locked=true;
  widget.setLayerContext(c.layerProject(),c.layerWorkspace());EXPECT_TRUE(place->isEnabled());
  c.docMutable().layerProject.results[0].locked=false;
  c.docMutable().layerProject.results[0].stale.insert("DemandChanged");
  widget.setLayerContext(c.layerProject(),c.layerWorkspace());EXPECT_FALSE(place->isEnabled());
  auto busy=c.layerWorkspace();busy.busy=true;
  widget.setLayerContext(c.layerProject(),busy);
  EXPECT_FALSE(stock->isEnabled());EXPECT_FALSE(place->isEnabled());
  ASSERT_TRUE(c.newProject(true));
  widget.setDocument(c.doc());widget.setLayerContext(c.layerProject(),c.layerWorkspace());
  EXPECT_FALSE(stock->isEnabled());EXPECT_FALSE(place->isEnabled());
}
TEST(LayerUi, NestValidationBannerDoesNotCoverApprovedControls) {
  DocumentController c; QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));
  NestDialog dialog(c,{},nullptr);
  control<QDoubleSpinBox>(dialog,"nestTail")->setValue(6000);
  control<QPushButton>(dialog,"nestConfirm")->click();
  auto *banner=control<QLabel>(dialog,"nestError");
  auto *tail=control<QWidget>(dialog,"nestTailPlacement");
  auto *common=control<QWidget>(dialog,"nestCommonLine");
  ASSERT_NE(banner,nullptr);ASSERT_NE(tail,nullptr);ASSERT_NE(common,nullptr);
  EXPECT_EQ(dialog.size(),QSize(820,556));
  EXPECT_GT(banner->geometry().top(),tail->geometry().bottom());
  EXPECT_GT(banner->geometry().top(),common->geometry().bottom());
  auto *confirm=control<QPushButton>(dialog,"nestConfirm");
  EXPECT_GT(confirm->mapTo(&dialog,QPoint()).y(),banner->geometry().bottom());
}
TEST(LayerUi, LibraryShowsThreeCardsAndCountsUnplacedDemandFromResults) {
  DocumentController c; QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));
  const auto firstId=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createCircle(60,100,2,&error));
  ASSERT_TRUE(c.createCircle(50,200,2,&error));
  auto &rectangle=c.docMutable().library[1];
  rectangle.profile.type=ProfileType::Rectangular;rectangle.profile.width=80;rectangle.profile.height=40;
  ASSERT_TRUE(c.setPartDemand(firstId,3));
  ASSERT_TRUE(c.createManualStock(firstId,6000,2,0,&error));
  ASSERT_TRUE(c.placeManualResult(c.layerProject().results.back().id,firstId,&error));
  PartsListWidget widget;widget.setDocument(c.doc());
  EXPECT_EQ(control<QScrollArea>(widget,"partList")->height(),315);
  auto rows=widget.findChildren<QWidget*>("partRow");ASSERT_EQ(rows.size(),3);
  bool remaining=false,rectangular=false,unplaced=false;
  for(auto *row:rows) for(auto *caption:row->findChildren<QLabel*>()) {
    if(row->property("partId").toString()==QString::fromStdString(firstId))remaining|=caption->text()=="2 unplaced / 3 requested";
    rectangular|=caption->text().contains("Rectangle W80");
    unplaced|=caption->text()=="1 unplaced / 1 requested";
  }
  EXPECT_TRUE(remaining);EXPECT_TRUE(rectangular);EXPECT_TRUE(unplaced);
}
TEST(LayerUi, PlacementStripShowsFreshControlsImmediatelyAndEmitsStableIdentity) {
  DocumentController c;QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));const auto partId=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createManualStock(partId,6000,2,0,&error));const auto id=c.layerProject().results.back().id;
  ASSERT_TRUE(c.placeManualResult(id,partId,&error));c.setLayerResultContext(id);
  PlacementStripWidget strip;strip.resize(915,26);strip.show();QApplication::processEvents();
  QString resultId,placementId;
  QObject::connect(&strip,&PlacementStripWidget::placementRequested,[&](const QString &r,const QString &p){resultId=r;placementId=p;});
  strip.setContext(c.layerProject(),c.layerWorkspace());
  auto *button=control<QPushButton>(strip,"placement-1");ASSERT_NE(button,nullptr);
  EXPECT_FALSE(button->isHidden());EXPECT_TRUE(strip.rect().contains(button->geometry()));
  button->click();EXPECT_EQ(resultId,QString::fromStdString(id));
  EXPECT_EQ(placementId,QString::fromStdString(c.layerProject().results[0].placementItems[0].id));
  c.docMutable().layerProject.results[0].locked=true;strip.setContext(c.layerProject(),c.layerWorkspace());
  EXPECT_TRUE(control<QPushButton>(strip,"placement-1")->isEnabled());
}
TEST(LayerUi, ManualStockConfirmMakesAppendedStockCurrentForPlace) {
  DocumentController c;seed(c);
  const auto revision=c.layerProject().contentRevision;
  ManualStockDialog dialog(c,"pA",nullptr);
  control<QPushButton>(dialog,"manualStockConfirm")->click();
  ASSERT_EQ(c.layerProject().results.size(),1u);
  EXPECT_EQ(dialog.result(),QDialog::Accepted);
  EXPECT_TRUE(c.layerWorkspace().resultContext);
  EXPECT_EQ(c.layerWorkspace().resultId,c.layerProject().results.back().id);
  EXPECT_EQ(c.layerProject().contentRevision,revision+1);
}
TEST(LayerUi, ResultContextHasPlacementOrderAndNoSourceSelectionOrBindings) {
  DocumentController c;
  seed(c);
  c.docMutable().layerProject.results = {{"rB", {"pA"}, false, {"1", "2", "3"}, 2, {}}};
  c.setLayerResultContext("rB");
  PartsListWidget widget;
  widget.setDocument(c.doc());
  widget.setLayerContext(c.layerProject(), c.layerWorkspace());
  const auto content = contextText(widget);
  EXPECT_TRUE(content.contains("2 placements / stock")) << content.toStdString();
  EXPECT_TRUE(content.contains("Order: 1 → 2 → 3"));
  EXPECT_TRUE(content.contains("No source contour selection"));
  EXPECT_TRUE(content.contains("Result rB · Fresh"));
  EXPECT_FALSE(content.contains("1 · cutoff"));
  EXPECT_FALSE(content.contains("1 selected"));
  auto *exportCurrent=control<QPushButton>(widget,"contextExportCurrent");
  auto *sortCurrent=control<QPushButton>(widget,"contextSortCurrent");
  auto *placePart=control<QPushButton>(widget,"contextPlacePart");
  ASSERT_NE(exportCurrent,nullptr);
  ASSERT_NE(sortCurrent,nullptr);
  ASSERT_NE(placePart,nullptr);
  EXPECT_TRUE(exportCurrent->isEnabled());
  EXPECT_TRUE(sortCurrent->isEnabled());
  EXPECT_FALSE(exportCurrent->isHidden());
  EXPECT_FALSE(sortCurrent->isHidden());
  EXPECT_FALSE(placePart->isHidden());
  QApplication::processEvents();
  EXPECT_GT(placePart->geometry().top(), exportCurrent->geometry().bottom());
  c.docMutable().layerProject.results[0].stale.insert("DemandChanged");
  widget.setLayerContext(c.layerProject(), c.layerWorkspace());
  EXPECT_FALSE(exportCurrent->isEnabled());
  EXPECT_FALSE(sortCurrent->isEnabled());
  c.setLayerPartContext();
  widget.setLayerContext(c.layerProject(),c.layerWorkspace());
  EXPECT_TRUE(exportCurrent->isHidden());
  EXPECT_TRUE(sortCurrent->isHidden());
}
TEST(LayerUi, ResultContextShowsProducerStockAccountingWithoutInventingMissingValues) {
  DocumentController c; seed(c);
  c.docMutable().layerProject.results = {{"rB", {"pA"}, false, {"1", "2", "3"}, 2, {}}};
  auto &result=c.docMutable().layerProject.results.front();
  result.stock=ResultStock{"Circle D100",3,6000,2,10,202};
  c.setLayerResultContext("rB");
  PartsListWidget widget;
  widget.setDocument(c.doc());widget.setLayerContext(c.layerProject(),c.layerWorkspace());
  const auto before=c.layerProject();
  auto content=contextText(widget);
  EXPECT_TRUE(content.contains("3 stock repeats"));
  EXPECT_TRUE(content.contains("Reserved tail: 10 mm")) << content.toStdString();
  EXPECT_TRUE(content.contains("Remnant includes reserved tail"));
  EXPECT_TRUE(content.contains("Used span: 202 mm (includes spacing)"));
  EXPECT_EQ(c.layerProject(),before);
  result.stock.reset();widget.setLayerContext(c.layerProject(),c.layerWorkspace());
  content=contextText(widget);
  EXPECT_TRUE(content.contains("Stock repeats unavailable"));
  EXPECT_TRUE(content.contains("Stock accounting unavailable"));
  EXPECT_FALSE(content.contains("Reserved tail: 10 mm"));
  EXPECT_FALSE(content.contains("Used span: 202 mm"));
}
TEST(LayerUi, ResultContextUsesContourOrdinalsWhileKeepingProducerOrderIdentity) {
  DocumentController c; QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));
  const auto partId=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createManualStock(partId,6000,2,0,&error));
  const auto resultId=c.layerProject().results.back().id;
  ASSERT_TRUE(c.placeManualResult(resultId,partId,&error));
  auto reversed=c.layerProject().results.back().order;
  std::reverse(reversed.begin(),reversed.end());
  ASSERT_TRUE(c.sortResult(resultId,reversed,&error));
  c.setLayerResultContext(resultId);
  const auto before=c.layerProject();
  PartsListWidget widget;
  widget.setDocument(c.doc());widget.setLayerContext(c.layerProject(),c.layerWorkspace());
  auto *summary=control<QLabel>(widget,"contextSummary");ASSERT_NE(summary,nullptr);
  EXPECT_TRUE(summary->text().contains("Order: 2 → 1")) << summary->text().toStdString();
  EXPECT_FALSE(summary->text().contains("-placement-"));
  EXPECT_EQ(c.layerProject(),before);
  EXPECT_EQ(c.layerProject().results.back().order,reversed);
}
TEST(LayerUi, IdentityDisclosureCanCollapseAndSurvivesContextRefresh) {
  DocumentController c;
  seed(c);
  PartsListWidget widget;
  widget.setDocument(c.doc());
  widget.setLayerContext(c.layerProject(), c.layerWorkspace());
  auto *disclosure = control<QToolButton>(widget, "contextIdentityToggle");
  auto *identity = control<QLabel>(widget, "contextIdentity");
  ASSERT_NE(disclosure, nullptr);
  ASSERT_NE(identity, nullptr);
  EXPECT_TRUE(disclosure->isChecked());
  EXPECT_FALSE(identity->isHidden());
  disclosure->click();
  EXPECT_TRUE(identity->isHidden());
  widget.setLayerContext(c.layerProject(), c.layerWorkspace());
  EXPECT_FALSE(disclosure->isChecked());
  EXPECT_TRUE(identity->isHidden());
  disclosure->click();
  EXPECT_FALSE(identity->isHidden());
  EXPECT_TRUE(identity->text().contains("Craft revision 0"));
  EXPECT_EQ(c.layerProject().parts.front().craftRevision, 0);
}
TEST(LayerUi, EmptyLibraryKeepsContextVisibleAndDropsOldPart) {
  DocumentController c;
  PartsListWidget widget;
  widget.resize(298,613);
  widget.show();
  widget.setLayerContext(c.layerProject(),c.layerWorkspace());
  QApplication::processEvents();
  auto* context=control<QWidget>(widget,"currentContext");
  ASSERT_NE(context,nullptr);
  EXPECT_TRUE(context->isVisibleTo(&widget));
  EXPECT_TRUE(contextText(widget).contains("No source part"));
  EXPECT_TRUE(contextText(widget).contains("No source contour selection"));
  EXPECT_TRUE(contextText(widget).contains("Activate a source part to assign layers"));
  seed(c);
  widget.setReviewPresentation(false);
  widget.setLayerContext(c.layerProject(),c.layerWorkspace());
  widget.clearParts();
  c.docMutable().layerProject.parts.clear();
  c.clearSelection();
  widget.setLayerContext(c.layerProject(),c.layerWorkspace());
  QApplication::processEvents();
  EXPECT_TRUE(context->isVisibleTo(&widget));
  EXPECT_TRUE(contextText(widget).contains("No part"));
  EXPECT_FALSE(contextText(widget).contains("Part pA"));
  EXPECT_TRUE(widget.findChildren<QWidget*>("partRow").isEmpty());
}
TEST(LayerUi, RowSwitchAndCancelDiscardWholeDraft) {
  QWidget owner;
  owner.resize(1366, 768);
  DocumentController c;
  seed(c);
  auto before = c.layerProject();
  ProjectLayersDialog d(c, &owner);
  control<QLineEdit>(d, "layerName")->setText("Draft two");
  control<QPushButton>(d, "layerRow3")->click();
  control<QLineEdit>(d, "layerName")->setText("Draft three");
  control<QPushButton>(d, "layerRow2")->click();
  EXPECT_EQ(control<QLineEdit>(d, "layerName")->text(), "Draft two");
  control<QPushButton>(d, "layerCancel")->click();
  EXPECT_EQ(c.layerProject(), before);
}
TEST(LayerUi, InvalidApplyStaysOpenAndValidMetadataCommitsOnce) {
  QWidget owner;
  owner.resize(1366, 768);
  DocumentController c;
  seed(c);
  ProjectLayersDialog d(c, &owner);
  d.show();
  control<QLineEdit>(d, "layerName")->clear();
  control<QPushButton>(d, "layerApply")->click();
  EXPECT_TRUE(d.isVisible());
  EXPECT_EQ(c.layerProject().contentRevision, 0u);
  auto *error = control<QLabel>(d, "layerError");
  ASSERT_TRUE(error->isVisible());
  QTextDocument guidance;
  guidance.setHtml(control<QLabel>(d, "layerImpact")->text());
  EXPECT_TRUE(guidance.toPlainText().contains(error->text()));
  EXPECT_TRUE(guidance.toPlainText().contains(
      "Name/color changes refresh labels. Process edits keep affected results and mark them stale."));
  control<QLineEdit>(d, "layerName")->setText("Fine cut");
  control<QPushButton>(d, "layerApply")->click();
  EXPECT_EQ(c.layerProject().layers[1].name, "Fine cut");
  EXPECT_EQ(c.layerProject().contentRevision, 1u);
  EXPECT_TRUE(c.isDirty());
  EXPECT_EQ(c.layerProject().parts[0].craftRevision, 0u);
}
TEST(LayerUi, IntentClearsSuggestionsAndProtectedEngraveHasNoPierce) {
  QWidget owner;
  owner.resize(1366, 768);
  DocumentController c;
  seed(c);
  ProjectLayersDialog d(c, &owner);
  control<QLineEdit>(d, "layerFeed")->setText("1200");
  control<QComboBox>(d, "layerIntent")->setCurrentIndex(1);
  EXPECT_TRUE(control<QLineEdit>(d, "layerFeed")->text().isEmpty());
  EXPECT_FALSE(control<QLineEdit>(d, "layerPierce")->isEnabled());
  control<QPushButton>(d, "layerRow8")->click();
  EXPECT_FALSE(control<QComboBox>(d, "layerIntent")->isEnabled());
  EXPECT_FALSE(control<QLineEdit>(d, "layerPierce")->isEnabled());
}
TEST(LayerUi, OverflowingIntentFieldsScrollWithoutMovingCatalogueOrFooter) {
  QWidget owner;
  owner.resize(1366, 768);
  DocumentController c;
  seed(c);
  const auto before = c.layerProject();
  ProjectLayersDialog d(c, &owner);
  d.show();
  control<QComboBox>(d, "layerIntent")->setCurrentIndex(1);
  QApplication::processEvents();
  auto *scroll = d.findChild<QScrollArea *>();
  ASSERT_NE(scroll, nullptr);
  auto *bar = scroll->verticalScrollBar();
  ASSERT_GT(bar->maximum(), 0);
  auto *name = control<QLineEdit>(d, "layerName");
  auto *footer = control<QPushButton>(d, "layerCancel");
  auto *row = control<QPushButton>(d, "layerRow2");
  const auto fieldPosition = name->mapTo(&d, QPoint());
  const auto footerPosition = footer->mapTo(&d, QPoint());
  const auto rowPosition = row->mapTo(&d, QPoint());
  bar->setValue(bar->maximum());
  QApplication::processEvents();
  EXPECT_LT(name->mapTo(&d, QPoint()).y(), fieldPosition.y());
  EXPECT_EQ(footer->mapTo(&d, QPoint()), footerPosition);
  EXPECT_EQ(row->mapTo(&d, QPoint()), rowPosition);
  name->setText("Scrolled draft");
  control<QPushButton>(d, "layerRow3")->click();
  control<QPushButton>(d, "layerRow2")->click();
  EXPECT_EQ(name->text(), "Scrolled draft");
  footer->click();
  EXPECT_EQ(c.layerProject(), before);
}
TEST(LayerUi, ResultsDestructionDoesNotInvokeExpiredReceiver) {
  // Turn a Qt lifetime assertion into a failing process exit instead of a
  // blocking MSVC Debug dialog. CTest runs this case in its own process.
  const auto previous = qInstallMessageHandler([](QtMsgType type, const QMessageLogContext &, const QString &message) {
    if (type == QtFatalMsg) {
      std::fprintf(stderr, "Qt lifetime failure: %s\n", qPrintable(message));
      std::fflush(stderr);
      std::_Exit(85);
    }
  });
  {
    NestingResultsWidget results(new LogWidget);
    results.resize(1000, 145);
    results.setReviewPresentation(false);
    results.clearResults();
    results.setReviewPresentation(true);
    // QTableWidget resets its model while its parent is being destroyed.
  }
  qInstallMessageHandler(previous);
}

TEST(LayerUi, ResultChecksAreIndependentOfCurrentRowAndCanBeToggled) {
  NestingResultsWidget results(new LogWidget);
  results.setReviewPresentation(true);
  auto *table=results.findChild<QTableWidget*>("nestingTable");
  ASSERT_NE(table,nullptr);
  EXPECT_TRUE(table->item(0,0)->flags() & Qt::ItemIsUserCheckable);
  const auto current=table->currentRow();
  table->item(0,0)->setCheckState(Qt::Checked);
  EXPECT_EQ(table->currentRow(),current);
  EXPECT_EQ(table->item(current,0)->data(Qt::UserRole).toString(),"rB");
  EXPECT_EQ(results.checkedResultIds(),QStringList{"rA"});
  const auto rect=table->visualRect(table->model()->index(0,0));
  const QPointF point(rect.left()+9,rect.top()+9);
  QMouseEvent press(QEvent::MouseButtonPress,point,point,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
  QApplication::sendEvent(table->viewport(),&press);
  QMouseEvent release(QEvent::MouseButtonRelease,point,point,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
  QApplication::sendEvent(table->viewport(),&release);
  EXPECT_TRUE(results.checkedResultIds().isEmpty());
  EXPECT_EQ(table->currentRow(),current);
}

TEST(LayerUi, ExplicitSourceContextClearsCurrentResultButKeepsChecks) {
  DocumentController c; seed(c);
  c.docMutable().layerProject.results = {
    {"rA", {"pA"}, true, {"1"}, 1, {}},
    {"rB", {"pA"}, false, {"2", "3"}, 2, {}}};
  NestingResultsWidget results(new LogWidget);
  auto *table=control<QTableWidget>(results,"nestingTable");
  results.refreshLayerState(c.layerProject(),"rB");
  ASSERT_EQ(table->currentRow(),1);
  table->item(0,0)->setCheckState(Qt::Checked);
  int selectionCommands=0,lockCommands=0;
  QObject::connect(&results,&NestingResultsWidget::resultSelected,
                   [&](int){++selectionCommands;});
  QObject::connect(&results,&NestingResultsWidget::resultLockToggled,
                   [&](const QString &,bool){++lockCommands;});
  std::reverse(c.docMutable().layerProject.results.begin(),
               c.docMutable().layerProject.results.end());
  const auto before=c.layerProject();
  results.refreshLayerState(c.layerProject());
  EXPECT_EQ(table->currentRow(),0); // preserve stable rB, not the old row index
  EXPECT_EQ(results.checkedResultIds(),QStringList{"rA"});
  results.refreshLayerState(c.layerProject(),QString()); // authoritative source context
  EXPECT_EQ(table->currentRow(),-1);
  EXPECT_TRUE(table->selectedItems().isEmpty());
  EXPECT_EQ(results.checkedResultIds(),QStringList{"rA"});
  EXPECT_EQ(table->item(1,6)->checkState(),Qt::Checked);
  results.refreshLayerState(c.layerProject(),"missing");
  EXPECT_EQ(table->currentRow(),-1);
  EXPECT_EQ(selectionCommands,0); EXPECT_EQ(lockCommands,0);
  EXPECT_EQ(c.layerProject(),before);
}

TEST(LayerUi, ResultLockCheckboxEmitsItsOwnCommandWithoutChangingCurrentRow) {
  NestingResultsWidget results(new LogWidget);results.setReviewPresentation(true);
  auto *table=control<QTableWidget>(results,"nestingTable");
  QString received;bool locked=false;
  QObject::connect(&results,&NestingResultsWidget::resultLockToggled,[&](const QString &id,bool value){received=id;locked=value;});
  auto *lock=table->item(0,6);
  EXPECT_TRUE(lock->flags()&Qt::ItemIsUserCheckable);
  const auto current=table->currentRow();
  lock->setCheckState(Qt::Unchecked);
  EXPECT_EQ(received,"rA");EXPECT_FALSE(locked);EXPECT_EQ(table->currentRow(),current);
}
TEST(LayerUi, AssignUsesCapturedSelectionAndSameTargetIsNoOp) {
  QWidget owner;
  owner.resize(1366, 768);
  DocumentController c;
  seed(c);
  AssignLayerDialog d(c, &owner);
  EXPECT_FALSE(control<QPushButton>(d, "assignApply")->isEnabled());
  control<QComboBox>(d, "assignTarget")->setCurrentIndex(1);
  EXPECT_TRUE(control<QPushButton>(d, "assignApply")->isEnabled());
  control<QPushButton>(d, "assignApply")->click();
  EXPECT_EQ(c.layerProject().parts[0].contours[0].layerId, layerId(2));
  EXPECT_EQ(c.layerProject().parts[0].craftRevision, 1u);
  EXPECT_TRUE(c.layerPreviewBlocked());
}
TEST(LayerUi, AllHoleFilterAndChangedContextCannotCommit) {
  QWidget owner;
  owner.resize(1366, 768);
  DocumentController c;
  seed(c);
  AssignLayerDialog d(c, &owner);
  d.show();
  control<QRadioButton>(d, "assignAll")->click();
  control<QComboBox>(d, "assignFilter")->setCurrentIndex(2);
  control<QComboBox>(d, "assignTarget")->setCurrentIndex(2);
  c.clearSelection();
  control<QPushButton>(d, "assignApply")->click();
  EXPECT_EQ(c.layerProject().contentRevision, 0u);
  EXPECT_TRUE(d.isVisible());
  c.setLayerResultContext("r1");
  EXPECT_FALSE(c.canAssignLayers());
  EXPECT_THROW(c.beginLayerAssign(), LayerError);
}
TEST(LayerUi, ImportRecognizesWithoutGeneratingAndPreservesCatalogue) {
  QTemporaryDir directory("debug_output/layer-import-XXXXXX");
  directory.setAutoRemove(false);
  ASSERT_TRUE(directory.isValid());
  QFile file(directory.filePath("circle.dxf"));
  ASSERT_TRUE(file.open(QIODevice::WriteOnly));
  file.write("0\nSECTION\n2\nENTITIES\n0\nLINE\n8\nCUT\n10\n0\n20\n0\n11\n10\n2"
             "1\n0\n0\nLINE\n8\nCUT\n10\n10\n20\n0\n11\n5\n21\n8\n0\nLINE\n8\nC"
             "UT\n10\n5\n20\n8\n11\n0\n21\n0\n0\nENDSEC\n0\nEOF\n");
  file.close();
  DocumentController c;
  c.docMutable().profile.outerRadius = 30;
  c.docMutable().profile.length = 1000;
  auto edit = c.beginLayerEdit();
  edit.layers[0].feed = "1200";
  c.commitLayers(edit);
  c.importDxf(file.fileName());
  ASSERT_FALSE(c.layerProject().parts.empty());
  EXPECT_TRUE(c.hasFeatures());
  EXPECT_TRUE(c.canAssignLayers());
  EXPECT_FALSE(c.hasToolpaths());
  EXPECT_TRUE(c.isDirty());
  EXPECT_TRUE(c.layerPreviewBlocked());
  EXPECT_DOUBLE_EQ(*c.layerProject().layers[0].suggested.feedMmMin, 1200.0);
  const auto oldId = c.layerProject().parts.front().id;
  const auto oldEpoch = c.layerProject().parts.front().epoch;
  auto assign = c.beginLayerAssign();
  assign.all = true;
  assign.target = layerId(2);
  c.commitAssign(assign);
  c.docMutable().layerProject.results = {{"kept", {oldId}, true, {"1"}, 1, {}}};
  const auto revision = c.layerProject().contentRevision;
  auto oldEdit = c.beginLayerEdit();
  oldEdit.layers[2].name = "Old draft";
  c.importDxf(file.fileName());
  ASSERT_EQ(c.layerProject().parts.size(), 2u);
  EXPECT_EQ(c.layerProject().parts.front().id, oldId);
  EXPECT_EQ(c.layerProject().parts.front().contours.front().layerId, layerId(2));
  EXPECT_NE(c.layerWorkspace().partId, oldId);
  EXPECT_EQ(c.layerProject().contentRevision, revision + 1);
  EXPECT_EQ(c.layerProject().parts.front().epoch, oldEpoch);
  ASSERT_EQ(c.layerProject().results.size(), 1u);
  EXPECT_TRUE(c.layerProject().results.front().locked);
  EXPECT_TRUE(c.layerProject().results.front().stale.contains("LibraryChanged"));
  const auto secondId = c.layerWorkspace().partId;
  c.selectAllFeatures();
  EXPECT_EQ(c.layerWorkspace().selected.front().partId, secondId);
  EXPECT_TRUE(c.activatePart(oldId));
  EXPECT_TRUE(c.selectedFeatureIds().empty());
  c.selectAllFeatures();
  EXPECT_EQ(c.layerWorkspace().selected.front().partId, oldId);
  EXPECT_EQ(c.layerProject().parts.front().contours.front().layerId, layerId(2));
  EXPECT_TRUE(c.layerPreviewBlocked());
  EXPECT_TRUE(c.activatePart(secondId));
  EXPECT_TRUE(c.layerPreviewBlocked()); // shared L1 suggestion remains set
  EXPECT_EQ(c.layerProject().contentRevision, revision + 1);
  EXPECT_THROW(c.commitLayers(oldEdit), LayerError);
  auto before = c.layerProject();
  c.importDxf(directory.filePath("missing.dxf"));
  EXPECT_EQ(c.layerProject(), before);
  EXPECT_EQ(c.doc().library.size(), 2u);
  EXPECT_FALSE(c.activatePart("missing"));
  EXPECT_FALSE(c.setPartDemand(oldId, -1));
  EXPECT_FALSE(c.setPartDemand(oldId, 10000));
  EXPECT_EQ(c.layerProject(), before);
  EXPECT_TRUE(c.setPartDemand(oldId, 0));
  EXPECT_EQ(c.doc().library.front().demand, 0);
  EXPECT_EQ(c.layerProject().parts.front().craftRevision, 1u);
  EXPECT_EQ(c.layerProject().contentRevision, before.contentRevision + 1);
  EXPECT_TRUE(c.setPartDemand(oldId, 0));
  EXPECT_EQ(c.layerProject().contentRevision, before.contentRevision + 1);
}
TEST(LayerUi, BusyGuardsAndGenerateIsNotSave) {
  DocumentController c;
  seed(c);
  auto edit = c.beginLayerEdit();
  edit.layers[1].name = "x";
  c.setPlaybackBusy(true);
  EXPECT_THROW(c.commitLayers(edit), LayerError);
  EXPECT_FALSE(c.canAssignLayers());
  const auto view = c.layerWorkspace().activeLayerId;
  c.setActiveViewLayer(8);
  EXPECT_EQ(c.layerWorkspace().activeLayerId, view);
  c.setPlaybackBusy(false);
  c.commitLayers(edit);
  ASSERT_TRUE(QMetaObject::invokeMethod(&c, "onPipelineComplete",
                                        Qt::DirectConnection, Q_ARG(bool, true),
                                        Q_ARG(QStringList, QStringList{})));
  EXPECT_TRUE(c.isDirty());
}
TEST(LayerUi, LibraryDemandUsesStableIdentityAfterSortAndRefresh) {
  TubeDocument doc;
  LibraryPart a; a.id="a"; a.name="Z first"; a.profile.length=500;
  LibraryPart b; b.id="b"; b.name="A second"; b.profile.length=100;
  doc.library={a,b};
  PartsListWidget widget;
  widget.setDocument(doc);
  widget.sortParts(PartsListWidget::SortByLength);
  QString target; int value=-1;
  QObject::connect(&widget,&PartsListWidget::demandChanged,[&](const QString &id,int n){target=id;value=n;});
  auto *spin=widget.findChild<QSpinBox*>("partDemand-a");
  ASSERT_NE(spin,nullptr);
  EXPECT_TRUE(spin->isEnabled());
  spin->setValue(0);
  EXPECT_EQ(target,"a"); EXPECT_EQ(value,0);
  widget.restorePartOrder();
  spin->setValue(7);
  EXPECT_EQ(target,"a"); EXPECT_EQ(value,7);
  bool summaryUpdated=false;
  for(auto *label:spin->parentWidget()->findChildren<QLabel*>())
    summaryUpdated|=label->text()=="7 unplaced / 7 requested";
  EXPECT_TRUE(summaryUpdated);
  // A direct observer can rebuild the list during the stable-ID signal.
  // The following legacy signal must use the captured identity/index safely.
  int legacyIndex=-1;
  QObject::connect(&widget,&PartsListWidget::partQuantityChanged,[&](int index,int){legacyIndex=index;});
  QObject::connect(&widget,&PartsListWidget::demandChanged,[&](const QString &id,int n){
    EXPECT_EQ(id,"a");doc.library[0].demand=n;widget.setDocument(doc);
  });
  spin->setValue(8);
  EXPECT_EQ(target,"a");EXPECT_EQ(value,8);EXPECT_EQ(legacyIndex,0);
}
TEST(LayerUi, CirclePreparationAppendsRealContoursAndNeverChains) {
  DocumentController c;
  c.setActiveViewLayer(4);
  QString error;
  EXPECT_FALSE(c.createCircle(100,100,50,&error));
  EXPECT_TRUE(c.layerProject().parts.empty());
  EXPECT_FALSE(c.isDirty());
  ASSERT_TRUE(c.createCircle(100,100,2,&error)) << error.toStdString();
  ASSERT_EQ(c.doc().library.size(),1u);
  ASSERT_FALSE(c.layerProject().parts.front().contours.empty());
  const auto original=c.layerProject().parts.front();
  for(const auto &binding:original.contours) EXPECT_EQ(binding.layerId,layerId(1));
  EXPECT_EQ(c.layerWorkspace().activeLayerId,layerId(4));
  EXPECT_FALSE(c.hasToolpaths());
  EXPECT_TRUE(c.doc().gcode.isEmpty());
  EXPECT_FALSE(c.isGenerating());
  ASSERT_TRUE(c.createCircle(60,200,2,&error)) << error.toStdString();
  ASSERT_EQ(c.doc().library.size(),2u);
  EXPECT_EQ(c.layerProject().parts.front(),original);
  EXPECT_EQ(c.doc().library.back().demand,1);
  EXPECT_TRUE(c.activatePart(original.id));
  EXPECT_DOUBLE_EQ(c.doc().profile.outerRadius,50);
  EXPECT_DOUBLE_EQ(c.doc().profile.length,100);
}
TEST(LayerUi, RealMultipartLayersKeepLocalIdsScopedAndDeduplicateStaleRevisions) {
  DocumentController c;QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));const auto a=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createCircle(100,200,2,&error));const auto b=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createCircle(80,100,2,&error));const auto other=c.layerWorkspace().partId;
  ASSERT_EQ(c.layerProject().parts[0].contours.front().localId,"1");
  ASSERT_EQ(c.layerProject().parts[1].contours.front().localId,"1");
  ASSERT_TRUE(c.activatePart(a));c.selectFeature(1);
  const auto bBefore=c.layerProject().parts[1];
  auto assign=c.beginLayerAssign();assign.target=layerId(2);
  EXPECT_EQ(c.commitAssign(assign).changed,1u);
  EXPECT_EQ(c.layerProject().parts[1],bBefore);
  EXPECT_EQ(c.layerProject().parts[0].contours.front().layerId,layerId(2));
  ASSERT_TRUE(c.activatePart(b));c.selectFeature(1);
  assign=c.beginLayerAssign();assign.target=layerId(2);c.commitAssign(assign);
  ASSERT_TRUE(c.activatePart(other));assign=c.beginLayerAssign();assign.all=true;
  assign.target=layerId(4);c.commitAssign(assign);
  ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error))<<error.toStdString();
  ASSERT_EQ(c.layerProject().results.size(),2u);
  const auto mixed=std::find_if(c.layerProject().results.begin(),c.layerProject().results.end(),
      [&](const auto &r){return r.partIds==std::vector<std::string>{a,b};});
  ASSERT_NE(mixed,c.layerProject().results.end());const auto mixedId=mixed->id;
  ASSERT_TRUE(c.setResultLocked(mixedId,true,&error));
  const auto fresh=c.layerProject();
  auto edit=c.beginLayerEdit();edit.layers[1].name="Same named local contours";
  c.commitLayers(edit);
  for(size_t i=0;i<3;++i)EXPECT_EQ(c.layerProject().parts[i],fresh.parts[i]);
  EXPECT_EQ(c.layerProject().results,fresh.results);
  edit=c.beginLayerEdit();edit.layers[6].power="500";edit.layers[6].pierce="0";
  c.commitLayers(edit);
  EXPECT_TRUE(c.layerProject().layers[6].suggested.pierceMs.has_value());
  EXPECT_FALSE(c.layerProject().layers[0].suggested.pierceMs.has_value());
  EXPECT_EQ(c.layerProject().results,fresh.results);
  const auto revision=c.layerProject().contentRevision;
  edit=c.beginLayerEdit();edit.layers[0].feed="1200";edit.layers[1].power="500";
  const auto impact=c.commitLayers(edit);
  EXPECT_EQ(impact.parts,2u);EXPECT_EQ(impact.results,1u);EXPECT_EQ(impact.locked,1u);
  EXPECT_EQ(c.layerProject().contentRevision,revision+1);
  for(size_t i=0;i<2;++i)EXPECT_EQ(c.layerProject().parts[i].craftRevision,fresh.parts[i].craftRevision+1);
  EXPECT_EQ(c.layerProject().parts[2],fresh.parts[2]);
  for(size_t i=0;i<fresh.results.size();++i) {
    const auto &before=fresh.results[i];const auto &after=c.layerProject().results[i];
    EXPECT_EQ(after.order,before.order);EXPECT_EQ(after.placementItems,before.placementItems);
    EXPECT_EQ(after.locked,before.locked);
    EXPECT_EQ(after.stale.contains("LayerSuggestionsChanged"),after.id==mixedId);
  }
  edit=c.beginLayerEdit();EXPECT_EQ(c.commitLayers(edit).changed,0u);
  EXPECT_EQ(c.layerProject().contentRevision,revision+1);
  ASSERT_TRUE(c.activatePart(a));c.selectFeature(1);assign=c.beginLayerAssign();assign.target=layerId(3);
  ASSERT_TRUE(c.activatePart(b));const auto beforeWrongContext=c.layerProject();
  EXPECT_THROW(c.commitAssign(assign),LayerError);EXPECT_EQ(c.layerProject(),beforeWrongContext);
  EXPECT_EQ(c.layerProject().parts[0].contours.front().layerId,layerId(2));
  EXPECT_EQ(c.layerProject().parts[1].contours.front().layerId,layerId(2));
  EXPECT_FALSE(c.hasToolpaths());EXPECT_FALSE(c.isGenerating());
}
TEST(LayerUi, CircleWizardRetainsDraftBackRejectsInvalidAndCancelsAtomically) {
  DocumentController c;
  StandardPartDialog dialog(c);
  control<QPushButton>(dialog,"profileCircle")->click();
  control<QLineEdit>(dialog,"circleDiameter")->setText("80");
  control<QPushButton>(dialog,"circleNext")->click();
  control<QLineEdit>(dialog,"circleLength")->setText("250");
  control<QPushButton>(dialog,"circleBack")->click();
  EXPECT_EQ(control<QLineEdit>(dialog,"circleDiameter")->text(),"80");
  control<QPushButton>(dialog,"circleNext")->click();
  EXPECT_EQ(control<QLineEdit>(dialog,"circleLength")->text(),"250");
  control<QLineEdit>(dialog,"circleWall")->setText("40");
  control<QPushButton>(dialog,"circleNext")->click();
  EXPECT_TRUE(c.doc().library.empty());
  EXPECT_FALSE(control<QLabel>(dialog,"circleError")->text().isEmpty());
  control<QPushButton>(dialog,"circleCancel")->click();
  EXPECT_TRUE(c.doc().library.empty()); EXPECT_FALSE(c.isDirty());
}
TEST(LayerUi, NonCircleProfilesRetainStagedDestinationsAndCancelAtomically) {
  DocumentController c;QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));
  const auto before=c.captureSnapshot();
  for(const QString name:{"Square","Rectangle","Ellipse","Stadium"}) {
    StandardPartDialog dialog(c);dialog.show();QApplication::processEvents();
    auto *tile=control<QPushButton>(dialog,("profile"+name).toUtf8().constData());
    ASSERT_TRUE(tile->isEnabled()) << name.toStdString();tile->click();
    auto *dimension=control<QLineEdit>(dialog,"profileDimension0");
    ASSERT_TRUE(dimension->isVisible());
    const auto original=dimension->text();dimension->setText("0");
    control<QPushButton>(dialog,"circleNext")->click();
    EXPECT_FALSE(control<QLabel>(dialog,"circleError")->text().isEmpty());
    EXPECT_EQ(c.layerProject(),before.document.layerProject);
    dimension->setText(original);control<QPushButton>(dialog,"circleNext")->click();
    EXPECT_TRUE(control<QLineEdit>(dialog,"profileLength")->isVisible());
    control<QLineEdit>(dialog,"profileLength")->setText("250");
    control<QPushButton>(dialog,"circleBack")->click();EXPECT_EQ(dimension->text(),original);
    control<QPushButton>(dialog,"circleNext")->click();
    EXPECT_EQ(control<QLineEdit>(dialog,"profileLength")->text(),"250");
    EXPECT_EQ(c.layerProject(),before.document.layerProject);
    EXPECT_EQ(c.doc().library.size(),before.document.library.size());
    control<QPushButton>(dialog,"circleCancel")->click();EXPECT_FALSE(dialog.isVisible());
  }
}
TEST(LayerUi, Wave1AWizardCreatesFiveProfilesAndUndoRestoresWorkspace) {
  for(const QString name:{"Circle","Square","Rectangle","Ellipse","Stadium"}) {
    DocumentController c;const auto before=c.captureSnapshot();StandardPartDialog dialog(c);
    control<QPushButton>(dialog,("profile"+name).toUtf8().constData())->click();
    control<QPushButton>(dialog,"circleNext")->click();
    if(name=="Circle") {
      control<QLineEdit>(dialog,"circleLength")->setText("200");
      control<QLineEdit>(dialog,"circleLeftAngle")->setText("30");
    }else {
      control<QLineEdit>(dialog,"profileLength")->setText("200");
      control<QLineEdit>(dialog,"profileEnd0Angle1")->setText("45");
      control<QLineEdit>(dialog,"profileEnd1Angle1")->setText("30");
    }
    control<QPushButton>(dialog,"circleNext")->click();
    ASSERT_EQ(dialog.result(),QDialog::Accepted)<<name.toStdString()<<control<QLabel>(dialog,"circleError")->text().toStdString();
    ASSERT_EQ(c.doc().library.size(),1u);ASSERT_TRUE(c.doc().importedGeom.drawSpec);
    EXPECT_GT(c.doc().profile.length,200);EXPECT_DOUBLE_EQ(c.doc().importedGeom.drawSpec->profile.length,200);
    QString error;ASSERT_TRUE(c.undo(&error))<<error.toStdString();
    EXPECT_EQ(c.doc().library.size(),before.document.library.size());EXPECT_FALSE(c.isDirty());
  }
}
TEST(LayerUi, Wave1AStadiumStrictWidthAndIntersectingEndsFailAtomically) {
  DocumentController c;StandardPartDialog dialog(c);
  control<QPushButton>(dialog,"profileStadium")->click();
  for(const auto height:{"80","100"}) {
    control<QLineEdit>(dialog,"profileDimension1")->setText(height);
    EXPECT_DOUBLE_EQ(control<QLineEdit>(dialog,"profileDimension2")->text().toDouble(),QString(height).toDouble()/2);
    EXPECT_FALSE(control<QLineEdit>(dialog,"profileDimension2")->isEnabled());
    control<QPushButton>(dialog,"circleNext")->click();
    EXPECT_FALSE(control<QLabel>(dialog,"circleError")->text().isEmpty());EXPECT_TRUE(c.doc().library.empty());
  }
  control<QLineEdit>(dialog,"profileDimension1")->setText("40");control<QPushButton>(dialog,"circleNext")->click();
  control<QLineEdit>(dialog,"profileLength")->setText("20");
  control<QLineEdit>(dialog,"profileEnd0Angle1")->setText("60");
  control<QLineEdit>(dialog,"profileEnd1Angle1")->setText("-60");
  control<QPushButton>(dialog,"circleNext")->click();EXPECT_TRUE(c.doc().library.empty());
  EXPECT_TRUE(control<QLabel>(dialog,"circleError")->text().contains("intersect"));
}
TEST(LayerUi, ImportMappingStagesCancelsAndCommitsAtomically) {
  DocumentController c;
  QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));
  auto prepared=[&] {
    PreparedLayerImport p; p.success=true; p.source=c.doc().library.front();
    p.source.name="Import fixture";p.token=layerToken(c.layerProject(),c.layerWorkspace());
    for(size_t i=0;i<p.source.features.features.size();++i)p.evidence.push_back({{"source-cut"},true,false});
    return p;
  };
  const auto original=c.layerProject();
  {
    ImportLayerDialog dialog(c,prepared());
    control<QComboBox>(dialog,"importTarget")->setCurrentIndex(3);
    control<QPushButton>(dialog,"importCancel")->click();
    EXPECT_EQ(c.layerProject(),original);
  }
  auto pending=prepared();
  LayerImportOptions invalid;invalid.targets["source-cut"]="layer-09";
  EXPECT_FALSE(c.commitImport(pending,invalid,&error));
  EXPECT_EQ(c.layerProject(),original);
  auto edit=c.beginLayerEdit();edit.layers[2].name="Changed while staged";c.commitLayers(edit);
  const auto changed=c.layerProject();
  EXPECT_FALSE(c.commitImport(pending,{},&error));
  EXPECT_EQ(c.layerProject(),changed);
  {
    ImportLayerDialog dialog(c,prepared());
    control<QComboBox>(dialog,"importTarget")->setCurrentIndex(3);
    control<QPushButton>(dialog,"importCommit")->click();
  }
  ASSERT_EQ(c.layerProject().parts.size(),2u);
  for(const auto &binding:c.layerProject().parts.back().contours)EXPECT_EQ(binding.layerId,layerId(3));
  EXPECT_EQ(c.layerProject().parts.front(),original.parts.front());
  auto off=prepared();LayerImportOptions ignored;ignored.targets["source-cut"]=layerId(8);
  ASSERT_TRUE(c.commitImport(off,ignored,&error))<<error.toStdString();
  for(const auto &binding:c.layerProject().parts.back().contours)EXPECT_EQ(binding.layerId,layerId(1));
  EXPECT_FALSE(c.hasToolpaths());EXPECT_FALSE(c.isGenerating());
}
TEST(LayerUi, SnapshotRoundTripDeepCopiesProjectAndResetsTransientContext) {
  DocumentController c;
  QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));
  c.selectAllFeatures(); c.setActiveViewLayer(4); c.markDirty();
  auto snapshot=c.captureSnapshot();
  const auto id=c.layerWorkspace().partId;
  auto edit=c.beginLayerEdit(); edit.layers[1].name="Changed after snapshot"; c.commitLayers(edit);
  c.setActiveViewLayer(8); c.clearSelection();
  ASSERT_TRUE(c.restoreSnapshot(snapshot,&error)) << error.toStdString();
  auto expectedProject=snapshot.document.layerProject;
  expectedProject.generation=c.layerProject().generation; // Runtime instance token is intentionally new.
  EXPECT_EQ(c.layerProject(),expectedProject);
  ASSERT_EQ(c.doc().library.size(),snapshot.document.library.size());
  EXPECT_EQ(c.doc().library.front().id,snapshot.document.library.front().id);
  EXPECT_EQ(c.doc().library.front().demand,snapshot.document.library.front().demand);
  EXPECT_EQ(c.layerWorkspace().partId,id);
  EXPECT_EQ(c.layerWorkspace().activeLayerId,layerId(1));
  EXPECT_TRUE(c.selectedFeatureIds().empty());
  EXPECT_TRUE(c.isDirty());
  auto changed=c.captureSnapshot(); changed.document.layerProject.layers[1].name="mutated copy";
  EXPECT_NE(changed.document.layerProject,c.layerProject());
  EXPECT_EQ(c.layerProject().layers[1].name,snapshot.document.layerProject.layers[1].name);
}
TEST(LayerUi, NewProjectDirtyGuardAndExplicitDiscardClearAllSources) {
  DocumentController c;
  QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));
  EXPECT_FALSE(c.newProject(false,&error));
  EXPECT_TRUE(error.contains("unsaved"));
  EXPECT_FALSE(c.doc().library.empty());
  ASSERT_TRUE(c.newProject(true,&error)) << error.toStdString();
  EXPECT_TRUE(c.doc().library.empty());
  EXPECT_TRUE(c.layerProject().parts.empty());
  EXPECT_FALSE(c.isDirty());
  EXPECT_EQ(c.layerWorkspace().activeLayerId,layerId(1));
  EXPECT_FALSE(c.canAssignLayers());
}
TEST(LayerUi, ManualSortCommandIsBusyAndAtomicThroughController) {
  DocumentController c; QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));
  const auto id=c.layerWorkspace().partId;
  c.docMutable().layerProject.results={{"r1",{id},false,{"v1","v2"},2,{}}};
  EXPECT_TRUE(c.sortResult("r1",{"v2","v1"},&error))<<error.toStdString();
  EXPECT_EQ(c.layerProject().results[0].order,(std::vector<std::string>{"v2","v1"}));
  const auto before=c.layerProject();
  EXPECT_FALSE(c.sortResult("r1",{"v2"},&error));
  EXPECT_FALSE(error.isEmpty()); EXPECT_EQ(c.layerProject(),before);
  c.setPlaybackBusy(true);
  EXPECT_FALSE(c.sortResult("r1",{"v1","v2"},&error));
  EXPECT_TRUE(error.contains("busy")); EXPECT_EQ(c.layerProject(),before);
}

TEST(LayerUi, ResultLockCommandIsAtomicAndStaleUnlockKeepsSourceAndOrder) {
  DocumentController c;seed(c);QString error;
  c.docMutable().layerProject.results={{"r1",{"pA"},false,{"v1/c1"},1,{"DemandChanged"}}};
  const auto before=c.layerProject();
  ASSERT_TRUE(c.setResultLocked("r1",true,&error));
  EXPECT_EQ(c.layerProject().contentRevision,before.contentRevision+1);
  const auto locked=c.layerProject();
  EXPECT_TRUE(c.setResultLocked("r1",true));EXPECT_EQ(c.layerProject(),locked);
  ASSERT_TRUE(c.setResultLocked("r1",false));
  EXPECT_EQ(c.layerProject().parts,before.parts);
  EXPECT_EQ(c.layerProject().results[0].order,before.results[0].order);
  EXPECT_EQ(c.layerProject().results[0].stale,before.results[0].stale);
  const auto unlocked=c.layerProject();
  c.setPlaybackBusy(true);EXPECT_FALSE(c.setResultLocked("r1",true,&error));
  EXPECT_EQ(c.layerProject(),unlocked);c.setPlaybackBusy(false);
  c.docMutable().layerProject.contentRevision=std::numeric_limits<std::uint64_t>::max();
  const auto exhausted=c.layerProject();
  EXPECT_FALSE(c.setResultLocked("r1",true,&error));EXPECT_EQ(c.layerProject(),exhausted);
}

TEST(LayerUi, ResultCommandsExposeReadOnlyExportAndPlaybackPlans) {
  DocumentController c; QString error, summary;
  ASSERT_TRUE(c.createCircle(100,100,2,&error)) << error.toStdString();
  const auto id=c.layerWorkspace().partId;
  c.docMutable().layerProject.results={{"r1",{id},false,{"v1","v2"},2,{}}};
  ASSERT_TRUE(c.buildResultExportSummary(ResultScope::Current, "r1", {}, &summary, &error))
      << error.toStdString();
  EXPECT_TRUE(summary.contains("Scope: current"));
  EXPECT_TRUE(summary.contains("Results: 1"));
  EXPECT_TRUE(summary.contains("No file written"));
  std::vector<std::string> order;
  ASSERT_TRUE(c.prepareResultPlayback("r1", &order, &error)) << error.toStdString();
  EXPECT_EQ(order, (std::vector<std::string>{"v1","v2"}));
  const auto before=c.layerProject();
  c.docMutable().layerProject.results[0].stale.insert("DemandChanged");
  EXPECT_FALSE(c.buildResultExportSummary(ResultScope::Current, "r1", {}, &summary, &error));
  EXPECT_TRUE(error.contains("stale"));
  EXPECT_FALSE(c.prepareResultPlayback("r1", &order, &error));
  EXPECT_TRUE(error.contains("stale"));
  EXPECT_NE(c.layerProject(), before); // only the explicit stale fixture mutation changed state
}

TEST(LayerUi, ExportAndResultTableUseResultOwnedStockAndStableChecks) {
  DocumentController c; seed(c);
  c.docMutable().layerProject.results={{"r1",{"pA"},false,{"v1/c1"},2,{},
    ResultStock{"Job stock",3,6000,2,10,202}}};
  QString summary,error;
  ASSERT_TRUE(c.buildResultExportSummary(ResultScope::All,{}, {},&summary,&error));
  EXPECT_TRUE(summary.contains("Stock: 6000 mm"))<<summary.toStdString();
  EXPECT_TRUE(summary.contains("Repeats: 3"));
  EXPECT_TRUE(summary.contains("Remnant: 5798 mm"));
  EXPECT_TRUE(summary.contains("Reserved tail: 10 mm"));
  NestingResultsWidget results(new LogWidget);
  results.refreshLayerState(c.layerProject());
  auto *table=control<QTableWidget>(results,"nestingTable");
  ASSERT_EQ(table->rowCount(),1);
  EXPECT_TRUE(table->item(0,0)->text().contains("Job stock"));
  EXPECT_EQ(table->item(0,1)->text(),"3");EXPECT_EQ(table->item(0,4)->text(),"5798");
  table->item(0,0)->setCheckState(Qt::Checked);
  results.refreshLayerState(c.layerProject());
  EXPECT_EQ(results.checkedResultIds(),QStringList{"r1"});
  c.docMutable().layerProject.results.insert(c.docMutable().layerProject.results.begin(),
    LayerResult{"r2",{"pA"},false,{"v2/c1"},1,{}});
  results.refreshLayerState(c.layerProject());
  EXPECT_EQ(results.checkedResultIds(),QStringList{"r1"});
  EXPECT_EQ(table->item(1,0)->data(Qt::UserRole).toString(),"r1");
  const auto missing=c.layerProject();
  c.docMutable().layerProject.results.clear();results.refreshLayerState(c.layerProject());
  EXPECT_EQ(table->rowCount(),0);EXPECT_TRUE(results.checkedResultIds().isEmpty());
}

TEST(LayerUi, AutoNestValidatesScopeStockAndRetainsLockedRows) {
  DocumentController c;QString error;ASSERT_TRUE(c.createCircle(50,100,2,&error));
  const auto part=c.layerWorkspace().partId;ASSERT_TRUE(c.setPartDemand(part,3));
  ASSERT_TRUE(c.createManualStock(part,6000,2,0,&error));const auto locked=c.layerProject().results[0].id;
  ASSERT_TRUE(c.placeManualResult(locked,part,&error));ASSERT_TRUE(c.setResultLocked(locked,true,&error));
  ASSERT_FALSE(c.autoNest(NestScope::Checked,{},6000,2,0,&error));
  EXPECT_TRUE(error.contains("Select"));
  ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error)) << error.toStdString();
  ASSERT_EQ(c.layerProject().results.size(),2u);
  EXPECT_EQ(c.layerProject().results[0].id,locked);
  EXPECT_TRUE(c.layerProject().results[0].locked);
  EXPECT_TRUE(c.layerProject().results[1].stock.has_value());
  EXPECT_EQ(c.layerProject().results[1].stock->lengthMm,6000);
  const auto before=c.layerProject();
  EXPECT_FALSE(c.autoNest(NestScope::All,{},0,2,0,&error));
  EXPECT_TRUE(error.contains("Stock")); EXPECT_EQ(c.layerProject(),before);
  EXPECT_FALSE(c.autoNest(NestScope::All,{},6000,2,6000,&error));
  EXPECT_TRUE(error.contains("tail")); EXPECT_EQ(c.layerProject(),before);
  c.docMutable().layerProject.results[0].stale.insert("DemandChanged");const auto stale=c.layerProject();
  EXPECT_FALSE(c.autoNest(NestScope::All,{},6000,2,0,&error));
  EXPECT_TRUE(error.contains("stale"));EXPECT_EQ(c.layerProject(),stale);
}

TEST(LayerUi, SharedSectionAutoCombinesDistinctSourcesAndDialogPolicies) {
  DocumentController c; QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error)); const auto a=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createCircle(100,200,2,&error)); const auto b=c.layerWorkspace().partId;
  NestDialog dialog(c,{},nullptr);
  auto *table=control<QTableWidget>(dialog,"nestPartsTable");
  ASSERT_EQ(table->rowCount(),1);
  ManualStockDialog manual(c,QString::fromStdString(b),nullptr);
  EXPECT_EQ(control<QComboBox>(manual,"manualStockSection")->count(),1);
  const auto before=c.layerProject();dialog.reject();manual.reject();EXPECT_EQ(c.layerProject(),before);
  ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error))<<error.toStdString();
  ASSERT_EQ(c.layerProject().results.size(),1u);
  const auto &r=c.layerProject().results[0];
  EXPECT_EQ(r.partIds,(std::vector<std::string>{a,b}));
  EXPECT_DOUBLE_EQ(r.stock->usedSpanMm,302);
  EXPECT_EQ(r.placementItems[1].contourIds,(std::vector<std::string>{"1","2"}));
}

TEST(LayerUi, SharedSectionLockedManualInsertionKeepsLockAndSourceDemand) {
  DocumentController c; QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));const auto a=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createCircle(100,200,2,&error));const auto b=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createCircle(80,200,2,&error));const auto other=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createManualStock(a,6000,2,0,&error));const auto id=c.layerProject().results.back().id;
  ASSERT_TRUE(c.placeManualResult(id,a,&error));
  ASSERT_TRUE(c.setResultLocked(id,true,&error));
  const auto rev=c.layerProject().contentRevision;
  ASSERT_TRUE(c.placeManualResult(id,b,&error))<<error.toStdString();
  EXPECT_EQ(c.layerProject().contentRevision,rev+1);
  EXPECT_TRUE(c.layerProject().results[0].locked);
  EXPECT_DOUBLE_EQ(c.layerProject().results[0].stock->usedSpanMm,302);
  const auto before=c.layerProject();
  EXPECT_FALSE(c.placeManualResult(id,other,&error));EXPECT_EQ(c.layerProject(),before);
  EXPECT_FALSE(c.placeManualResult(id,b,&error));EXPECT_EQ(c.layerProject(),before);
  for(const auto &source:c.doc().library)EXPECT_EQ(source.demand,1);
  PlacementMenuDialog menu(c,QString::fromStdString(id),QString::fromStdString(c.layerProject().results[0].placementItems[1].id),nullptr);
  EXPECT_TRUE(control<QPushButton>(menu,"placementEarlier")->isEnabled());
  EXPECT_TRUE(control<QPushButton>(menu,"placementRemove")->isEnabled());
}

TEST(LayerUi, ManualSortDialogStagesOrderAndCancelPreservesResult) {
  DocumentController c; seed(c); QString error;
  c.docMutable().layerProject.results={{"r1",{"pA"},false,{"1","2","3"},1,{}}};
  ManualSortDialog dialog(c,"r1",nullptr);
  auto *list=control<QListWidget>(dialog,"manualOrderList"); ASSERT_NE(list,nullptr);
  auto *down=control<QPushButton>(dialog,"manualMoveDown"); ASSERT_NE(down,nullptr);
  auto *cancel=control<QPushButton>(dialog,"manualCancel"); ASSERT_NE(cancel,nullptr);
  list->setCurrentRow(0); down->click(); cancel->click();
  EXPECT_EQ(c.layerProject().results[0].order,(std::vector<std::string>{"1","2","3"}));
  ManualSortDialog apply(c,"r1",nullptr); list=control<QListWidget>(apply,"manualOrderList");
  control<QPushButton>(apply,"manualMoveDown")->click();
  control<QPushButton>(apply,"manualFinish")->click();
  EXPECT_EQ(c.layerProject().results[0].order,(std::vector<std::string>{"2","1","3"}));
  EXPECT_EQ(c.layerProject().contentRevision,1u);
}

TEST(LayerUi, ManualStockAndPlacementAreAtomicAndKeepRequestedDemand) {
  DocumentController c;QString error;ASSERT_TRUE(c.createCircle(50,100,2,&error));
  const auto part=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createManualStock(part,6000,2,0,&error)) << error.toStdString();
  ASSERT_EQ(c.layerProject().results.size(),1u);
  const auto id=c.layerProject().results.front().id;
  EXPECT_EQ(c.layerProject().results.front().placements,0);
  ASSERT_TRUE(c.placeManualResult(id,part,&error)) << error.toStdString();
  EXPECT_EQ(c.layerProject().results.front().placements,1);
  EXPECT_EQ(c.layerProject().results.front().partIds,std::vector<std::string>{part});
  const auto before=c.layerProject();
  EXPECT_FALSE(c.placeManualResult(id,part,&error));
  EXPECT_TRUE(error.contains("capacity") || error.contains("demand"));
  EXPECT_EQ(c.layerProject(),before);
}

TEST(LayerUi, NestDialogUsesIndependentSectionStockLengths) {
  DocumentController c;ASSERT_TRUE(c.createCircle(50,100,2));ASSERT_TRUE(c.createCircle(60,100,2));
  NestDialog dialog(c, {}, nullptr);
  auto *table = control<QTableWidget>(dialog, "nestPartsTable"); ASSERT_NE(table, nullptr);
  ASSERT_EQ(table->rowCount(), 2);
  table->item(0, 1)->setText("6000");
  table->item(1, 1)->setText("3000");
  control<QPushButton>(dialog, "nestConfirm")->click();
  ASSERT_EQ(c.layerProject().results.size(), 2u);
  EXPECT_DOUBLE_EQ(c.layerProject().results[0].stock->lengthMm, 6000);
  EXPECT_DOUBLE_EQ(c.layerProject().results[1].stock->lengthMm, 3000);
}

TEST(LayerUi, Wave2BNestRowsFlagsAndPlacementSixActionsAreBounded) {
  DocumentController c; ASSERT_TRUE(c.createCircle(50,100,2)); const auto part=c.layerWorkspace().partId;
  NestDialog dialog(c,{},nullptr);
  ASSERT_NE(control<QPushButton>(dialog,"nestAddStockRow"),nullptr);
  ASSERT_NE(control<QPushButton>(dialog,"nestRemoveStockRow"),nullptr);
  for(const auto *name:{"nestPrioritizeUtilization","nestFreeCircleRotation","nestDisableZRotation","nestDisableYRotation","nestIdenticalCommonLine"}) {
    auto *box=control<QCheckBox>(dialog,name); ASSERT_NE(box,nullptr); EXPECT_TRUE(box->isEnabled()); box->setChecked(true);
  }
  control<QPushButton>(dialog,"nestAddStockRow")->click();
  auto *table=control<QTableWidget>(dialog,"nestPartsTable"); ASSERT_EQ(table->rowCount(),2);
  control<QPushButton>(dialog,"nestRemoveStockRow")->click(); ASSERT_EQ(table->rowCount(),1);
  control<QPushButton>(dialog,"nestRemoveStockRow")->click(); ASSERT_EQ(table->rowCount(),1);
  EXPECT_TRUE(c.nestSessionSettings().has_value()==false);
  {
    DocumentController twoSections; ASSERT_TRUE(twoSections.createCircle(50,100,2)); ASSERT_TRUE(twoSections.createCircle(60,100,2));
    NestDialog multi(twoSections,{},nullptr);
    auto *multiTable=control<QTableWidget>(multi,"nestPartsTable"); ASSERT_EQ(multiTable->rowCount(),2);
    control<QPushButton>(multi,"nestRemoveStockRow")->click(); EXPECT_EQ(multiTable->rowCount(),2);
    control<QPushButton>(multi,"nestAddStockRow")->click(); EXPECT_EQ(multiTable->rowCount(),3);
    control<QPushButton>(multi,"nestRemoveStockRow")->click(); EXPECT_EQ(multiTable->rowCount(),2);
  }
  ASSERT_TRUE(c.setPartDemand(part,2)); ASSERT_TRUE(c.createManualStock(part,500,2,0)); const auto result=c.layerProject().results.back().id;
  ASSERT_TRUE(c.placeManualResult(result,part)); ASSERT_TRUE(c.placeManualResult(result,part));
  PlacementMenuDialog menu(c,QString::fromStdString(result),QString::fromStdString(c.layerProject().results.back().placementItems.front().id),nullptr);
  EXPECT_EQ(menu.size(),QSize(250,276));
  for(const auto *name:{"placementEarlier","placementLater","placementRotateCcw","placementRotateCw","placementFlipZ","placementRemove"}) {
    auto *button=control<QPushButton>(menu,name); ASSERT_NE(button,nullptr); EXPECT_GE(button->x(),0); EXPECT_LE(button->x()+button->width(),250); EXPECT_GE(button->y(),0); EXPECT_LE(button->y()+button->height(),276);
  }
}

TEST(LayerUi, PlacementMenuCloseNoOpAndMoveRemoveKeepStableIds) {
  DocumentController c;ASSERT_TRUE(c.createCircle(50,100,2));const auto part=c.layerWorkspace().partId;
  ASSERT_TRUE(c.setPartDemand(part,2));ASSERT_TRUE(c.createManualStock(part,6000,2,0));
  const auto result=c.layerProject().results[0].id;
  ASSERT_TRUE(c.placeManualResult(result,part));ASSERT_TRUE(c.placeManualResult(result,part));
  const auto first=c.layerProject().results[0].placementItems[0].id;
  const auto second=c.layerProject().results[0].placementItems[1].id;
  const auto before=c.layerProject();
  PlacementMenuDialog cancel(c,QString::fromStdString(result),QString::fromStdString(first),nullptr);
  cancel.reject(); EXPECT_EQ(c.layerProject(),before);
  PlacementMenuDialog move(c,QString::fromStdString(result),QString::fromStdString(first),nullptr);
  EXPECT_FALSE(control<QPushButton>(move,"placementEarlier")->isEnabled());
  control<QPushButton>(move,"placementLater")->click();
  EXPECT_EQ(c.layerProject().results[0].placementItems[1].id,first);
  PlacementMenuDialog remove(c,QString::fromStdString(result),QString::fromStdString(first),nullptr);
  control<QPushButton>(remove,"placementRemove")->click();
  ASSERT_EQ(c.layerProject().results[0].placementItems.size(),1u);
  EXPECT_EQ(c.layerProject().results[0].placementItems[0].id,second);
  EXPECT_EQ(c.layerProject().contentRevision,before.contentRevision+2);
  EXPECT_DOUBLE_EQ(c.layerProject().results[0].stock->usedSpanMm,100);
}
TEST(LayerUi, NestDialogHasApprovedGroupsAndAvailabilityIsAtomic) {
  DocumentController c;seed(c);const auto before=c.layerProject();
  NestDialog dialog(c,{},nullptr);
  for(const auto *name:{"nestAppliedTo","nestTailPlacement","nestParameters","nestCommonLine"})
    ASSERT_NE(control<QWidget>(dialog,name),nullptr)<<name;
  for(const auto *name:{"nestUtilization","nestFreeRotation","nestDisableZ","nestDisableY","nestIdenticalCommonLine","nestIslandCommonLine","nestSpecificTail"})
    ASSERT_NE(control<QWidget>(dialog,name),nullptr)<<name;
  auto *table=control<QTableWidget>(dialog,"nestPartsTable");
  table->item(0,2)->setText("0");
  control<QPushButton>(dialog,"nestConfirm")->click();
  EXPECT_EQ(c.layerProject(),before);
  EXPECT_TRUE(control<QLabel>(dialog,"nestError")->text().contains("availability"));
  control<QPushButton>(dialog,"nestCancel")->click();EXPECT_EQ(c.layerProject(),before);
}
TEST(LayerUi, PlacementMenuRejectsChangedGenerationAndBusyContext) {
  DocumentController c;seed(c);
  c.docMutable().layerProject.results={{"r",{"pA"},false,{"1"},1,{},ResultStock{"S",1,1000,2,0,100},{{"pl","pA",{"1"},100,0,0}}}};
  PlacementMenuDialog dialog(c,"r","pl",nullptr);
  ++c.docMutable().layerProject.generation;const auto before=c.layerProject();
  control<QPushButton>(dialog,"placementRemove")->click();EXPECT_EQ(c.layerProject(),before);
  EXPECT_TRUE(control<QLabel>(dialog,"placementMenuError")->text().contains("Context changed"));
  c.setPlaybackBusy(true);QString error;
  EXPECT_FALSE(c.removeManualPlacement("r","pl",&error));EXPECT_EQ(c.layerProject(),before);
}

TEST(LayerUi, ExportDialogStagesNameAndScopeAndPreviewNeverMutatesProject) {
  DocumentController c;QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));const auto part=c.layerWorkspace().partId;
  ASSERT_TRUE(c.setPartDemand(part,3));ASSERT_TRUE(c.createManualStock(part,6000,2,0,&error));
  const auto first=QString::fromStdString(c.layerProject().results.back().id);
  ASSERT_TRUE(c.placeManualResult(first.toStdString(),part,&error));ASSERT_TRUE(c.setResultLocked(first.toStdString(),true,&error));
  ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error));
  const auto second=QString::fromStdString(c.layerProject().results.back().id);
  const auto before=c.layerProject();const bool dirty=c.isDirty();
  ResultExportDialog dialog(c,second,{first});
  auto *scope=control<QComboBox>(dialog,"exportScope");ASSERT_NE(scope,nullptr);
  auto *filename=control<QLineEdit>(dialog,"exportFilename");ASSERT_NE(filename,nullptr);
  auto *build=control<QPushButton>(dialog,"exportBuildPreview");ASSERT_NE(build,nullptr);
  filename->setText("bad.epf");build->click();
  EXPECT_TRUE(control<QLabel>(dialog,"exportError")->text().contains(".ltcp"));
  EXPECT_EQ(c.layerProject(),before);
  filename->setText("job.ltcp");scope->setCurrentIndex(1);build->click();
  auto *preview=control<QTextEdit>(dialog,"exportPreviewText");ASSERT_NE(preview,nullptr);
  const auto text=preview->toPlainText();
  EXPECT_TRUE(text.contains("job.ltcp"));EXPECT_TRUE(text.contains("Scope: Checked results"));
  EXPECT_TRUE(text.contains("Result "+first));EXPECT_FALSE(text.contains("Result "+second));
  // G4-EXPORT-R01-P3 replaces the old unconditional producer fence with a
  // validated typed candidate; preview itself still performs no write.
  EXPECT_TRUE(text.contains("validated chart paths, surface normals and layer intent"));
  EXPECT_TRUE(control<QPushButton>(dialog,"exportWrite")->isEnabled());
  EXPECT_NE(c.camPaths(part),nullptr);EXPECT_FALSE(c.hasToolpaths());
  EXPECT_TRUE(control<QLabel>(dialog,"exportFootnote")->text().contains("no file written"));
  EXPECT_EQ(c.layerProject(),before);EXPECT_EQ(c.isDirty(),dirty);
  control<QPushButton>(dialog,"exportDone")->click();
  EXPECT_EQ(dialog.result(),QDialog::Accepted);
  EXPECT_EQ(c.layerProject(),before);
}

TEST(LayerUi, ExportDialogRejectsUncheckedStaleAndChangedContextWithoutMutation) {
  DocumentController c;seed(c);
  c.docMutable().layerProject.results={{"r1",{"pA"},false,{"v1/c1"},1,{}}};
  const auto before=c.layerProject();
  ResultExportDialog dialog(c,"r1",{});
  auto *scope=control<QComboBox>(dialog,"exportScope");
  auto *build=control<QPushButton>(dialog,"exportBuildPreview");
  scope->setCurrentIndex(1);build->click();
  EXPECT_TRUE(control<QLabel>(dialog,"exportError")->text().contains("No results selected"));
  EXPECT_EQ(c.layerProject(),before);
  scope->setCurrentIndex(2);c.docMutable().layerProject.results[0].stale.insert("DemandChanged");
  build->click();
  EXPECT_TRUE(control<QLabel>(dialog,"exportError")->text().contains("stale"));
  auto stale=c.layerProject();
  control<QPushButton>(dialog,"exportCancel")->click();
  EXPECT_EQ(c.layerProject(),stale);
  ResultExportDialog changed(c,"r1",{});
  c.setActiveViewLayer(2); // View is transient; it must not invalidate a document token.
  c.markDirty();
  control<QPushButton>(changed,"exportBuildPreview")->click();
  EXPECT_TRUE(control<QLabel>(changed,"exportError")->text().contains("Context changed"));
}

TEST(LayerUi, NewAndRestoreRejectDraftsFromPreviousDocumentInstances) {
  DocumentController c;
  auto draft=c.beginLayerEdit(); draft.layers[2].name="Obsolete";
  ASSERT_TRUE(c.newProject(true));
  EXPECT_THROW(c.commitLayers(draft),LayerError);
  const auto snapshot=c.captureSnapshot();
  auto beforeRestore=c.beginLayerEdit();beforeRestore.layers[2].name="Also obsolete";
  ASSERT_TRUE(c.restoreSnapshot(snapshot));
  EXPECT_THROW(c.commitLayers(beforeRestore),LayerError);
  EXPECT_GT(c.layerProject().generation,snapshot.document.layerProject.generation);
}
TEST(LayerUi, InvalidSnapshotNeverReplacesLiveProjectOrSelection) {
  DocumentController c; QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));
  c.selectAllFeatures();
  const auto snapshot=c.captureSnapshot();
  const auto selection=c.selectedFeatureIds();
  auto broken=snapshot;broken.document.layerProject.parts[0].contours[0].layerId="layer-09";
  EXPECT_FALSE(c.restoreSnapshot(broken,&error));
  EXPECT_FALSE(error.isEmpty());
  EXPECT_EQ(c.layerProject(),snapshot.document.layerProject);
  EXPECT_EQ(c.selectedFeatureIds(),selection);
  broken=snapshot;broken.document.library[0].id="dangling";
  EXPECT_FALSE(c.restoreSnapshot(broken,&error));
  EXPECT_EQ(c.layerProject(),snapshot.document.layerProject);
  broken=snapshot;broken.document.library[0].profile.length=std::numeric_limits<double>::quiet_NaN();
  EXPECT_FALSE(c.restoreSnapshot(broken,&error));
  EXPECT_EQ(c.layerProject(),snapshot.document.layerProject);
}
TEST(LayerUi, SnapshotRestoreUsesCurrentSourceWorksetAndInvalidatesDerivedPreview) {
  DocumentController c; QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));
  ASSERT_TRUE(c.createCircle(60,200,2,&error));
  auto snapshot=c.captureSnapshot();
  snapshot.currentPartId=snapshot.document.library[0].id;
  // Workset fields in an input snapshot are not authority for another part.
  ASSERT_TRUE(c.restoreSnapshot(snapshot,&error))<<error.toStdString();
  EXPECT_DOUBLE_EQ(c.doc().profile.outerRadius,50);
  EXPECT_DOUBLE_EQ(c.doc().profile.length,100);
  EXPECT_EQ(c.doc().features.features.size(),snapshot.document.library[0].features.features.size());
  EXPECT_TRUE(c.doc().gcode.isEmpty());
  EXPECT_FALSE(c.hasToolpaths());
}
TEST(LayerUi, RetainedSnapshotIsSessionLocalValidatedAndIndependentOfLaterChanges) {
  DocumentController c; QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));
  const auto revision=c.layerProject().contentRevision;
  EXPECT_FALSE(c.retainSnapshot("C:/job.review.json",&error));
  EXPECT_FALSE(c.hasRetainedSnapshot()); EXPECT_TRUE(c.isDirty());
  ASSERT_TRUE(c.retainSnapshot("job.review.json",&error));
  EXPECT_TRUE(c.isDirty()); EXPECT_EQ(c.layerProject().contentRevision,revision);
  const auto id=c.layerWorkspace().partId;
  ASSERT_TRUE(c.setPartDemand(id,9));
  ASSERT_TRUE(c.newProject(true));
  ASSERT_TRUE(c.openRetainedSnapshot(&error));
  ASSERT_EQ(c.doc().library.size(),1u);
  EXPECT_EQ(c.doc().library[0].demand,1); EXPECT_TRUE(c.isDirty());
  EXPECT_EQ(c.doc().info.name,"job.review.json");
  DocumentController other; EXPECT_FALSE(other.hasRetainedSnapshot());
  EXPECT_FALSE(other.openRetainedSnapshot(&error));
}
TEST(LayerUi, RestoringProjectClearsLibraryChecksAndRefreshKeepsThemCleared) {
  DocumentController c; QString error; PartsListWidget library;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));library.setDocument(c.doc());
  auto checks=library.findChildren<QCheckBox*>();ASSERT_EQ(checks.size(),1);
  EXPECT_TRUE(checks[0]->isChecked());
  ASSERT_TRUE(c.retainSnapshot("job.review.json"));
  ASSERT_TRUE(c.newProject(true));library.setDocument(c.doc());
  ASSERT_TRUE(c.openRetainedSnapshot());library.setDocument(c.doc());
  checks=library.findChildren<QCheckBox*>();ASSERT_EQ(checks.size(),1);
  EXPECT_FALSE(checks[0]->isChecked());
  library.setDocument(c.doc());
  checks=library.findChildren<QCheckBox*>();ASSERT_EQ(checks.size(),1);
  EXPECT_FALSE(checks[0]->isChecked());
}
TEST(LayerUi, DirtyDestinationSaveCancelClearsIntentAndSaveNewRetainsSources) {
  DocumentController c; QString error; QWidget owner;
  QTemporaryDir files;ASSERT_TRUE(files.isValid());const auto savedPath=files.filePath("retained.ltcp");
  io::QtAtomicFileStore store;
  ProjectSessionFlow flow(c);
  ASSERT_TRUE(c.createCircle(100,100,2,&error));
  const auto original=c.layerProject();
  flow.requestNew(&owner);
  auto *dirty=owner.findChild<QDialog*>("dirtyProjectDialog"); ASSERT_NE(dirty,nullptr);
  control<QPushButton>(*dirty,"dirtySave")->click();
  auto *save=owner.findChild<QDialog*>("saveSnapshotDialog"); ASSERT_NE(save,nullptr);
  control<QLineEdit>(*save,"snapshotFilename")->setText("bad.epf");
  control<QPushButton>(*save,"snapshotConfirm")->click();
  EXPECT_EQ(c.layerProject(),original); EXPECT_FALSE(c.hasRetainedSnapshot());
  control<QPushButton>(*save,"snapshotCancel")->click();
  EXPECT_EQ(c.layerProject(),original);
  // A later standalone Save must not execute the canceled New destination.
  flow.requestSave(&owner);
  save=flow.activeDialog(); ASSERT_NE(save,nullptr);
  control<QLineEdit>(*save,"snapshotFilename")->setText(savedPath);
  control<QPushButton>(*save,"snapshotConfirm")->click();
  EXPECT_EQ(c.doc().library.size(),1u); EXPECT_FALSE(c.isDirty());
  c.setPartDemand(c.layerWorkspace().partId,3);
  flow.requestNew(&owner); dirty=flow.activeDialog(); ASSERT_NE(dirty,nullptr);
  control<QPushButton>(*dirty,"dirtySave")->click();
  save=flow.activeDialog(); ASSERT_NE(save,nullptr);
  control<QPushButton>(*save,"snapshotConfirm")->click();
  EXPECT_TRUE(c.doc().library.empty()); EXPECT_FALSE(c.isDirty());
  ASSERT_TRUE(c.openProject(savedPath,store,&error));
  ASSERT_EQ(c.doc().library.size(),1u); EXPECT_EQ(c.doc().library[0].demand,3);
}
TEST(LayerUi, DirtyCancelAndOpenCancelPreserveDocumentDiscardNewClearsIt) {
  DocumentController c; QString error; QWidget owner; ProjectSessionFlow flow(c);
  QTemporaryDir files;ASSERT_TRUE(files.isValid());const auto savedPath=files.filePath("target.ltcp");
  io::QtAtomicFileStore store;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));
  ASSERT_TRUE(c.saveProject(savedPath,store,&error));
  c.setPartDemand(c.layerWorkspace().partId,4);
  const auto before=c.layerProject();
  flow.requestNew(&owner);
  control<QPushButton>(*flow.activeDialog(),"dirtyCancel")->click();
  EXPECT_EQ(c.layerProject(),before);
  flow.requestOpen(&owner);
  control<QPushButton>(*flow.activeDialog(),"dirtyDiscard")->click();
  control<QPushButton>(*flow.activeDialog(),"snapshotCancel")->click();
  EXPECT_EQ(c.layerProject(),before); EXPECT_TRUE(c.isDirty());
  flow.requestNew(&owner);
  control<QPushButton>(*flow.activeDialog(),"dirtyDiscard")->click();
  EXPECT_TRUE(c.doc().library.empty()); EXPECT_FALSE(c.isDirty());
  flow.requestOpen(&owner);
  control<QLineEdit>(*flow.activeDialog(),"snapshotFilename")->setText(savedPath);
  control<QPushButton>(*flow.activeDialog(),"snapshotConfirm")->click();
  ASSERT_EQ(c.doc().library.size(),1u); EXPECT_EQ(c.doc().library[0].demand,1);
}
TEST(LayerUi, SharedSectionCheckedDialogUsesNonRepresentativeSourceAndAtomicCancel) {
  DocumentController c;QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));const auto a=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createCircle(100,200,2,&error));const auto b=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createCircle(100,200,3,&error));
  NestDialog dialog(c,{QString::fromStdString(b)},nullptr);
  auto *table=control<QTableWidget>(dialog,"nestPartsTable");ASSERT_EQ(table->rowCount(),2);
  control<QComboBox>(dialog,"nestScope")->setCurrentIndex(1);
  table->item(0,1)->setText("1000");table->item(0,2)->setText("1");
  table->item(1,1)->setText("invalid outside scope");
  control<QPushButton>(dialog,"nestConfirm")->click();
  ASSERT_EQ(c.layerProject().results.size(),1u);
  EXPECT_EQ(c.layerProject().results[0].partIds,(std::vector<std::string>{b}));
  EXPECT_DOUBLE_EQ(c.layerProject().results[0].stock->lengthMm,1000);
  ManualStockDialog manual(c,QString::fromStdString(b),nullptr);
  EXPECT_EQ(control<QComboBox>(manual,"manualStockSection")->currentIndex(),0);
  const auto before=c.layerProject();manual.reject();EXPECT_EQ(c.layerProject(),before);
  ManualStockDialog confirm(c,QString::fromStdString(b),nullptr);
  control<QPushButton>(confirm,"manualStockConfirm")->click();
  ASSERT_EQ(c.layerProject().results.size(),2u);
  EXPECT_TRUE(sameStockSection(c.layerProject(),a,c.layerProject().results.back().sectionPartId));
  const auto captured=c.captureSnapshot();
  auto bad=captured;bad.document.layerProject.parts[0].sectionKey="round/40/2";
  const auto live=c.layerProject();EXPECT_FALSE(c.restoreSnapshot(bad,&error));EXPECT_EQ(c.layerProject(),live);
  ASSERT_TRUE(c.restoreSnapshot(captured,&error))<<error.toStdString();
}
TEST(LayerUi, SharedSectionBusyStaleAndContextChangeNeverCommit) {
  DocumentController c;QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));const auto a=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createCircle(100,200,2,&error));const auto b=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createManualStock(a,6000,2,0,&error));const auto id=c.layerProject().results[0].id;
  NestDialog changed(c,{},nullptr);ASSERT_TRUE(c.setPartDemand(a,2));const auto stale=c.layerProject();
  control<QPushButton>(changed,"nestConfirm")->click();EXPECT_EQ(c.layerProject(),stale);
  EXPECT_FALSE(c.placeManualResult(id,b,&error));EXPECT_EQ(c.layerProject(),stale);
  c.setPlaybackBusy(true);const auto busy=c.layerProject();
  EXPECT_FALSE(c.autoNest(NestScope::All,{},6000,2,0,&error));EXPECT_EQ(c.layerProject(),busy);
  EXPECT_FALSE(c.createManualStock(a,6000,2,0,&error));EXPECT_EQ(c.layerProject(),busy);
  EXPECT_FALSE(c.placeManualResult(id,b,&error));EXPECT_EQ(c.layerProject(),busy);
}
TEST(LayerUi, SharedSectionPlaceButtonsTrackChecksCompatibilityDemandAndLock) {
  DocumentController c;QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));const auto a=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createCircle(100,200,2,&error));const auto b=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createCircle(80,200,2,&error));const auto x=c.layerWorkspace().partId;
  ASSERT_TRUE(c.createManualStock(a,6000,2,0,&error));const auto id=c.layerProject().results[0].id;
  ASSERT_TRUE(c.setResultLocked(id,true,&error));c.setLayerResultContext(id);
  PartsListWidget library;library.setDocument(c.doc());
  QObject::connect(&library,&PartsListWidget::checkedPartsChanged,[&]{library.setLayerContext(c.layerProject(),c.layerWorkspace());});
  auto rows=library.findChildren<QWidget*>("partRow");
  for(auto *row:rows)row->findChild<QCheckBox*>()->setChecked(false);
  auto *tool=control<QToolButton>(library,"placeCheckedPart");auto *context=control<QPushButton>(library,"contextPlacePart");
  EXPECT_FALSE(tool->isEnabled());EXPECT_FALSE(context->isEnabled());
  for(auto *row:rows)if(row->property("partId").toString()==QString::fromStdString(x))row->findChild<QCheckBox*>()->setChecked(true);
  EXPECT_FALSE(tool->isEnabled());EXPECT_FALSE(context->isEnabled());
  for(auto *row:rows)row->findChild<QCheckBox*>()->setChecked(false);
  for(auto *row:rows)if(row->property("partId").toString()==QString::fromStdString(b))row->findChild<QCheckBox*>()->setChecked(true);
  EXPECT_TRUE(tool->isEnabled());EXPECT_TRUE(context->isEnabled());
  ASSERT_TRUE(c.placeManualResult(id,b,&error));library.setLayerContext(c.layerProject(),c.layerWorkspace());
  EXPECT_FALSE(tool->isEnabled());EXPECT_FALSE(context->isEnabled());EXPECT_TRUE(c.layerProject().results[0].locked);
}
TEST(LayerUi, StockPersistentInputsStartIdleAfterDialogShows) {
  DocumentController c;seed(c);NestDialog dialog(c,{},nullptr);
  auto *table=control<QTableWidget>(dialog,"nestPartsTable");
  const auto inputs=table->findChildren<QLineEdit*>();ASSERT_EQ(inputs.size(),2);
  for(auto *input:inputs)std::printf("before-show class=%s selected=%d focus=%d\n",input->metaObject()->className(),input->hasSelectedText(),input->hasFocus());
  dialog.show();QApplication::processEvents();
  for(auto *input:inputs) {
    std::printf("after-show class=%s selected=%d focus=%d\n",input->metaObject()->className(),input->hasSelectedText(),input->hasFocus());
    EXPECT_FALSE(input->hasSelectedText());
  }
}
int main(int argc, char **argv) {
  installQtCrtTrace();
  QApplication app(argc, argv);
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
