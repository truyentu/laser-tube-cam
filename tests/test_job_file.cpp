#include <gtest/gtest.h>
#include <io/JobFile.h>
#include <io/LtcpFormat.h>
#include <core/document_state.h>
#include <core/cam_job_consumer.h>
#include <core/tolerances.h>
#include <functional>
#include "g4_job_fixture.h"

using namespace ltc;
using namespace ltc::io;
using namespace ltc::g4jobtest;
namespace {
enum class Fault { None, NullBegin, Open, ShortWrite, Write, CommitFalse, Commit, Read };
struct Store : IAtomicFileStore {
    std::string bytes="old destination bytes", staged;
    std::filesystem::path destination, readPath;
    Fault fault=Fault::None;
    int begins=0, writes=0, commits=0, cancels=0, reads=0;
    std::size_t requestedLimit=0;
    std::function<void()> onBegin, onCommit;
    struct Writer : IAtomicWrite {
        Store &store;
        explicit Writer(Store &s):store(s) {}
        std::size_t write(std::string_view value) override {
            ++store.writes;
            if(store.fault==Fault::Write)throw FileStoreError(FileStoreErrorCode::WriteFailed,"Injected write failure");
            store.staged=value;
            return store.fault==Fault::ShortWrite?value.size()-1:value.size();
        }
        bool commit() override {
            ++store.commits;
            if(store.fault==Fault::Commit)throw FileStoreError(FileStoreErrorCode::CommitFailed,"Injected commit failure");
            if(store.fault==Fault::CommitFalse)return false;
            store.bytes=store.staged;
            if(store.onCommit)store.onCommit();
            return true;
        }
        void cancel() noexcept override {++store.cancels;store.staged.clear();}
    };
    std::unique_ptr<IAtomicWrite> begin(const std::filesystem::path &path) override {
        ++begins; destination=path;
        if(fault==Fault::NullBegin)return {};
        if(fault==Fault::Open)throw FileStoreError(FileStoreErrorCode::OpenFailed,"Injected open failure");
        if(onBegin)onBegin();
        return std::make_unique<Writer>(*this);
    }
    std::string read(const std::filesystem::path &path,std::size_t limit) override {
        ++reads; readPath=path; requestedLimit=limit;
        if(fault==Fault::Read)throw FileStoreError(FileStoreErrorCode::ReadFailed,"Injected read failure");
        if(bytes.size()>limit)throw FileStoreError(FileStoreErrorCode::LimitExceeded,"Read limit");
        return bytes;
    }
};
CamJobDocument document() {return {assemble(fixture()).value(),{{"vendor.example",R"({"part":"tube"})"}}};}
DocumentState dirtyState() {
    DocumentState state(fixture().project); state.markContentChanged();
    state.commitSave(state.token()); state.markContentChanged(); return state;
}
template<class F> void fileError(F operation,FileStoreErrorCode code) {
    try {operation();FAIL()<<"Expected file failure";}
    catch(const FileStoreError &error){EXPECT_EQ(error.code,code)<<error.what();}
}
void expectDirtyUnchanged(const DocumentState &state,const DocumentToken &token,const CamProject &project) {
    EXPECT_EQ(state.token(),token); EXPECT_EQ(state.project(),project);
    EXPECT_EQ(state.savedRevision(),1u); EXPECT_TRUE(state.isDirty());
}
}

