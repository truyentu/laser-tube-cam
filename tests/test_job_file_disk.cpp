#include <gtest/gtest.h>
#include <io/JobFile.h>
#include <io/LtcpFormat.h>
#include <io/QtAtomicFileStore.h>
#include <core/cam_job_consumer.h>
#include <core/tolerances.h>
#include <QCoreApplication>
#include <QDateTime>
#include "g4_job_fixture.h"

using namespace ltc;
using namespace ltc::io;
namespace {
std::filesystem::path directory() {
    static const auto value=[] {
        const auto name=QString("debug_output/g4-t10-job-file-%1-%2")
            .arg(QCoreApplication::applicationPid()).arg(QDateTime::currentMSecsSinceEpoch());
        const auto path=std::filesystem::path(name.toStdWString());
        if(!std::filesystem::create_directory(path))
            throw std::runtime_error("Evidence directory must be newly created");
        return path;
    }();
    return value;
}
CamJobDocument document() {return {g4jobtest::assemble(g4jobtest::fixture()).value(),{}};}
template<class F> void fileError(F operation,FileStoreErrorCode code) {
    try {operation();FAIL()<<"Expected file failure";}
    catch(const FileStoreError &error){EXPECT_EQ(error.code,code)<<error.what();}
}
// Faults at the store seam, with real QSaveFile temporary bytes and cancellation.
// This does not simulate an OS crash or a failure inside QSaveFile::commit.
struct FaultStore : IAtomicFileStore {
    QtAtomicFileStore real;
    bool shortWrite=false, cancelled=false;
    explicit FaultStore(bool shortWrite):shortWrite(shortWrite) {}
    struct Write : IAtomicWrite {
        FaultStore &owner;
        std::unique_ptr<IAtomicWrite> real;
        Write(FaultStore &owner,std::unique_ptr<IAtomicWrite> real)
            :owner(owner),real(std::move(real)) {}
        std::size_t write(std::string_view bytes) override {
            return real->write(owner.shortWrite?bytes.substr(0,bytes.size()-1):bytes);
        }
        bool commit() override {return false;}
        void cancel() noexcept override {owner.cancelled=true;real->cancel();}
    };
    std::unique_ptr<IAtomicWrite> begin(const std::filesystem::path &path) override {
        return std::make_unique<Write>(*this,real.begin(path));
    }
    std::string read(const std::filesystem::path &path,std::size_t limit) override {
        return real.read(path,limit);
    }
};
}

TEST(JobFileDisk, UnicodeReplacementRoundTripConsumer) {
    QtAtomicFileStore store;
    const auto path=directory()/std::filesystem::path(L"job-\u1ed1ng.ltcp");
    writeAtomically(store,path,"old destination");
    const auto doc=document(); const auto receipt=exportCamJobFile(store,path,doc);
    EXPECT_EQ(receipt.bytes,encodeCamJob(doc).size());
    EXPECT_EQ(store.read(path,receipt.bytes),encodeCamJob(doc));
    const auto restored=readCamJobFile(store,path);
    const auto points=evaluateCamJob(restored.job,100000); ASSERT_TRUE(points.isOk());
    ASSERT_FALSE(points.value().empty());
    EXPECT_NEAR(points.value()[0].position.x,312,tol::roundTrip);
    EXPECT_NEAR(points.value()[0].normal.z,1,tol::parallel);
    EXPECT_EQ(restored.job.results[0].stock->repeats,2);
}
TEST(JobFileDisk, ShortWriteAndCommitFailurePreserveRealOldBytes) {
    QtAtomicFileStore store;
    for(const bool shortWrite:{true,false}) {
        const auto path=directory()/(shortWrite?"short-write.ltcp":"commit-failure.ltcp");
        writeAtomically(store,path,"old destination"); FaultStore injected(shortWrite);
        fileError([&]{exportCamJobFile(injected,path,document());},
                  shortWrite?FileStoreErrorCode::WriteFailed:FileStoreErrorCode::CommitFailed);
        EXPECT_TRUE(injected.cancelled);
        EXPECT_EQ(store.read(path,100),"old destination");
    }
    for(const auto &entry:std::filesystem::directory_iterator(directory()))
        EXPECT_EQ(entry.path().extension(),".ltcp");
}
TEST(JobFileDisk, BoundedReadAndKindValidationPreserveDestination) {
    QtAtomicFileStore store;
    const auto path=directory()/"bounded.ltcp";
    const auto doc=document(); const auto bytes=encodeCamJob(doc);
    exportCamJobFile(store,path,doc); LtcpLimits limits; limits.maxEncodedBytes=bytes.size();
    EXPECT_NO_THROW(readCamJobFile(store,path,limits)); --limits.maxEncodedBytes;
    fileError([&]{readCamJobFile(store,path,limits);},FileStoreErrorCode::LimitExceeded);
    auto invalid=doc; invalid.job.results[0].staleReasons={"SourceChanged"};
    EXPECT_THROW(exportCamJobFile(store,path,invalid),LtcpError);
    EXPECT_EQ(store.read(path,bytes.size()),bytes);
    const auto project=directory()/"editable.ltcp"; const auto projectBytes=encodeProject(LtcpProject{});
    writeAtomically(store,project,projectBytes);
    EXPECT_THROW(readCamJobFile(store,project),LtcpError);
    EXPECT_EQ(store.read(project,projectBytes.size()),projectBytes);
}
