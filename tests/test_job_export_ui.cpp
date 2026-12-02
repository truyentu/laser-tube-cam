#include <ui/DocumentController.h>
#include <ui/JobExportFlow.h>
#include <ui/dialogs/ResultExportDialog.h>
#include <io/JobFile.h>
#include <io/QtAtomicFileStore.h>
#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTextEdit>
#include <gtest/gtest.h>
#include <functional>
using namespace ltc;
namespace {
struct Store : io::IAtomicFileStore {
    std::string old="old destination";int begins=0;bool fail=false,cancelled=false;
    std::function<void()> onBegin;
    struct Write : io::IAtomicWrite {
        Store &owner;std::string bytes;
        explicit Write(Store &owner):owner(owner) {}
        std::size_t write(std::string_view data) override {bytes=data;return data.size();}
        bool commit() override {if(owner.fail)return false;owner.old=bytes;return true;}
        void cancel() noexcept override {owner.cancelled=true;}
    };
    std::unique_ptr<io::IAtomicWrite> begin(const std::filesystem::path &) override {
        ++begins;if(onBegin)onBegin();return std::make_unique<Write>(*this);
    }
    std::string read(const std::filesystem::path &,std::size_t) override {return old;}
};
QStringList seed(DocumentController &c) {
    QString error;EXPECT_TRUE(c.createCircle(100,100,2,&error))<<error.toStdString();
    const auto part=c.layerWorkspace().partId;EXPECT_TRUE(c.setPartDemand(part,3));
    EXPECT_TRUE(c.createManualStock(part,6000,2,0,&error));
    const auto first=c.layerProject().results.back().id;
    EXPECT_TRUE(c.placeManualResult(first,part,&error));
    EXPECT_TRUE(c.setResultLocked(first,true,&error));
    EXPECT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error));
    const auto second=c.layerProject().results.back().id;c.setLayerResultContext(second);
    return {QString::fromStdString(first),QString::fromStdString(second)};
}
auto preview(DocumentController &c,const QStringList &ids,ResultScope scope=ResultScope::Current) {
    QString error;auto value=c.prepareJobExport(scope,ids[1],{ids[0]},&error);
    EXPECT_TRUE(bool(value))<<error.toStdString();return value;
}
template<class T> T *control(QObject &owner,const char *name) {
    auto *value=owner.findChild<T*>(name);EXPECT_NE(value,nullptr)<<name;return value;
}
}
TEST(JobExportUi, ScopeAndPathGuards) {
    DocumentController c;const auto ids=seed(c);
    auto current=preview(c,ids);ASSERT_TRUE(bool(current));
    ASSERT_EQ(current->document.job.results.size(),1u);
    EXPECT_EQ(current->document.job.results[0].id,ids[1].toStdString());
    auto checked=preview(c,ids,ResultScope::Selected);ASSERT_TRUE(bool(checked));
    ASSERT_EQ(checked->document.job.results.size(),1u);
    EXPECT_EQ(checked->document.job.results[0].id,ids[0].toStdString());
    auto all=preview(c,ids,ResultScope::All);ASSERT_TRUE(bool(all));
    EXPECT_EQ(all->document.job.results.size(),2u);
    EXPECT_FALSE(all->document.job.paths.empty());
    QString error;Store store;EXPECT_FALSE(c.writeJobExport({}, {},store,&error));
    EXPECT_EQ(store.begins,0);
    EXPECT_FALSE(bool(c.prepareJobExport(ResultScope::Selected,ids[1],{},&error)));
}
TEST(JobExportUi, PreviewNoWriteAndNoImplicitLegacyGenerateNestSort) {
    DocumentController c;const auto ids=seed(c);const auto before=c.captureProject();
    const auto rev=c.layerProject().contentRevision;const bool dirty=c.isDirty();
    auto value=preview(c,ids);ASSERT_TRUE(bool(value));
    EXPECT_EQ(c.captureProject().project,before.project);
    EXPECT_EQ(c.layerProject().contentRevision,rev);EXPECT_EQ(c.isDirty(),dirty);
    EXPECT_TRUE(c.projectFilename().isEmpty());EXPECT_FALSE(c.hasToolpaths());
    EXPECT_FALSE(c.isGenerating());EXPECT_NE(c.camPaths(c.doc().library[0].id),nullptr);
}
TEST(JobExportUi, WriteSuccessDirtyUnchanged) {
    DocumentController c;const auto ids=seed(c);auto value=preview(c,ids);ASSERT_TRUE(bool(value));
    const auto before=c.captureProject().project;const bool dirty=c.isDirty();Store store;QString error;
    const auto receipt=c.writeJobExport(value,"job.ltcp",store,&error);ASSERT_TRUE(receipt)<<error.toStdString();
    EXPECT_EQ(receipt->bytes,store.old.size());EXPECT_EQ(receipt->path,"job.ltcp");
    const auto decoded=io::decodeCamJob(store.old);EXPECT_EQ(decoded.job.results.size(),1u);
    EXPECT_EQ(c.captureProject().project,before);EXPECT_EQ(c.isDirty(),dirty);
    EXPECT_TRUE(c.projectFilename().isEmpty());
}
TEST(JobExportUi, ContextChangeRequiresReopenAndSupersededCandidateRejects) {
    DocumentController c;const auto ids=seed(c);auto first=preview(c,ids);auto second=preview(c,ids);
    Store store;QString error;EXPECT_FALSE(c.writeJobExport(first,"job.ltcp",store,&error));
    c.markDirty();EXPECT_FALSE(c.writeJobExport(second,"job.ltcp",store,&error));
    EXPECT_TRUE(error.contains("Context changed"));EXPECT_EQ(store.begins,0);
}
TEST(JobExportUi, CompetingCamOperationAndBusyRejectBeforeWrite) {
    DocumentController c;const auto ids=seed(c);auto first=preview(c,ids);ASSERT_TRUE(bool(first));
    c.beginCamGeneration(c.doc().library[0].id);Store store;QString error;
    EXPECT_FALSE(c.writeJobExport(first,"job.ltcp",store,&error));c.cancelCamGeneration();
    auto second=preview(c,ids);c.setPlaybackBusy(true);
    EXPECT_FALSE(c.writeJobExport(second,"job.ltcp",store,&error));EXPECT_EQ(store.begins,0);
}
TEST(JobExportUi, RefusesCurrentEditableProjectDestinationAndHardlink) {
    DocumentController c;const auto ids=seed(c);QTemporaryDir dir;ASSERT_TRUE(dir.isValid());
    const auto path=dir.path()+"/editable.ltcp";io::QtAtomicFileStore real;QString error;
    ASSERT_TRUE(c.saveProject(path,real,&error))<<error.toStdString();
    auto value=preview(c,ids);ASSERT_TRUE(bool(value));Store store;
    EXPECT_FALSE(c.writeJobExport(value,path,store,&error));
    EXPECT_TRUE(error.contains("open editable project"));EXPECT_EQ(store.begins,0);
    const auto alias=dir.path()+"/alias.ltcp";
    std::filesystem::create_hard_link(std::filesystem::path(path.toStdWString()),std::filesystem::path(alias.toStdWString()));
    EXPECT_FALSE(c.writeJobExport(value,alias,store,&error));EXPECT_EQ(store.begins,0);
    EXPECT_EQ(c.projectFilename(),path);EXPECT_FALSE(c.isDirty());
}
TEST(JobExportUi, WriteFailurePreservesOldFileAndAllowsRetry) {
    DocumentController c;const auto ids=seed(c);auto value=preview(c,ids);ASSERT_TRUE(bool(value));
    const auto before=c.captureProject().project;Store store;store.fail=true;QString error;
    EXPECT_FALSE(c.writeJobExport(value,"job.ltcp",store,&error));
    EXPECT_EQ(store.old,"old destination");EXPECT_TRUE(store.cancelled);
    EXPECT_EQ(c.captureProject().project,before);store.fail=false;
    EXPECT_TRUE(c.writeJobExport(value,"job.ltcp",store,&error));EXPECT_EQ(store.begins,2);
}
TEST(JobExportUi, LateNewReceiptOwnsOriginalSnapshotAndNeverAcknowledgesNewDocument) {
    DocumentController c;const auto ids=seed(c);auto value=preview(c,ids);ASSERT_TRUE(bool(value));
    Store store;QString error;store.onBegin=[&]{EXPECT_TRUE(c.newProject(true,&error));
        EXPECT_TRUE(c.createCircle(50,200,2,&error));};
    const auto receipt=c.writeJobExport(value,"job.ltcp",store,&error);ASSERT_TRUE(receipt)<<error.toStdString();
    EXPECT_EQ(io::decodeCamJob(store.old).job.projectId,value->document.job.projectId);
    EXPECT_NE(c.layerProject().generation,value->token.generation);
    EXPECT_NEAR(c.captureProject().project.parts[0].profile.diameterMm,50,1e-9);
    EXPECT_NEAR(value->document.job.sources[0].captured.profile.diameterMm,100,1e-9);
    EXPECT_TRUE(c.isDirty());EXPECT_TRUE(c.projectFilename().isEmpty());
}
TEST(JobExportUi, DestinationCancelNoMutationAndDoneNoWrite) {
    DocumentController c;const auto ids=seed(c);const auto before=c.captureProject().project;Store store;
    ResultExportDialog dialog(c,ids[1],{ids[0]},nullptr,[](QWidget*,const QString&){return QString();},&store);
    control<QPushButton>(dialog,"exportBuildPreview")->click();
    auto *write=control<QPushButton>(dialog,"exportWrite");ASSERT_NE(write,nullptr);EXPECT_TRUE(write->isEnabled());
    write->click();QApplication::processEvents();EXPECT_EQ(store.begins,0);
    EXPECT_EQ(c.captureProject().project,before);
    control<QPushButton>(dialog,"exportDone")->click();EXPECT_EQ(dialog.result(),QDialog::Accepted);
}
TEST(JobExportUi, WriteFailureKeepsDialogAndOldFileThenShowsExactReceipt) {
    DocumentController c;const auto ids=seed(c);Store store;store.fail=true;
    ResultExportDialog dialog(c,ids[1],{},nullptr,[](QWidget*,const QString&){return "job.ltcp";},&store);
    control<QPushButton>(dialog,"exportBuildPreview")->click();
    auto *write=control<QPushButton>(dialog,"exportWrite");ASSERT_NE(write,nullptr);write->click();
    QApplication::processEvents();EXPECT_EQ(store.old,"old destination");
    EXPECT_TRUE(control<QLabel>(dialog,"exportWriteError")->text().contains("preserved"));
    EXPECT_TRUE(write->isEnabled());store.fail=false;write->click();QApplication::processEvents();
    EXPECT_TRUE(control<QLabel>(dialog,"exportReceipt")->text().contains("job.ltcp"));
    EXPECT_FALSE(control<QTextEdit>(dialog,"exportPreviewText")->toPlainText().contains("No file written"));
    EXPECT_TRUE(c.isDirty());
}
