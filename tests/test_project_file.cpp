#include <gtest/gtest.h>
#include <io/ProjectFile.h>
#include "r5_authoring_fixture.h"
#include <functional>
#include <nlohmann/json.hpp>

using namespace ltc;
using namespace ltc::io;
namespace {
struct Store : IAtomicFileStore {
  std::string bytes="old file", staged;
  bool failWrite=false, failCommit=false, began=false, canceled=false;
  std::size_t requestedLimit=0;
  std::function<void()> onCommit;
  struct Writer : IAtomicWrite {
    Store &store;
    explicit Writer(Store &store):store(store) {}
    std::size_t write(std::string_view bytes) override { store.staged=bytes; return store.failWrite?0:bytes.size(); }
    bool commit() override {
      if (store.failCommit) return false;
      store.bytes=store.staged;
      if (store.onCommit) store.onCommit();
      return true;
    }
    void cancel() noexcept override {store.canceled=true;}
  };
  std::unique_ptr<IAtomicWrite> begin(const std::filesystem::path &) override {began=true;return std::make_unique<Writer>(*this);}
  std::string read(const std::filesystem::path &,std::size_t limit) override {
    requestedLimit=limit;
    if (bytes.size()>limit) throw FileStoreError(FileStoreErrorCode::LimitExceeded,"Too large");
    return bytes;
  }
};
LtcpProject snapshot() { LtcpProject value;value.project=test::authoringProject();return value; }
}

TEST(ProjectFile, SuccessfulAtomicSaveAcknowledgesOnlyItsExactToken) {
  const auto file=snapshot(); DocumentState state(file.project);
  state.markContentChanged(); const auto token=state.token(); Store store;
  const auto receipt=saveProjectFile(store,"project.ltcp",state,file);
  EXPECT_TRUE(receipt.acknowledged); EXPECT_EQ(receipt.encodedToken,token);
  EXPECT_EQ(receipt.bytes,store.bytes.size()); EXPECT_FALSE(state.isDirty());
  EXPECT_EQ(readProjectFile(store,"project.ltcp"),file);
  EXPECT_EQ(state.token(),token);
}
TEST(ProjectFile, WriteAndCommitFailurePreserveDirtyStateAndPriorFile) {
  for (bool commitFailure:{false,true}) {
    const auto file=snapshot(); DocumentState state(file.project); state.markContentChanged();
    const auto token=state.token(); Store store;store.failCommit=commitFailure;store.failWrite=!commitFailure;
    EXPECT_THROW(saveProjectFile(store,"project.ltcp",state,file),FileStoreError);
    EXPECT_EQ(store.bytes,"old file"); EXPECT_TRUE(store.canceled);
    EXPECT_EQ(state.token(),token); EXPECT_TRUE(state.isDirty()); EXPECT_EQ(state.savedRevision(),0u);
  }
}
TEST(ProjectFile, LateSaveCannotCleanNewerContent) {
  const auto file=snapshot(); DocumentState state(file.project);state.markContentChanged(); Store store;
  const auto token=state.token();
  store.onCommit=[&]{auto edited=state.project();edited.notes="new edit during commit";state.commitContent(edited,state.token());};
  const auto receipt=saveProjectFile(store,"project.ltcp",state,file);
  EXPECT_FALSE(receipt.acknowledged); EXPECT_EQ(receipt.encodedToken,token);
  EXPECT_TRUE(state.isDirty()); EXPECT_EQ(state.savedRevision(),0u);
  EXPECT_EQ(decodeProject(store.bytes),file);
  EXPECT_EQ(state.project().notes,"new edit during commit");
}
TEST(ProjectFile, LateSaveCannotCleanNewDocumentWithSameRevision) {
  const auto file=snapshot(); DocumentState state(file.project);state.markContentChanged(); Store store;
  store.onCommit=[&]{state.newProject(file.project);state.markContentChanged();};
  const auto receipt=saveProjectFile(store,"project.ltcp",state,file);
  EXPECT_FALSE(receipt.acknowledged); EXPECT_TRUE(state.isDirty());
  EXPECT_NE(state.generation(),receipt.encodedToken.generation);
  EXPECT_EQ(state.contentRevision(),receipt.encodedToken.contentRevision);
}
TEST(ProjectFile, SnapshotMismatchFailsBeforeOpeningDestination) {
  auto file=snapshot(); DocumentState state(file.project);file.project.notes="different snapshot"; Store store;
  EXPECT_THROW(saveProjectFile(store,"project.ltcp",state,file),DocumentStateError);
  EXPECT_FALSE(store.began);EXPECT_EQ(store.bytes,"old file");EXPECT_FALSE(state.isDirty());
}
TEST(ProjectFile, InvalidOrMissingAssetFileNeverReplacesCurrentDocument) {
  const auto file=snapshot(); DocumentState state(file.project);state.markContentChanged();
  const auto token=state.token(); const auto before=state.project(); Store store;
  store.bytes="invalid JSON";
  EXPECT_THROW(readProjectFile(store,"project.ltcp"),LtcpError);
  auto imported=file;
  imported.project.parts[0].source.kind=CamSourceKind::Step;
  imported.project.parts[0].source.assetId="missing";
  EXPECT_THROW(saveProjectFile(store,"project.ltcp",state,imported),DocumentStateError);
  imported.assets.push_back({"missing","model/step","sample.step",{1,2,3},""});
  auto root=nlohmann::json::parse(encodeProject(imported));
  root["assets"]=nlohmann::json::array();
  store.bytes=root.dump();
  EXPECT_THROW(readProjectFile(store,"project.ltcp"),LtcpError);
  EXPECT_EQ(state.project(),before);EXPECT_EQ(state.token(),token);EXPECT_TRUE(state.isDirty());
}
TEST(ProjectFile, EncodedReadLimitIsPassedToStoreBeforeDecoding) {
  Store store;store.bytes="12345"; LtcpLimits limits;limits.maxEncodedBytes=4;
  EXPECT_THROW(readProjectFile(store,"project.ltcp",limits),FileStoreError);
  EXPECT_EQ(store.requestedLimit,4u);
}
