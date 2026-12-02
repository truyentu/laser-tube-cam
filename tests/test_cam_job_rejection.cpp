#include <gtest/gtest.h>
#include <core/cam_job_consumer.h>
#include <io/CamJobCodec.h>
#include <io/LtcpPreflight.h>
#include <nlohmann/json.hpp>
#include <limits>
#include "g4_job_fixture.h"
using namespace ltc;
using namespace ltc::io;
using namespace ltc::g4jobtest;
using json=nlohmann::json;
namespace {
json root() { return json::parse(encodeCamJob({assemble(fixture()).value(),{}})); }
const std::string segment="/job/paths/0/paths/0/segments/0";
template<class F> void errorAt(F operation,LtcpErrorCode code,const std::string &path) {
    try { operation(); FAIL()<<"Expected rejection at "<<path; }
    catch(const LtcpError &e) { EXPECT_EQ(e.code,code)<<e.what(); EXPECT_EQ(e.path,path)<<e.what(); }
}
void rejectMutation(const std::string &pointer,json value,LtcpErrorCode code=LtcpErrorCode::InvalidValue) {
    auto r=root(); r[json::json_pointer(pointer)]=std::move(value);
    errorAt([&]{decodeCamJob(r.dump());},code,pointer);
}
}
TEST(CamJobReject, DuplicateKeysAndEscapedPointer) {
    errorAt([]{decodeCamJob(R"({"a/b~c":1,"a/b~c":2})");},LtcpErrorCode::DuplicateKey,"/a~1b~0c");
}
TEST(CamJobReject, StrictFieldsTypesUnitsAndLaw) {
    rejectMutation("/job/paths/0/paths/0/closed",1,LtcpErrorCode::TypeMismatch);
    rejectMutation("/job/results/0/stock/repeats",true,LtcpErrorCode::TypeMismatch);
    rejectMutation("/job/results/0/stock/repeats",2.0,LtcpErrorCode::TypeMismatch);
    rejectMutation("/units/power","percent"); rejectMutation("/units/length","inch");
    rejectMutation("/normalLaw","linear-endpoint-normal");
    rejectMutation("/frame","world"); rejectMutation("/curveSpace","x-degree");
    rejectMutation("/jobSchema","9.0",LtcpErrorCode::UnsupportedVersion);
    rejectMutation("/job/experimental",false);
    rejectMutation("/job/sources/0/recipe",json::object());
}
TEST(CamJobReject, MissingAndInvalidNormalsAndUnknownCurveTag) {
    auto r=root(); auto &start=r[json::json_pointer(segment+"/curve/start")]; start.erase("normalLocal");
    errorAt([&]{decodeCamJob(r.dump());},LtcpErrorCode::MissingField,segment+"/curve/start/normalLocal");
    rejectMutation(segment+"/curve/start/normalLocal",{{"x",0},{"y",0},{"z",0}});
    rejectMutation(segment+"/curve/start/normalLocal",{{"x",0},{"y",-1},{"z",0}});
    rejectMutation(segment+"/curve/type","xyz-g2");
    rejectMutation(segment+"/curve/start/face","top");
}
TEST(CamJobReject, ArcRadiusSweepAndEndpointMustAgree) {
    auto r=root(); auto &curve=r[json::json_pointer(segment+"/curve")];
    // Valid full chart circle starts at (15,0), center (10,0).
    const auto p=fixture().paths[0].profile;
    const auto start=node(p,15,0);
    curve={{"type","arc-chart"},{"start",{{"chart",{{"xMm",15},{"sMm",0}}},{"normalLocal",{{"x",0},{"y",1},{"z",0}}},{"face",nullptr}}},
           {"end",{{"chart",{{"xMm",15},{"sMm",0}}},{"normalLocal",{{"x",0},{"y",1},{"z",0}}},{"face",nullptr}}},
           {"center",{{"xMm",10},{"sMm",0}}},{"radiusMm",5},{"sweepDeg",360}};
    EXPECT_NO_THROW(decodeCamJob(r.dump()));
    curve["radiusMm"]=0; errorAt([&]{decodeCamJob(r.dump());},LtcpErrorCode::InvalidValue,segment+"/curve");
    curve["radiusMm"]=5; curve["sweepDeg"]=180;
    errorAt([&]{decodeCamJob(r.dump());},LtcpErrorCode::InvalidValue,segment+"/curve/end");
}
TEST(CamJobReject, DuplicateIdsQualifiedOrderAndStamps) {
    auto r=root(); r["job"]["sources"].push_back(r["job"]["sources"][0]);
    errorAt([&]{decodeCamJob(r.dump());},LtcpErrorCode::DuplicateId,"/job/sources/1/captured/partId");
    r=root(); r["job"]["results"][0]["order"][0]["partId"]="other";
    errorAt([&]{decodeCamJob(r.dump());},LtcpErrorCode::DanglingReference,"/job/results/0/order/0");
    r=root(); r["job"]["paths"][0]["stamp"]["craftRevision"]=9;
    errorAt([&]{decodeCamJob(r.dump());},LtcpErrorCode::StaleResults,"/job/paths/0/stamp");
    r=root(); r["job"]["paths"][0].erase("stamp");
    errorAt([&]{decodeCamJob(r.dump());},LtcpErrorCode::MissingField,"/job/paths/0/stamp");
    r=root(); r["job"]["results"][0]["order"][1]=r["job"]["results"][0]["order"][0];
    errorAt([&]{decodeCamJob(r.dump());},LtcpErrorCode::DuplicateId,"/job/results/0/order/1");
}
TEST(CamJobReject, RequiredCapabilitiesAreExactAndUnique) {
    auto r=root(); r["capabilities"]["required"].push_back("future-v9");
    errorAt([&]{decodeCamJob(r.dump());},LtcpErrorCode::UnsupportedCapability,"/capabilities/required/4");
    r=root(); r["capabilities"]["required"].push_back(r["capabilities"]["required"][0]);
    errorAt([&]{decodeCamJob(r.dump());},LtcpErrorCode::DuplicateId,"/capabilities/required/4");
    r=root(); r["capabilities"]["required"].erase(0);
    errorAt([&]{decodeCamJob(r.dump());},LtcpErrorCode::RequiredCapabilityMissing,"/capabilities/required");
}
TEST(CamJobReject, NewCollectionsAreCountedBeforeDomEvenWithBrokenTail) {
    LtcpLimits l; l.maxParts=0;
    errorAt([&]{decodeCamJob(R"({"job":{"sources":[{BROKEN)",l);},LtcpErrorCode::LimitExceeded,"/job/sources");
    l={}; l.maxPathPoints=0;
    errorAt([&]{decodeCamJob(R"({"job":{"paths":[{"paths":[{"segments":[{BROKEN)",l);},LtcpErrorCode::LimitExceeded,"/job/paths/0/paths/0/segments");
    l={}; l.maxPlacements=0;
    errorAt([&]{decodeCamJob(R"({"job":{"results":[{"placements":[{BROKEN)",l);},LtcpErrorCode::LimitExceeded,"/job/results/0/placements");
}
TEST(CamJobReject, LimitsNodesDepthDecodedAndEncodedBudgets) {
    auto bytes=root().dump(); LtcpLimits l; l.maxDecodedBudgetBytes=256;
    EXPECT_THROW(decodeCamJob(bytes,l),LtcpError);
    l={}; l.maxEncodedBytes=1; errorAt([&]{decodeCamJob("broken",l);},LtcpErrorCode::LimitExceeded,"/");
    l={}; l.maxDepth=1; errorAt([&]{decodeCamJob(R"({"job":{BROKEN)",l);},LtcpErrorCode::LimitExceeded,"/job");
    l={}; l.maxNodes=1; EXPECT_THROW(decodeCamJob(bytes,l),LtcpError);
}
TEST(CamJobReject, EvaluationBudgetIsCheckedBeforeAllocationAtExactBoundary) {
    auto d=CamJobDocument{assemble(fixture()).value(),{}};
    auto samples=evaluateCamJob(d.job,1000000); ASSERT_TRUE(samples.isOk());
    LtcpLimits l; l.maxPathPoints=samples.value().size(); EXPECT_NO_THROW(encodeCamJob(d,l));
    --l.maxPathPoints;
    errorAt([&]{encodeCamJob(d,l);},LtcpErrorCode::LimitExceeded,"/job/results");
    auto r=root(); r["job"]["results"][0]["stock"]["repeats"]=2147483647;
    EXPECT_THROW(decodeCamJob(r.dump()),LtcpError);
}
TEST(CamJobReject, SemanticErrorsUseExistingNumericPointers) {
    auto r=root();
    r[json::json_pointer(segment+"/curve/start/chart/xMm")]=1100;
    r[json::json_pointer(segment+"/curve/end/chart/xMm")]=1100;
    errorAt([&]{decodeCamJob(r.dump());},LtcpErrorCode::InvalidValue,"/job/results/0/stock");
    rejectMutation(segment+"/sourceKey","");
    rejectMutation(segment+"/role","Engrave");
    rejectMutation(segment+"/approximationBoundMm",1.);
    rejectMutation("/job/sources/0/sourceDigest","bad-sha256");
}
TEST(CamJobReject, DuplicateInventoriesAndStaleResultsReject) {
    for(const auto name:{"layers","paths","results"}) {
        auto r=root(); r["job"][name].push_back(r["job"][name][0]);
        const auto field=std::string(name)=="paths"?"partId":"id";
        errorAt([&]{decodeCamJob(r.dump());},LtcpErrorCode::DuplicateId,"/job/"+std::string(name)+"/1/"+field);
    }
    auto r=root(); r["job"]["results"][0]["staleReasons"]={"changed"};
    errorAt([&]{decodeCamJob(r.dump());},LtcpErrorCode::StaleResults,"/job/results/0/staleReasons");
    rejectMutation("/job/paths/0/producerSignature","future-v9",LtcpErrorCode::UnsupportedCapability);
}
TEST(CamJobReject, AggregateSaxCurveNodesAndSegmentsAreBounded) {
    LtcpLimits l; l.maxPathPoints=2;
    const auto twoSegments=R"({"job":{"paths":[{"paths":[{"segments":[{"curve":{"start":{},"end":{}}},{"curve":{"start":{BROKEN)";
    errorAt([&]{decodeCamJob(twoSegments,l);},LtcpErrorCode::LimitExceeded,"/job/paths/0/paths/0/segments/1/curve/start");
    l.maxPathPoints=1;
    errorAt([&]{decodeCamJob(R"({"job":{"paths":[{"paths":[{"segments":[{}]},{"segments":[{BROKEN)",l);},
            LtcpErrorCode::LimitExceeded,"/job/paths/0/paths/1/segments");
}
TEST(CamJobReject, InvalidSurfaceAndDemandUseSerializedOwnerPointers) {
    auto r=root(); r["job"]["paths"][0]["profile"]["kind"]="ellipse";
    errorAt([&]{decodeCamJob(r.dump());},LtcpErrorCode::InvalidValue,"/job/paths/0/profile");
    r=root(); r["job"]["paths"][0]["stamp"]["demand"]=10000;
    errorAt([&]{decodeCamJob(r.dump());},LtcpErrorCode::InvalidValue,"/job/paths/0/stamp/demand");
    auto doc=CamJobDocument{assemble(fixture()).value(),{}};
    std::get<ChartLine>(doc.job.paths[0].paths[0].segments[0].curve).start.normalLocal.x=std::numeric_limits<double>::infinity();
    errorAt([&]{encodeCamJob(doc);},LtcpErrorCode::InvalidValue,segment+"/curve/start/normalLocal");
}
TEST(CamJobReject, ProjectIdentityAndChartOverflowPointersStayInSchema) {
    rejectMutation("/job/projectId","");
    rejectMutation(segment+"/curve/start/chart/sMm",std::numeric_limits<double>::max());
    auto doc=CamJobDocument{assemble(fixture()).value(),{}};
    doc.job.sources[0].kind=static_cast<CamSourceKind>(999);
    doc.job.sources[0].sourceDigest=std::string(64,'a');
    doc.job.paths[0].sourceDigest=doc.job.sources[0].sourceDigest;
    errorAt([&]{encodeCamJob(doc);},LtcpErrorCode::InvalidValue,"/job/sources/0/kind");
}
