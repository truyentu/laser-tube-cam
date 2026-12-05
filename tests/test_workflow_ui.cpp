#include <ui/MainWindow.h>
#include <ui/ProjectSessionFlow.h>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
#include <QToolButton>
#include <QSlider>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QEventLoop>
#include <QTimer>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QJsonObject>
#include <numbers>
#include <io/QtAtomicFileStore.h>
#include <algorithm>
#include <gtest/gtest.h>

using namespace ltc;
TEST(WorkflowWave1B, ProcessMainClickDifferentiatesAndCaretOpensConfigurationMenu) {
  MainWindow window;window.show();QApplication::processEvents();auto *c=window.findChild<DocumentController*>();QString error;
  PartDrawSpec s;s.profile.type=ProfileType::Angle;s.profile.width=80;s.profile.height=60;s.profile.wallThickness=5;s.profile.length=200;
  ASSERT_TRUE(c->createStandardPart(s,&error));QApplication::processEvents();auto *button=window.findChild<QToolButton*>("tool-process");ASSERT_NE(button,nullptr);auto *processAction=window.findChild<RibbonToolbar*>()->action("tool-process");ASSERT_EQ(button->defaultAction(),processAction);auto *menu=processAction->menu();ASSERT_NE(menu,nullptr);
  button->click();EXPECT_EQ(c->doc().features.features.size(),6u);EXPECT_FALSE(menu->isVisible());
  const auto before=c->captureProject().project;
  const QPointF point(button->width()/2.,61);QMouseEvent press(QEvent::MouseButtonPress,point,point,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
  QApplication::sendEvent(button,&press);QMouseEvent release(QEvent::MouseButtonRelease,point,point,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);QApplication::sendEvent(button,&release);QApplication::processEvents();
  EXPECT_TRUE(menu->isVisible());EXPECT_EQ(menu->actions().size(),3);EXPECT_EQ(c->captureProject().project,before);menu->close();
}
TEST(WorkflowWave1A, CurrentViewportUsesMiterSolidRatherThanPlacementEnvelope) {
  MainWindow window;window.show();QApplication::processEvents();
  auto *c=window.findChild<DocumentController*>();PartDrawSpec s;
  s.profile.outerRadius=25;s.profile.wallThickness=2;s.profile.length=200;
  s.beginMiterDeg=45;s.endMiterDeg=30;QString error;
  ASSERT_TRUE(c->createStandardPart(s,&error))<<error.toStdString();QApplication::processEvents();
  auto *viewer=window.findChild<TubeViewerWidget*>();ASSERT_NE(viewer,nullptr);
  const auto view=viewer->viewToolDiagnostics();
  EXPECT_NEAR(view.value("sourceBodyVolumeMm3").toDouble(),std::numbers::pi*(25*25-23*23)*200,.01);
}
namespace {
std::string createResult(MainWindow &window) {
  auto *controller=window.findChild<DocumentController*>();
  QString error;
  EXPECT_TRUE(controller->createCircle(100,100,2,&error))<<error.toStdString();
  EXPECT_TRUE(controller->autoNest(NestScope::All,{},6000,2,0,&error))<<error.toStdString();
  const auto id=controller->layerProject().results.back().id;
  controller->setLayerResultContext(id);
  QApplication::processEvents();
  return id;
}
}
TEST(WorkflowUi, FreshResultReviewDoesNotRequireGeometricToolpaths) {
  MainWindow window;
  createResult(window);
  auto *controller=window.findChild<DocumentController*>();
  EXPECT_FALSE(controller->hasToolpaths());
  auto *scope=window.findChild<QLabel*>("playbackScope");ASSERT_NE(scope,nullptr);
  EXPECT_TRUE(scope->text().contains("ordinal"))<<scope->text().toStdString();
  auto *play=window.findChild<QPushButton*>("reviewPlay");ASSERT_NE(play,nullptr);
  EXPECT_TRUE(play->isEnabled());
  const auto before=controller->captureSnapshot();
  play->click();EXPECT_TRUE(controller->layerWorkspace().busy);
  auto *stop=window.findChild<QPushButton*>("reviewStop");ASSERT_NE(stop,nullptr);
  stop->click();EXPECT_FALSE(controller->layerWorkspace().busy);
  EXPECT_EQ(controller->layerProject(),before.document.layerProject);
  controller->setLayerPartContext();EXPECT_FALSE(play->isEnabled());
}
TEST(WorkflowUi, ManualSortStagesPicksInlineAndCancelNeverChangesResult) {
  MainWindow window;const auto id=createResult(window);
  auto *controller=window.findChild<DocumentController*>();
  const auto before=controller->captureSnapshot();
  auto *ribbon=window.findChild<RibbonToolbar*>();ASSERT_NE(ribbon,nullptr);
  ribbon->action("tool-sort")->trigger();
  auto *menu=window.findChild<QMenu*>("resultSortMenu");ASSERT_NE(menu,nullptr);
  menu->actions().back()->trigger();menu->close();
  auto *bar=window.findChild<QWidget*>("manualSortBar");ASSERT_NE(bar,nullptr);
  EXPECT_FALSE(bar->isHidden());
  EXPECT_EQ(window.findChild<QDialog*>("manualSortDialog"),nullptr);
  EXPECT_THROW(controller->captureSnapshot(),LayerError);
  const auto order=controller->layerProject().results.back().order;
  auto *viewer=window.findChild<TubeViewerWidget*>();ASSERT_NE(viewer,nullptr);
  // Exercise the actual viewport signal boundary with a real result-owned ID.
  EXPECT_TRUE(QMetaObject::invokeMethod(viewer,"resultContourClicked",Qt::DirectConnection,
      Q_ARG(QString,QString::fromStdString(id)),Q_ARG(QString,QString::fromStdString(order.back()))));
  EXPECT_EQ(controller->layerProject(),before.document.layerProject);
  auto *cancel=bar->findChild<QPushButton*>("manualCancel");ASSERT_NE(cancel,nullptr);
  cancel->click();EXPECT_TRUE(bar->isHidden());EXPECT_FALSE(controller->layerWorkspace().busy);
  EXPECT_EQ(controller->layerProject(),before.document.layerProject);
}
TEST(WorkflowUi, ManualMenuMouseClickStartsInlineStaging) {
  MainWindow window;window.show();createResult(window);
  auto *controller=window.findChild<DocumentController*>();
  window.findChild<RibbonToolbar*>()->action("tool-sort")->trigger();
  QApplication::processEvents();
  auto *menu=window.findChild<QMenu*>("resultSortMenu");ASSERT_NE(menu,nullptr);
  auto *action=menu->actions().back();
  bool dispatched=false;
  QObject::connect(action,&QAction::triggered,&window,[&]{dispatched=true;});
  const auto point=menu->actionGeometry(action).center();
  const auto global=menu->mapToGlobal(point);
  EXPECT_TRUE(menu->isVisible());EXPECT_TRUE(menu->isEnabled());EXPECT_TRUE(action->isEnabled());
  EXPECT_EQ(menu->actionAt(point),action);
  for(auto *item:menu->actions()) {
    if(item->text().isEmpty())continue;
    EXPECT_EQ(menu->actionAt(menu->actionGeometry(item).center()),item);
  }
  QMouseEvent move(QEvent::MouseMove,point,global,Qt::NoButton,Qt::NoButton,Qt::NoModifier);
  QApplication::sendEvent(menu,&move);
  QMouseEvent press(QEvent::MouseButtonPress,point,global,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
  QApplication::sendEvent(menu,&press);
  EXPECT_EQ(menu->activeAction(),action);
  QMouseEvent release(QEvent::MouseButtonRelease,point,global,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
  QApplication::sendEvent(menu,&release);
  QApplication::processEvents();
  EXPECT_TRUE(dispatched);
  auto *bar=window.findChild<QWidget*>("manualSortBar");ASSERT_NE(bar,nullptr);
  EXPECT_TRUE(bar->isVisible());
  EXPECT_TRUE(controller->layerWorkspace().busy);
  window.findChild<QPushButton*>("manualCancel")->click();
}
TEST(WorkflowUi, ManualFinishCommitsUniquePicksAndPreservesAccounting) {
  MainWindow window;const auto id=createResult(window);
  auto *controller=window.findChild<DocumentController*>();
  const auto before=controller->layerProject();
  auto *ribbon=window.findChild<RibbonToolbar*>();ribbon->action("tool-sort")->trigger();
  auto *menu=window.findChild<QMenu*>("resultSortMenu");ASSERT_NE(menu,nullptr);
  menu->actions().back()->trigger();menu->close();
  auto *finish=window.findChild<QPushButton*>("manualFinish");ASSERT_NE(finish,nullptr);
  auto *viewer=window.findChild<TubeViewerWidget*>();
  const auto picked=QString::fromStdString(before.results.back().order.back());
  for(int i=0;i<2;++i)EXPECT_TRUE(QMetaObject::invokeMethod(viewer,"resultContourClicked",Qt::DirectConnection,
      Q_ARG(QString,QString::fromStdString(id)),Q_ARG(QString,picked)));
  finish->click();EXPECT_FALSE(controller->layerWorkspace().busy);
  const auto &result=controller->layerProject().results.back();
  EXPECT_EQ(result.order.front(),picked.toStdString());
  EXPECT_EQ(result.order.size(),before.results.back().order.size());
  EXPECT_EQ(result.placementItems,before.results.back().placementItems);
  EXPECT_EQ(result.stock,before.results.back().stock);
  EXPECT_EQ(controller->layerProject().parts,before.parts);
}
TEST(WorkflowUi, SelectedReviewAndSpeedSeekStopAreReadOnly) {
  MainWindow window;const auto id=createResult(window);
  auto *controller=window.findChild<DocumentController*>();
  auto *viewer=window.findChild<TubeViewerWidget*>();
  const auto before=controller->captureSnapshot();
  const auto contour=QString::fromStdString(before.document.layerProject.results.back().order.back());
  ASSERT_TRUE(QMetaObject::invokeMethod(viewer,"resultContourClicked",Qt::DirectConnection,
      Q_ARG(QString,QString::fromStdString(id)),Q_ARG(QString,contour)));
  EXPECT_TRUE(window.findChild<QLabel*>("playbackScope")->text().contains("Selected 1"));
  auto *speed=window.findChild<QComboBox*>("reviewSpeed");ASSERT_NE(speed,nullptr);
  ASSERT_EQ(speed->count(),6);
  EXPECT_DOUBLE_EQ(speed->itemData(0).toDouble(),0.1);
  EXPECT_DOUBLE_EQ(speed->itemData(3).toDouble(),1.0);
  EXPECT_DOUBLE_EQ(speed->itemData(5).toDouble(),4.0);
  speed->setCurrentIndex(speed->findData(4.0));
  auto *seek=window.findChild<QSlider*>("reviewProgress");ASSERT_NE(seek,nullptr);
  seek->setValue(67);EXPECT_EQ(seek->value(),67);
  auto *play=window.findChild<QPushButton*>("reviewPlay");ASSERT_NE(play,nullptr);
  play->click();EXPECT_TRUE(controller->layerWorkspace().busy);
  window.findChild<QPushButton*>("reviewStop")->click();EXPECT_FALSE(controller->layerWorkspace().busy);
  EXPECT_EQ(controller->layerProject(),before.document.layerProject);
  const auto source=controller->layerProject().parts.front().id;
  controller->setPartDemand(source,2);EXPECT_FALSE(play->isEnabled());
}
TEST(WorkflowUi, ChangingContextCancelsManualStagingWithoutMutation) {
  MainWindow window;createResult(window);
  auto *controller=window.findChild<DocumentController*>();
  const auto before=controller->captureSnapshot();
  window.findChild<RibbonToolbar*>()->action("tool-sort")->trigger();
  auto *menu=window.findChild<QMenu*>("resultSortMenu");ASSERT_NE(menu,nullptr);
  menu->actions().back()->trigger();menu->close();
  auto *bar=window.findChild<QWidget*>("manualSortBar");ASSERT_NE(bar,nullptr);
  controller->setLayerPartContext();
  EXPECT_TRUE(bar->isHidden());EXPECT_FALSE(controller->layerWorkspace().busy);
  EXPECT_EQ(controller->layerProject(),before.document.layerProject);
}
TEST(WorkflowUi, EmptyManualFinishAndDuplicateSelectionAreNoOps) {
  MainWindow window;const auto id=createResult(window);
  auto *c=window.findChild<DocumentController*>();QString error;
  QTemporaryDir files;ASSERT_TRUE(files.isValid());io::QtAtomicFileStore store;
  ASSERT_TRUE(c->saveProject(files.filePath("manual.ltcp"),store,&error));const auto before=c->captureSnapshot();
  window.findChild<RibbonToolbar*>()->action("tool-sort")->trigger();
  auto *menu=window.findChild<QMenu*>("resultSortMenu");ASSERT_NE(menu,nullptr);
  menu->actions().back()->trigger();menu->close();
  auto *finish=window.findChild<QPushButton*>("manualFinish");ASSERT_NE(finish,nullptr);finish->click();
  EXPECT_FALSE(c->isDirty());EXPECT_EQ(c->layerProject(),before.document.layerProject);
  const auto contour=QString::fromStdString(before.document.layerProject.results.back().order.front());
  auto *viewer=window.findChild<TubeViewerWidget*>();
  for(int i=0;i<2;++i)ASSERT_TRUE(QMetaObject::invokeMethod(viewer,"resultContourClicked",Qt::DirectConnection,
      Q_ARG(QString,QString::fromStdString(id)),Q_ARG(QString,contour)));
  EXPECT_TRUE(window.findChild<QLabel*>("playbackScope")->text().startsWith("All"));
  EXPECT_EQ(c->layerProject(),before.document.layerProject);EXPECT_FALSE(c->isDirty());
}
TEST(WorkflowUi, ReviewTimerUsesSpeedAndCompletionRestartAndPauseRetainPosition) {
  MainWindow window;createResult(window);auto *c=window.findChild<DocumentController*>();
  auto *speed=window.findChild<QComboBox*>("reviewSpeed");ASSERT_NE(speed,nullptr);
  const int idx4x=speed->findData(4.0);ASSERT_GE(idx4x,0);speed->setCurrentIndex(idx4x);
  auto *seek=window.findChild<QSlider*>("reviewProgress");ASSERT_NE(seek,nullptr);
  auto *play=window.findChild<QPushButton*>("reviewPlay");ASSERT_NE(play,nullptr);
  const auto before=c->layerProject();seek->setValue(100);play->click();EXPECT_EQ(seek->value(),0);
  QEventLoop loop;QTimer deadline;deadline.setSingleShot(true);
  QObject::connect(&deadline,&QTimer::timeout,&loop,&QEventLoop::quit);
  int firstProgress=0;
  auto progress=QObject::connect(seek,&QSlider::valueChanged,&loop,[&](int value){
    if(value>0&&firstProgress==0){firstProgress=value;loop.quit();}
  });
  deadline.start(5000);loop.exec();deadline.stop();QObject::disconnect(progress);
  EXPECT_EQ(firstProgress,8);ASSERT_TRUE(c->layerWorkspace().busy);
  const int pausedAt=seek->value();play->click();
  EXPECT_FALSE(c->layerWorkspace().busy);EXPECT_EQ(seek->value(),pausedAt);
  seek->setValue(99);
  progress=QObject::connect(seek,&QSlider::valueChanged,&loop,[&](int value){if(value==100)loop.quit();});
  play->click();deadline.start(5000);loop.exec();deadline.stop();QObject::disconnect(progress);
  EXPECT_EQ(seek->value(),100);EXPECT_FALSE(c->layerWorkspace().busy);EXPECT_EQ(c->layerProject(),before);
}
TEST(WorkflowUi, FaceSortRetainsApprovedFormAndValidationWithoutInventingSolver) {
  MainWindow window;createResult(window);auto *c=window.findChild<DocumentController*>();
  const auto before=c->layerProject();window.findChild<RibbonToolbar*>()->action("tool-sort")->trigger();
  auto *menu=window.findChild<QMenu*>("resultSortMenu");ASSERT_NE(menu,nullptr);
  QAction *face=nullptr;for(auto *action:menu->actions())if(action->text()=="Sort by face...")face=action;
  ASSERT_NE(face,nullptr);ASSERT_TRUE(face->isEnabled());face->trigger();menu->close();
  auto *dialog=window.findChild<QDialog*>("faceSortDialog");ASSERT_NE(dialog,nullptr);
  auto *length=dialog->findChild<QLineEdit*>("faceSegmentLength");ASSERT_NE(length,nullptr);
  auto *confirm=dialog->findChild<QPushButton*>("faceConfirm");ASSERT_NE(confirm,nullptr);
  length->setText("0");confirm->click();
  EXPECT_TRUE(dialog->findChild<QLabel*>("faceError")->text().contains("positive"));
  length->setText("100");confirm->click();EXPECT_TRUE(dialog->isHidden());
  EXPECT_EQ(c->layerProject().results.size(),before.results.size());
}

TEST(WorkflowUi, Wave2BSortYFaceAndStaticReviewControlsCommitRealProducers) {
  MainWindow window; const auto id=createResult(window); auto *c=window.findChild<DocumentController*>();
  auto *ribbon=window.findChild<RibbonToolbar*>(); ASSERT_NE(ribbon,nullptr);
  ribbon->action("tool-sort")->trigger(); auto *menu=window.findChild<QMenu*>("resultSortMenu"); ASSERT_NE(menu,nullptr);
  QAction *alongY=nullptr,*face=nullptr;
  for(auto *a:menu->actions()){if(a->text()=="Sort along Y axis")alongY=a;if(a->text()=="Sort by face...")face=a;}
  ASSERT_NE(alongY,nullptr); ASSERT_TRUE(alongY->isEnabled()); ASSERT_NE(face,nullptr); ASSERT_TRUE(face->isEnabled());
  auto reversed=c->layerProject().results.back().order; std::reverse(reversed.begin(),reversed.end());
  ASSERT_TRUE(c->sortResult(id,reversed));
  const auto before=c->layerProject().results.back().order; alongY->trigger(); menu->close();
  EXPECT_NE(c->layerProject().results.back().order,before); EXPECT_TRUE(c->canUndo());
  ribbon->action("tool-sort")->trigger(); menu=window.findChild<QMenu*>("resultSortMenu"); ASSERT_NE(menu,nullptr);
  face=menu->actions().at(2); face->trigger(); menu->close();
  auto *dialog=window.findChild<QDialog*>("faceSortDialog"); ASSERT_NE(dialog,nullptr);
  auto *spin=dialog->findChild<QDoubleSpinBox*>("faceSegmentLength"); ASSERT_NE(spin,nullptr); spin->setValue(100);
  dialog->findChild<QPushButton*>("faceConfirm")->click(); EXPECT_TRUE(dialog->isHidden());
  auto *viewer=window.findChild<TubeViewerWidget*>(); ASSERT_NE(viewer,nullptr);
  const auto key=QString::fromStdString(c->layerProject().results.back().order.front());
  ASSERT_TRUE(QMetaObject::invokeMethod(viewer,"resultContourClicked",Qt::DirectConnection,Q_ARG(QString,QString::fromStdString(id)),Q_ARG(QString,key)));
  auto *bar=window.findChild<QWidget*>("camPlayback"); ASSERT_NE(bar,nullptr);
  for(const auto *name:{"reviewMoveFirst","reviewMoveEarlier","reviewMoveLater","reviewMoveLast"}) {
    auto *button=bar->findChild<QPushButton*>(name); ASSERT_NE(button,nullptr); EXPECT_GE(button->x(),0); EXPECT_LE(button->x()+button->width(),bar->width());
  }
}
TEST(WorkflowUi, ExportSummaryUsesResultSourcesCompensationAndRevisionInsteadOfActivePart) {
  DocumentController c;QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error));const auto a=c.layerWorkspace().partId;
  auto craft=c.beginCraft(CraftOperation::Compensation);craft.request.all=true;
  craft.request.settings=CompensationIntent{.25,CompensationSide::Outward};c.commitCraft(craft);
  ASSERT_TRUE(c.createCircle(100,200,2,&error));const auto b=c.layerWorkspace().partId;
  ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error));const auto id=QString::fromStdString(c.layerProject().results.back().id);
  const auto before=c.layerProject();const bool dirty=c.isDirty();QString summary;
  ASSERT_TRUE(c.buildResultExportSummary(ResultScope::Current,id,{},&summary,&error));
  EXPECT_TRUE(summary.contains("Source "+QString::fromStdString(a)+" · Craft revision 1"))<<summary.toStdString();
  EXPECT_TRUE(summary.contains("Compensation: outward 0.25 mm"))<<summary.toStdString();
  EXPECT_TRUE(summary.contains("Source "+QString::fromStdString(b)+" · Craft revision 0"));
  EXPECT_TRUE(summary.contains("no compensation"));EXPECT_EQ(c.layerProject(),before);EXPECT_EQ(c.isDirty(),dirty);
  c.setPartDemand(a,2);EXPECT_FALSE(c.buildResultExportSummary(ResultScope::Current,id,{},&summary,&error));
}
TEST(WorkflowUi, IntegratedAuthoringReviewAndDiskRestoreRetainDataAndResetTransientReview) {
  MainWindow window;auto *c=window.findChild<DocumentController*>();QString error;
  QTemporaryDir files;ASSERT_TRUE(files.isValid());const auto savedPath=files.filePath("chain.ltcp");
  auto *ribbon=window.findChild<RibbonToolbar*>();
  ASSERT_TRUE(c->createCircle(100,100,2,&error));const auto a=c->layerWorkspace().partId;
  ASSERT_TRUE(c->createCircle(100,200,2,&error));const auto b=c->layerWorkspace().partId;
  auto assign=c->beginLayerAssign();assign.all=true;assign.target=layerId(2);c->commitAssign(assign);
  auto craft=c->beginCraft(CraftOperation::Compensation);craft.request.all=true;
  craft.request.settings=CompensationIntent{.25,CompensationSide::Outward};c->commitCraft(craft);
  ASSERT_TRUE(c->autoNest(NestScope::All,{},6000,2,0,&error));const auto id=QString::fromStdString(c->layerProject().results.back().id);
  c->setLayerResultContext(id.toStdString());
  auto *viewer=window.findChild<TubeViewerWidget*>();
  ribbon->action("tool-sort")->trigger();auto *menu=window.findChild<QMenu*>("resultSortMenu");ASSERT_NE(menu,nullptr);
  menu->actions().back()->trigger();menu->close();
  const auto last=QString::fromStdString(c->layerProject().results.back().order.back());
  ASSERT_TRUE(QMetaObject::invokeMethod(viewer,"resultContourClicked",Qt::DirectConnection,Q_ARG(QString,id),Q_ARG(QString,last)));
  window.findChild<QPushButton*>("manualFinish")->click();
  ASSERT_TRUE(QMetaObject::invokeMethod(viewer,"resultContourClicked",Qt::DirectConnection,Q_ARG(QString,id),Q_ARG(QString,last)));
  window.findChild<QPushButton*>("reviewPlay")->click();window.findChild<QPushButton*>("reviewStop")->click();
  QString summary;ASSERT_TRUE(c->buildResultExportSummary(ResultScope::Current,id,{},&summary,&error));
  EXPECT_TRUE(summary.contains("Compensation: outward 0.25 mm"));
  ribbon->action("save-snapshot")->trigger();auto *save=window.findChild<QDialog*>("saveSnapshotDialog");ASSERT_NE(save,nullptr);
  save->findChild<QLineEdit*>("snapshotFilename")->setText("bad.epf");save->findChild<QPushButton*>("snapshotConfirm")->click();
  EXPECT_FALSE(c->hasRetainedSnapshot());EXPECT_TRUE(c->isDirty());
  save->findChild<QLineEdit*>("snapshotFilename")->setText(savedPath);save->findChild<QPushButton*>("snapshotConfirm")->click();
  EXPECT_FALSE(c->hasRetainedSnapshot());EXPECT_FALSE(c->isDirty());
  const auto retained=c->captureSnapshot();const auto oldDraft=c->beginLayerEdit();
  ASSERT_TRUE(c->setPartDemand(b,2));const auto stale=c->layerProject();
  EXPECT_FALSE(window.findChild<QPushButton*>("reviewPlay")->isEnabled());
  ribbon->action("new-project")->trigger();auto *dirty=window.findChild<QDialog*>("dirtyProjectDialog");ASSERT_NE(dirty,nullptr);
  dirty->findChild<QPushButton*>("dirtyCancel")->click();EXPECT_EQ(c->layerProject(),stale);
  QApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
  ribbon->action("new-project")->trigger();dirty=window.findChild<QDialog*>("dirtyProjectDialog");ASSERT_NE(dirty,nullptr);
  dirty->findChild<QPushButton*>("dirtySave")->click();
  save=window.findChild<QDialog*>("saveSnapshotDialog");ASSERT_NE(save,nullptr);save->findChild<QPushButton*>("snapshotCancel")->click();
  EXPECT_EQ(c->layerProject(),stale);QApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
  ribbon->action("new-project")->trigger();dirty=window.findChild<QDialog*>("dirtyProjectDialog");ASSERT_NE(dirty,nullptr);
  dirty->findChild<QPushButton*>("dirtyDiscard")->click();EXPECT_TRUE(c->doc().library.empty());
  QApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
  ribbon->action("open-snapshot")->trigger();auto *open=window.findChild<QDialog*>("openSnapshotDialog");ASSERT_NE(open,nullptr);
  open->findChild<QLineEdit*>("snapshotFilename")->setText(savedPath);
  open->findChild<QPushButton*>("snapshotConfirm")->click();
  ASSERT_EQ(c->doc().library.size(),2u);EXPECT_EQ(c->doc().library[0].id,a);EXPECT_EQ(c->doc().library[1].id,b);
  EXPECT_EQ(c->doc().library[1].demand,1);EXPECT_EQ(c->doc().library[1].craft,retained.document.library[1].craft);
  EXPECT_EQ(c->layerProject().parts,retained.document.layerProject.parts);EXPECT_EQ(c->layerProject().results,retained.document.layerProject.results);
  EXPECT_EQ(c->layerProject().layers,retained.document.layerProject.layers);EXPECT_GT(c->layerProject().generation,retained.document.layerProject.generation);
  EXPECT_FALSE(c->isDirty());EXPECT_TRUE(c->selectedFeatureIds().empty());EXPECT_FALSE(c->layerWorkspace().resultContext);
  EXPECT_EQ(window.findChild<QSlider*>("reviewProgress")->value(),0);EXPECT_FALSE(window.findChild<QPushButton*>("reviewPlay")->isEnabled());
  auto draft=oldDraft;EXPECT_THROW(c->commitLayers(draft),LayerError);
}
TEST(WorkflowUi, DirtyOpenPinsDiskDestinationBeforeSavingTheCurrentDocumentElsewhere) {
  DocumentController c;QWidget owner;ProjectSessionFlow flow(c);QString error;
  QTemporaryDir files;ASSERT_TRUE(files.isValid());io::QtAtomicFileStore store;
  const auto target=files.filePath("target.ltcp"),current=files.filePath("current.ltcp");
  ASSERT_TRUE(c.createCircle(100,100,2,&error));const auto source=c.layerWorkspace().partId;
  ASSERT_TRUE(c.saveProject(target,store,&error));
  ASSERT_TRUE(c.setPartDemand(source,2));flow.requestOpen(&owner);
  ASSERT_NE(flow.activeDialog(),nullptr);flow.activeDialog()->findChild<QPushButton*>("dirtySave")->click();
  ASSERT_NE(flow.activeDialog(),nullptr);flow.activeDialog()->findChild<QLineEdit*>("snapshotFilename")->setText(current);
  flow.activeDialog()->findChild<QPushButton*>("snapshotConfirm")->click();
  auto *open=flow.activeDialog();ASSERT_NE(open,nullptr);
  EXPECT_EQ(open->findChild<QLineEdit*>("snapshotFilename")->text(),target);
  open->findChild<QPushButton*>("snapshotConfirm")->click();
  ASSERT_EQ(c.doc().library.size(),1u);EXPECT_EQ(c.doc().library[0].demand,1);
  EXPECT_EQ(c.projectFilename(),target);
  ASSERT_TRUE(c.openProject(current,store,&error));EXPECT_EQ(c.doc().library[0].demand,2);
}
TEST(WorkflowUi, ManualOrderIgnoresSeekShortcutsWhileControlsAreDisabled) {
  MainWindow window;createResult(window);auto *c=window.findChild<DocumentController*>();
  const auto before=c->layerProject();window.findChild<RibbonToolbar*>()->action("tool-sort")->trigger();
  auto *menu=window.findChild<QMenu*>("resultSortMenu");ASSERT_NE(menu,nullptr);
  menu->actions().back()->trigger();menu->close();
  auto *seek=window.findChild<QSlider*>("reviewProgress");ASSERT_NE(seek,nullptr);EXPECT_FALSE(seek->isEnabled());
  for(auto *shortcut:window.findChildren<QShortcut*>())if(shortcut->key()==QKeySequence(Qt::Key_End))
    ASSERT_TRUE(QMetaObject::invokeMethod(shortcut,"activated",Qt::DirectConnection));
  EXPECT_EQ(seek->value(),0);EXPECT_EQ(c->layerProject(),before);
  window.findChild<QPushButton*>("manualCancel")->click();
}

