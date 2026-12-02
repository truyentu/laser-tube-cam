#include <gtest/gtest.h>
#include <ui/MainWindow.h>
#include <ui/DocumentController.h>
#include <ui/RibbonToolbar.h>
#include <ui/TubeViewerWidget.h>
#include <ui/ViewTools.h>
#include <QApplication>
#include <QPushButton>
#include <QLabel>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QContextMenuEvent>
#include <QMenu>
#include <QTemporaryDir>
#include <QEventLoop>
#include <QTimer>
#include <io/QtAtomicFileStore.h>

using namespace ltc;
namespace {
struct MergeUi : testing::Test {
    MainWindow window;
    DocumentController* c=window.findChild<DocumentController*>();
    RibbonToolbar* r=window.findChild<RibbonToolbar*>();
    TubeViewerWidget* v=window.findChild<TubeViewerWidget*>();
    std::string result,part;
    void seed(int count=3) {
        ASSERT_TRUE(c->createCircle(50,100,2));part=c->layerWorkspace().partId;
        ASSERT_TRUE(c->setPartDemand(part,count));ASSERT_TRUE(c->createManualStock(part,1000,2,0));
        result=c->layerProject().results.back().id;
        for(int i=0;i<count;++i)ASSERT_TRUE(c->placeManualResult(result,part));
        c->setLayerResultContext(result);
    }
    void begin() {auto* a=r->action("merge-manual");ASSERT_NE(a,nullptr);ASSERT_TRUE(a->isEnabled());a->trigger();}
    void pick(int n) {auto* b=window.findChild<QPushButton*>(QString("placement-%1").arg(n));ASSERT_NE(b,nullptr);b->click();}
};
}
TEST_F(MergeUi, EntryRangeAndExitAreSessionOnly) {
    auto* entry=r->action("merge-manual");ASSERT_NE(entry,nullptr);EXPECT_FALSE(entry->isEnabled());
    seed();r->action("select-all")->trigger();const auto before=c->captureProject().project;
    EXPECT_TRUE(window.findChild<QLabel*>("contextViewState")->text().contains("6 selected · 6 Result contours"));
    for(int n=1;n<=8;++n)window.findChild<QToolButton*>(QString("viewLayer%1").arg(n))->click();
    EXPECT_TRUE(window.findChild<QLabel*>("contextViewState")->text().contains("6 selected · 6 Result contours"));
    begin();EXPECT_TRUE(window.property("manualMergeActive").toBool());
    EXPECT_FALSE(r->isEnabled());pick(3);pick(1);
    EXPECT_EQ(v->property("mergePlacementSelection").toStringList().size(),3);
    EXPECT_EQ(c->captureProject().project,before);
    auto* exit=window.findChild<QPushButton*>("manualMergeExit");ASSERT_NE(exit,nullptr);exit->click();
    EXPECT_FALSE(window.property("manualMergeActive").toBool());EXPECT_TRUE(r->isEnabled());
    EXPECT_EQ(c->captureProject().project,before);
    EXPECT_TRUE(window.findChild<QLabel*>("playbackScope")->text().contains("Selected 6 / 6"));
}

