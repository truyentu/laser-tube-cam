#include <gtest/gtest.h>
#include <core/import_options.h>
#include <io/LtcpFormat.h>
#include <nlohmann/json.hpp>
#include "r5_authoring_fixture.h"

#ifdef LTC_HAS_OCCT
#include <geometry/api/GeometryFactory.h>
#include <geometry/occt/OcctTubeAnalyzer.h>
#include <import/StepImportStage.h>
#include <recognition/RecognitionStage.h>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <STEPControl_Writer.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Trsf.hxx>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <numbers>
#endif

#ifdef LTC_HAS_WORKER
#include <core/cam_job_consumer.h>
#include <io/CamJobCodec.h>
#include <worker/WorkerCommands.h>
#endif

using namespace ltc;
using namespace ltc::io;
using json = nlohmann::json;

TEST(PreserveRoll, ImportOptionsDefaultFalseAndOptionalJsonRoundTrip) {
    ImportOptions defaults;
    EXPECT_FALSE(defaults.preserveRoll);

    LtcpProject proj;
    proj.project = test::authoringProject();
    auto &part = proj.project.parts.front();
    part.source.kind = CamSourceKind::Step;
    part.source.assetId = "asset-1";
    part.source.importOptions.extensionDirection = ImportOptions::ExtensionDirection::Z;
    part.source.importOptions.preserveRoll = false;
    const std::vector<std::uint8_t> dummyBytes{'S', 'T', 'E', 'P'};
    proj.assets.push_back({"asset-1", "model/step", "tube.step", dummyBytes, sha256Hex(dummyBytes)});

    const auto encodedDefault = encodeProject(proj);
    const auto parsedDefault = json::parse(encodedDefault);
    const auto &optsDefault = parsedDefault.at("parts").at(0).at("source").at("importOptions");
    EXPECT_FALSE(optsDefault.contains("preserveRoll"));

    const auto decodedOld = decodeProject(encodedDefault);
    EXPECT_FALSE(decodedOld.project.parts.front().source.importOptions.preserveRoll);

    part.source.importOptions.preserveRoll = true;
    const auto encodedTrue = encodeProject(proj);
    const auto parsedTrue = json::parse(encodedTrue);
    const auto &optsTrue = parsedTrue.at("parts").at(0).at("source").at("importOptions");
    ASSERT_TRUE(optsTrue.contains("preserveRoll"));
    EXPECT_TRUE(optsTrue.at("preserveRoll").get<bool>());

    const auto decodedTrue = decodeProject(encodedTrue);
    EXPECT_TRUE(decodedTrue.project.parts.front().source.importOptions.preserveRoll);
}

#ifdef LTC_HAS_OCCT
namespace {

// Builds a hollow round tube along +Z in z in [zStart, zStart + length],
// with a radial hole along +X (phi = 0 deg) and a longitudinal flat slot at
// angle flatDeg from +X so legacy auto-roll WOULD rotate the section if
// preserveRoll == false.
TopoDS_Shape makeTubeAlongZWithHoleAndFlat(
    double radiusMm, double wallMm, double zStartMm, double lengthMm,
    double holeZMm, double holeRadiusMm, double flatAngleDeg) {
    gp_Ax2 zAxis(gp_Pnt(0.0, 0.0, zStartMm), gp_Dir(0.0, 0.0, 1.0));
    TopoDS_Shape outer = BRepPrimAPI_MakeCylinder(zAxis, radiusMm, lengthMm).Shape();
    gp_Ax2 innerAxis(gp_Pnt(0.0, 0.0, zStartMm - 5.0), gp_Dir(0.0, 0.0, 1.0));
    TopoDS_Shape inner = BRepPrimAPI_MakeCylinder(innerAxis, radiusMm - wallMm, lengthMm + 10.0).Shape();
    TopoDS_Shape tube = BRepAlgoAPI_Cut(outer, inner).Shape();

    // Radial hole strictly along +X (phi = 0 deg) on one wall
    gp_Ax2 holeAxis(gp_Pnt(0.0, 0.0, holeZMm), gp_Dir(1.0, 0.0, 0.0));
    TopoDS_Shape holeCyl = BRepPrimAPI_MakeCylinder(holeAxis, holeRadiusMm, radiusMm + 10.0).Shape();
    tube = BRepAlgoAPI_Cut(tube, holeCyl).Shape();

    // Longitudinal planar cutout normal to flatAngleDeg so legacy rollAngle != 0
    if (std::isfinite(flatAngleDeg)) {
        const double slotLen = lengthMm * 0.4;
        const double slotZ0 = zStartMm + lengthMm * 0.52;
        TopoDS_Shape box = BRepPrimAPI_MakeBox(
            gp_Pnt(radiusMm - wallMm - 2.0, -3.0, slotZ0),
            gp_Pnt(radiusMm + 5.0, 3.0, slotZ0 + slotLen)).Shape();
        gp_Trsf rot;
        rot.SetRotation(gp_Ax1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)),
                        flatAngleDeg * std::numbers::pi / 180.0);
        box = BRepBuilderAPI_Transform(box, rot, true).Shape();
        tube = BRepAlgoAPI_Cut(tube, box).Shape();
    }
    return tube;
}

