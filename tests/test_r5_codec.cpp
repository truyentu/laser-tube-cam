#include <gtest/gtest.h>
#include <io/LtcpFormat.h>
#include <io/LtcpAuthoring.h>
#include <core/cam_surface.h>
#include <core/part_draw_spec.h>
#include <nlohmann/json.hpp>
#include <fstream>
#include <filesystem>
#include "r5_authoring_fixture.h"

using namespace ltc;
using namespace ltc::io;
using json = nlohmann::json;

TEST(R5Codec, Wave1BOpenProfilesProcessLabelsAndLegacyDefaults) {
  LtcpProject file;
  file.project.processLabels.hBeamCustom=true;
  file.project.processLabels.angleBoundaryMm=7;
  for(auto kind:{CamProfileKind::Angle,CamProfileKind::Channel,CamProfileKind::HBeam}) {
    CamPart p;p.id="open-"+std::to_string(file.project.parts.size());p.name=p.id;
    p.profile.kind=kind;p.profile.widthMm=100;p.profile.heightMm=100;
    p.profile.wallMm=8;p.profile.webThicknessMm=kind==CamProfileKind::HBeam?6:0;
    p.profile.cornerRadiusMm=5;p.profile.lengthMm=300;
    p.contours.push_back({{p.id,p.topologyEpoch,"end"},ContourKind::Cutoff,layerId(1),true,false,true,CutoffEnd::Start});
    file.project.parts.push_back(p);
  }
  auto root=json::parse(encodeProject(file)); EXPECT_EQ(decodeProject(root.dump()),file);
  root["project"].erase("processLabels");
  for(auto &p:root["parts"])p["profile"].erase("webThicknessMm");
  // H-beam's omitted web thickness falls back to its flange thickness.
  auto legacy=decodeProject(root.dump());
  EXPECT_EQ(legacy.project.processLabels,ProcessLabelsConfig{});
  for(auto &p:legacy.project.parts)EXPECT_DOUBLE_EQ(p.profile.webThicknessMm,0);
}
namespace {
LtcpProject portableProject() {
  LtcpProject file;
  file.project = test::authoringProject();
  auto &source = file.project.parts[0].source;
  source.kind = CamSourceKind::Dxf;
  source.assetId = "asset-a";
  source.importOptions.identifyMarkingLayer = true;
  source.importOptions.extensionDirection = ImportOptions::ExtensionDirection::Y;
  source.importOptions.leadInLength = 2;
  source.wrapXOffsetMm = 4;
  source.wrapRotationDeg = 90;
  source.tilingEnabled = true;
  source.repeatCount = 3;
  source.repeatSpacingMm = 100;
  const std::string dxf = "0\nSECTION\n2\nENTITIES\n0\nENDSEC\n0\nEOF\n";
  std::vector<std::uint8_t> bytes(dxf.begin(), dxf.end());
  file.assets.push_back({"asset-a", "application/dxf", "sample.dxf", bytes, sha256Hex(bytes)});
  file.project.layers[0].suggested = {3000, 1000, 10};
  file.project.nextStableId = 41;
  file.project.layerRevision = 4;
  file.project.results[0].layerRevision = 4;
  return file;
}
template<class F> void errorAt(F operation, LtcpErrorCode code, const std::string &path) {
  try { operation(); FAIL() << "Expected validation failure at " << path; }
  catch (const LtcpError &error) { EXPECT_EQ(error.code, code) << error.what(); EXPECT_EQ(error.path, path); }
}
}

TEST(R5Codec, PortableSourceCraftPlacementsStampsAndOrderRoundTrip) {
  const auto file = portableProject();
  const auto encoded = encodeProject(file);
  EXPECT_EQ(decodeProject(encoded), file);
  for (const auto forbidden : {"shapeHandle", "QObject", "HWND", "machinePaths", "gcode", "originalFile"})
    EXPECT_EQ(encoded.find(forbidden), std::string::npos);
}

TEST(R5Codec, Wave2BPlacementFlagsStrictAndLegacyByteStable) {
  auto file=portableProject();
  const auto legacy=encodeProject(file);
  EXPECT_EQ(legacy.find("flipZ"),std::string::npos);
  EXPECT_EQ(legacy.find("coEdgeWithPrev"),std::string::npos);
  file.project.results[0].placementItems[0].flipZ=true;
  EXPECT_EQ(decodeProject(encodeProject(file)),file);
  auto root=json::parse(encodeProject(file));
  root["results"][0]["placementItems"][0]["flipZ"]=1;
  EXPECT_THROW(decodeProject(root.dump()),LtcpError);
  EXPECT_EQ(encodeProject(decodeProject(legacy)),legacy);
}