TEST_F(MergeUi, Wave2BAutoMergeDialogCommitsAndSupportsUndo) {
  seed(); auto *entry=r->findChild<QMenu*>("mergeEntryMenu"); ASSERT_NE(entry,nullptr);
  auto *automatic=r->action("merge-auto"); ASSERT_NE(automatic,nullptr); ASSERT_TRUE(automatic->isEnabled()); automatic->trigger();
  auto *dialog=window.findChild<QDialog*>("autoMergeDialog"); ASSERT_NE(dialog,nullptr);
  dialog->findChild<QPushButton*>("autoMergeConfirm")->click();
  EXPECT_FALSE(dialog->isVisible()); EXPECT_TRUE(c->canUndo());
}
TEST_F(MergeUi, ChipMergeFeedsQualifiedPseudoAndHistoryAndDisk) {
    seed();const auto items=c->layerProject().results.back().placementItems;begin();pick(1);pick(2);
    auto* commit=window.findChild<QAction*>("manualMergeCommit");ASSERT_NE(commit,nullptr);ASSERT_TRUE(commit->isEnabled());
    const auto rev=c->layerProject().contentRevision;commit->trigger();
    ASSERT_EQ(c->layerProject().results.back().mergeGroups.size(),1u);
    EXPECT_TRUE(window.findChild<QLabel*>("contextIdentity")->text().contains("1 Merge group"));
    EXPECT_EQ(c->layerProject().contentRevision,rev+1);EXPECT_FALSE(window.property("manualMergeActive").toBool());
    r->action("select-pseudo")->trigger();
    EXPECT_EQ(v->property("resultReviewSelection").toStringList().size(),2);
    EXPECT_TRUE(window.findChild<QLabel*>("contextViewState")->text().contains("2 selected · 6 Result contours"));
    const auto expected=std::set<std::string>{items[0].id+"/2",items[1].id+"/1"};
    EXPECT_EQ(queryViewSelection(inspectView(*c),ViewFilter{{},true}),expected);
    auto* undo=window.findChild<QAction*>("manualMergeUndo");auto* redo=window.findChild<QAction*>("manualMergeRedo");
    ASSERT_NE(undo,nullptr);ASSERT_NE(redo,nullptr);ASSERT_TRUE(undo->isEnabled());undo->trigger();
    EXPECT_TRUE(c->layerProject().results.back().mergeGroups.empty());ASSERT_TRUE(redo->isEnabled());redo->trigger();
    EXPECT_EQ(queryViewSelection(inspectView(*c),ViewFilter{{},true}),expected);
    QTemporaryDir directory;io::QtAtomicFileStore store;QString error;const auto filename=directory.filePath("merged.ltcp");
    ASSERT_TRUE(c->saveProject(filename,store,&error))<<error.toStdString();DocumentController reopened;
    ASSERT_TRUE(reopened.openProject(filename,store,&error))<<error.toStdString();reopened.setLayerResultContext(result);
    EXPECT_EQ(queryViewSelection(inspectView(reopened),ViewFilter{{},true}),expected);
    QString summary;EXPECT_FALSE(c->buildResultExportSummary(ResultScope::Current,QString::fromStdString(result),{},&summary,&error));
    EXPECT_TRUE(error.contains("Grouped Result export is unsupported"));
    commit->trigger();EXPECT_EQ(c->layerProject().results.back().mergeGroups.size(),1u);
}
TEST_F(MergeUi, ThirdPickResetsAndBodyUsesSameRange) {
    seed();begin();pick(1);pick(3);pick(2);
    EXPECT_EQ(v->property("mergePlacementSelection").toStringList().size(),1);
    const auto id=c->layerProject().results.back().placementItems[2].id;
    v->resultPlacementClicked(QString::fromStdString(result),QString::fromStdString(id));
    EXPECT_EQ(v->property("mergePlacementSelection").toStringList().size(),2);
    EXPECT_EQ(window.findChildren<QDialog*>("placementMenuDialog").size(),0);
}
TEST_F(MergeUi, StaleContextInvalidatesAndLateCommitCannotWrite) {
    seed();begin();pick(1);pick(2);auto* commit=window.findChild<QAction*>("manualMergeCommit");ASSERT_NE(commit,nullptr);
    c->setLayerPartContext();const auto before=c->captureProject().project;
    EXPECT_FALSE(window.property("manualMergeActive").toBool());commit->trigger();
    EXPECT_EQ(c->captureProject().project,before);EXPECT_FALSE(r->action("merge-manual")->isEnabled());
}
TEST_F(MergeUi, EscapeExitsWithoutWritingAndSingleCannotCommit) {
    seed();begin();pick(1);auto* commit=window.findChild<QAction*>("manualMergeCommit");ASSERT_NE(commit,nullptr);EXPECT_FALSE(commit->isEnabled());
    const auto before=c->captureProject().project;QKeyEvent escape(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);QApplication::sendEvent(v,&escape);
    EXPECT_FALSE(window.property("manualMergeActive").toBool());EXPECT_EQ(c->captureProject().project,before);
}
TEST_F(MergeUi, ModifiersExtendAndPopupEscapePrecedesModeExit) {
    seed(4);begin();pick(2);pick(3);
    auto* b=window.findChild<QPushButton*>("placement-1");ASSERT_NE(b,nullptr);
    QMouseEvent press(QEvent::MouseButtonPress,QPointF(4,4),QPointF(b->mapToGlobal(QPoint(4,4))),Qt::LeftButton,Qt::LeftButton,Qt::ControlModifier);
    QMouseEvent release(QEvent::MouseButtonRelease,QPointF(4,4),QPointF(b->mapToGlobal(QPoint(4,4))),Qt::LeftButton,Qt::NoButton,Qt::ControlModifier);
    QApplication::sendEvent(b,&press);QApplication::sendEvent(b,&release);
    EXPECT_EQ(v->property("mergePlacementSelection").toStringList().size(),3);
    QContextMenuEvent context(QContextMenuEvent::Mouse,{200,200},v->mapToGlobal(QPoint(200,200)));QApplication::sendEvent(v,&context);
    auto* menu=window.findChild<QMenu*>("manualMergeContextMenu");ASSERT_NE(menu,nullptr);EXPECT_TRUE(menu->isVisible());
    QKeyEvent escape(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);QApplication::sendEvent(v,&escape);
    EXPECT_FALSE(menu->isVisible());EXPECT_TRUE(window.property("manualMergeActive").toBool());
    QApplication::sendEvent(v,&escape);EXPECT_FALSE(window.property("manualMergeActive").toBool());
}
TEST_F(MergeUi, LockedBusyAndSourceRevisionRejectAndDisableHistory) {
    seed();ASSERT_TRUE(c->setResultLocked(result,true));EXPECT_FALSE(r->action("merge-manual")->isEnabled());
    ASSERT_TRUE(c->setResultLocked(result,false));begin();pick(1);pick(2);
    auto* undo=window.findChild<QAction*>("manualMergeUndo");ASSERT_NE(undo,nullptr);EXPECT_FALSE(undo->isEnabled());
    c->setPlaybackBusy(true);EXPECT_TRUE(window.property("manualMergeActive").toBool());
    auto* commit=window.findChild<QAction*>("manualMergeCommit");const auto busy=c->layerProject();
    commit->trigger();EXPECT_EQ(c->layerProject(),busy);c->setPlaybackBusy(false);
    window.findChild<QPushButton*>("manualMergeExit")->click();
    begin();pick(1);pick(2);ASSERT_TRUE(c->setPartDemand(part,4));
    const auto stale=c->captureProject().project;EXPECT_TRUE(window.property("manualMergeActive").toBool());
    commit->trigger();EXPECT_EQ(c->captureProject().project,stale);EXPECT_FALSE(r->action("merge-manual")->isEnabled());
}
TEST_F(MergeUi, AlreadyGroupedRangeAndForeignPickNeverAuthor) {
    seed();begin();pick(1);pick(2);auto* commit=window.findChild<QAction*>("manualMergeCommit");ASSERT_NE(commit,nullptr);commit->trigger();
    begin();pick(1);pick(2);EXPECT_FALSE(commit->isEnabled());
    EXPECT_FALSE(window.findChild<QLabel*>("manualMergeStatus")->text().isEmpty());
    const auto before=c->captureProject().project;v->resultPlacementClicked("foreign","unknown");commit->trigger();
    EXPECT_EQ(c->captureProject().project,before);
    window.findChild<QPushButton*>("manualMergeExit")->click();
}
TEST_F(MergeUi, OldPopupCannotCommitIntoReopenedSessionAndCloseDiscardsRange) {
    seed();begin();pick(1);pick(2);
    QContextMenuEvent context(QContextMenuEvent::Mouse,{200,200},v->mapToGlobal(QPoint(200,200)));QApplication::sendEvent(v,&context);
    auto* old=window.findChild<QAction*>("manualMergeCommitMenu");ASSERT_NE(old,nullptr);
    window.findChild<QPushButton*>("manualMergeExit")->click();begin();pick(2);pick(3);
    const auto before=c->captureProject().project;old->trigger();EXPECT_EQ(c->captureProject().project,before);
    window.close();EXPECT_FALSE(window.property("manualMergeActive").toBool());
    window.findChild<QAction*>("manualMergeCommit")->trigger();EXPECT_EQ(c->captureProject().project,before);
}
TEST_F(MergeUi, ResultMeasureRightClickStillCancelsMeasure) {
    seed();r->action("tool-measure")->trigger();ASSERT_TRUE(v->viewToolDiagnostics()["measuring"].toBool());
    QContextMenuEvent context(QContextMenuEvent::Mouse,{200,200},v->mapToGlobal(QPoint(200,200)));QApplication::sendEvent(v,&context);
    EXPECT_FALSE(v->viewToolDiagnostics()["measuring"].toBool());
}
TEST_F(MergeUi, ShownUndoDiscardsDelayedSourceFitAfterRestoringResultContext) {
    window.resize(1366,768);window.show();QApplication::processEvents();seed();
    begin();pick(1);pick(2);window.findChild<QAction*>("manualMergeCommit")->trigger();
    window.findChild<QAction*>("manualMergeUndo")->trigger();
    v->setViewPreset("left");const auto camera=v->camSceneDiagnostics().value("camera");
    QEventLoop settle;QTimer::singleShot(150,&settle,&QEventLoop::quit);settle.exec();
    EXPECT_EQ(v->camSceneDiagnostics()["camera"],camera);
    EXPECT_TRUE(c->layerWorkspace().resultContext);EXPECT_TRUE(c->layerProject().results.back().mergeGroups.empty());
    EXPECT_TRUE(window.findChild<QAction*>("manualMergeRedo")->isEnabled());
}
TEST_F(MergeUi, CurrentGroupedExportWarnsInPlaceAndFileExportRetainsScopeDialog) {
    seed();begin();pick(1);pick(2);window.findChild<QAction*>("manualMergeCommit")->trigger();
    const auto before=c->captureProject().project;
    window.findChild<QPushButton*>("contextExportCurrent")->click();
    auto* warning=window.findChild<QLabel*>("manualMergeExportWarning");ASSERT_NE(warning,nullptr);
    EXPECT_FALSE(warning->isHidden());EXPECT_TRUE(warning->text().contains("Export blocked: grouped Result"));
    EXPECT_EQ(window.findChild<QDialog*>("resultExportDialog"),nullptr);
    EXPECT_EQ(c->captureProject().project,before);
    c->setLayerPartContext();EXPECT_TRUE(warning->isHidden());c->setLayerResultContext(result);
    r->action("review-export")->trigger();
    auto* dialog=window.findChild<QDialog*>("resultExportDialog");ASSERT_NE(dialog,nullptr);
    dialog->findChild<QPushButton*>("exportBuildPreview")->click();
    EXPECT_TRUE(dialog->findChild<QLabel*>("exportError")->text().contains("Grouped Result export is unsupported"));
    EXPECT_EQ(c->captureProject().project,before);
}
