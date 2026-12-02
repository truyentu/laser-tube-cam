#include <gtest/gtest.h>
#include <core/cam_project.h>
#include <core/result_workflow.h>
#include <io/LtcpFormat.h>
#include <cmath>
#include <limits>
#include <nlohmann/json.hpp>
#include "r5_authoring_fixture.h"

using namespace ltc;
using namespace ltc::io;

namespace {
LtcpProject projectFixture() {
  LtcpProject file;
  file.project = test::authoringProject();
  file.project.id = "project-1";
  file.project.name = "Round trip";
  auto &part = file.project.parts[0];
  part.id = "part-a";
  part.name = "A";
  part.demand = 2;
  part.profile.kind = CamProfileKind::Ellipse;
  part.profile.widthMm = 60.0;
  part.profile.heightMm = 40.0;
  file.project.results[0].inputStamps[0].demand = part.demand;
  file.assets.push_back({"asset-1", "application/dxf", "part-a.dxf", {0, 1, 2, 3}, ""});
  file.resumeContext = LtcpResumeContext{"part-a", "result-a", layerId(2)};
  return file;
}

LtcpProject mergeProjectFixture() {
  LtcpProject file;
  auto makePart = [](const std::string &id) {
    CamPart part;
    part.id = id;
    part.name = id;
    part.profile.kind = CamProfileKind::Circle;
    part.profile.diameterMm = 50;
    part.profile.lengthMm = 100;
    part.profile.wallMm = 2;
    part.source.kind = CamSourceKind::Parametric;
    part.sectionKey = "circle-50-2";
    part.contours = {
        {{id, 1, "start"}, ContourKind::Cutoff, layerId(1), true, true, true, CutoffEnd::Start},
        {{id, 1, "end"}, ContourKind::Cutoff, layerId(1), true, true, true, CutoffEnd::End},
    };
    return part;
  };
  file.project.parts = {makePart("part-a"), makePart("part-b")};

  CamResult result;
  result.id = "result-merge";
  result.partIds = {"part-a", "part-b"};
  result.stock = ResultStock{"Stock", 1, 204, 2, 0, 202};
  result.placementItems = {
      {"placement-1", "part-a", {"start", "end"}, 100, 0, 0},
      {"placement-2", "part-b", {"start", "end"}, 100, 102, 0},
  };
  result.order = {
      {"placement-1", {"part-a", 1, "start"}},
      {"placement-1", {"part-a", 1, "end"}},
      {"placement-2", {"part-b", 1, "start"}},
      {"placement-2", {"part-b", 1, "end"}},
  };
  result.inputStamps = {
      {"part-a", 1, 0, 0, 1, {"start", "end"}},
      {"part-b", 1, 0, 0, 1, {"start", "end"}},
  };
  result.sectionPartId = "part-a";
  result.sectionKey = "circle-50-2";
  result.engineSignature = "bounded-v1";
  result.mergeGroups = {
      {"result-merge-merge-1", {"placement-1", "placement-2"},
       {{"placement-1", {"part-a", 1, "end"}},
        {"placement-2", {"part-b", 1, "start"}}},
       {{"part-a", 1, 0}, {"part-b", 1, 0}}, 0},
  };
  file.project.results.push_back(std::move(result));
  return file;
}

template<class Operation>
void expectError(Operation operation, LtcpErrorCode code) {
  try { operation(); FAIL() << "Expected an LTCP validation error"; }
  catch (const LtcpError &error) {
    EXPECT_EQ(error.code, code) << error.what();
    EXPECT_FALSE(error.path.empty());
  }
}
}

TEST(Ltcp, ProjectRoundTripsAuthoringStateAndAssetHash) {
  const auto source = projectFixture();
  const auto encoded = encodeProject(source);
  EXPECT_NE(encoded.find("\"formatVersion\": \"2.0\""), std::string::npos);
  const auto decoded = decodeProject(encoded);
  EXPECT_EQ(decoded.project, source.project);
  ASSERT_EQ(decoded.assets.size(), 1u);
  EXPECT_EQ(decoded.assets[0].bytes, source.assets[0].bytes);
  EXPECT_EQ(decoded.assets[0].sha256, sha256Hex(source.assets[0].bytes));
  ASSERT_TRUE(decoded.resumeContext.has_value());
  EXPECT_EQ(decoded.resumeContext->layerId, layerId(2));
}