TEST(JobFile, SuccessKeepsDirty) {
    auto state=dirtyState(); const auto token=state.token(); const auto project=state.project();
    const auto doc=document(); Store store;
    const auto receipt=exportCamJobFile(store,"output-job.ltcp",doc);
    EXPECT_GT(receipt.bytes,0u); EXPECT_EQ(receipt.bytes,store.bytes.size());
    EXPECT_EQ(store.destination,std::filesystem::path("output-job.ltcp"));
    EXPECT_EQ(store.bytes,encodeCamJob(doc));
    EXPECT_EQ(store.begins,1); EXPECT_EQ(store.writes,1); EXPECT_EQ(store.commits,1); EXPECT_EQ(store.cancels,0);
    expectDirtyUnchanged(state,token,project);
}
TEST(JobFile, SuccessKeepsCleanDocumentClean) {
    DocumentState state(fixture().project); const auto token=state.token(); Store store;
    const auto receipt=exportCamJobFile(store,"clean-job.ltcp",document());
    EXPECT_EQ(receipt.bytes,store.bytes.size()); EXPECT_EQ(state.token(),token);
    EXPECT_FALSE(state.isDirty()); EXPECT_EQ(state.savedRevision(),0u);
}
TEST(JobFile, ShortWritePreservesOldBytes) {
    auto state=dirtyState(); const auto token=state.token(); const auto project=state.project();
    Store store; store.fault=Fault::ShortWrite;
    fileError([&]{exportCamJobFile(store,"job.ltcp",document());},FileStoreErrorCode::WriteFailed);
    EXPECT_EQ(store.bytes,"old destination bytes"); EXPECT_TRUE(store.staged.empty());
    EXPECT_EQ(store.commits,0); EXPECT_EQ(store.cancels,1);
    expectDirtyUnchanged(state,token,project);
}
TEST(JobFile, CommitFailurePreservesOldBytes) {
    auto state=dirtyState(); const auto token=state.token(); const auto project=state.project();
    Store store; store.fault=Fault::CommitFalse;
    fileError([&]{exportCamJobFile(store,"job.ltcp",document());},FileStoreErrorCode::CommitFailed);
    EXPECT_EQ(store.bytes,"old destination bytes"); EXPECT_TRUE(store.staged.empty());
    EXPECT_EQ(store.commits,1); EXPECT_EQ(store.cancels,1);
    expectDirtyUnchanged(state,token,project);
}
TEST(JobFile, ExceptionsCancelOnlyStartedWrites) {
    for(const auto &[fault,code]:std::vector<std::pair<Fault,FileStoreErrorCode>>{
        {Fault::NullBegin,FileStoreErrorCode::OpenFailed},{Fault::Open,FileStoreErrorCode::OpenFailed},
        {Fault::Write,FileStoreErrorCode::WriteFailed},{Fault::Commit,FileStoreErrorCode::CommitFailed}}) {
        Store store; store.fault=fault;
        fileError([&]{exportCamJobFile(store,"job.ltcp",document());},code);
        EXPECT_EQ(store.bytes,"old destination bytes"); EXPECT_EQ(store.begins,1);
        EXPECT_EQ(store.cancels,fault==Fault::NullBegin||fault==Fault::Open?0:1);
    }
}
TEST(JobFile, InvalidJobNeverBeginsWrite) {
    auto invalid=document(); invalid.job.results[0].staleReasons={"SourceChanged"}; Store store;
    EXPECT_THROW(exportCamJobFile(store,"job.ltcp",invalid),LtcpError);
    invalid=document(); invalid.extensions["vendor.bad"]="{broken";
    EXPECT_THROW(exportCamJobFile(store,"job.ltcp",invalid),LtcpError);
    LtcpLimits limits; limits.maxEncodedBytes=1;
    EXPECT_THROW(exportCamJobFile(store,"job.ltcp",document(),limits),LtcpError);
    limits={}; limits.maxPathPoints=1;
    EXPECT_THROW(exportCamJobFile(store,"job.ltcp",document(),limits),LtcpError);
    EXPECT_EQ(store.begins,0); EXPECT_EQ(store.writes,0); EXPECT_EQ(store.commits,0);
    EXPECT_EQ(store.bytes,"old destination bytes");
}
TEST(JobFile, ReadRejectsProjectKind) {
    Store store; store.bytes=encodeProject(LtcpProject{});
    EXPECT_THROW(readCamJobFile(store,"editable.ltcp"),LtcpError);
    EXPECT_EQ(store.begins,0); EXPECT_EQ(store.reads,1);
}
TEST(JobFile, ReadRoundTripConsumer) {
    const auto original=document(); Store store;
    exportCamJobFile(store,"job.ltcp",original);
    const auto restored=readCamJobFile(store,"job.ltcp");
    EXPECT_EQ(encodeCamJob(restored),encodeCamJob(original));
    EXPECT_EQ(store.readPath,std::filesystem::path("job.ltcp"));
    const auto points=evaluateCamJob(restored.job,100000); ASSERT_TRUE(points.isOk());
    ASSERT_FALSE(points.value().empty());
    EXPECT_NEAR(points.value()[0].position.x,312,tol::roundTrip);
    EXPECT_NEAR(points.value()[0].normal.z,1,tol::parallel);
    EXPECT_EQ(restored.job.results[0].stock->repeats,2);
}
TEST(JobFile, BoundedRead) {
    Store store; store.bytes=encodeCamJob(document()); LtcpLimits limits;
    limits.maxEncodedBytes=store.bytes.size();
    EXPECT_NO_THROW(readCamJobFile(store,"job.ltcp",limits));
    EXPECT_EQ(store.requestedLimit,limits.maxEncodedBytes);
    --limits.maxEncodedBytes;
    fileError([&]{readCamJobFile(store,"job.ltcp",limits);},FileStoreErrorCode::LimitExceeded);
    EXPECT_EQ(store.requestedLimit,limits.maxEncodedBytes); EXPECT_EQ(store.begins,0);
}
TEST(JobFile, ReadFailuresNeverReplaceCallerState) {
    auto state=dirtyState(); const auto token=state.token(); const auto project=state.project(); Store store;
    store.fault=Fault::Read;
    fileError([&]{readCamJobFile(store,"job.ltcp");},FileStoreErrorCode::ReadFailed);
    store.fault=Fault::None; store.bytes="{broken";
    EXPECT_THROW(readCamJobFile(store,"job.ltcp"),LtcpError);
    auto root=encodeCamJob(document()); const auto begin=root.find("stock-outward-v1");
    ASSERT_NE(begin,std::string::npos); root.replace(begin,16,"unsupported-law"); store.bytes=root;
    EXPECT_THROW(readCamJobFile(store,"job.ltcp"),LtcpError);
    expectDirtyUnchanged(state,token,project); EXPECT_EQ(store.begins,0);
}
TEST(JobFile, LateReceiptKeepsDetachedJobAndDoesNotAcknowledgeNewerDocument) {
    for(const bool newDocument:{false,true}) {
        auto state=dirtyState(); const auto oldToken=state.token(); Store store;
        auto doc=document(); const auto original=encodeCamJob(doc);
        store.onBegin=[&]{doc.extensions["vendor.late"]="true";};
        store.onCommit=[&]{
            if(newDocument)state.newProject();
            else {auto changed=state.project();changed.notes="edited during write";state.commitContent(changed,state.token());}
            if(newDocument)state.markContentChanged();
        };
        const auto receipt=exportCamJobFile(store,"job.ltcp",doc);
        EXPECT_EQ(receipt.bytes,original.size()); EXPECT_EQ(store.bytes,original);
        EXPECT_NE(state.token(),oldToken); EXPECT_TRUE(state.isDirty());
        EXPECT_EQ(state.savedRevision(),newDocument?0u:1u);
        EXPECT_EQ(decodeCamJob(store.bytes).extensions.count("vendor.late"),0u);
    }
}
