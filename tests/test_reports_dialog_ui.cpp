#include <ui/DocumentController.h>
#include <ui/MainWindow.h>
#include <ui/dialogs/ReportsDialog.h>
#include <QApplication>
#include <QDialog>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyle>
#include <QStyleOptionButton>
#include <QTableWidget>
#include <gtest/gtest.h>

using namespace ltc;
namespace {
void sharedReport(DocumentController &c, double stock=6000) {
  QString error;
  ASSERT_TRUE(c.createCircle(100,100,2,&error))<<error.toStdString();
  ASSERT_TRUE(c.createCircle(100,200,2,&error))<<error.toStdString();
  ASSERT_TRUE(c.autoNest(NestScope::All,{},stock,2,0,&error))<<error.toStdString();
}
template<class T> T *item(QObject &owner,const char *id) {
  auto *found=owner.findChild<T*>(id);EXPECT_NE(found,nullptr)<<id;return found;
}
void escape(QWidget &target) {
  QKeyEvent key(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);
  QApplication::sendEvent(&target,&key);QApplication::processEvents();
}
}
TEST(ReportsDialogUi, TemplatesAndEveryDeferredControlPreserveDataAndScroll) {
  DocumentController c;sharedReport(c);const auto before=c.layerProject();const auto dirty=c.isDirty();
  ReportsDialog dialog(c.reportSnapshot());dialog.show();QApplication::processEvents();
  auto *preview=item<QScrollArea>(dialog,"reportPreview");ASSERT_NE(preview,nullptr);
  auto *detailed=item<QPushButton>(dialog,"reportDetailed");ASSERT_NE(detailed,nullptr);detailed->click();
  QApplication::processEvents();ASSERT_NE(dialog.findChild<QWidget*>("reportSummarySection"),nullptr);
  preview->verticalScrollBar()->setValue(120);const int scroll=preview->verticalScrollBar()->value();
  for(const auto &id:{"reportImportTemplate","reportExportTemplate","reportSaveAs","reportExcel","reportPdf","reportPrinting","reportQuotation"}) {
    auto *button=item<QPushButton>(dialog,id);ASSERT_NE(button,nullptr);button->click();QApplication::processEvents();
    auto *notice=item<QDialog>(dialog,"reportNotice");ASSERT_NE(notice,nullptr);EXPECT_TRUE(notice->isVisible());
    auto *reason=item<QLabel>(*notice,"reportNoticeReason");ASSERT_NE(reason,nullptr);EXPECT_FALSE(reason->text().isEmpty());
    escape(*notice);EXPECT_FALSE(notice->isVisible());EXPECT_TRUE(dialog.isVisible());
    EXPECT_EQ(preview->verticalScrollBar()->value(),scroll);EXPECT_TRUE(detailed->isChecked());
    EXPECT_EQ(c.layerProject(),before);EXPECT_EQ(c.isDirty(),dirty);
  }
  auto *save=item<QPushButton>(dialog,"reportSaveTemplate");ASSERT_NE(save,nullptr);EXPECT_FALSE(save->isEnabled());
  auto *simple=item<QPushButton>(dialog,"reportSimple");ASSERT_NE(simple,nullptr);simple->click();
  EXPECT_EQ(dialog.findChild<QWidget*>("reportSummarySection"),nullptr);
  EXPECT_TRUE(simple->isChecked());EXPECT_FALSE(detailed->isChecked());
  escape(dialog);EXPECT_FALSE(dialog.isVisible());EXPECT_EQ(c.layerProject(),before);
}
TEST(ReportsDialogUi, SourceEditDoesNotRefreshDetachedNumbersUntilReopen) {
  DocumentController c;sharedReport(c);ReportsDialog dialog(c.reportSnapshot());dialog.show();
  auto *total=item<QLabel>(dialog,"reportPlacedTotal");ASSERT_NE(total,nullptr);EXPECT_EQ(total->text(),"2");
  ASSERT_TRUE(c.setPartDemand(c.layerWorkspace().partId,2));
  item<QPushButton>(dialog,"reportDetailed")->click();
  EXPECT_EQ(item<QLabel>(dialog,"reportPlacedTotal")->text(),"2");
  ReportsDialog stale(c.reportSnapshot());stale.show();
  EXPECT_NE(stale.findChild<QWidget*>("reportUnavailable"),nullptr);
  EXPECT_EQ(stale.findChild<QLabel*>("reportPlacedTotal"),nullptr);
}
TEST(ReportsDialogUi, EmptyAndInvalidStatesRetainControlsWithoutNumericalTables) {
  for(const auto status:{ReportStatus::Empty,ReportStatus::Stale,ReportStatus::Invalid}) {
    ReportSnapshot snapshot;snapshot.status=status;snapshot.reason="Unavailable report input";
    ReportsDialog dialog(snapshot);dialog.show();QApplication::processEvents();
    EXPECT_NE(dialog.findChild<QWidget*>("reportUnavailable"),nullptr);
    EXPECT_EQ(dialog.findChild<QLabel*>("reportPlacedTotal"),nullptr);
    EXPECT_NE(dialog.findChild<QPushButton*>("reportDetailed"),nullptr);
    EXPECT_NE(dialog.findChild<QPushButton*>("reportPdf"),nullptr);
    auto *close=item<QPushButton>(dialog,"reportClose");ASSERT_NE(close,nullptr);
    close->click();EXPECT_FALSE(dialog.isVisible());
  }
}
TEST(ReportsDialogUi, ControlsStayInsideViewportAndQtTabCycleStaysModal) {
  DocumentController c;sharedReport(c);ReportsDialog dialog(c.reportSnapshot());dialog.show();QApplication::processEvents();
  EXPECT_EQ(dialog.size(),QSize(1366,768));
  for(auto *button:dialog.findChildren<QPushButton*>())if(button->isVisibleTo(&dialog))
    EXPECT_TRUE(dialog.rect().contains(QRect(button->mapTo(&dialog,QPoint()),button->size())))<<button->objectName().toStdString();
  auto *close=item<QPushButton>(dialog,"reportClose");ASSERT_NE(close,nullptr);close->setFocus();
  for(int i=0;i<18;++i) {
    QKeyEvent tab(QEvent::KeyPress,Qt::Key_Tab,Qt::NoModifier);QApplication::sendEvent(QApplication::focusWidget(),&tab);
    auto *focused=QApplication::focusWidget();ASSERT_NE(focused,nullptr);
    EXPECT_TRUE(focused==&dialog||dialog.isAncestorOf(focused));
  }
}
TEST(ReportsDialogUi, ActionCaptionsFitWithoutClippingAndAnchorsExposeSummaryAndTotals) {
  DocumentController c;sharedReport(c);ReportsDialog dialog(c.reportSnapshot());dialog.show();
  QApplication::processEvents();
  for(const auto &id:{"reportImportTemplate","reportExportTemplate","reportSaveTemplate","reportSaveAs","reportExcel","reportPdf","reportPrinting"}) {
    auto *button=item<QPushButton>(dialog,id);ASSERT_NE(button,nullptr);button->ensurePolished();
    QStyleOptionButton option;option.initFrom(button);
    const auto contents=button->style()->subElementRect(QStyle::SE_PushButtonContents,&option,button);
    EXPECT_LE(QFontMetrics(button->font()).horizontalAdvance(button->text()),contents.width())<<id;
  }
  item<QPushButton>(dialog,"reportDetailed")->click();
  dialog.scrollToSection("summary",true);
  auto *preview=item<QScrollArea>(dialog,"reportPreview");ASSERT_NE(preview,nullptr);
  EXPECT_GT(preview->verticalScrollBar()->value(),0);
  auto *summary=item<QWidget>(dialog,"reportSummarySection");ASSERT_NE(summary,nullptr);
  EXPECT_GE(summary->mapTo(preview->viewport(),QPoint()).y(),0);
  EXPECT_LT(summary->mapTo(preview->viewport(),QPoint()).y(),preview->viewport()->height());
  dialog.scrollToSection("totals");
  auto *total=item<QWidget>(dialog,"reportPlacedTotal");ASSERT_NE(total,nullptr);
  EXPECT_GE(total->mapTo(preview->viewport(),QPoint()).y(),0);
  EXPECT_LT(total->mapTo(preview->viewport(),QPoint()).y(),preview->viewport()->height());
}
TEST(ReportsDialogUi, FileMenuMouseEntryUsesAllResultsAndRestoresChecksAndFocus) {
  MainWindow window;window.show();auto *c=window.findChild<DocumentController*>();ASSERT_NE(c,nullptr);
  sharedReport(*c,200);auto *table=window.findChild<QTableWidget*>("nestingTable");ASSERT_NE(table,nullptr);
  ASSERT_EQ(table->rowCount(),2);table->item(0,0)->setCheckState(Qt::Checked);
  const auto before=c->layerProject();const auto workspace=c->layerWorkspace();
  auto *ribbon=window.findChild<RibbonToolbar*>();ASSERT_NE(ribbon,nullptr);
  auto *entry=ribbon->action("nesting-report");ASSERT_NE(entry,nullptr);EXPECT_TRUE(entry->isEnabled());
  auto *file=ribbon->action("tool-file");auto *menu=file->menu();ASSERT_NE(menu,nullptr);
  menu->popup(window.mapToGlobal(QPoint(400,200)));QApplication::processEvents();
  const auto point=menu->actionGeometry(entry).center(),global=menu->mapToGlobal(point);
  ASSERT_EQ(menu->actionAt(point),entry);
  QMouseEvent press(QEvent::MouseButtonPress,point,global,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
  QMouseEvent release(QEvent::MouseButtonRelease,point,global,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
  QApplication::sendEvent(menu,&press);QApplication::sendEvent(menu,&release);QApplication::processEvents();
  auto *dialog=window.findChild<QDialog*>("reportsDialog");ASSERT_NE(dialog,nullptr);EXPECT_TRUE(dialog->isVisible());
  EXPECT_TRUE(item<QLabel>(*dialog,"reportStatus")->text().contains("2 stocks"));
  item<QPushButton>(*dialog,"reportClose")->click();QApplication::processEvents();
  EXPECT_EQ(c->layerProject(),before);EXPECT_EQ(c->layerWorkspace().resultId,workspace.resultId);
  EXPECT_EQ(table->item(0,0)->checkState(),Qt::Checked);EXPECT_EQ(table->item(1,0)->checkState(),Qt::Unchecked);
  EXPECT_EQ(QApplication::focusWidget(),window.findChild<QToolButton*>("tool-file"));
}
TEST(ReportsDialogUi, EmptyEntryOpensButBusyPreventsBothFileDestinations) {
  MainWindow window;window.show();auto *c=window.findChild<DocumentController*>();ASSERT_NE(c,nullptr);
  auto *ribbon=window.findChild<RibbonToolbar*>();ASSERT_NE(ribbon,nullptr);
  auto *entry=ribbon->action("nesting-report");ASSERT_NE(entry,nullptr);EXPECT_TRUE(entry->isEnabled());entry->trigger();
  QApplication::processEvents();auto *dialog=window.findChild<QDialog*>("reportsDialog");ASSERT_NE(dialog,nullptr);
  EXPECT_NE(dialog->findChild<QWidget*>("reportUnavailable"),nullptr);dialog->close();
  QApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
  sharedReport(*c);c->setPlaybackBusy(true);
  EXPECT_FALSE(entry->isEnabled());EXPECT_FALSE(ribbon->action("report-quotation")->isEnabled());
  entry->trigger();EXPECT_EQ(window.findChild<QDialog*>("reportsDialog"),nullptr);
  c->setPlaybackBusy(false);EXPECT_TRUE(entry->isEnabled());
}
