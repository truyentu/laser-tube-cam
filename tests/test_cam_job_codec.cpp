#include <gtest/gtest.h>
#include <core/cam_job_consumer.h>
#include <core/tolerances.h>
#include <io/CamJobCodec.h>
#include <io/LtcpFormat.h>
#include <nlohmann/json.hpp>
#include <fstream>
#include <filesystem>
#include "g4_job_fixture.h"
#include "r5_authoring_fixture.h"
using namespace ltc;
using namespace ltc::io;
using namespace ltc::g4jobtest;
using json=nlohmann::json;
TEST(CamJobCodec, Wave1BOpenCutoffWebRoundTripAndTransverseConsumer) {
    for(auto kind:{CamProfileKind::Angle,CamProfileKind::Channel,CamProfileKind::HBeam}) {
        auto f=fixture();auto &part=f.project.parts[0];
        part.profile={};part.profile.kind=kind;part.profile.widthMm=100;part.profile.heightMm=100;
        part.profile.wallMm=8;part.profile.webThicknessMm=6;part.profile.lengthMm=300;
        part.contours[0].closed=false;part.contours[0].cutoffEnd=CutoffEnd::Start;
        for(auto &placement:f.project.results[0].placementItems)placement.rotationDeg=0;
        auto &paths=f.paths[0];paths.profile=part.profile;auto &path=paths.paths[0];path.closed=false;
        const auto face=kind==CamProfileKind::HBeam?CamFace::Web:CamFace::Left;
        const double start=kind==CamProfileKind::HBeam?200:0;
        path.segments[0].curve=ChartLine{node(part.profile,10,start,face),node(part.profile,10,start+50,face)};
        auto job=assemble(f);ASSERT_TRUE(job.isOk()) << job.error().message;
        CamJobDocument doc{job.value(),{}};
        const auto restored=decodeCamJob(encodeCamJob(doc));
        EXPECT_EQ(json::parse(encodeCamJob(restored)),json::parse(encodeCamJob(doc)));
        auto evaluated=evaluateCamJob(restored.job,10000);ASSERT_TRUE(evaluated.isOk());
        for(auto &p:evaluated.value())EXPECT_DOUBLE_EQ(p.normal.x,0);
        auto root=json::parse(encodeCamJob(doc));
        for(auto &s:root["job"]["sources"])s["captured"]["profile"].erase("webThicknessMm");
        for(auto &s:root["job"]["paths"])s["profile"].erase("webThicknessMm");
        EXPECT_NO_THROW(decodeCamJob(root.dump()));
    }
}
namespace {
CamJobDocument document() { return {assemble(fixture()).value(),{{"vendor.example",R"({"schema":1,"enabled":true})"}}}; }
CamJobDocument arcDocument(double sweep) {
    auto d=document(); const auto p=d.job.paths[0].profile;
    const double s=50*std::numbers::pi-1;
    auto &segment=d.job.paths[0].paths[0].segments[0];
    segment.curve=ChartArc{node(p,25,s),node(p,20,s-5),{20,s},5,sweep};
    return d;
}
}
TEST(CamJobCodec, FullProvenanceRoundTrip) {
    auto d=document(); auto &source=d.job.sources[0];
    source.kind=CamSourceKind::Dxf; source.sourceDigest=std::string(64,'a');
    d.job.paths[0].sourceDigest=source.sourceDigest;
    source.captured.craft.contours["1"].start=StartIntent{};
    source.captured.craft.lastApplied[CraftOperation::Start]={true,true,true,false,StartIntent{}};
    d.job.paths[0].producerSignature="g4-craft-chart-v1";
    d.job.layers[0].suggested={1200,456,7};
    auto bytes=encodeCamJob(d); auto restored=decodeCamJob(bytes);
    EXPECT_EQ(json::parse(encodeCamJob(restored)),json::parse(bytes));
    EXPECT_EQ(restored.job.results,d.job.results);
    EXPECT_EQ(restored.job.sources[0].captured.craft,source.captured.craft);
    EXPECT_EQ(restored.job.sources[0].sourceDigest,source.sourceDigest);
    for(const auto key:{"sourceRecipe","assetId","assets","absolutePath","experimental","gcode"})
        EXPECT_EQ(bytes.find(std::string("\"")+key+"\""),std::string::npos);
}
TEST(CamJobCodec, LineArcNormalLossless) {
    auto d=arcDocument(270); const auto original=std::get<ChartArc>(d.job.paths[0].paths[0].segments[0].curve);
    auto decoded=decodeCamJob(encodeCamJob(d));
    const auto &curve=decoded.job.paths[0].paths[0].segments[0].curve;
    ASSERT_TRUE(std::holds_alternative<ChartArc>(curve)); const auto &arc=std::get<ChartArc>(curve);
    EXPECT_DOUBLE_EQ(arc.radiusMm,original.radiusMm); EXPECT_DOUBLE_EQ(arc.sweepDeg,270);
    EXPECT_DOUBLE_EQ(arc.start.chart.sMm,original.start.chart.sMm);
    EXPECT_EQ(arc.start.normalLocal,original.start.normalLocal); EXPECT_EQ(arc.end.normalLocal,original.end.normalLocal);
    EXPECT_EQ(arc.start.face,original.start.face);
    auto line=decodeCamJob(encodeCamJob(document()));
    EXPECT_TRUE(std::holds_alternative<ChartLine>(line.job.paths[0].paths[0].segments[0].curve));
}
TEST(CamJobCodec, MajorArcUnwrappedSeam) {
    auto d=arcDocument(270); auto decoded=decodeCamJob(encodeCamJob(d));
    auto points=evaluateCamJob(decoded.job,100000); ASSERT_TRUE(points.isOk());
    EXPECT_NEAR(points.value().front().position.x,327,tol::roundTrip);
    const auto &arc=std::get<ChartArc>(decoded.job.paths[0].paths[0].segments[0].curve);
    EXPECT_GT(arc.center.sMm,150); EXPECT_NEAR(arc.sweepDeg,270,tol::angleDeg);
}
TEST(CamJobCodec, ConsumerNumericOracleBeforeAfterCodec) {
    auto d=document(); const auto decoded=decodeCamJob(encodeCamJob(d));
    auto before=evaluateCamJob(d.job,10000),after=evaluateCamJob(decoded.job,10000);
    ASSERT_TRUE(before.isOk()); ASSERT_TRUE(after.isOk()); ASSERT_EQ(before.value().size(),after.value().size());
    EXPECT_NEAR(after.value().front().position.x,312,tol::roundTrip);
    EXPECT_NEAR(after.value().front().normal.y,0,tol::parallel);
    EXPECT_NEAR(after.value().front().normal.z,1,tol::parallel);
    bool repeat=false;
    for(std::size_t i=0;i<after.value().size();++i) {
        EXPECT_EQ(after.value()[i].position,before.value()[i].position);
        EXPECT_EQ(after.value()[i].normal,before.value()[i].normal);
        if(after.value()[i].repeatIndex==1&&after.value()[i].placementId=="p1") {
            repeat=true; EXPECT_NEAR(after.value()[i].position.x,312,tol::roundTrip);
        }
    }
    EXPECT_TRUE(repeat);
}
TEST(CamJobCodec, ProjectV2Unchanged) {
    LtcpProject p; p.project=test::authoringProject(); const auto bytes=encodeProject(p);
    EXPECT_EQ(decodeProject(bytes),p); EXPECT_EQ(encodeProject(decodeProject(bytes)),bytes);
    EXPECT_EQ(bytes.find("jobSchema"),std::string::npos);
    EXPECT_TRUE(std::holds_alternative<LtcpProject>(decode(bytes).payload));
    const auto path=std::filesystem::path(__FILE__).parent_path()/"fixtures/ltcp/empty-project-v2.json";
    std::ifstream input(path); ASSERT_TRUE(input.good());
    const auto historical=json::parse(input);
    EXPECT_EQ(encodeProject(LtcpProject{}),historical.dump(2));
}
TEST(CamJobCodec, OldReaderFailsClosed) {
    const auto root=json::parse(encodeCamJob(document()));
    // The preserved pre-G4 reader rejects every nonempty required-capability
    // list. A typed job always carries these four entries (no downgrade flag).
    ASSERT_EQ(root.at("capabilities").at("required").size(),4u);
    EXPECT_THROW(decodeJob(root.dump()),LtcpError);
    auto typed=decode(root.dump()); EXPECT_TRUE(std::holds_alternative<CamJobDocument>(typed.payload));
    EXPECT_THROW(decodeProject(root.dump()),LtcpError);
}
TEST(CamJobCodec, LegacyJobRemainsExperimental) {
    LtcpJob old; old.results.push_back({"r",{"p"},{"c"},{{"place","p",0,0}},{{1,2,3,4,2}}, {}});
    auto decoded=decode(encodeJob(old)); EXPECT_TRUE(std::holds_alternative<LtcpJob>(decoded.payload));
    EXPECT_THROW(decodeCamJob(encodeJob(old)),LtcpError);
    old.experimental=false; EXPECT_THROW(encodeJob(old),LtcpError);
}
TEST(CamJobCodec, OptionalExtensionsRetainSemantics) {
    auto d=document(); auto restored=decodeCamJob(encodeCamJob(d));
    EXPECT_EQ(json::parse(restored.extensions.at("vendor.example")),json::parse(d.extensions.at("vendor.example")));
}
TEST(CamJobCodec, GoldenJobsEvaluateWithIndependentOracle) {
    // Source-relative lookup works under direct execution and CTest's build cwd.
    auto root=std::filesystem::path(__FILE__).parent_path()/"fixtures"/"ltcp";
    for(const auto name:{"g4-current-job-v1.json","g4-multi-result-job-v1.json"}) {
        std::ifstream input(root/name); ASSERT_TRUE(input.good());
        std::string bytes((std::istreambuf_iterator<char>(input)),{});
        auto d=decodeCamJob(bytes); auto points=evaluateCamJob(d.job,100000);
        ASSERT_TRUE(points.isOk()); ASSERT_FALSE(points.value().empty());
        EXPECT_NEAR(points.value()[0].position.x,312,tol::roundTrip);
        EXPECT_NEAR(points.value()[0].normal.z,1,tol::parallel);
        EXPECT_EQ(d.job.results.size(),std::string(name).find("multi")!=std::string::npos?2u:1u);
    }
}