TEST(Ltcp, RejectsWrongVersionKindAndTypes) {
  EXPECT_THROW(decodeProject(R"({"formatVersion":"1.0","kind":"cam-project"})"), LtcpError);
  EXPECT_THROW(decodeProject(R"({"formatVersion":"2.0","kind":"cam-job"})"), LtcpError);
  EXPECT_THROW(decodeProject(R"({"formatVersion":"2.0","kind":"cam-project","units":3})"), LtcpError);
}

TEST(Ltcp, RejectsDuplicateKeysAndUnknownRequiredCapability) {
  const std::string duplicate = R"({"formatVersion":"2.0","formatVersion":"2.0","kind":"cam-project"})";
  expectError([&] { decodeProject(duplicate); }, LtcpErrorCode::DuplicateKey);
  auto capability = encodeProject(projectFixture());
  capability.insert(1, R"("capabilities":{"required":["arc-v9"]},)");
  expectError([&] { decodeProject(capability); }, LtcpErrorCode::UnsupportedCapability);
}

TEST(Ltcp, RejectsDanglingRefsNonFiniteAndLimitsBeforeAllocation) {
  auto file = projectFixture();
  file.project.results[0].partIds = {"missing"};
  EXPECT_THROW(encodeProject(file), LtcpError);
  file = projectFixture();
  file.project.parts[0].profile.widthMm = std::numeric_limits<double>::quiet_NaN();
  EXPECT_THROW(encodeProject(file), LtcpError);
  LtcpLimits limits; limits.maxParts = 0;
  EXPECT_THROW(encodeProject(projectFixture(), limits), LtcpError);
}

TEST(Ltcp, JobIsSeparateReadOnlyExperimentalPayload) {
  LtcpJob job;
  job.scope = JobScope::Checked;
  job.results.push_back({"result-1", {"part-a"}, {"cut-1"}, {{"placement-1", "part-a", 10.0, 0.0}}, {{1.0, 2.0, 3000.0, 500.0, 2}}, {}});
  const auto decoded = decodeJob(encodeJob(job));
  EXPECT_EQ(decoded, job);
  EXPECT_THROW(decodeProject(encodeJob(job)), LtcpError);
}

TEST(Ltcp, StaleOrEmptyJobNeverEncodes) {
  LtcpJob empty;
  EXPECT_THROW(encodeJob(empty), LtcpError);
  LtcpJob stale;
  stale.results.push_back({"result-1", {"part-a"}, {"cut-1"}, {}, {}, {"CraftChanged"}});
  EXPECT_THROW(encodeJob(stale), LtcpError);
}