TEST(R5Codec, Wave2BCoEdgePlacementRoundTrip) {
  LtcpProject file;auto &p=file.project;
  CamPart a;a.id="a";a.profile.diameterMm=50;a.profile.wallMm=2;a.profile.lengthMm=100;a.sectionKey="circle50";
  a.contours={{{"a",1,"s"},ContourKind::Cutoff,layerId(1),true,true,true,CutoffEnd::Start},
              {{"a",1,"e"},ContourKind::Cutoff,layerId(1),true,true,true,CutoffEnd::End}};
  p.parts={a};CamResult r;r.id="r";r.partIds={"a"};r.sectionPartId="a";r.sectionKey=a.sectionKey;
  r.stock=ResultStock{"stock",1,500,2,0,200};r.inputStamps={{"a",1,0,0,1,{"s","e"}}};
  r.placementItems={{"p1","a",{"s","e"},100,0,0,true,false},{"p2","a",{"s","e"},100,100,180,true,true}};
  r.order={{"p1",a.contours[0].ref},{"p1",a.contours[1].ref},{"p2",a.contours[0].ref},{"p2",a.contours[1].ref}};
  p.results={r};EXPECT_EQ(decodeProject(encodeProject(file)),file);
}

TEST(R5Codec, RetainsOptionalOpaqueExtensions) {
  auto root = json::parse(encodeProject(portableProject()));
  root["extensions"] = {{"vendor.example", {{"schema", 1}, {"values", {true, nullptr, "text"}}}}};
  const auto decoded = decodeProject(root.dump());
  EXPECT_EQ(json::parse(encodeProject(decoded))["extensions"], root["extensions"]);
}

TEST(R5Codec, Wave1AManualAxisIndexRoundTripsAndLegacyDefaultsToZero) {
  auto file=portableProject(); file.project.parts[0].source.importOptions.manualAxisIndex=2;
  auto root=json::parse(encodeProject(file));
  EXPECT_EQ(decodeProject(root.dump()),file);
  root["parts"][0]["source"]["importOptions"].erase("manualAxisIndex");
  EXPECT_EQ(decodeProject(root.dump()).project.parts[0].source.importOptions.manualAxisIndex,0);
  root["parts"][0]["source"]["importOptions"]["manualAxisIndex"]=-1;
  EXPECT_THROW(decodeProject(root.dump()),LtcpError);
}

TEST(R5Codec, InvalidResumeContextUsesNeutralContextWithoutChangingContent) {
  auto root = json::parse(encodeProject(portableProject()));
  const auto project = decodeProject(root.dump()).project;
  for (const auto resume : {json{{"partId", "missing"}, {"resultId", ""}, {"layerId", layerId(1)}},
                            json{{"partId", 123}}, json(nullptr)}) {
    root["resumeContext"] = resume;
    const auto decoded = decodeProject(root.dump());
    EXPECT_FALSE(decoded.resumeContext.has_value());
    EXPECT_EQ(decoded.project, project);
  }
  root.erase("resumeContext");
  EXPECT_FALSE(decodeProject(root.dump()).resumeContext.has_value());
}

TEST(R5Codec, MissingOrEmptyDigestAndMissingSourceAssetAreRejected) {
  auto root = json::parse(encodeProject(portableProject()));
  root["assets"][0]["sha256"] = "";
  errorAt([&]{decodeProject(root.dump());}, LtcpErrorCode::AssetHashMismatch, "/assets/0/sha256");
  root = json::parse(encodeProject(portableProject()));
  root["assets"] = json::array();
  errorAt([&]{decodeProject(root.dump());}, LtcpErrorCode::DanglingReference, "/parts/0/source/assetId");
}

TEST(R5Codec, SourceMediaTypeMustMatchRecipe) {
  auto file = portableProject();
  file.assets[0].mediaType = "model/step";
  errorAt([&]{encodeProject(file);}, LtcpErrorCode::InvalidValue, "/parts/0/source/assetId");
}

TEST(R5Codec, CollectionLimitStopsSaxBeforeInvalidTrailingPayload) {
  LtcpLimits limits;
  limits.maxParts = 0;
  // The parser must stop at the first item, before reading the malformed rest
  // or constructing a DOM for a collection it is not allowed to hold.
  errorAt([&]{decodeProject(R"({"parts":[{BROKEN)", limits);}, LtcpErrorCode::LimitExceeded, "/parts");
}