TEST(WorkflowWave3A, AddPartDialogAndScopeNoticeRemainCleanAndBounded) {
  MainWindow window;
  window.resize(1366, 768);
  window.show();
  QApplication::processEvents();

  auto *c = window.findChild<DocumentController *>();
  auto *addBtn = window.findChild<QToolButton *>("addPart");
  ASSERT_NE(c, nullptr);
  ASSERT_NE(addBtn, nullptr);
  const auto before = c->layerProject();

  int actionCount = 0;
  QString openedDialogName;
  QSize openedDialogSize;
  QTimer::singleShot(0, [&]() {
    auto *addMenu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
    if (!addMenu) return;
    actionCount = static_cast<int>(addMenu->actions().size());
    QAction *railingAct = addMenu->actions().size() > 4 ? addMenu->actions().at(4) : nullptr;
    addMenu->close();
    if (railingAct) {
      QTimer::singleShot(0, [&]() {
        if (auto *anyModal = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
          openedDialogName = anyModal->objectName();
          openedDialogSize = anyModal->size();
          anyModal->reject();
        }
      });
      railingAct->trigger();
    }
  });
  addBtn->click();
  QApplication::processEvents();

  EXPECT_EQ(actionCount, 7);
  EXPECT_EQ(openedDialogName, "addRailingPartDialog");
  EXPECT_EQ(openedDialogSize, QSize(943, 624));
  EXPECT_EQ(c->layerProject(), before);
}
