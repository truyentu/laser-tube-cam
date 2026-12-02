#include <gtest/gtest.h>
#include <io/IAtomicFileStore.h>
#include <io/QtAtomicFileStore.h>
#include <io/ProjectFile.h>
#include "r5_authoring_fixture.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSaveFile>

using namespace ltc::io;
namespace {
struct MemoryStore : IAtomicFileStore {
  std::string target="old valid project", staged;
  bool shortWrite=false, commitFailure=false, canceled=false, committed=false, opened=false;
  struct Write : IAtomicWrite {
    MemoryStore &owner;
    explicit Write(MemoryStore &owner):owner(owner) {}
    std::size_t write(std::string_view bytes) override {
      owner.staged=bytes;
      return owner.shortWrite?bytes.size()-1:bytes.size();
    }
    bool commit() override {
      if (owner.commitFailure) return false;
      owner.target=owner.staged; owner.committed=true; return true;
    }
    void cancel() noexcept override { owner.canceled=true; owner.staged.clear(); }
  };
  std::unique_ptr<IAtomicWrite> begin(const std::filesystem::path &) override {opened=true;return std::make_unique<Write>(*this);}
  std::string read(const std::filesystem::path &,std::size_t) override {return target;}
};
template<class F> void fileError(F operation,FileStoreErrorCode code) {
  try { operation(); FAIL()<<"Expected atomic store failure"; }
  catch (const FileStoreError &e) { EXPECT_EQ(e.code,code); }
}
std::filesystem::path directory() {
  static const auto value=[] {
    const auto name=QString("debug_output/r5-atomic-store-%1-%2")
      .arg(QCoreApplication::applicationPid()).arg(QDateTime::currentMSecsSinceEpoch());
    if (!QDir().mkpath(name)) throw std::runtime_error("Cannot create isolated atomic-store evidence directory");
    return std::filesystem::path(name.toStdWString());
  }();
  return value;
}
}

TEST(AtomicStore, CompleteWriteCommitsOnce) {
  MemoryStore store;
  writeAtomically(store,"project.ltcp","new complete project");
  EXPECT_EQ(store.target,"new complete project");
  EXPECT_TRUE(store.opened); EXPECT_TRUE(store.committed); EXPECT_FALSE(store.canceled);
}
TEST(AtomicStore, ShortWriteCancelsAndPreservesOldTarget) {
  MemoryStore store; store.shortWrite=true;
  fileError([&]{writeAtomically(store,"project.ltcp","new project");},FileStoreErrorCode::WriteFailed);
  EXPECT_EQ(store.target,"old valid project"); EXPECT_TRUE(store.canceled); EXPECT_FALSE(store.committed);
}
TEST(AtomicStore, CommitFailureCancelsAndPreservesOldTarget) {
  MemoryStore store; store.commitFailure=true;
  fileError([&]{writeAtomically(store,"project.ltcp","new project");},FileStoreErrorCode::CommitFailed);
  EXPECT_EQ(store.target,"old valid project"); EXPECT_TRUE(store.canceled); EXPECT_FALSE(store.committed);
}
TEST(AtomicStore, QtReplacementAndBoundedReadUseExactBytesAndUnicodePath) {
  QtAtomicFileStore store;
  const auto path=directory()/std::filesystem::path(L"project-\u1ed1ng.ltcp");
  const std::string bytes("new\0project\nbytes",17);
  writeAtomically(store,path,"old");
  writeAtomically(store,path,bytes);
  EXPECT_EQ(store.read(path,bytes.size()),bytes);
  fileError([&]{store.read(path,bytes.size()-1);},FileStoreErrorCode::LimitExceeded);
  EXPECT_EQ(store.read(path,bytes.size()),bytes);
}
TEST(AtomicStore, QtDirectoryTargetFailsWithoutReplacingExistingData) {
  QtAtomicFileStore store;
  const auto path=directory()/"directory-target";
  ASSERT_TRUE(QDir().mkpath(QString::fromStdWString(path.wstring())));
  fileError([&]{writeAtomically(store,path,"cannot replace directory");},FileStoreErrorCode::OpenFailed);
  EXPECT_TRUE(std::filesystem::is_directory(path));
}
TEST(AtomicStore, QtMissingReadHasNoSideEffects) {
  QtAtomicFileStore store;
  const auto path=directory()/"missing.ltcp";
  fileError([&]{store.read(path,100);},FileStoreErrorCode::OpenFailed);
  EXPECT_FALSE(std::filesystem::exists(path));
}

TEST(AtomicStore, RealProjectSaveAndReadKeepStaleAuthoringAndCleanOnlySavedRevision) {
  QtAtomicFileStore store;
  ltc::io::LtcpProject file; file.project=ltc::test::authoringProject();
  file.project.results[0].staleReasons={"CraftChanged"};
  ltc::DocumentState state(file.project);state.markContentChanged();
  const auto token=state.token();
  const auto path=directory()/"authoring-project.ltcp";
  const auto saved=saveProjectFile(store,path,state,file);
  EXPECT_TRUE(saved.acknowledged); EXPECT_EQ(saved.encodedToken,token);
  EXPECT_FALSE(state.isDirty());
  const auto loaded=readProjectFile(store,path);
  EXPECT_EQ(loaded,file);
  EXPECT_EQ(loaded.project.results[0].staleReasons,std::vector<std::string>{"CraftChanged"});
  EXPECT_EQ(state.token(),token);
}