std::filesystem::path writeTempStep(const TopoDS_Shape &shape, const std::string &stem) {
    const auto dir = std::filesystem::temp_directory_path() / "ltc_c183_tests";
    std::filesystem::create_directories(dir);
    const auto path = dir / (stem + ".step");
    STEPControl_Writer writer;
    writer.Transfer(shape, STEPControl_AsIs);
    const auto status = writer.Write(path.string().c_str());
    EXPECT_EQ(status, IFSelect_RetDone);
    return path;
}

std::optional<Vec3> findRadialHoleCentroid(const FeatureList &features, double expectedXMm) {
    for (const auto &f : features.features) {
        if (f.isEndCut() || f.boundary3D.points.empty()) continue;
        Vec3 sum{0, 0, 0};
        for (const auto &pt : f.boundary3D.points) {
            sum.x += pt.x;
            sum.y += pt.y;
            sum.z += pt.z;
        }
        const double inv = 1.0 / static_cast<double>(f.boundary3D.points.size());
        sum.x *= inv;
        sum.y *= inv;
        sum.z *= inv;
        if (std::abs(sum.x - expectedXMm) < 5.0) {
            return sum;
        }
    }
    return std::nullopt;
}

} // namespace

TEST(OcctPreserveRoll, KeepsAzimuthZeroDegAndReportsAxialShiftX0) {
    constexpr double kRadius = 20.0;
    constexpr double kWall = 2.0;
    constexpr double kZStart = -13.35;
    constexpr double kLength = 220.0;
    constexpr double kHoleZ = 56.65; // local x after shift = 70.0 mm
    constexpr double kHoleRadius = 4.0;
    constexpr double kFlatAngleDeg = 37.5;

    const auto shape = makeTubeAlongZWithHoleAndFlat(
        kRadius, kWall, kZStart, kLength, kHoleZ, kHoleRadius, kFlatAngleDeg);
    const auto stepPath = writeTempStep(shape, "preserve_roll_tube_z");

    // 1. With preserveRoll = true: hole at +X (phi=0) maps strictly to (y=0, z=-R)
    {
        auto reader = GeometryFactory::createStepReader();
        auto analyzer = GeometryFactory::createTubeAnalyzer();
        StepImportStage importStage;
        ImportOptions opts;
        opts.extensionDirection = ImportOptions::ExtensionDirection::Z;
        opts.preserveRoll = true;
        const auto imported = importStage.execute(stepPath, *reader, *analyzer, opts);
        ASSERT_TRUE(imported.success) << imported.errorMessage;
        EXPECT_NEAR(imported.axialShiftX0Mm, kZStart, 1e-3);
        EXPECT_NEAR(analyzer->lastAxialShiftX0Mm(), kZStart, 1e-3);

        RecognitionStage recog;
        const auto recOut = recog.execute(*analyzer, imported.profile, opts);
        ASSERT_TRUE(recOut.success) << recOut.errorMessage;
        const auto holeCenter = findRadialHoleCentroid(recOut.features, kHoleZ - kZStart);
        ASSERT_TRUE(holeCenter.has_value());
        EXPECT_NEAR(holeCenter->y, 0.0, 0.05);
        EXPECT_LT(holeCenter->z, -kRadius * 0.9);
        const double chuckDeg = std::atan2(-holeCenter->z, holeCenter->y) * 180.0 / std::numbers::pi;
        EXPECT_NEAR(chuckDeg, 90.0, 0.1);
    }

    // 2. With preserveRoll = false (legacy default): longitudinal flat causes roll != 0
    {
        auto reader = GeometryFactory::createStepReader();
        auto analyzer = GeometryFactory::createTubeAnalyzer();
        StepImportStage importStage;
        ImportOptions opts;
        opts.extensionDirection = ImportOptions::ExtensionDirection::Z;
        opts.preserveRoll = false;
        const auto imported = importStage.execute(stepPath, *reader, *analyzer, opts);
        ASSERT_TRUE(imported.success) << imported.errorMessage;
        EXPECT_NEAR(imported.axialShiftX0Mm, kZStart, 1e-3);

        RecognitionStage recog;
        const auto recOut = recog.execute(*analyzer, imported.profile, opts);
        ASSERT_TRUE(recOut.success) << recOut.errorMessage;
        const auto holeCenter = findRadialHoleCentroid(recOut.features, kHoleZ - kZStart);
        ASSERT_TRUE(holeCenter.has_value());
        const double chuckDeg = std::atan2(-holeCenter->z, holeCenter->y) * 180.0 / std::numbers::pi;
        EXPECT_GT(std::abs(chuckDeg - 90.0), 10.0);
    }
}
#endif

