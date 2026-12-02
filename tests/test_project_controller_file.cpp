#include <ui/DocumentController.h>
#include <io/IAtomicFileStore.h>
#include <io/QtAtomicFileStore.h>
#include <QDir>
#include <QUuid>
#include <gtest/gtest.h>
#include <functional>

using namespace ltc;
namespace {
struct Store : io::IAtomicFileStore {
  std::string bytes="old file", staged;
  bool failWrite=false,failCommit=false,canceled=false,began=false;
  std::function<void()> onCommit,onRead;
  struct Write : io::IAtomicWrite {
    Store &s;explicit Write(Store &s):s(s){}
    size_t write(std::string_view bytes) override {s.staged=bytes;return s.failWrite?0:bytes.size();}
    bool commit() override {if(s.failCommit)return false;s.bytes=s.staged;if(s.onCommit)s.onCommit();return true;}
    void cancel() noexcept override {s.canceled=true;}
  };
  std::unique_ptr<io::IAtomicWrite> begin(const std::filesystem::path &) override {began=true;return std::make_unique<Write>(*this);}
  std::string read(const std::filesystem::path &,size_t limit) override {
    if(bytes.size()>limit)throw io::FileStoreError(io::FileStoreErrorCode::LimitExceeded,"Too large");
    if(onRead)onRead();return bytes;
  }
};
void seed(DocumentController &c) {QString e;ASSERT_TRUE(c.createCircle(50,200,2,&e))<<e.toStdString();}
}
TEST(ProjectControllerFile, AtomicSaveAndFreshControllerOpenRestoreRealCircle) {
  DocumentController c;seed(c);QString error;Store store;
  ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error));
  const auto before=c.captureProject();
  ASSERT_TRUE(c.saveProject("part.ltcp",store,&error))<<error.toStdString();
  EXPECT_FALSE(c.isDirty());EXPECT_EQ(c.projectFilename(),"part.ltcp");
  DocumentController reopened;
  ASSERT_TRUE(reopened.openProject("relocated.ltcp",store,&error))<<error.toStdString();
  EXPECT_EQ(reopened.captureProject().project,before.project);
  EXPECT_FALSE(reopened.isDirty());EXPECT_FALSE(reopened.hasToolpaths());
  EXPECT_EQ(reopened.doc().features.features.size(),2u);
  ASSERT_TRUE(reopened.createCircle(60,150,2,&error));EXPECT_EQ(reopened.doc().library.back().id,"part-2");
}
TEST(ProjectControllerFile, FailedWriteOrCommitNeverCleansOrAdvancesDestination) {
  for(bool failCommit:{false,true}) {
    DocumentController c;seed(c);c.selectAllFeatures();Store store;QString error;
    store.failCommit=failCommit;store.failWrite=!failCommit;
    const auto before=c.captureSnapshot();const auto selected=c.selectedFeatureIds();
    EXPECT_FALSE(c.saveProject("failed.ltcp",store,&error));EXPECT_FALSE(error.isEmpty());
    EXPECT_EQ(store.bytes,"old file");EXPECT_TRUE(store.canceled);
    EXPECT_EQ(c.layerProject(),before.document.layerProject);EXPECT_EQ(c.selectedFeatureIds(),selected);
    EXPECT_TRUE(c.isDirty());EXPECT_TRUE(c.projectFilename().isEmpty());
  }
}
TEST(ProjectControllerFile, LateSaveCannotCleanNewContentOrAnotherGeneration) {
  for(bool newGeneration:{false,true}) {
    DocumentController c;seed(c);Store store;QString error;
    store.onCommit=[&]{if(newGeneration){c.newProject(true);seed(c);}else c.setPartDemand(c.layerWorkspace().partId,2);};
    EXPECT_FALSE(c.saveProject("late.ltcp",store,&error));
    EXPECT_TRUE(c.isDirty());EXPECT_TRUE(c.projectFilename().isEmpty());
    EXPECT_EQ(io::decodeProject(store.bytes).project.parts[0].demand,1);
  }
}
TEST(ProjectControllerFile, InvalidAndUnsupportedOpenPreserveDocumentAndSelection) {
  DocumentController c;seed(c);c.selectAllFeatures();Store store;QString error;
  const auto before=c.captureProject();const auto clock=c.layerProject();const auto selected=c.selectedFeatureIds();
  for(int kind=0;kind<3;++kind) {
    auto invalid=before;
    if(kind==0)store.bytes="invalid JSON";
    else if(kind==1){invalid.project.parts[0].profile.kind=CamProfileKind::Ellipse;
      invalid.project.parts[0].profile.widthMm=50;invalid.project.parts[0].profile.heightMm=40;store.bytes=io::encodeProject(invalid);}
    else {invalid.project.parts[0].contours[0].ref.localId="not-produced";store.bytes=io::encodeProject(invalid);}
    EXPECT_FALSE(c.openProject("bad.ltcp",store,&error));EXPECT_FALSE(error.isEmpty());
    EXPECT_EQ(c.captureProject(),before);EXPECT_EQ(c.layerProject(),clock);
    EXPECT_EQ(c.selectedFeatureIds(),selected);EXPECT_TRUE(c.isDirty());EXPECT_TRUE(c.projectFilename().isEmpty());
  }
}
TEST(ProjectControllerFile, StaleOpenKeepsCapturedDemandAndOrderAndEngineMismatch) {
  DocumentController c;seed(c);Store store;QString error;
  ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error));
  const auto fresh=c.captureProject();ASSERT_TRUE(c.setPartDemand(c.layerWorkspace().partId,2));
  auto stale=c.captureProject();stale.engineSignature="older-engine";store.bytes=io::encodeProject(stale);
  DocumentController reopened;ASSERT_TRUE(reopened.openProject("stale.ltcp",store,&error))<<error.toStdString();
  const auto after=reopened.captureProject();
  EXPECT_EQ(after.project.results[0].inputStamps,fresh.project.results[0].inputStamps);
  EXPECT_EQ(after.project.results[0].order,fresh.project.results[0].order);
  EXPECT_TRUE(reopened.layerProject().results[0].stale.contains("EngineMismatch"));
  EXPECT_FALSE(reopened.isDirty());EXPECT_FALSE(reopened.canUseResult(reopened.layerProject().results[0].id,ResultAction::Export));
}
TEST(ProjectControllerFile, ChangedGenerationDuringReadCannotReplaceNewDocument) {
  DocumentController c;seed(c);Store store;QString error;
  store.bytes=io::encodeProject(c.captureProject());
  store.onRead=[&]{c.newProject(true);seed(c);c.setPartDemand(c.layerWorkspace().partId,4);};
  EXPECT_FALSE(c.openProject("late-open.ltcp",store,&error));
  EXPECT_EQ(c.doc().library[0].demand,4);EXPECT_TRUE(c.isDirty());EXPECT_TRUE(c.projectFilename().isEmpty());
}
TEST(ProjectControllerFile, ActualAtomicFileRoundTripUsesEmbeddedDxf) {
  const auto dir=QString("debug_output/r5-controller-%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
  ASSERT_TRUE(QDir().mkpath(dir));const auto path=QDir(dir).absoluteFilePath("editable.ltcp");
  DocumentController c;seed(c);QString error;
  auto prepared=c.prepareDxf("tests/fixtures/ltcp/triangle-cut.dxf");ASSERT_TRUE(prepared.success)<<prepared.message.toStdString();
  ASSERT_TRUE(c.commitImport(prepared,{},&error));const auto before=c.captureProject();io::QtAtomicFileStore store;
  ASSERT_TRUE(c.saveProject(path,store,&error))<<error.toStdString();
  DocumentController reopened;ASSERT_TRUE(reopened.openProject(path,store,&error))<<error.toStdString();
  EXPECT_EQ(reopened.captureProject().project,before.project);
  EXPECT_EQ(reopened.captureProject().assets,before.assets);
  EXPECT_FALSE(reopened.isDirty());EXPECT_FALSE(reopened.hasToolpaths());
}
