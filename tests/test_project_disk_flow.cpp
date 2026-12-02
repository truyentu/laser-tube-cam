#include <ui/ProjectSessionFlow.h>
#include <io/LtcpFormat.h>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <gtest/gtest.h>

using namespace ltc;
namespace {
struct Store : io::IAtomicFileStore {
  std::string bytes;bool fail=false;
  struct Write:io::IAtomicWrite {
    Store &s;std::string staged;explicit Write(Store &s):s(s){}
    size_t write(std::string_view b)override{staged=b;return s.fail?0:b.size();}
    bool commit()override{s.bytes=staged;return true;}
    void cancel()noexcept override{}
  };
  std::unique_ptr<io::IAtomicWrite> begin(const std::filesystem::path &)override{return std::make_unique<Write>(*this);}
  std::string read(const std::filesystem::path &,size_t)override{return bytes;}
};
void click(ProjectSessionFlow &flow,const char *name) {
  ASSERT_NE(flow.activeDialog(),nullptr);auto *button=flow.activeDialog()->findChild<QPushButton*>(name);
  ASSERT_NE(button,nullptr);button->click();
}
void path(ProjectSessionFlow &flow,const QString &value) {
  ASSERT_NE(flow.activeDialog(),nullptr);auto *input=flow.activeDialog()->findChild<QLineEdit*>("snapshotFilename");
  ASSERT_NE(input,nullptr);input->setText(value);
}
void seed(DocumentController &c){ASSERT_TRUE(c.createCircle(50,200,2));}
}
TEST(ProjectDiskFlow, SaveCancelClearsPendingNewThenStandaloneSaveKeepsDocument) {
  DocumentController c;seed(c);QWidget owner;Store store;ProjectSessionFlow flow(c,&owner,&store);
  const auto before=c.layerProject();flow.requestNew(&owner);click(flow,"dirtySave");click(flow,"snapshotCancel");
  EXPECT_EQ(c.layerProject(),before);EXPECT_TRUE(c.isDirty());
  flow.requestSave(&owner);path(flow,"keep.ltcp");click(flow,"snapshotConfirm");
  EXPECT_EQ(c.doc().library.size(),1u);EXPECT_FALSE(c.isDirty());EXPECT_EQ(c.projectFilename(),"keep.ltcp");
  EXPECT_EQ(io::decodeProject(store.bytes).project.parts.size(),1u);EXPECT_FALSE(c.hasRetainedSnapshot());
}
TEST(ProjectDiskFlow, FailedSaveClearsDestinationAndRetryDoesNotExecuteOldNew) {
  DocumentController c;seed(c);QWidget owner;Store store;ProjectSessionFlow flow(c,&owner,&store);
  store.fail=true;const auto before=c.layerProject();flow.requestNew(&owner);click(flow,"dirtySave");
  path(flow,"retry.ltcp");click(flow,"snapshotConfirm");
  EXPECT_EQ(c.layerProject(),before);EXPECT_TRUE(c.isDirty());ASSERT_NE(flow.activeDialog(),nullptr);
  EXPECT_FALSE(flow.activeDialog()->findChild<QLabel*>("snapshotMessage")->text().isEmpty());
  store.fail=false;click(flow,"snapshotConfirm");
  EXPECT_EQ(c.doc().library.size(),1u);EXPECT_FALSE(c.isDirty());
}
TEST(ProjectDiskFlow, SuccessfulSaveContinuesNewAndFileCanBeOpened) {
  DocumentController c;seed(c);QWidget owner;Store store;ProjectSessionFlow flow(c,&owner,&store);
  flow.requestNew(&owner);click(flow,"dirtySave");path(flow,"old.ltcp");click(flow,"snapshotConfirm");
  EXPECT_TRUE(c.doc().library.empty());EXPECT_FALSE(c.isDirty());
  flow.requestOpen(&owner);path(flow,"old.ltcp");click(flow,"snapshotConfirm");
  EXPECT_EQ(c.doc().library.size(),1u);EXPECT_FALSE(c.isDirty());EXPECT_EQ(c.projectFilename(),"old.ltcp");
}
TEST(ProjectDiskFlow, OpenCancelAndInvalidReadPreserveDirtyContext) {
  DocumentController c;seed(c);c.selectAllFeatures();QWidget owner;Store store;ProjectSessionFlow flow(c,&owner,&store);
  const auto before=c.captureProject();const auto selected=c.selectedFeatureIds();
  flow.requestOpen(&owner);click(flow,"dirtyDiscard");click(flow,"snapshotCancel");
  EXPECT_EQ(c.captureProject(),before);EXPECT_EQ(c.selectedFeatureIds(),selected);EXPECT_TRUE(c.isDirty());
  flow.requestOpen(&owner);click(flow,"dirtyDiscard");path(flow,"bad.ltcp");click(flow,"snapshotConfirm");
  EXPECT_EQ(c.captureProject(),before);EXPECT_EQ(c.selectedFeatureIds(),selected);EXPECT_TRUE(c.isDirty());
  ASSERT_NE(flow.activeDialog(),nullptr);EXPECT_FALSE(flow.activeDialog()->findChild<QLabel*>("snapshotMessage")->text().isEmpty());
}