#ifdef LTC_HAS_WORKER
TEST(WorkerCommands, GenerateSingleAndNestHighsProduceValidCamJob20) {
    const auto tube1 = makeTubeAlongZWithHoleAndFlat(20.0, 2.0, -13.35, 1400.0, 200.0, 5.0, std::numeric_limits<double>::quiet_NaN());
    const auto step1 = writeTempStep(tube1, "worker_tube_1400");
    const auto outDir = std::filesystem::temp_directory_path() / "ltc_c183_tests";
    const auto singleLtcp = outDir / "single_job.ltcp";
    const auto nestLtcp = outDir / "nest_6m.ltcp";

    // 1. generate-single
    {
        json req = {
            {"command", "generate-single"},
            {"stepPath", step1.string()},
            {"outputLtcpPath", singleLtcp.string()},
            {"axisHint", "Z"},
            {"preserveRoll", true},
            {"onlyOuterWall", false},
            {"sourceStraightStepSha256", "deadbeef"},
            {"initialBendRollDeg", 40.0},
            {"axialOriginOffsetMm", 15.0}
        };
        const auto resp = ltc::worker::executeRequest(req);
        ASSERT_TRUE(resp.value("ok", false)) << resp.dump(2);
        ASSERT_TRUE(std::filesystem::exists(singleLtcp));
        EXPECT_NEAR(resp.at("axialShiftX0Mm").get<double>(), -13.35, 1e-3);
        EXPECT_GT(resp.at("contourCount").get<int>(), 0);

        std::ifstream ifs(singleLtcp, std::ios::binary);
        std::string bytes((std::istreambuf_iterator<char>(ifs)), {});
        const auto decoded = decodeCamJob(bytes);
        ASSERT_EQ(decoded.job.results.size(), 1u);
        ASSERT_EQ(decoded.job.paths.size(), 1u);
        ASSERT_TRUE(decoded.extensions.contains("mach3wpfDatumSync"));
        const auto ext = json::parse(decoded.extensions.at("mach3wpfDatumSync"));
        EXPECT_TRUE(ext.at("preserveRoll").get<bool>());
        EXPECT_NEAR(ext.at("axialShiftX0Mm").get<double>(), -13.35, 1e-3);
        EXPECT_EQ(ext.at("sourceStraightStepSha256").get<std::string>(), "deadbeef");

        const auto evaluated = evaluateCamJob(decoded.job, 200000);
        ASSERT_TRUE(evaluated.isOk()) << evaluated.error().message;
        ASSERT_FALSE(evaluated.value().empty());
        for (const auto &pt : evaluated.value()) {
            EXPECT_NEAR(pt.normal.x, 0.0, 1e-9);
        }
    }

    // 2. nest-highs 6m bar
    {
        json req = {
            {"command", "nest-highs"},
            {"outputLtcpPath", nestLtcp.string()},
            {"stockLengthMm", 6000.0},
            {"gapMm", 5.0},
            {"reservedTailMm", 150.0},
            {"allowIdenticalCoEdge", true},
            {"allowIslandCoEdge", false},
            {"parts", json::array({
                {
                    {"partId", "tube-a"},
                    {"name", "Tube 1400"},
                    {"stepPath", step1.string()},
                    {"demand", 4},
                    {"axisHint", "Z"},
                    {"preserveRoll", true}
                }
            })}
        };
        const auto resp = ltc::worker::executeRequest(req);
        ASSERT_TRUE(resp.value("ok", false)) << resp.dump(2);
        ASSERT_TRUE(std::filesystem::exists(nestLtcp));
        EXPECT_GE(resp.at("totalBars").get<int>(), 1);
        EXPECT_GT(resp.at("utilizationPct").get<double>(), 85.0);

        std::ifstream ifs(nestLtcp, std::ios::binary);
        std::string bytes((std::istreambuf_iterator<char>(ifs)), {});
        const auto decoded = decodeCamJob(bytes);
        ASSERT_FALSE(decoded.job.results.empty());
        int totalPlacements = 0;
        for (const auto &r : decoded.job.results) {
            const int reps = r.stock ? std::max(1, r.stock->repeats) : 1;
            totalPlacements += static_cast<int>(r.placementItems.size()) * reps;
        }
        EXPECT_EQ(totalPlacements, 4);
    }

    // 3. generate-single with optional leadInLength, kerfWidthMm & microjoint -> real LeadIn & MicrojointGap roles
    {
        const auto craftedLtcp = outDir / "single_crafted.ltcp";
        json req = {
            {"command", "generate-single"},
            {"stepPath", step1.string()},
            {"outputLtcpPath", craftedLtcp.string()},
            {"axisHint", "Z"},
            {"preserveRoll", true},
            {"leadInLength", 2.0},
            {"kerfWidthMm", 0.4},
            {"microjoint", {{"count", 1}, {"widthMm", 1.5}}}
        };
        const auto resp = ltc::worker::executeRequest(req);
        ASSERT_TRUE(resp.value("ok", false)) << resp.dump(2);
        std::ifstream ifs(craftedLtcp, std::ios::binary);
        std::string bytes((std::istreambuf_iterator<char>(ifs)), {});
        const auto decoded = decodeCamJob(bytes);
        bool sawLeadIn = false, sawMicrojoint = false;
        for (const auto &sp : decoded.job.paths) {
            for (const auto &cp : sp.paths) {
                for (const auto &seg : cp.segments) {
                    if (seg.role == CamPathRole::LeadIn) sawLeadIn = true;
                    if (seg.role == CamPathRole::MicrojointGap) sawMicrojoint = true;
                }
            }
        }
        EXPECT_TRUE(sawLeadIn) << "Expected real CamPathRole::LeadIn segments when leadInLength > 0";
        EXPECT_TRUE(sawMicrojoint) << "Expected real CamPathRole::MicrojointGap segments when microjoint is requested";
    }

    // 4. UTF-8 / Vietnamese Unicode paths in both STEP input and CLI --request/--response
    {
        const auto uniDir = outDir / std::filesystem::path(u8"Thử_Nghiệm_Ống_Đục_Lỗ");
        std::filesystem::create_directories(uniDir);
        const auto uniStep = uniDir / std::filesystem::path(u8"ống_mẫu.step");
        const auto uniLtcp = uniDir / std::filesystem::path(u8"kết_quả.ltcp");
        const auto uniReq = uniDir / std::filesystem::path(u8"yêu_cầu.json");
        const auto uniResp = uniDir / std::filesystem::path(u8"phản_hồi.json");
        std::filesystem::copy_file(step1, uniStep, std::filesystem::copy_options::overwrite_existing);

        auto toUtf8 = [](const std::filesystem::path &p) {
            const auto u8 = p.u8string();
            return std::string(reinterpret_cast<const char *>(u8.data()), u8.size());
        };
        json req = {
            {"command", "generate-single"},
            {"stepPath", toUtf8(uniStep)},
            {"outputLtcpPath", toUtf8(uniLtcp)},
            {"axisHint", "Z"},
            {"preserveRoll", true}
        };
        {
            std::ofstream ofs(uniReq, std::ios::binary | std::ios::trunc);
            ofs << req.dump(2);
        }
        std::string arg0 = "laser-cam-worker";
        std::string arg1 = "--request";
        std::string arg2 = toUtf8(uniReq);
        std::string arg3 = "--response";
        std::string arg4 = toUtf8(uniResp);
        char *cliArgv[] = {arg0.data(), arg1.data(), arg2.data(), arg3.data(), arg4.data()};
        const int rc = ltc::worker::runCli(5, cliArgv);
        EXPECT_EQ(rc, 0);
        ASSERT_TRUE(std::filesystem::exists(uniResp));
        ASSERT_TRUE(std::filesystem::exists(uniLtcp));
        std::ifstream ifs(uniResp, std::ios::binary);
        const auto parsedResp = json::parse(ifs);
        EXPECT_TRUE(parsedResp.value("ok", false)) << parsedResp.dump(2);
    }
}
#endif
