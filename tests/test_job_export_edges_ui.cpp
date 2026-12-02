#include <ui/DocumentController.h>
#include <ui/MainWindow.h>
#include <ui/RibbonToolbar.h>
#include <ui/dialogs/ResultExportDialog.h>
#include <QAction>
#include <QApplication>
#include <QEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QTextEdit>
#include <gtest/gtest.h>
#include <algorithm>

using namespace ltc;
namespace {
QString seed(DocumentController &c) {
    EXPECT_TRUE(c.createCircle(100,100,2));
    EXPECT_TRUE(c.autoNest(NestScope::All,{},6000,2,0));
    const auto id=c.layerProject().results.back().id;c.setLayerResultContext(id);
    return QString::fromStdString(id);
}
struct Store : io::IAtomicFileStore {
    int begins=0;std::function<void()> onBegin;
    struct Write : io::IAtomicWrite {
        size_t write(std::string_view b)override{return b.size();}
        bool commit()override{return true;}void cancel()noexcept override{}
    };
    std::unique_ptr<io::IAtomicWrite> begin(const std::filesystem::path &)override {
        ++begins;if(onBegin)onBegin();return std::make_unique<Write>();
    }
    std::string read(const std::filesystem::path &,size_t)override{return {};}
};
QPushButton *button(QObject &o,const char *name){return o.findChild<QPushButton*>(name);}
}
TEST(JobExportUi, SinglePrimaryRouteNoLegacyGcode) {
    MainWindow w;auto *c=w.findChild<DocumentController*>();const auto id=seed(*c);
    auto *ribbon=w.findChild<RibbonToolbar*>();auto *menu=w.findChild<QAction*>("menu-job-export");
    ASSERT_NE(menu,nullptr);EXPECT_FALSE(menu->text().contains("G-code"));
    for(auto *entry:{menu,ribbon->action("review-export")}) {
        ASSERT_NE(entry,nullptr);entry->trigger();
        auto *dialog=w.findChild<QDialog*>("resultExportDialog");ASSERT_NE(dialog,nullptr);
        EXPECT_NE(button(*dialog,"exportBuildPreview"),nullptr);dialog->reject();
        QApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
    }
}
TEST(JobExportUi, FilenameAndFormContextRejectWithoutPreparingPaths) {
    DocumentController c;auto id=seed(c);ResultExportDialog dialog(c,id,{});
    dialog.findChild<QLineEdit*>("exportFilename")->setText("../job.ltcp");
    button(dialog,"exportBuildPreview")->click();
    EXPECT_TRUE(dialog.findChild<QLabel*>("exportError")->text().contains("filename"));
    EXPECT_EQ(c.camPaths(c.doc().library[0].id),nullptr);
    dialog.findChild<QLineEdit*>("exportFilename")->setText("job.ltcp");c.markDirty();
    button(dialog,"exportBuildPreview")->click();
    EXPECT_TRUE(dialog.findChild<QLabel*>("exportError")->text().contains("Context changed"));
}
TEST(JobExportUi, ContextChangeInsideChooserNeverBeginsWrite) {
    DocumentController c;auto id=seed(c);Store store;
    ResultExportDialog dialog(c,id,{},nullptr,[&](QWidget*,const QString&){c.markDirty();return "job.ltcp";},&store);
    button(dialog,"exportBuildPreview")->click();button(dialog,"exportWrite")->click();QApplication::processEvents();
    EXPECT_EQ(store.begins,0);EXPECT_FALSE(button(dialog,"exportWrite")->isEnabled());
    EXPECT_TRUE(dialog.findChild<QLabel*>("exportWriteError")->text().contains("Context changed"));
}
TEST(JobExportUi, BusyDisablesAllExitControlsAndNestedWriteRejects) {
    DocumentController c;auto id=seed(c);Store store;QString error;
    ResultExportDialog dialog(c,id,{},nullptr,[](QWidget*,const QString&){return "job.ltcp";},&store);
    button(dialog,"exportBuildPreview")->click();
    ResultExportDialog active(c,id,{},nullptr,[](QWidget*,const QString&){return "job.ltcp";},&store);
    button(active,"exportBuildPreview")->click();
    active.show();
    store.onBegin=[&]{
        for(const auto *name:{"exportWrite","exportDone","exportCancel","exportClose"})
            EXPECT_FALSE(button(active,name)->isEnabled());
        EXPECT_TRUE(button(active,"exportWrite")->text().contains("Writing"));
        active.reject();EXPECT_TRUE(active.isVisible());
        EXPECT_FALSE(c.prepareJobExport(ResultScope::Current,id,{},&error));
        EXPECT_TRUE(error.contains("busy"));
    };
    button(active,"exportWrite")->click();QApplication::processEvents();
    EXPECT_EQ(store.begins,1);EXPECT_TRUE(button(active,"exportDone")->isEnabled());
}
TEST(JobExportUi, DestroyedDialogCancelsQueuedWrite) {
    DocumentController c;auto id=seed(c);Store store;
    auto *dialog=new ResultExportDialog(c,id,{},nullptr,[](QWidget*,const QString&){return "job.ltcp";},&store);
    button(*dialog,"exportBuildPreview")->click();button(*dialog,"exportWrite")->click();
    delete dialog;QApplication::processEvents();EXPECT_EQ(store.begins,0);
}
TEST(JobExportUi, DestroyedDialogDuringStoreDoesNotReceiveLateReceipt) {
    DocumentController c;auto id=seed(c);Store store;
    QPointer<ResultExportDialog> dialog=new ResultExportDialog(c,id,{},nullptr,[](QWidget*,const QString&){return "job.ltcp";},&store);
    button(*dialog,"exportBuildPreview")->click();store.onBegin=[&]{delete dialog.data();};
    button(*dialog,"exportWrite")->click();QApplication::processEvents();
    EXPECT_TRUE(dialog.isNull());EXPECT_EQ(store.begins,1);EXPECT_TRUE(c.isDirty());
}
TEST(JobExportUi, DestroyedControllerDuringStoreClosesWithoutLateReceipt) {
    auto *c=new DocumentController;auto id=seed(*c);Store store;
    ResultExportDialog dialog(*c,id,{},nullptr,[](QWidget*,const QString&){return "job.ltcp";},&store);
    button(dialog,"exportBuildPreview")->click();store.onBegin=[&]{delete c;};
    button(dialog,"exportWrite")->click();QApplication::processEvents();
    EXPECT_EQ(store.begins,1);EXPECT_TRUE(dialog.findChild<QLabel*>("exportReceipt")->text().isEmpty());
}
TEST(JobExportUi, MissingSourcePathsRejectWithQualifiedPartAndNoWrite) {
    DocumentController c;auto id=seed(c);const auto part=c.layerWorkspace().partId;
    c.docMutable().features.features[0].sourceCurves.curves.clear();
    QString error;EXPECT_FALSE(c.prepareJobExport(ResultScope::Current,id,{},&error));
    EXPECT_TRUE(error.contains(QString::fromStdString(part)))<<error.toStdString();
    EXPECT_EQ(c.camPaths(part),nullptr);
}
TEST(JobExportUi, RejectedCompetingPreviewDoesNotInvalidateWritingSnapshot) {
    DocumentController c;auto id=seed(c);Store store;QString error;
    const auto candidate=c.prepareJobExport(ResultScope::Current,id,{},&error);ASSERT_TRUE(candidate);
    store.onBegin=[&]{
        EXPECT_FALSE(c.prepareJobExport(ResultScope::Current,id,{},&error));
        EXPECT_TRUE(c.isJobExportCurrent(candidate));
    };
    EXPECT_TRUE(c.writeJobExport(candidate,"job.ltcp",store,&error));
    EXPECT_TRUE(c.isJobExportCurrent(candidate));
}
TEST(JobExportUi, PreviewShowsActualQualifiedManualOrder) {
    DocumentController c;auto id=seed(c);auto order=c.layerProject().results[0].order;
    std::reverse(order.begin(),order.end());ASSERT_TRUE(c.sortResult(id.toStdString(),order));
    ResultExportDialog dialog(c,id,{});button(dialog,"exportBuildPreview")->click();
    const auto text=dialog.findChild<QTextEdit*>("exportPreviewText")->toPlainText();
    EXPECT_TRUE(text.contains(QString::fromStdString(order.front())))<<text.toStdString();
}
TEST(JobExportUi, LongReceiptRemainsAccessibleInsideApprovedStatusBounds) {
    DocumentController c;auto id=seed(c);Store store;
    const auto destination=QString("C:/")+QString(220,'x')+"/tube-job.ltcp";
    ResultExportDialog dialog(c,id,{},nullptr,[destination](QWidget*,const QString&){return destination;},&store);
    dialog.show();button(dialog,"exportBuildPreview")->click();button(dialog,"exportWrite")->click();
    QApplication::processEvents();
    auto *area=dialog.findChild<QScrollArea*>("exportReceiptArea");
    ASSERT_NE(area,nullptr)<<"Long receipts need accessible overflow, not clipped bytes";
    auto *receipt=dialog.findChild<QLabel*>("exportReceipt");ASSERT_NE(receipt,nullptr);
    EXPECT_EQ(dialog.size(),QSize(820,488));EXPECT_EQ(area->geometry(),QRect(15,376,790,48));
    EXPECT_TRUE(receipt->text().contains(destination));EXPECT_TRUE(receipt->text().contains("Bytes:"));
    EXPECT_GT(area->verticalScrollBar()->maximum(),0);
    area->verticalScrollBar()->setValue(area->verticalScrollBar()->maximum());
    EXPECT_LE(receipt->mapTo(area->viewport(),QPoint(0,receipt->height())).y(),area->viewport()->height());
}
TEST(JobExportUi, AlreadyDirtyRevisionChangeImmediatelyDisablesExport) {
    DocumentController c;auto id=seed(c);ASSERT_TRUE(c.isDirty());
    ResultExportDialog dialog(c,id,{});button(dialog,"exportBuildPreview")->click();
    ASSERT_TRUE(button(dialog,"exportWrite")->isEnabled());
    c.markDirty();
    EXPECT_FALSE(button(dialog,"exportWrite")->isEnabled());
    EXPECT_TRUE(dialog.findChild<QLabel*>("exportWriteError")->text().contains("Context changed"));
}