TEST(Ltcp, AssetHashMatchesIndependentSha256KnownVectors) {
  const std::vector<std::pair<std::string, std::string>> vectors{
    {"", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
    {"abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"},
    {"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
     "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"}
  };
  for (const auto &[input, digest] : vectors) {
    const std::vector<std::uint8_t> bytes(input.begin(), input.end());
    EXPECT_EQ(sha256Hex(bytes), digest);
  }
}

TEST(Ltcp, Base64RoundTripsBinaryAndPaddingLengths) {
  EXPECT_EQ(base64Encode({0, 1, 2, 3}), "AAECAw==");
  for (std::size_t size = 0; size < 257; ++size) {
    std::vector<std::uint8_t> bytes;
    for (std::size_t i = 0; i < size; ++i) bytes.push_back(static_cast<std::uint8_t>(i));
    EXPECT_EQ(base64Decode(base64Encode(bytes)), bytes);
  }
  EXPECT_THROW(base64Decode("AA=A"), LtcpError);
}

TEST(Ltcp, StaleProjectRemainsStaleAfterRoundTrip) {
  auto source = projectFixture();
  source.project.results[0].staleReasons = {"CraftChanged", "DemandChanged"};
  const auto decoded = decodeProject(encodeProject(source));
  EXPECT_EQ(decoded.project.results, source.project.results);
}

TEST(Ltcp, DemandDoesNotCoerceBooleansStringsOrFractionalNumbers) {
  for (const std::string wrong : {"true", "\"2\"", "2.0"}) {
    auto text = encodeProject(projectFixture());
    const std::string token = "\"demand\": 2";
    const auto position = text.find(token);
    ASSERT_NE(position, std::string::npos);
    text.replace(position, token.size(), "\"demand\": " + wrong);
    expectError([&] { decodeProject(text); }, LtcpErrorCode::TypeMismatch);
  }
}

TEST(Ltcp, TamperedAssetDigestIsRejected) {
  auto text = encodeProject(projectFixture());
  const auto digest = sha256Hex({0, 1, 2, 3});
  const auto position = text.find(digest);
  ASSERT_NE(position, std::string::npos);
  text[position] = text[position] == '0' ? '1' : '0';
  expectError([&] { decodeProject(text); }, LtcpErrorCode::AssetHashMismatch);
}

TEST(Ltcp, FileByteLimitIsCheckedBeforeJsonParsing) {
  LtcpLimits limits;
  limits.maxEncodedBytes = 1;
  expectError([&] { decodeProject("not JSON", limits); }, LtcpErrorCode::LimitExceeded);
}

TEST(Ltcp, MergeMetadataRoundTripsAndPublishesQualifiedBoundaryRefs) {
  const auto source = mergeProjectFixture();
  const auto encoded = encodeProject(source);
  const auto root = nlohmann::json::parse(encoded);
  ASSERT_TRUE(root.contains("capabilities"));
  EXPECT_EQ(root.at("capabilities").at("required"),
            nlohmann::json::array({"result-merge/1.0"}));
  ASSERT_EQ(root.at("results").at(0).at("mergeGroups").size(), 1u);
  EXPECT_EQ(root.at("results").at(0).at("mergeGroups").at(0).at("internalCutoffs").at(0)
                .at("contour").at("localId"),
            "end");
  const auto decoded = decodeProject(encoded);
  EXPECT_EQ(decoded.project, source.project);
  ASSERT_EQ(decoded.project.results.at(0).mergeGroups.size(), 1u);
  EXPECT_EQ(decoded.project.results.at(0).mergeGroups.at(0).internalCutoffs.at(1).placementId,
            "placement-2");
}

TEST(Ltcp, MergeRequiresVersionedCapabilityAndRejectsUnknownOrMissingVersion) {
  auto root = nlohmann::json::parse(encodeProject(mergeProjectFixture()));
  root["capabilities"] = {{"required", {"result-merge/2.0"}}};
  expectError([&] { decodeProject(root.dump()); }, LtcpErrorCode::UnsupportedCapability);
  root.erase("capabilities");
  expectError([&] { decodeProject(root.dump()); }, LtcpErrorCode::RequiredCapabilityMissing);
  root["capabilities"] = {{"required", nlohmann::json::array()}};
  expectError([&] { decodeProject(root.dump()); }, LtcpErrorCode::RequiredCapabilityMissing);
}

TEST(Ltcp, MergeMetadataRejectsDanglingBoundaryReferences) {
  auto root = nlohmann::json::parse(encodeProject(mergeProjectFixture()));
  root["results"][0]["mergeGroups"][0]["internalCutoffs"][0]["contour"]["localId"] = "missing";
  EXPECT_THROW(decodeProject(root.dump()), LtcpError);
}

TEST(Ltcp, OldProjectWithoutMergeMetadataRemainsReadable) {
  auto root = nlohmann::json::parse(encodeProject(projectFixture()));
  for (auto &part : root["parts"])
    for (auto &contour : part["contours"]) {
      contour.erase("closed");
      contour.erase("planar");
      contour.erase("cutoffEnd");
    }
  for (auto &result : root["results"]) result.erase("mergeGroups");
  const auto decoded = decodeProject(root.dump());
  EXPECT_TRUE(decoded.project.results.at(0).mergeGroups.empty());
  EXPECT_EQ(decoded.project.parts.at(0).contours.at(0).closed, true);
  EXPECT_EQ(decoded.project.parts.at(0).contours.at(0).planar, true);
  EXPECT_EQ(decoded.project.parts.at(0).contours.at(0).cutoffEnd, CutoffEnd::Unknown);
}