TEST(R5Codec, AggregateAssetBudgetIsCheckedBeforeDecoding) {
  auto root = json::parse(encodeProject(portableProject()));
  root["assets"][0]["bytes"] = "AAECAw==";
  LtcpLimits limits;
  limits.maxDecodedAssetBytes = 3;
  errorAt([&]{decodeProject(root.dump(), limits);}, LtcpErrorCode::LimitExceeded, "/assets/0/bytes");
}

TEST(R5Codec, RejectsNonCanonicalBase64Padding) {
  EXPECT_THROW(base64Decode("AB=="), LtcpError);
  EXPECT_THROW(base64Decode("AAB="), LtcpError);
}

TEST(R5Codec, QualifiedOrderRejectsWrongEpochWithFieldPath) {
  auto root = json::parse(encodeProject(portableProject()));
  root["results"][0]["order"][0]["epoch"] = 99;
  errorAt([&]{decodeProject(root.dump());}, LtcpErrorCode::InvalidValue, "/results/0/order/0");
}

TEST(R5Codec, ImportOptionsDoNotCoerceNumbersToBooleans) {
  auto root = json::parse(encodeProject(portableProject()));
  root["parts"][0]["source"]["importOptions"]["onlyOuterWall"] = 1;
  errorAt([&]{decodeProject(root.dump());}, LtcpErrorCode::TypeMismatch, "/parts/0/source/importOptions/onlyOuterWall");
}

TEST(R5Codec, ProjectMetadataDatesSurviveRoundTrip) {
  auto root=json::parse(encodeProject(portableProject()));
  root["project"]["createdDate"]="2026-11-13T10:00:00Z";
  root["project"]["modifiedDate"]="2026-11-13T11:00:00Z";
  EXPECT_NO_THROW({
    const auto restored=json::parse(encodeProject(decodeProject(root.dump())));
    EXPECT_EQ(restored["project"],root["project"]);
  });
}

TEST(R5Codec, DuplicatePartIdentityHasStructuredCodeAndPath) {
  auto root=json::parse(encodeProject(portableProject()));
  root["parts"].push_back(root["parts"][0]);
  errorAt([&]{decodeProject(root.dump());},LtcpErrorCode::DuplicateId,"/parts/1/id");
}

TEST(R5Codec, DepthNodeAndAggregateBudgetsStopBeforeSchemaParsing) {
  LtcpLimits limits;
  limits.maxDepth=2;
  errorAt([&]{decodeProject(R"({"extension":{"inner":{}}})",limits);},LtcpErrorCode::LimitExceeded,"/extension/inner");
  limits={}; limits.maxNodes=1;
  errorAt([&]{decodeProject(R"({"a":1})",limits);},LtcpErrorCode::LimitExceeded,"/");
  limits={}; limits.maxDecodedBudgetBytes=256;
  errorAt([&]{decodeProject("{\"a\":\""+std::string(100,'x')+"\"}",limits);},LtcpErrorCode::LimitExceeded,"/a");
}

TEST(R5Codec, PlacementAndAggregateAssetLimitsApplyAcrossCollections) {
  auto root=json::parse(encodeProject(portableProject()));
  LtcpLimits limits; limits.maxPlacements=0;
  errorAt([&]{decodeProject(root.dump(),limits);},LtcpErrorCode::LimitExceeded,"/results/0/placements");
  root["assets"].push_back(root["assets"][0]);
  root["assets"][1]["id"]="asset-b";
  limits={}; limits.maxDecodedAssetBytes=portableProject().assets[0].bytes.size();
  errorAt([&]{decodeProject(root.dump(),limits);},LtcpErrorCode::LimitExceeded,"/assets/1/bytes");
}

TEST(R5Codec, AllProfileKindsAndCraftOperationsRetainTheirExactValues) {
  for (const auto kind : {CamProfileKind::Circle,CamProfileKind::Square,CamProfileKind::Rectangle,CamProfileKind::Ellipse,CamProfileKind::Stadium}) {
    LtcpProject file; file.project=test::authoringProject();
    auto &part=file.project.parts[0];
    part.profile.kind=kind; part.profile.widthMm=60; part.profile.heightMm=kind==CamProfileKind::Square?60:40;
    part.profile.cornerRadiusMm=kind==CamProfileKind::Ellipse?0:kind==CamProfileKind::Stadium?20:3;
    part.profile.seamAngleDeg=45;
    part.profile.beginMiterDeg=10; part.profile.endBevelDeg=-15;
    // This fixture represents a fresh placed result. Nonzero end planes grow
    // its axial stock span beyond the authored centerline length.
    auto &result=file.project.results[0];
    const double envelope=axialEnvelopeMaxMm(part.profile);
    ASSERT_GT(envelope,part.profile.lengthMm);
    result.placementItems[0].lengthMm=envelope;
    result.stock->usedSpanMm=envelope;
    part.source.holes={{false,true,50,90,10,0,0},{true,false,100,180,0,12,8}};
    auto &intent=part.craft.contours["hole-1"];
    intent.start=StartIntent{}; intent.start->method=StartMethod::Priority;
    intent.start->enabled={false,true,true,false}; intent.start->avoidCorner=true;
    intent.lead->in.type=LeadType::Arc; intent.lead->in.radius=4;
    intent.lead->out.length=2; intent.lead->sectionPosition=true; intent.lead->sectionAngle=30;
    intent.lead->holePosition=true; intent.lead->holeSide=3;
    intent.compensation=CompensationIntent{.15,CompensationSide::Inward};
    intent.microjoint=MicrojointIntent{};
    part.craft.lastApplied[CraftOperation::Start]={false,true,true,false,*intent.start};
    part.craft.lastApplied[CraftOperation::Compensation]={true,true,true,false,*intent.compensation};
    part.craft.lastApplied[CraftOperation::Microjoint]={false,true,true,true,*intent.microjoint};
    EXPECT_EQ(decodeProject(encodeProject(file)),file);
  }
}

TEST(R5Codec, Wave2ACraftFieldsRoundTripAndLegacyDefaults) {
  auto file = portableProject();
  auto &intent = file.project.parts[0].craft.contours["hole-1"];
  intent.start = StartIntent{};
  intent.start->manualPositionRatio = .375;
  intent.start->closureMode = ClosureMode::Overcut;
  intent.start->closureLengthMm = 5;
  intent.lead = LeadIntent{};
  intent.lead->outerInnerFlip = true;
  intent.lead->outsidePlateInMm = 3;
  intent.lead->outsidePlateOutMm = 4;
  intent.compensation = CompensationIntent{};
  intent.compensation->corner = CompensationCorner::Round;
  intent.compensation->allowExtended = true;
  intent.compensation->extendedMode = ExtendedCompensationMode::MinCutting;
  intent.microjoint = MicrojointIntent{};
  intent.microjoint->batchEnabled = false;
  intent.microjoint->manualJoints = {{.2, 2.5, true}};
  intent.reverse = ReverseIntent{true, WindingTarget::Clockwise};
  intent.move = MoveIntent{2, 6};
  const auto encoded = encodeProject(file);
  EXPECT_EQ(decodeProject(encoded), file);

  auto legacy = json::parse(encoded);
  auto &stored = legacy["parts"][0]["craft"]["contours"]["hole-1"];
  stored["start"].erase("manualPositionRatio");
  stored["start"].erase("closureMode");
  stored["start"].erase("closureLengthMm");
  stored["lead"].erase("outerInnerFlip");
  stored["lead"].erase("outsidePlateInMm");
  stored["lead"].erase("outsidePlateOutMm");
  stored["compensation"].erase("corner");
  stored["compensation"].erase("allowExtended");
  stored["compensation"].erase("extendedMode");
  stored["microjoint"].erase("batchEnabled");
  stored["microjoint"].erase("manualJoints");
  stored.erase("reverse");
  stored.erase("move");
  const auto restored = decodeProject(legacy.dump());
  const auto &neutral = restored.project.parts[0].craft.contours.at("hole-1");
  EXPECT_FALSE(neutral.start->manualPositionRatio);
  EXPECT_EQ(neutral.start->closureMode, ClosureMode::Seal);
  EXPECT_DOUBLE_EQ(neutral.start->closureLengthMm, 0);
  EXPECT_FALSE(neutral.lead->outerInnerFlip);
  EXPECT_DOUBLE_EQ(neutral.lead->outsidePlateInMm, 0);
  EXPECT_EQ(neutral.compensation->corner, CompensationCorner::Sharp90);
  EXPECT_FALSE(neutral.compensation->allowExtended);
  EXPECT_TRUE(neutral.microjoint->batchEnabled);
  EXPECT_TRUE(neutral.microjoint->manualJoints.empty());
  EXPECT_FALSE(neutral.reverse);
  EXPECT_FALSE(neutral.move);
}

TEST(R5Codec, RepeatedPartContoursKeepSeparatePlacementIdentities) {
  auto file=portableProject();
  auto &result=file.project.results[0];
  auto second=result.placementItems[0]; second.id="placement-2"; second.offsetMm=302;
  result.placementItems.push_back(second); result.stock->usedSpanMm=602;
  const auto firstOrder=result.order;
  for (auto entry:firstOrder) {entry.placementId=second.id; result.order.push_back(entry);}
  std::swap(result.order.front(),result.order.back());
  EXPECT_EQ(decodeProject(encodeProject(file)),file);
}

TEST(R5Codec, EmptyEditableProjectRemainsValidButProductionJobIsFenced) {
  const LtcpProject empty;
  EXPECT_EQ(decodeProject(encodeProject(empty)),empty);
  LtcpJob job; job.experimental=false; job.results.push_back({"result-a"});
  errorAt([&]{encodeJob(job);},LtcpErrorCode::RequiredCapabilityMissing,"/job/experimental");
}

namespace {
std::string fixtureBytes(const std::string &name) {
  const auto path=std::filesystem::path(__FILE__).parent_path()/"fixtures"/"ltcp"/name;
  std::ifstream input(path,std::ios::binary);
  if (!input) throw std::runtime_error("Cannot open LTCP fixture: "+name);
  return {std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
}
}
TEST(R5Codec, DeterministicEmptyProjectFixtureUsesAuthoritativeCatalogue) {
  const auto file=decodeProject(fixtureBytes("empty-project-v2.json"));
  EXPECT_EQ(file,LtcpProject{});
  EXPECT_EQ(decodeProject(encodeProject(file)),file);
}

TEST(R5Codec, EmbeddedStepAndDxfFixturesDoNotNeedTheirOriginalPaths) {
  struct Fixture {const char *name,*media,*digest; CamSourceKind kind;};
  for (const auto &fixture:std::vector<Fixture>{
       {"straight-D50-t2-L200-X.step","model/step","d38d57eef746442c20e3e2ab35176fe6f51325db8154610183745f8d54a89785",CamSourceKind::Step},
       {"triangle-cut.dxf","application/dxf","8e083ed51c7e3f5f125fd474335b2521eb7d90d59c3c6bfd4752af3ad406fb76",CamSourceKind::Dxf}}) {
    LtcpProject file; file.project=test::authoringProject();
    auto &part=file.project.parts[0];
    part.source.kind=fixture.kind; part.source.assetId="asset-a";
    if (fixture.kind==CamSourceKind::Step) {
      part.profile.diameterMm=50; part.profile.lengthMm=200; part.sectionKey="circle-50-2";
      auto &result=file.project.results[0]; result.sectionKey=part.sectionKey;
      result.placementItems[0].lengthMm=200; result.stock->usedSpanMm=200;
    }
    const auto raw=fixtureBytes(fixture.name);
    const std::vector<std::uint8_t> bytes(raw.begin(),raw.end());
    EXPECT_EQ(sha256Hex(bytes),fixture.digest);
    file.assets.push_back({"asset-a",fixture.media,fixture.name,bytes,fixture.digest});
    const auto encoded=encodeProject(file);
    EXPECT_EQ(encoded.find(std::filesystem::path(__FILE__).parent_path().string()),std::string::npos);
    EXPECT_EQ(decodeProject(encoded),file);
  }
}

TEST(R5Codec, UnknownAuthoringFieldsAreRejectedInsteadOfSilentlyDropped) {
  auto root=json::parse(encodeProject(portableProject()));
  root["partOverrides"]=json::object();
  errorAt([&]{decodeProject(root.dump());},LtcpErrorCode::InvalidValue,"/partOverrides");
  root.erase("partOverrides");
  root["assets"][0]["sourcePath"]="unrecognized-authoring-value";
  errorAt([&]{decodeProject(root.dump());},LtcpErrorCode::InvalidValue,"/assets/0/sourcePath");
}

TEST(R5Codec, MapIdentityErrorsUseEscapedJsonPointerTokens) {
  auto root=json::parse(encodeProject(portableProject()));
  auto value=root["parts"][0]["craft"]["contours"]["hole-1"];
  value["lead"]["in"]["length"]=true;
  root["parts"][0]["craft"]["contours"]=json{{"a/b~c",value}};
  errorAt([&]{decodeProject(root.dump());},LtcpErrorCode::TypeMismatch,"/parts/0/craft/contours/a~1b~0c/lead/in/length");
}

TEST(R5Codec, ApprovedG0MinimalEmptyEnvelopeUsesDocumentedDefaults) {
  auto root=json::parse(encodeProject(LtcpProject{}));
  for (const auto field:{"createdDate","modifiedDate","nextStableId","layerRevision"}) root["project"].erase(field);
  root["layers"]=json::array();
  // This exact minimal shape is explicitly valid in the approved G0 envelope.
  EXPECT_NO_THROW({const auto decoded=decodeProject(root.dump()); EXPECT_EQ(decoded,LtcpProject{});});
}

TEST(R5Codec, Wave3ADefaultSourceRecipeOmitsNewKeysAndDecodesLegacyJson) {
  // Default Parametric recipe writes zero Wave 3A keys.
  LtcpProject paramFile;
  paramFile.project = test::authoringProject();
  const auto paramEncoded = encodeProject(paramFile);
  EXPECT_EQ(paramEncoded.find("authoredInSmartDraw"), std::string::npos);
  EXPECT_EQ(paramEncoded.find("smartFeatures"), std::string::npos);
  EXPECT_EQ(paramEncoded.find("hasEndCutoffs"), std::string::npos);
  EXPECT_EQ(encodeProject(decodeProject(paramEncoded)), paramEncoded);

  // Default DXF recipe writes zero Wave 3A keys.
  const auto dxfFile = portableProject();
  const auto dxfEncoded = encodeProject(dxfFile);
  EXPECT_EQ(dxfEncoded.find("authoredInSmartDraw"), std::string::npos);
  EXPECT_EQ(dxfEncoded.find("smartFeatures"), std::string::npos);
  EXPECT_EQ(dxfEncoded.find("hasEndCutoffs"), std::string::npos);
  const auto dxfDecoded = decodeProject(dxfEncoded);
  EXPECT_FALSE(dxfDecoded.project.parts[0].source.authoredInSmartDraw);
  EXPECT_TRUE(dxfDecoded.project.parts[0].source.smartFeatures.empty());
  EXPECT_FALSE(dxfDecoded.project.parts[0].source.hasEndCutoffs);
  EXPECT_EQ(encodeProject(dxfDecoded), dxfEncoded);

  // Explicit neutral values in JSON decode cleanly and normalize away on Save.
  auto explicitNeutral = json::parse(paramEncoded);
  explicitNeutral["parts"][0]["source"]["authoredInSmartDraw"] = false;
  explicitNeutral["parts"][0]["source"]["smartFeatures"] = json::array();
  explicitNeutral["parts"][0]["source"]["hasEndCutoffs"] = false;
  const auto normalized = decodeProject(explicitNeutral.dump());
  EXPECT_EQ(normalized, paramFile);
  EXPECT_EQ(encodeProject(normalized), paramEncoded);
}

TEST(R5Codec, Wave3ASmartDrawAndWrappingFlagsRoundTripAndStrictSchema) {
  LtcpProject file;
  file.project = test::authoringProject();
  auto &smartPart = file.project.parts[0];
  smartPart.profile.kind = CamProfileKind::Rectangle;
  smartPart.profile.widthMm = 60.0;
  smartPart.profile.heightMm = 40.0;
  smartPart.profile.cornerRadiusMm = 3.0;
  smartPart.profile.wallMm = 2.0;
  smartPart.profile.lengthMm = 300.0;
  smartPart.sectionKey = "rect-60-40-3-2";
  file.project.results[0].sectionKey = smartPart.sectionKey;
  smartPart.source.kind = CamSourceKind::Parametric;
  smartPart.source.authoredInSmartDraw = true;

  SmartBranchHole bhRect;
  bhRect.shape = BranchShapeKind::Rectangle;
  bhRect.widthMm = 24.0;
  bhRect.heightMm = 14.0;
  bhRect.cornerRadiusMm = 2.5;
  bhRect.throughAll = true;
  bhRect.extrusionLengthMm = 40.0;
  bhRect.reverseDirection = false;
  bhRect.isMark = false;
  bhRect.xMm = 60.0;
  bhRect.yMm = 2.0;
  bhRect.zMm = -1.5;
  bhRect.rxDeg = 90.0;
  bhRect.ryDeg = 35.0;
  bhRect.rzDeg = -15.0;
  bhRect.arrayEnabled = true;
  bhRect.axialCount = 3;
  bhRect.axialPitchMm = 30.0;
  bhRect.rotaryCount = 2;
  bhRect.rotaryStepDeg = 180.0;

  SmartBranchHole bhMark;
  bhMark.shape = BranchShapeKind::Waist;
  bhMark.widthMm = 20.0;
  bhMark.heightMm = 10.0;
  bhMark.throughAll = false;
  bhMark.extrusionLengthMm = 12.0;
  bhMark.reverseDirection = true;
  bhMark.isMark = true;
  bhMark.xMm = 120.0;

  SmartSharpVGroove vg;
  vg.xMm = 160.0;
  vg.vAngleDeg = 90.0;
  vg.bottomClearanceMm = 1.0;
  vg.faceRotationDeg = 90.0;
  vg.isMark = true;
  vg.arrayEnabled = true;
  vg.axialCount = 2;
  vg.axialPitchMm = 45.0;

  SmartPlaneCut pc;
  pc.xMm = 10.0;
  pc.yMm = 1.0;
  pc.zMm = -2.0;
  pc.rxDeg = 15.0;
  pc.ryDeg = -20.0;
  pc.rzDeg = 45.0;
  pc.cutLeftSide = true;

  SmartArcEnd arc;
  arc.rightEnd = true;
  arc.radiusMm = 25.0;
  arc.centerOffsetMm = 4.0;
  arc.penetrationMm = 15.0;
  arc.rotateXDeg = 90.0;
  arc.reverseAxis = true;

  smartPart.source.smartFeatures = {
      SmartDrawFeature{"sf-1", "Extrusion cut--Rectangle", false, bhRect},
      SmartDrawFeature{"sf-2", "Extrusion cut--Waist", true, bhMark},
      SmartDrawFeature{"sf-3", "Sharp V-groove", false, vg},
      SmartDrawFeature{"sf-4", "Plane cut", true, pc},
      SmartDrawFeature{"sf-5", "Arc tube top", false, arc},
  };

  // Add a second part using CamSourceKind::Dxf with hasEndCutoffs = true
  CamPart wrapPart;
  wrapPart.id = "part-wrap";
  wrapPart.name = "Wrapped DXF";
  wrapPart.profile = smartPart.profile;
  wrapPart.profile.lengthMm = 120.0;
  wrapPart.sectionKey = smartPart.sectionKey;
  wrapPart.source.kind = CamSourceKind::Dxf;
  wrapPart.source.assetId = "asset-wrap";
  wrapPart.source.hasEndCutoffs = true;
  wrapPart.contours = {
      {{"part-wrap", 1, "c-start"}, ContourKind::Cutoff, layerId(1), true, true, true, CutoffEnd::Start},
      {{"part-wrap", 1, "c-wrap"}, ContourKind::Hole, layerId(1), true, true, false, CutoffEnd::Unknown},
      {{"part-wrap", 1, "c-end"}, ContourKind::Cutoff, layerId(1), true, true, true, CutoffEnd::End},
  };
  file.project.parts.push_back(wrapPart);
  const std::string dxf = "0\nSECTION\n2\nENTITIES\n0\nENDSEC\n0\nEOF\n";
  const std::vector<std::uint8_t> dxfBytes(dxf.begin(), dxf.end());
  file.assets.push_back({"asset-wrap", "application/dxf", "wrap.dxf", dxfBytes, sha256Hex(dxfBytes)});

  const auto encoded = encodeProject(file);
  const auto root = json::parse(encoded);

  // Check exact tagged-variant JSON structure
  const auto &src0 = root.at("parts").at(0).at("source");
  EXPECT_EQ(src0.at("authoredInSmartDraw"), true);
  EXPECT_FALSE(src0.contains("hasEndCutoffs"));
  ASSERT_EQ(src0.at("smartFeatures").size(), 5u);
  for (const auto &item : src0.at("smartFeatures")) {
    EXPECT_TRUE(item.contains("id"));
    EXPECT_TRUE(item.contains("name"));
    EXPECT_TRUE(item.contains("hidden"));
    EXPECT_TRUE(item.contains("type"));
    EXPECT_TRUE(item.contains("value"));
    EXPECT_EQ(item.size(), 5u);
  }
  const auto &src1 = root.at("parts").at(1).at("source");
  EXPECT_EQ(src1.at("hasEndCutoffs"), true);
  EXPECT_FALSE(src1.contains("authoredInSmartDraw"));
  EXPECT_FALSE(src1.contains("smartFeatures"));

  const auto decoded = decodeProject(encoded);
  EXPECT_EQ(decoded, file);
  EXPECT_EQ(encodeProject(decoded), encoded);

  // Reject unknown keys in SmartDrawFeature envelope and inner value object
  {
    auto bad = root;
    bad["parts"][0]["source"]["smartFeatures"][0]["unexpected"] = 42;
    errorAt([&] { decodeProject(bad.dump()); }, LtcpErrorCode::InvalidValue,
            "/parts/0/source/smartFeatures/0/unexpected");
  }
  {
    auto bad = root;
    bad["parts"][0]["source"]["smartFeatures"][0]["value"]["unexpectedInner"] = true;
    errorAt([&] { decodeProject(bad.dump()); }, LtcpErrorCode::InvalidValue,
            "/parts/0/source/smartFeatures/0/value/unexpectedInner");
  }
  {
    auto bad = root;
    bad["parts"][0]["source"]["smartFeatures"][0]["type"] = "five-axis-bevel";
    errorAt([&] { decodeProject(bad.dump()); }, LtcpErrorCode::InvalidValue,
            "/parts/0/source/smartFeatures/0/type");
  }
  {
    auto bad = root;
    bad["parts"][0]["source"]["authoredInSmartDraw"] = 1;
    errorAt([&] { decodeProject(bad.dump()); }, LtcpErrorCode::TypeMismatch,
            "/parts/0/source/authoredInSmartDraw");
  }
  {
    auto bad = root;
    bad["parts"][1]["source"]["hasEndCutoffs"] = "yes";
    errorAt([&] { decodeProject(bad.dump()); }, LtcpErrorCode::TypeMismatch,
            "/parts/1/source/hasEndCutoffs");
  }
}

TEST(R5Codec, Wave3ARejectsInvalidSmartDrawRecipeAndSourceKindMismatches) {
  // Invalid smart feature parameter in persisted Parametric source
  {
    LtcpProject file;
    file.project = test::authoringProject();
    file.project.parts[0].source.authoredInSmartDraw = true;
    SmartPlaneCut badCut;
    badCut.rzDeg = 90.0; // |nx| == 0 < 0.25
    file.project.parts[0].source.smartFeatures = {
        SmartDrawFeature{"sf-bad", "Plane cut", false, badCut}};
    errorAt([&] { encodeProject(file); }, LtcpErrorCode::InvalidValue,
            "/parts/0/source/smartFeatures/0");
  }

  // DXF source cannot carry authoredInSmartDraw or smartFeatures
  {
    auto dxf = portableProject();
    dxf.project.parts[0].source.authoredInSmartDraw = true;
    errorAt([&] { encodeProject(dxf); }, LtcpErrorCode::InvalidValue,
            "/parts/0/source/authoredInSmartDraw");

    dxf = portableProject();
    dxf.project.parts[0].source.smartFeatures = {
        SmartDrawFeature{"sf-1", "Branch", false, SmartBranchHole{}}};
    errorAt([&] { encodeProject(dxf); }, LtcpErrorCode::InvalidValue,
            "/parts/0/source/smartFeatures");
  }

  // Parametric source cannot set DXF hasEndCutoffs
  {
    LtcpProject param;
    param.project = test::authoringProject();
    param.project.parts[0].source.hasEndCutoffs = true;
    errorAt([&] { encodeProject(param); }, LtcpErrorCode::InvalidValue,
            "/parts/0/source/hasEndCutoffs");
  }
}


TEST(R5Codec, Wave3BSmartDrawEedfAndExtendedProfilesRoundTrip) {
  PartDrawSpec spec;
  spec.authoredInSmartDraw = true;
  spec.profile.type = ProfileType::CSteel;
  spec.profile.width = 100.0;
  spec.profile.height = 50.0;
  spec.profile.cornerRadius = 5.0;
  spec.profile.wallThickness = 2.0;
  spec.profile.flangeLength = 15.0;
  spec.profile.length = 120.0;

  SmartBranchHole nh;
  nh.shape = BranchShapeKind::NestedHole;
  nh.reverseCut = false;
  nh.arrayEnabled = true;
  nh.arrangeByXY = true;
  nh.arrayCountX = 2;
  nh.arrayOffsetXMm = 30.0;
  nh.nestedHoles = {
      {NestedHoleShapeKind::Circular, 0.0, 0.0, 12.0, 12.0, 12.0, 0.0, 0.0, false},
      {NestedHoleShapeKind::Stadium, 0.0, 0.0, 0.0, 8.0, 4.0, 2.0, 15.0, true},
  };
  spec.smartFeatures.push_back({"f-nh", defaultSmartFeatureName(nh), false, nh});

  SmartSharpVGroove vg;
  vg.grooveKind = VGrooveKind::Round;
  vg.bendRadiusMm = 1.5;
  vg.vAngleDeg = 90.0;
  vg.xMm = 70.0;
  vg.bottomClearanceMm = 1.5;
  spec.smartFeatures.push_back({"f-vg", defaultSmartFeatureName(vg), false, vg});

  const std::string eedf = writeSmartDrawEedf(spec);
  PartDrawSpec restored;
  std::string err;
  ASSERT_TRUE(readSmartDrawEedf(eedf, &restored, &err)) << err;
  EXPECT_EQ(restored.profile.type, ProfileType::CSteel);
  EXPECT_DOUBLE_EQ(restored.profile.flangeLength, 15.0);
  EXPECT_EQ(restored.smartFeatures, spec.smartFeatures);
  EXPECT_EQ(writeSmartDrawEedf(restored), eedf);
}
