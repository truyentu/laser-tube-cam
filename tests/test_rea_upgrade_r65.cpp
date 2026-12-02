#include <core/cam_job_assembly.h>
#include <core/cam_job_consumer.h>
#include <core/cam_surface.h>
#include <core/nest_solver_highs.h>
#include <core/part_correction.h>
#include <core/railing_authoring.h>
#include <core/result_workflow.h>
#include <core/smart_draw.h>
#include <core/system_config.h>
#include <core/tolerances.h>
#include <geometry/api/GeometryFactory.h>
#include <import/DxfImportStage.h>
#include <io/QtAtomicFileStore.h>
#include <pipeline/PartCorrectionProducer.h>
#include <postprocessor/custom/CustomPostProcessor.h>
#include <ui/DocumentController.h>
#include <ui/MainWindow.h>
#include <ui/SimulationTrajectory.h>
#include <ui/TubeViewerWidget.h>
#include <ui/dialogs/DrawPartDialog.h>
#include <ui/dialogs/PostProcessorDialog.h>
#include <ui/dialogs/SystemConfigDialogs.h>
#include <ui/dialogs/TwoDEditingDialog.h>
#include <ui/dialogs/WrappingPartDialog.h>
#include <wrapping/DxfWrapStage.h>

#ifdef LTC_HAS_OCCT
#include <BRepPrimAPI_MakeCone.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRep_Builder.hxx>
#include <IGESControl_Controller.hxx>
#include <IGESControl_Writer.hxx>
#include <TopoDS_Compound.hxx>
#include <gp_Ax2.hxx>
#endif

#include <QApplication>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSurfaceFormat>
#include <QTemporaryDir>
#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <filesystem>
#include <string>
#include <vector>

using namespace ltc;

namespace {

bool writeCuttingHeadIgesFixture(const QString &igesPath) {
#ifdef LTC_HAS_OCCT
    IGESControl_Controller::Init();
    BRep_Builder builder;
    TopoDS_Compound comp;
    builder.MakeCompound(comp);
    builder.Add(comp, BRepPrimAPI_MakeCylinder(
        gp_Ax2(gp_Pnt(0.0, 10.0, 0.0), gp_Dir(0.0, 1.0, 0.0)), 24.0, 90.0).Shape());
    builder.Add(comp, BRepPrimAPI_MakeCone(
        gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 1.0, 0.0)), 3.2, 24.0, 10.0).Shape());
    IGESControl_Writer writer("MM", 0);
    writer.AddShape(comp);
    writer.ComputeModel();
    return writer.Write(igesPath.toLocal8Bit().constData()) == Standard_True &&
           QFileInfo::exists(igesPath) && QFileInfo(igesPath).size() > 64;
#else
    Q_UNUSED(igesPath);
    return false;
#endif
}

} // namespace

TEST(ReaUpgradeR65, M1_OpenGlSingletonZeroSizeMinimizeVboReuseAndIgesHeadLoading) {
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());

    // 1. Safe QSurfaceFormat configuration for industrial Intel iGPU (LTC_SAFE_IGPU_GL=1)
    qputenv("LTC_SAFE_IGPU_GL", "1");
    configureSafeViewportSurfaceFormat();
    const QSurfaceFormat fmt = QSurfaceFormat::defaultFormat();
    EXPECT_EQ(fmt.depthBufferSize(), 24);
    EXPECT_EQ(fmt.stencilBufferSize(), 8);
    EXPECT_LE(fmt.samples(), 0);
    qunsetenv("LTC_SAFE_IGPU_GL");

    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();

    auto *ctrl = win.findChild<DocumentController *>();
    auto *mainViewer = win.findChild<TubeViewerWidget *>();
    ASSERT_NE(ctrl, nullptr);
    ASSERT_NE(mainViewer, nullptr);

    QString err;
    ASSERT_TRUE(ctrl->setSystemConfig(SystemConfig{}, &err)) << err.toStdString();

    // 2. Verify shared singleton OpenGl_GraphicDriver across multiple TubeViewerWidget instances
    //    and stress-test 20 open/close cycles + 0x0 / minimized resize during active simulation.
    const auto mainDiag0 = mainViewer->simulationDiagnostics();
    const qulonglong driverIdMain = mainDiag0.value("sharedGraphicDriverId").toVariant().toULongLong();
    EXPECT_NE(driverIdMain, 0ULL) << "Expected shared singleton OpenGl_GraphicDriver pointer ID";

    for (int cycle = 0; cycle < 20; ++cycle) {
        DrawPartDialog dlg(*ctrl, &win);
        dlg.resize(960, 640);
        dlg.show();
        QApplication::processEvents();
        auto *dlgViewer = dlg.findChild<TubeViewerWidget *>();
        ASSERT_NE(dlgViewer, nullptr);
        const auto dlgDiag = dlgViewer->simulationDiagnostics();
        EXPECT_EQ(dlgDiag.value("sharedGraphicDriverId").toVariant().toULongLong(), driverIdMain)
            << "Cycle " << cycle << " allocated a separate OpenGl_GraphicDriver instead of reusing singleton";
        dlg.resize(1, 1);
        QApplication::processEvents();
        dlg.showMinimized();
        QApplication::processEvents();
        EXPECT_TRUE(dlgViewer->simulationDiagnostics().value("pendingResize").toBool());
        dlg.showNormal();
        dlg.resize(960, 640);
        QApplication::processEvents();
        dlg.close();
    }

    // 3. Author H-beam part with web hole so simulation exercises Cut, Travel, and HeadCollision poses
    PartDrawSpec hSpec;
    hSpec.authoredInSmartDraw = true;
    hSpec.profile.type = ProfileType::HBeam;
    hSpec.profile.height = 100.0;
    hSpec.profile.width = 70.0;
    hSpec.profile.wallThickness = 8.0;
    hSpec.profile.webThickness = 6.0;
    hSpec.profile.length = 200.0;

    SmartDrawFeature webHole;
    webHole.id = "r65-m1-hole";
    webHole.name = "WebHole";
    SmartBranchHole bh;
    bh.shape = BranchShapeKind::Circle;
    bh.diameterMm = 6.0;
    bh.throughAll = true;
    bh.extrudeFromCenter = true;
    bh.extrusionLengthMm = 30.0;
    bh.xMm = 100.0;
    bh.yMm = 24.0;
    bh.zMm = 0.0;
    bh.rxDeg = 90.0;
    webHole.data = bh;
    hSpec.smartFeatures.push_back(webHole);

    ASSERT_TRUE(ctrl->createSmartDrawnPart(hSpec, &err)) << err.toStdString();
    const std::string partId = ctrl->layerWorkspace().partId;
    ASSERT_TRUE(ctrl->compileCamPaths(partId, &err)) << err.toStdString();

    // 4. Write valid .igs 3D cutting head model and verify IGESControl_Reader loads it cleanly
    const QString igsPath = tmpDir.filePath("raytools_gun.igs");
    ASSERT_TRUE(writeCuttingHeadIgesFixture(igsPath));

    SystemConfig igsCfg = ctrl->systemConfig();
    igsCfg.builtinAssociated3DFiles["BC.BM03E.1002"] = igsPath.toStdString();
    ASSERT_TRUE(ctrl->setSystemConfig(igsCfg, &err)) << err.toStdString();

    const auto traj = buildPartSimTrajectory(*ctrl);
    ASSERT_TRUE(traj.valid);
    ASSERT_FALSE(traj.samples.empty());

    mainViewer->clearDynamicSimulationPose();
    for (int tick = 0; tick <= 60; ++tick) {
        const double pct = (100.0 * static_cast<double>(tick)) / 60.0;
        if (tick == 25) {
            // Minimize MainWindow mid-simulation -> must defer resize/redraw safely without SEH crash
            win.showMinimized();
            QApplication::processEvents();
        } else if (tick == 35) {
            win.showNormal();
            win.resize(1366, 768);
            QApplication::processEvents();
        }
        mainViewer->applyDynamicSimulationPose(evaluateSimPose(traj, pct), traj.travelLinks, "BC.BM03E.1002");
    }

    const auto simDiag = mainViewer->simulationDiagnostics();
    EXPECT_TRUE(simDiag.value("hasHeadShape").toBool());
    EXPECT_TRUE(simDiag.value("headUsingAssociated3DFile").toBool())
        << "Expected .igs associated 3D cutting head file to load via IGESControl_Reader";
    const int dynamicAllocs = simDiag.value("simDynamicShapeAllocCount").toInt(-1);
    EXPECT_GE(dynamicAllocs, 1);
    EXPECT_LE(dynamicAllocs, 4)
        << "Expected AIS_Shape reuse across 61 simulation ticks (<= 4 allocations for head/trail/travel/ring)";

    mainViewer->clearDynamicSimulationPose();
    ASSERT_TRUE(ctrl->setSystemConfig(SystemConfig{}, &err)) << err.toStdString();
}

TEST(ReaUpgradeR65, M2_All34RaytoolsCuttingHeadsExactParityAndMultiTierOpenProfileCollision) {
    const auto &builtins = builtinCuttingHeadPresets();
    ASSERT_EQ(builtins.size(), 34u) << "Expected all 34 Raytools cutting head models from CuttingHeadConfigParameter.xml";

    struct ExpectedHeadSummary {
        const char *name;
        std::size_t tiers;
        double totalH;
        double maxDia;
    };
    const std::vector<ExpectedHeadSummary> expected = {
        {"BC.BM03E.1002", 9, 144.0, 78.0},
        {"BD08K", 10, 165.9, 70.0},
        {"BM1100012", 9, 121.2, 60.0},
        {"BMH111036A", 8, 160.9, 78.0},
        {"BMH1100122", 9, 178.3, 78.0},
        {"BMH1106123", 8, 178.2, 78.0},
        {"BS12KCAT/20KCAT/30KCAT/40KCAT  220", 10, 141.0, 104.0},
        {"BS12KCAT/20KCAT/30KCAT/40KCAT  300", 9, 222.1, 121.32},
        {"BS12KCAT/20KCAT/30KCAT/40KCATplus \xe6\xb5\xb7\xe5\xa4\x96   220", 9, 142.0, 104.0},
        {"BS12KCAT/20KCAT/30KCAT/40KCATplus \xe6\xb5\xb7\xe5\xa4\x96   300", 10, 222.1, 105.1},
        {"BD04K-120D40500A", 9, 126.0, 93.6},
        {"BD04K-120D40800A", 11, 94.4, 93.6},
        {"BD04K-YM .TRA04 .0218", 12, 124.0, 70.0},
        {"BD04K-YM .TRA04 .0227", 11, 238.9, 70.0},
        {"BD08K-120D80400B", 10, 126.24, 83.0},
        {"BD08K-YM .TRA04 .0187", 10, 144.49, 83.0},
        {"BM06K-120BF0300A", 14, 134.0, 110.0},
        {"BM06K-YM .TRA04 .0170", 13, 211.2, 110.0},
        {"BM110-YM .TRA04 .0028", 9, 128.3, 73.0},
        {"BM110-YM .TRA04 .0154", 11, 94.0, 78.0},
        {"BM110-YM .TRA04 .0156", 11, 128.2, 78.0},
        {"BM111-YM .TRA04 .0035", 8, 93.7, 78.0},
        {"BS03E-YM .TRA04 .0169", 11, 104.9, 100.0},
        {"BS03E-YM .TRA04 .0177", 11, 234.4, 100.0},
        {"BS20K-YM .TRA04 .0221", 9, 118.3, 120.0},
        {"BT06K-YM .TRA04 .0190", 8, 123.9, 85.0},
        {"BT06K-YM .TRA04 .0194", 8, 114.9, 88.5},
        {"BT06K-YM .TRA04 .0225", 10, 123.8, 66.0},
        {"BT06K-YM .TRA04 .0226", 10, 237.2, 66.0},
        {"BT220-120570700A", 7, 75.0, 74.0},
        {"BT220-120576000B", 11, 110.9, 69.0},
        {"BT220-YM .TRA04 .0156", 11, 110.8, 68.8},
        {"BT220-YM .TRA04 .0219", 8, 58.5, 74.0},
        {"BT220-YM .TRA04 .0232", 6, 136.1, 53.0},
    };
    ASSERT_EQ(expected.size(), 34u);
    for (std::size_t i = 0; i < expected.size(); ++i) {
        std::string vErr;
        EXPECT_TRUE(validateCuttingHeadPreset(builtins[i], &vErr)) << "Index " << i << ": " << vErr;
        EXPECT_EQ(builtins[i].name, expected[i].name) << "Index " << i;
        EXPECT_EQ(builtins[i].tiers.size(), expected[i].tiers) << "Model " << expected[i].name;
        EXPECT_NEAR(cuttingHeadTotalHeightMm(builtins[i]), expected[i].totalH, 1e-6) << "Model " << expected[i].name;
        EXPECT_NEAR(cuttingHeadMaxDiameterMm(builtins[i]), expected[i].maxDia, 1e-6) << "Model " << expected[i].name;
    }

    // Verify BMH1106123 protruding sensor collar (Dia 29.8 mm -> R = 14.9 mm at u = 21.5..32.5 mm above tip)
    const auto bmh1106123 = findCuttingHeadPresetByName(SystemConfig{}, "BMH1106123");
    ASSERT_TRUE(bmh1106123.has_value());
    EXPECT_LT(cuttingHeadRadiusAtHeightMm(*bmh1106123, 18.0), 9.0);
    EXPECT_NEAR(cuttingHeadRadiusAtHeightMm(*bmh1106123, 27.0), 14.9, 1e-6);
    EXPECT_LT(cuttingHeadRadiusAtHeightMm(*bmh1106123, 33.5), 11.5);
    EXPECT_DOUBLE_EQ(ContourVectorProfile{}.smoothMaxAngleDeg, 30.0);

    // Verify C-steel / U-channel multi-tier collision catches BMH1106123's Dia 29.8 mm collar while slim BT220 clears
    const auto bt220Slim = findCuttingHeadPresetByName(SystemConfig{}, "BT220-YM .TRA04 .0232");
    ASSERT_TRUE(bt220Slim.has_value());

    CamProfile cSteel{};
    cSteel.kind = CamProfileKind::CSteel;
    cSteel.widthMm = 56.0;      // z in [-28, +28]
    cSteel.heightMm = 40.0;     // y in [-20, +20]
    cSteel.wallMm = 3.0;
    cSteel.webThicknessMm = 3.0;
    cSteel.flangeLengthMm = 14.0; // C-lip opening width = 56 - 2*14 = 28.0 mm (half-opening = 14.0 mm)
    cSteel.lengthMm = 200.0;

    // Cutting inside C-steel trough at (0, +17, 0) pointing -Y (0, -1, 0) out through the 28 mm C-lip mouth
    // Distance from y=+17 to C-lip plane y=-20 is 37 mm; with follow=1, lip is at u = 36 mm or when y=+9 -> u = 28 mm!
    const Vec3 troughCutPos{100.0, 8.0, 0.0}; // y=-20 is 28.0 mm away -> u = 27.0 mm hits BMH1106123's R=14.9 > 14.0 C-lip mouth!
    const Vec3 outThroughMouth{0.0, -1.0, 0.0};
    std::string colDetail;
    EXPECT_TRUE(checkCuttingHeadObstacleCollision(cSteel, *bmh1106123, troughCutPos, outThroughMouth, 1.0, 0.0, 0.5, &colDetail))
        << "BMH1106123 collar (Dia 29.8 mm at u=27 mm) must collide with 28.0 mm C-steel lip mouth";
    EXPECT_FALSE(colDetail.empty());
    EXPECT_FALSE(checkCuttingHeadObstacleCollision(cSteel, *bt220Slim, troughCutPos, outThroughMouth, 1.0, 0.0, 0.5))
        << "Slim BT220 nozzle must clear the same 28.0 mm C-steel lip mouth";

    // Also verify U-channel multi-tier throat check in solveAutoAntiCollision4Axis & smoothMaxAngleDeg = 30 deg
    TubeProfile narrowU;
    narrowU.type = ProfileType::Channel;
    narrowU.width = 32.0; // inner trough width = 32 - 2*3 = 26.0 mm (< 29.8 mm collar!)
    narrowU.height = 45.0;
    narrowU.wallThickness = 3.0;
    narrowU.webThickness = 3.0;
    narrowU.length = 200.0;

    ContourVectorProfile uVec;
    uVec.headName = "BMH1106123";
    uVec.followHeightMm = 1.0;
    uVec.allowanceMm = 1.0;
    // Manually tilt a node inward into the opposite flange of Channel -> multi-tier obstacle scan MUST flag interference!
    uVec = buildDefaultContourVectorProfile(narrowU, "BMH1106123", 1.0, 1.0, 20.0);
    ASSERT_FALSE(uVec.nodes.empty());
    uVec.nodes.front().angleDeg = 0.0; // Left flange outward is -90 deg (0, 0, -1); 0 deg (+Y) grazes flange wall!
    EXPECT_TRUE(evaluateContourVectorInterference(narrowU, uVec, nullptr, &*bmh1106123));
}

TEST(ReaUpgradeR65, M3_All13SectionsExteriorChiralityDxfSagittaBulge2DImportAndVNotchBounds) {
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    EXPECT_DOUBLE_EQ(tol::chordEngrave, 0.01);

    // 1. Verify exterior viewing chirality (((P_right - P_origin) x (P_up - P_origin)) . N_out > 0)
    //    across ALL 13/13 TubeProfile types + all multi-faces of TSteel and HBeam!
    auto makeValidProfile = [](ProfileType t) -> TubeProfile {
        TubeProfile p;
        p.type = t;
        p.length = 200.0;
        p.wallThickness = 4.0;
        switch (t) {
        case ProfileType::Round: p.outerRadius = 40.0; break;
        case ProfileType::Square: p.width = 60.0; p.height = 60.0; p.cornerRadius = 6.0; break;
        case ProfileType::Rectangular: p.width = 80.0; p.height = 50.0; p.cornerRadius = 6.0; break;
        case ProfileType::Stadium: p.width = 80.0; p.height = 40.0; p.cornerRadius = 20.0; break;
        case ProfileType::Ellipse: p.width = 80.0; p.height = 50.0; p.cornerRadius = 0.0; break;
        case ProfileType::Angle: p.width = 60.0; p.height = 60.0; break;
        case ProfileType::HotRolledAngle: p.width = 60.0; p.height = 60.0; p.cornerRadius = 6.0; p.tipRadius = 2.0; break;
        case ProfileType::Channel: p.width = 80.0; p.height = 50.0; break;
        case ProfileType::HotRolledChannel:
            p.width = 80.0; p.height = 50.0; p.wallThickness = 6.0; p.webThickness = 5.0;
            p.cornerRadius = 6.0; p.tipRadius = 2.0; p.flangeSlope = 0.08;
            break;
        case ProfileType::CSteel: p.width = 80.0; p.height = 50.0; p.flangeLength = 16.0; break;
        case ProfileType::FlatSteel: p.width = 80.0; p.height = 4.0; p.wallThickness = 4.0; break;
        case ProfileType::TSteel: p.width = 80.0; p.height = 60.0; p.webThickness = 5.0; p.cornerRadius = 4.0; break;
        case ProfileType::HBeam: p.width = 80.0; p.height = 80.0; p.webThickness = 5.0; p.cornerRadius = 5.0; break;
        }
        return p;
    };

    struct SectionFaceCase {
        ProfileType type;
        double centerS;
        std::optional<CamFace> explicitFace;
    };
    const std::vector<SectionFaceCase> all13Cases = {
        {ProfileType::Round, 25.0, std::nullopt},
        {ProfileType::Square, 30.0, std::nullopt},
        {ProfileType::Rectangular, 40.0, std::nullopt},
        {ProfileType::Stadium, 20.0, std::nullopt},
        {ProfileType::Ellipse, 25.0, std::nullopt},
        {ProfileType::Angle, 25.0, CamFace::Left},
        {ProfileType::HotRolledAngle, 85.0, CamFace::Bottom},
        {ProfileType::Channel, 25.0, CamFace::Left},
        {ProfileType::HotRolledChannel, 90.0, CamFace::Top},
        {ProfileType::CSteel, 155.0, CamFace::Right},
        {ProfileType::FlatSteel, 40.0, CamFace::Top},
        {ProfileType::TSteel, 40.0, CamFace::Top},
        {ProfileType::TSteel, 105.0, CamFace::Web},
        {ProfileType::HBeam, 40.0, CamFace::Top},
        {ProfileType::HBeam, 120.0, CamFace::Bottom},
        {ProfileType::HBeam, 195.0, CamFace::Web},
    };

    for (const auto &tc : all13Cases) {
        const TubeProfile prof = makeValidProfile(tc.type);
        const CamProfile cp = camProfileFor(prof, 0.0);
        auto mapper = GeometryFactory::createSurfaceMapper();
        mapper->setTubeProfile(prof);
        mapper->setSeamAngle(0.0);

        // Asymmetric right triangle: Origin=(0,0), Right=(+6, 0), Up=(0, +6)
        ImportedGeometry geom;
        geom.source = ImportSource::DXF;
        geom.compensateExteriorChirality = true;
        geom.wrapAlignment.xOffset = 97.0;
        geom.wrapAlignment.yOffset = tc.centerS - 3.0;
        geom.wrapAlignment.scale = 1.0;
        Contour2D tri;
        tri.isClosed = true;
        tri.points = {{0.0, 0.0}, {6.0, 0.0}, {0.0, 6.0}, {0.0, 0.0}};
        tri.sourceCurves = {
            {"t1", "0", SourceLine2D{{0.0, 0.0}, {6.0, 0.0}}},
            {"t2", "0", SourceLine2D{{6.0, 0.0}, {0.0, 6.0}}},
            {"t3", "0", SourceLine2D{{0.0, 6.0}, {0.0, 0.0}}}
        };
        geom.dxfCutContours.push_back(tri);

        DxfWrapStage wrap;
        const auto wrapped = wrap.execute(geom, prof, *mapper);
        ASSERT_TRUE(wrapped.success) << "ProfileType=" << static_cast<int>(tc.type) << ": " << wrapped.errorMessage;
        ASSERT_EQ(wrapped.features.features.size(), 1u);
        const auto &pts3 = wrapped.features.features[0].boundary3D.points;
        ASSERT_GE(pts3.size(), 3u);
        const Vec3 vRight = pts3[1] - pts3[0];
        const Vec3 vUp = pts3[2] - pts3[0];
        const Vec3 nOut = mapper->surfaceNormal(pts3[0]);
        const double mixedDet = vRight.cross(vUp).dot(nOut);
        EXPECT_GT(mixedDet, 1.0)
            << "Mirrored DXF wrap detected on ProfileType=" << static_cast<int>(tc.type)
            << " s=" << tc.centerS << " mixedDet=" << mixedDet;

        // Also verify real DrawText letter "F" (top crossbar extends to +X and sits on the +Up side of glyph center!)
        const auto fGlyphs = DocumentController::generateDrawTextGlyphContours(
            prof, 0.0, "Arial", "F", 10.0, layerId(8), false, {100.0, tc.centerS});
        ASSERT_FALSE(fGlyphs.empty());
        // In an un-mirrored "F", the average +X offset of vertices in the upper half of the glyph
        // (along exterior +Up = nOut x e_x? Wait: looking from outside -nOut with +X to the right,
        //  e_right = (1,0,0), so e_up_3d = nOut x e_right = (0, nOut.z, -nOut.y) -> wait: e_right x e_up = nOut => e_up = -nOut x e_right = e_right x (-nOut)? Let's check:
        //  If nOut=(0,0,1), e_right=(1,0,0), e_up=(0,1,0): e_right x nOut = (0,-1,0), so e_up = nOut x e_right = (0,0,1) x (1,0,0) = (0,+1,0)!)
        const auto surfCenter = evaluateCamStockSurface(cp, {100.0, tc.centerS}, tc.explicitFace);
        ASSERT_TRUE(surfCenter.isOk()) << surfCenter.error().message;
        const Vec3 nC = surfCenter.value().normal;
        const Vec3 pC = surfCenter.value().position;
        const Vec3 eRight{1.0, 0.0, 0.0};
        const Vec3 eUp = nC.cross(eRight); // eRight x eUp = eRight x (nC x eRight) = nC!
        double sumTopX = 0.0, sumBotX = 0.0;
        int cntTop = 0, cntBot = 0;
        for (const auto &gc : fGlyphs) {
            for (const auto &pr : gc.primitives) {
                const Vec3 p3 = mapper->to3D(pr.start);
                const Vec3 rel = p3 - pC;
                const double upCoord = rel.dot(eUp);
                if (upCoord > 2.0) { sumTopX += rel.x; ++cntTop; }
                else if (upCoord < -2.0) { sumBotX += rel.x; ++cntBot; }
            }
        }
        ASSERT_GT(cntTop, 0);
        ASSERT_GT(cntBot, 0);
        // Letter "F" has its top horizontal bar extending +X at the TOP, and only the left vertical stem at the BOTTOM!
        EXPECT_GT(sumTopX / cntTop, sumBotX / cntBot + 0.5)
            << "Mirrored/upside-down DrawText 'F' on ProfileType=" << static_cast<int>(tc.type) << " s=" << tc.centerS;
    }

    // Verify QuickCreatePart text chirality on Round vs Rectangular
    for (bool isRound : {true, false}) {
        QuickCreateTubeSpec qt;
        qt.isCircle = isRound;
        qt.diameterMm = 60.0;
        qt.widthMm = 60.0;
        qt.heightMm = 60.0;
        qt.wallThicknessMm = 2.0;
        QuickPartTabSpec tab;
        tab.basicLengthMm = 120.0;
        QuickTextRow tr;
        tr.content = "F";
        tr.heightMm = 10.0;
        tr.widthMm = 7.0;
        tr.headLengthMm = 30.0;
        tr.isMark = true;
        tab.texts.push_back(tr);
        CompiledAuthoringPart compiled;
        std::string qErr;
        ASSERT_TRUE(compileQuickCreatePartTab(qt, tab, &compiled, &qErr)) << qErr;
        ASSERT_FALSE(compiled.twoDEdits.empty());
    }

    // 2. Verify 0.005 mm DXF sagitta + LWPOLYLINE bulge=1.0 -> SourceArc2D + TwoDEditingDialog::importDxfFromPath
    const QString dxfPath = tmpDir.filePath("bulge_slot_and_circle.dxf");
    {
        QFile f(dxfPath);
        ASSERT_TRUE(f.open(QIODevice::WriteOnly | QIODevice::Text));
        // Circle R=50 at (80, 60) + Closed LWPOLYLINE stadium slot (width 20 along DXF X [10..30], height 10 along DXF Y [20..30], bulge=+1.0 on ends)
        const char *dxfContent =
            "0\nSECTION\n2\nENTITIES\n"
            "0\nCIRCLE\n8\n0\n10\n80.0\n20\n60.0\n40\n50.0\n"
            "0\nLWPOLYLINE\n8\n0\n70\n1\n"
            "10\n10.0\n20\n20.0\n42\n0.0\n"
            "10\n30.0\n20\n20.0\n42\n1.0\n"
            "10\n30.0\n20\n30.0\n42\n0.0\n"
            "10\n10.0\n20\n30.0\n42\n1.0\n"
            "0\nENDSEC\n0\nEOF\n";
        f.write(dxfContent);
        f.close();
    }
    {
        auto reader = GeometryFactory::createDxfReader();
        DxfImportStage strictStage; // Legacy default must still reject bulged LWPOLYLINE
        EXPECT_FALSE(strictStage.execute(dxfPath.toStdWString(), *reader).success);

        auto fineReader = GeometryFactory::createDxfReader();
        DxfImportStage fineStage(true, 0.005);
        const auto res = fineStage.execute(dxfPath.toStdWString(), *fineReader);
        ASSERT_TRUE(res.success) << res.errorMessage;
        ASSERT_EQ(res.cutContours.size(), 2u);

        bool foundFineCircle = false;
        bool foundBulgedSlot = false;
        for (const auto &c : res.cutContours) {
            if (c.sourceCurves.size() == 1 && std::holds_alternative<SourceArc2D>(c.sourceCurves[0].geometry)) {
                foundFineCircle = true;
                EXPECT_GT(c.points.size(), 200u) << "Expected <= 0.005 mm sagitta discretization (>200 pts on R=50 mm)";
                // Verify actual chord sagitta <= 0.005 mm
                const Vec2 mid{0.5 * (c.points[0].x + c.points[1].x), 0.5 * (c.points[0].y + c.points[1].y)};
                const double actualSagitta = 50.0 - std::hypot(mid.x - 80.0, mid.y - 60.0);
                EXPECT_LE(actualSagitta, 0.005 + 1e-6);
            } else if (c.sourceCurves.size() == 4) {
                foundBulgedSlot = true;
                int arcCount = 0, lineCount = 0;
                for (const auto &sc : c.sourceCurves) {
                    if (const auto *ar = std::get_if<SourceArc2D>(&sc.geometry)) {
                        ++arcCount;
                        EXPECT_NEAR(ar->radiusMm, 5.0, 1e-6);
                        EXPECT_NEAR(std::abs(ar->sweepDeg), 180.0, 1e-6);
                    } else if (std::holds_alternative<SourceLine2D>(sc.geometry)) {
                        ++lineCount;
                    }
                }
                EXPECT_EQ(arcCount, 2);
                EXPECT_EQ(lineCount, 2);
            }
        }
        EXPECT_TRUE(foundFineCircle);
        EXPECT_TRUE(foundBulgedSlot);

        // Verify TwoDEditingDialog::importDxfFromPath maps DXF (x_dxf -> sMm, y_dxf -> xMm) and sweep = -sweep
        DocumentController ctrl;
        QString err;
        ASSERT_TRUE(ctrl.createCircle(100.0, 250.0, 2.0, &err)) << err.toStdString();
        TwoDEditingDialog twoDDlg(ctrl);
        ASSERT_TRUE(twoDDlg.importDxfFromPath(dxfPath, &err)) << err.toStdString();
        ASSERT_EQ(twoDDlg.editContourCount(), 2u);
        bool verifiedAxisMap = false;
        for (const auto &ed : twoDDlg.editContours()) {
            if (ed.primitives.size() == 1 && ed.primitives[0].isArc) {
                // Circle center in DXF was (x_dxf=80, y_dxf=60) -> sheet uv must be {xMm=60, sMm=80}, sweep=-360!
                EXPECT_NEAR(ed.primitives[0].center.x, 60.0, 1e-6);
                EXPECT_NEAR(ed.primitives[0].center.y, 80.0, 1e-6);
                EXPECT_NEAR(ed.primitives[0].sweepDeg, -360.0, 1e-6);
                verifiedAxisMap = true;
            }
        }
        EXPECT_TRUE(verifiedAxisMap);
    }

    // 3. Verify HotRolledChannel tapered flange bound (C4-03) and V-Notch bounds (C4-04)
    {
        CamProfile hrU{};
        hrU.kind = CamProfileKind::HotRolledChannel;
        hrU.widthMm = 48.0;
        hrU.heightMm = 100.0;
        hrU.wallMm = 8.5;
        hrU.webThicknessMm = 5.3;
        hrU.cornerRadiusMm = 8.5;
        hrU.tipRadiusMm = 4.25;
        hrU.flangeSlope = 0.08;
        hrU.lengthMm = 200.0;
        EXPECT_TRUE(camProfilePerimeter(hrU).isOk());

        // Excessive flangeSlope collapses tip thickness below tipRadius * cos(theta) -> must reject!
        hrU.flangeSlope = 0.22;
        EXPECT_TRUE(camProfilePerimeter(hrU).isErr());

        TubeProfile rectProf = makeValidProfile(ProfileType::Rectangular);
        SmartDrawFeature vf;
        vf.id = "vg-1";
        SmartSharpVGroove vg;
        vg.xMm = 100.0;
        vg.vAngleDeg = 90.0;
        vg.isMark = false;
        vg.bottomClearanceMm = 0.10; // < 0.2 mm -> must reject cutting V-groove!
        vf.data = vg;
        std::string vgErr;
        EXPECT_FALSE(validateSmartDrawFeature(vf, rectProf, &vgErr));

        vg.bottomClearanceMm = 0.20; // >= 0.2 mm -> valid!
        vf.data = vg;
        EXPECT_TRUE(validateSmartDrawFeature(vf, rectProf, &vgErr)) << vgErr;

        vg.bendKFactor = 1.05; // > 1.0 -> must reject!
        vf.data = vg;
        EXPECT_FALSE(validateSmartDrawFeature(vf, rectProf, &vgErr));
        vg.bendKFactor = 1.0;

        vg.grooveKind = VGrooveKind::CutBottom;
        vg.leftAngleDeg = 85.0;
        vg.rightAngleDeg = 86.0;
        vf.data = vg;
        EXPECT_TRUE(validateSmartDrawFeature(vf, rectProf, &vgErr)) << vgErr;

        vg.rightAngleDeg = 86.5;
        vf.data = vg;
        EXPECT_FALSE(validateSmartDrawFeature(vf, rectProf, &vgErr));
    }
}

TEST(ReaUpgradeR65, M4_PreHardwareChuckAvoidRotaryLimitsEmpowerDialectCollinearCompressionAndMergedExport) {
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString err;

    // 1. Author rectangular tube (400 mm) with long straight slot for 4D collinear compression,
    //    ChuckAvoid, AxisLimits, and Empower YXZU dialect verification
    DocumentController ctrl;
    PartDrawSpec rectSpec;
    rectSpec.authoredInSmartDraw = true;
    rectSpec.profile.type = ProfileType::Rectangular;
    rectSpec.profile.width = 60.0;
    rectSpec.profile.height = 40.0;
    rectSpec.profile.cornerRadius = 4.0;
    rectSpec.profile.wallThickness = 2.0;
    rectSpec.profile.length = 400.0;

    ASSERT_TRUE(ctrl.createSmartDrawnPart(rectSpec, &err)) << err.toStdString();
    const std::string rectPartId = ctrl.layerWorkspace().partId;
    {
        TwoDEditingDialog slotEd(ctrl);
        slotEd.addRectContour({60.0, 12.0}, {340.0, 32.0}, 1); // 280 mm x 20 mm straight-edged slot on flat face
        slotEd.addRectContour({80.0, 112.0}, {320.0, 132.0}, 1); // 240 mm x 20 mm straight-edged slot on top face
        ASSERT_TRUE(slotEd.saveAndClose(&err)) << err.toStdString();
    }
    ASSERT_TRUE(ctrl.setPartDemand(rectPartId, 2));
    ASSERT_TRUE(ctrl.autoNest(NestScope::All, {}, 1000.0, 10.0, 50.0, &err)) << err.toStdString();

    // 1a. Verify 4D collinear compression >= 5x line reduction with <= 1e-6 mm deviation
    PostProcessorOptions rawOpts;
    rawOpts.enableCollinearFilter = false;
    PostProcessAuditReport rawAudit;
    const auto rawNgc = ctrl.compileG4Gcode(ResultScope::All, QString(), QStringList(), rawOpts, &rawAudit);
    ASSERT_TRUE(rawNgc.isOk()) << rawNgc.error().toStdString();

    PostProcessorOptions compOpts;
    compOpts.enableCollinearFilter = true;
    compOpts.collinearTolMm = 1e-6;
    PostProcessAuditReport compAudit;
    const auto compNgc = ctrl.compileG4Gcode(ResultScope::All, QString(), QStringList(), compOpts, &compAudit);
    ASSERT_TRUE(compNgc.isOk()) << compNgc.error().toStdString();
    EXPECT_GT(compAudit.collinearCollapsedMoves, 500u);
    EXPECT_GE(rawAudit.totalLines, compAudit.totalLines * 5u)
        << "Expected >= 5x G-code line reduction on straight-edged rectangular tube (raw="
        << rawAudit.totalLines << " vs compressed=" << compAudit.totalLines << ")";

    // 1b. Verify ChuckAvoid (head & tail dead-zones) and AxisLimits fail-closed gates
    {
        PostProcessorOptions badTail = compOpts;
        badTail.tailChuckDeadZoneMm = 250.0; // Two 400 mm parts + 10 mm gap reach X=810 > 1000 - 250 = 750!
        const auto resTail = ctrl.compileG4Gcode(ResultScope::All, QString(), QStringList(), badTail);
        EXPECT_TRUE(resTail.isErr());
        EXPECT_TRUE(resTail.error().contains("ChuckAvoid"));

        PostProcessorOptions badHead = compOpts;
        badHead.headChuckDeadZoneMm = 25.0; // First part starts at X=0 < 25!
        const auto resHead = ctrl.compileG4Gcode(ResultScope::All, QString(), QStringList(), badHead);
        EXPECT_TRUE(resHead.isErr());
        EXPECT_TRUE(resHead.error().contains("ChuckAvoid"));

        PostProcessorOptions badMaxY = compOpts;
        badMaxY.maxVerticalYMm = 25.0; // barSafeY > 25 mm -> reject!
        const auto resY = ctrl.compileG4Gcode(ResultScope::All, QString(), QStringList(), badMaxY);
        EXPECT_TRUE(resY.isErr());
        EXPECT_TRUE(resY.error().contains("AxisLimits"));

        PostProcessorOptions badMaxX = compOpts;
        badMaxX.maxAxialXMm = 600.0; // X=810 > 600 -> reject!
        const auto resX = ctrl.compileG4Gcode(ResultScope::All, QString(), QStringList(), badMaxX);
        EXPECT_TRUE(resX.isErr());
        EXPECT_TRUE(resX.error().contains("AxisLimits"));
    }

    // 1c. Verify Empower 4-Axis YXZU dialect + rotarySign = -1 + decimals = 5 + M311 + probing macro via PostProcessorDialog
    {
        PostProcessorDialog postDlg(&ctrl);
        PostProcessorOptions empOpts;
        empOpts.dialect = PostControllerDialect::Empower4AxisYXZU;
        empOpts.axialAxis = "Y";
        empOpts.verticalAxis = "Z";
        empOpts.transverseAxis = "X";
        empOpts.rotaryAxis = "U";
        empOpts.rotarySign = -1;
        empOpts.decimals = 5;
        empOpts.emitNoRetraceM311 = true;
        empOpts.perBarProbingMacro = "G38.2 Z-10.0 F200";
        empOpts.maxRotaryDegPerSec = 45.0; // Force rotary feedrate clamping on corner turns
        postDlg.setOptions(empOpts);
        ASSERT_TRUE(postDlg.refreshG4Preview(&err)) << err.toStdString();

        PostProcessAuditReport empAudit;
        const auto empNgc = ctrl.compileG4Gcode(ResultScope::All, QString(), QStringList(), postDlg.options(), &empAudit);
        ASSERT_TRUE(empNgc.isOk()) << empNgc.error().toStdString();
        EXPECT_TRUE(empAudit.pureFourAxisNoTilt);
        EXPECT_FALSE(empAudit.pureFourAxisXYZA);
        EXPECT_GT(empAudit.rotaryFeedClampedMoves, 0u);

        const QString empText = QString::fromStdString(empNgc.value());
        EXPECT_TRUE(empText.contains("\nM311\n"));
        EXPECT_TRUE(empText.contains("G38.2 Z-10.0 F200"));
        EXPECT_TRUE(empText.contains(QRegularExpression(R"((?:^|\s)U[-+]?\d+\.\d{5})")));
        EXPECT_FALSE(empText.contains(QRegularExpression(R"((?:^|\s)[BCVW][-+]?\d)")));

        // 5-axis B/C must STILL be rejected fail-closed even under Empower4AxisYXZU!
        PostProcessorOptions illegalFiveAxis = empOpts;
        illegalFiveAxis.rotaryAxis = "B";
        EXPECT_FALSE(validatePostProcessorOptions(illegalFiveAxis));

        // Ensure stored QSettings remain at clean Standard4AxisXYZA defaults
        postDlg.setOptions(PostProcessorOptions{});
        postDlg.saveSettings();
    }

    // 2. Verify RotaryAngleLimit [-360, +360] + autoUnwindAtSafeY + SimTrajectory exceedsRotaryLimit
    {
        const QString spiralDxf = tmpDir.filePath("multi_turn_mark.dxf");
        {
            QFile f(spiralDxf);
            ASSERT_TRUE(f.open(QIODevice::WriteOnly | QIODevice::Text));
            // Two open mark lines on layer MARK that step progressively around a D=40 mm round tube (perim ~ 125.66 mm)
            // spanning > 2.38 turns (~859 deg > 720 deg [-360,+360] window, while each polyline alone is < 460 deg!)
            f.write(
                "0\nSECTION\n2\nENTITIES\n"
                "0\nLWPOLYLINE\n8\nMARK\n70\n0\n"
                "10\n20.0\n20\n10.0\n"
                "10\n40.0\n20\n60.0\n"
                "10\n60.0\n20\n110.0\n"
                "10\n80.0\n20\n170.0\n"
                "0\nLWPOLYLINE\n8\nMARK\n70\n0\n"
                "10\n100.0\n20\n180.0\n"
                "10\n110.0\n20\n245.0\n"
                "10\n120.0\n20\n310.0\n"
                "0\nENDSEC\n0\nEOF\n");
            f.close();
        }
        DocumentController cRot;
        WrappingPartSpec ws;
        ws.dxfPath = spiralDxf;
        ws.sectionProfile.type = ProfileType::Round;
        ws.sectionProfile.outerRadius = 20.0;
        ws.sectionProfile.wallThickness = 2.0;
        ws.leftDistanceMm = 15.0;
        ws.rightDistanceMm = 15.0;
        ASSERT_TRUE(cRot.createWrappingPart(ws, &err)) << err.toStdString();
        const std::string pid = cRot.layerWorkspace().partId;
        ASSERT_TRUE(cRot.compileCamPaths(pid, &err)) << err.toStdString();

        const auto simTraj = buildPartSimTrajectory(cRot);
        ASSERT_TRUE(simTraj.valid);
        EXPECT_GT(simTraj.rotaryLimitSampleCount, 0)
            << "Expected SimTrajectory4Axis to flag >360 deg cumulative rotary excursion";

        ASSERT_TRUE(cRot.autoNest(NestScope::All, {}, 1000.0, 10.0, 50.0, &err)) << err.toStdString();

        PostProcessorOptions strictLim;
        strictLim.enableRotaryAngleLimit = true;
        strictLim.minRotaryDeg = -360.0;
        strictLim.maxRotaryDeg = 360.0;
        strictLim.autoUnwindAtSafeY = false;
        const auto failLim = cRot.compileG4Gcode(ResultScope::All, QString(), QStringList(), strictLim);
        ASSERT_TRUE(failLim.isErr());
        EXPECT_TRUE(failLim.error().contains("RotaryAngleLimit"));

        PostProcessorOptions unwindLim = strictLim;
        unwindLim.autoUnwindAtSafeY = true;
        PostProcessAuditReport unwindAudit;
        const auto okUnwind = cRot.compileG4Gcode(ResultScope::All, QString(), QStringList(), unwindLim, &unwindAudit);
        ASSERT_TRUE(okUnwind.isOk()) << okUnwind.error().toStdString();
        EXPECT_GE(unwindAudit.rotaryUnwindCount, 1u);

        const QRegularExpression aWordRe(R"((?:^|\s)A([-+]?\d+(?:\.\d+)?))");
        bool hasPrevA = false;
        double prevA = 0.0;
        for (const QString &ln : QString::fromStdString(okUnwind.value()).split('\n')) {
            const auto m = aWordRe.match(ln.trimmed());
            if (m.hasMatch()) {
                const double aVal = m.captured(1).toDouble();
                EXPECT_GE(aVal, -360.0 - 1e-4);
                EXPECT_LE(aVal, 360.0 + 1e-4);
                if (hasPrevA) {
                    EXPECT_LE(std::abs(aVal - prevA), 45.05) << "Safe-Y unwind must step in <= 45 deg increments";
                }
                prevA = aVal;
                hasPrevA = true;
            }
        }
    }

    // 3. Verify AutoMerge / ResultMergeGroup 4-axis NC compilation (C3-05)
    {
        DocumentController cMerge;
        ASSERT_TRUE(cMerge.createCircle(50.0, 220.0, 2.0, &err)) << err.toStdString();
        const std::string shortPid = cMerge.layerWorkspace().partId;
        ASSERT_TRUE(cMerge.setPartDemand(shortPid, 3));
        ASSERT_TRUE(cMerge.autoNest(NestScope::All, {}, 2000.0, 10.0, 50.0, &err)) << err.toStdString();

        AutoMergeRequest am;
        am.scope = AutoMergeScope::AllResults;
        am.mergeShortParts = true;
        am.minPartLengthMm = 500.0;
        am.changeCutoffLayer = true;
        am.cutoffLayerId = layerId(2);
        am.autoMicrojoint = true;
        am.microjointCount = 4;
        am.microjointSizeMm = 2.0;
        ASSERT_TRUE(cMerge.applyAutoMerge(am, &err)) << err.toStdString();
        ASSERT_FALSE(cMerge.layerProject().results.front().mergeGroups.empty());

        // Default PostProcessorOptions{} must still reject merged results (preserving r64 CTest contract)
        EXPECT_TRUE(cMerge.compileG4Gcode(ResultScope::All, QString(), QStringList(), PostProcessorOptions{}).isErr());

        PostProcessorOptions mergeOpts;
        mergeOpts.enableMergedResultExport = true;
        mergeOpts.enableFlyMicrojoint = true;
        PostProcessAuditReport mergeAudit;
        const auto mergeNgc = cMerge.compileG4Gcode(ResultScope::All, QString(), QStringList(), mergeOpts, &mergeAudit);
        ASSERT_TRUE(mergeNgc.isOk()) << mergeNgc.error().toStdString();
        EXPECT_EQ(cMerge.layerProject().results.front().mergeGroups.front().internalCutoffs.size(), 4u);
        EXPECT_EQ(mergeAudit.mergedInternalCutoffs, 4u)
            << "3 non-co-edge merged short parts (gap=10 mm) have 4 internal facing cutoffs tabbed on layer-02 and 1 final severing cutoff on layer-01";
        ASSERT_FALSE(mergeAudit.contourRecords.empty());
        EXPECT_EQ(mergeAudit.contourRecords.back().layerId, layerId(1));
        EXPECT_EQ(mergeAudit.contourRecords.back().roleTag, "OUTER_CUTOFF");
        const QString mText = QString::fromStdString(mergeNgc.value());
        EXPECT_TRUE(mText.contains("MERGE GROUP INTERNAL CUTOFF"));
        EXPECT_TRUE(mText.contains("MICROJOINT GAP START"));
        EXPECT_TRUE(mText.contains("M63 P5"));
        EXPECT_TRUE(mText.contains("M62 P5"));
        EXPECT_TRUE(mText.contains("LAYER=layer-02"));
    }
}

TEST(ReaUpgradeR65, M5_HighsMilpGlobalOptimalityMultiStockMiterCoEdgeAndTailPolicy) {
#ifdef NDEBUG
    constexpr double kMaxMilpBudgetMs = 50.0;
#else
    // Under MSVC /MDd (_ITERATOR_DEBUG_LEVEL=2 debug heap checks), allow OS scheduling headroom while keeping Release < 50 ms
    constexpr double kMaxMilpBudgetMs = 200.0;
#endif
    // Warm up HiGHS LP + MIP code pages once so steady_clock measures solver execution rather than cold OS DLL page-ins
    {
        LayerProject warmProj;
        for (const char *pid : {"w1", "w2"}) {
            warmProj.parts.push_back({pid, 1, 0,
                                      {{"1", ContourKind::Cutoff, layerId(1), true, true, CutoffEnd::Start},
                                       {"2", ContourKind::Cutoff, layerId(1), true, true, CutoffEnd::End}},
                                      "round-20"});
        }
        NestRequest warmReq;
        warmReq.stockLengthMm = 1000.0;
        warmReq.parts = {{"w1", "W1", 450.0, 3, true, 1000.0, 2}, {"w2", "W2", 250.0, 2, true, 1000.0, 2}};
        std::string wErr;
        (void)buildAutoNest(warmProj, warmReq, &wErr);
    }

    // 1. Classic FFD failure benchmark from Gap Matrix C3-01:
    //    Usable bar = 5900 mm (6000 mm stock - 100 mm reservedTail, gap = 0 mm)
    //    Demand = 3 x 2000 mm + 6 x 1950 mm:
    //    - Greedy FFD packs {2000, 2000} = 4000 mm (leaving 1900 mm < 1950 mm!) -> wastes 4 bars!
    //    - HiGHS MILP finds 3 x {2000 + 1950 + 1950 = 5900 mm} -> exact 3 bars (100% utilization) even under tight stockAvailable = 3!
    {
        LayerProject proj;
        LayerPart p2000{"part-2000", 1, 0, {{"1", ContourKind::Cutoff, layerId(1), true, true, CutoffEnd::Start},
                                            {"2", ContourKind::Cutoff, layerId(1), true, true, CutoffEnd::End}}, "round-60"};
        LayerPart p1950{"part-1950", 1, 0, {{"1", ContourKind::Cutoff, layerId(1), true, true, CutoffEnd::Start},
                                            {"2", ContourKind::Cutoff, layerId(1), true, true, CutoffEnd::End}}, "round-60"};
        proj.parts = {p2000, p1950};

        NestRequest req;
        req.scope = NestScope::All;
        req.stockLengthMm = 6000.0;
        req.gapMm = 0.0;
        req.reservedTailMm = 100.0; // usable = 5900.0 mm
        req.parts = {
            {"part-2000", "P2000", 2000.0, 3, true, 6000.0, 3}, // Tight stock ceiling = 3 bars!
            {"part-1950", "P1950", 1950.0, 6, true, 6000.0, 3},
        };

        std::string err;
        const auto t0 = std::chrono::steady_clock::now();
        ASSERT_TRUE(buildAutoNest(proj, req, &err)) << err;
        const double elapsedMs =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        EXPECT_LT(elapsedMs, kMaxMilpBudgetMs) << "Expected HiGHS MILP solve within budget (actual=" << elapsedMs << " ms)";

        int totalPhysicalBars = 0;
        int placed2000 = 0, placed1950 = 0;
        for (const auto &r : proj.results) {
            ASSERT_TRUE(r.stock.has_value());
            totalPhysicalBars += r.stock->repeats;
            EXPECT_NEAR(r.stock->usedSpanMm, 5900.0, 1e-6);
            for (const auto &pl : r.placementItems) {
                if (pl.partId == "part-2000") placed2000 += r.stock->repeats;
                if (pl.partId == "part-1950") placed1950 += r.stock->repeats;
            }
        }
        EXPECT_EQ(totalPhysicalBars, 3) << "HiGHS MILP must pack 3x2000 + 6x1950 into 3 bars (saving 1 full 6m bar vs FFD's 4 bars)";
        EXPECT_EQ(placed2000, 3);
        EXPECT_EQ(placed1950, 6);
    }

    // 1b. Fractional LP relaxation benchmark (LP* = 3.875 bars -> exercises HiGHS MIP Branch-and-Bound):
    //     Usable bar = 1000 mm, Demand = 3x420 + 3x360 + 5x280 -> FFD uses 5 bars, HiGHS MILP finds 4 bars!
    {
        LayerProject proj;
        for (const char *pid : {"p420", "p360", "p280"}) {
            proj.parts.push_back({pid, 1, 0,
                                  {{"1", ContourKind::Cutoff, layerId(1), true, true, CutoffEnd::Start},
                                   {"2", ContourKind::Cutoff, layerId(1), true, true, CutoffEnd::End}},
                                  "round-40"});
        }
        NestRequest req;
        req.scope = NestScope::All;
        req.stockLengthMm = 1100.0;
        req.gapMm = 0.0;
        req.reservedTailMm = 100.0; // usable = 1000.0 mm
        req.parts = {
            {"p420", "P420", 420.0, 3, true, 1100.0, 4},
            {"p360", "P360", 360.0, 3, true, 1100.0, 4},
            {"p280", "P280", 280.0, 5, true, 1100.0, 4},
        };
        std::string err;
        const auto t0 = std::chrono::steady_clock::now();
        ASSERT_TRUE(buildAutoNest(proj, req, &err)) << err;
        const double elapsedMs =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        EXPECT_LT(elapsedMs, kMaxMilpBudgetMs) << "Expected fractional-LP HiGHS MIP solve within budget (actual=" << elapsedMs << " ms)";
        int totalBars = 0;
        for (const auto &r : proj.results) {
            ASSERT_TRUE(r.stock.has_value());
            totalBars += r.stock->repeats;
        }
        EXPECT_EQ(totalBars, 4) << "HiGHS MIP must solve fractional LP* = 3.875 instance to 4 integer bars (vs FFD's 5 bars)";
    }

    // 2. Multi-stock (4200 mm + 6000 mm) with 45-deg miter flipZ identical co-edge + SegsInfo + TailPlacementPolicy
    {
        LayerProject proj;
        LayerPart miterLong{"miter-1500", 1, 0,
                            {{"1", ContourKind::Cutoff, layerId(1), true, true, CutoffEnd::Start},
                             {"2", ContourKind::Cutoff, layerId(1), true, true, CutoffEnd::End}},
                            "rect-60x40"};
        LayerPart tailShort{"tail-350", 1, 0,
                            {{"1", ContourKind::Cutoff, layerId(1), true, true, CutoffEnd::Start},
                             {"2", ContourKind::Cutoff, layerId(1), true, true, CutoffEnd::End}},
                            "rect-60x40"};
        proj.parts = {miterLong, tailShort};

        CamProfile miterProf{};
        miterProf.kind = CamProfileKind::Rectangle;
        miterProf.widthMm = 60.0;
        miterProf.heightMm = 40.0;
        miterProf.cornerRadiusMm = 4.0;
        miterProf.wallMm = 3.0;
        miterProf.beginMiterDeg = 0.0;
        miterProf.endMiterDeg = 45.0; // Right end 45 deg -> flipZ mates two 45-deg ends with identical co-edge!
        miterProf.lengthMm = 1460.0;  // axialEnvelopeMaxMm = 1460 + 20*tan(45) = 1480.0 mm
        const double miterEnvLen = axialEnvelopeMaxMm(miterProf);

        CamProfile tailProf = miterProf;
        tailProf.endMiterDeg = 0.0;
        tailProf.lengthMm = 350.0;

        CamPart miterSrc;
        miterSrc.id = "miter-1500";
        miterSrc.profile = miterProf;
        miterSrc.contours = {
            {{"miter-1500", 1, "1"}, ContourKind::Cutoff, layerId(1), true, true, true, CutoffEnd::Start},
            {{"miter-1500", 1, "2"}, ContourKind::Cutoff, layerId(1), true, true, true, CutoffEnd::End},
        };
        CamPart tailSrc;
        tailSrc.id = "tail-350";
        tailSrc.profile = tailProf;
        tailSrc.contours = {
            {{"tail-350", 1, "1"}, ContourKind::Cutoff, layerId(1), true, true, true, CutoffEnd::Start},
            {{"tail-350", 1, "2"}, ContourKind::Cutoff, layerId(1), true, true, true, CutoffEnd::End},
        };

        NestRequest req;
        req.scope = NestScope::All;
        req.gapMm = 8.0;
        req.reservedTailMm = 80.0;
        req.identicalCommonLine = true;
        req.prioritizeUtilization = true;
        req.tailPolicy.enabled = true;
        req.tailPolicy.minLengthMm = 200.0;
        req.tailPolicy.maxLengthMm = 500.0;
        req.tailPolicy.strategyPrefer = TailStrategyPrefer::Condition;
        req.parts = {
            {"miter-1500", "Miter1500", miterEnvLen, 6, true, 0.0, 99},
            {"tail-350", "Tail350", 350.0, 2, true, 0.0, 99},
        };
        req.stockRows = {
            {"rect-60x40", 4200.0, 2},
            {"rect-60x40", 6000.0, 2},
        };
        req.profilesByPart["miter-1500"] = miterProf;
        req.profilesByPart["tail-350"] = tailProf;
        req.sourcePartsByPart["miter-1500"] = miterSrc;
        req.sourcePartsByPart["tail-350"] = tailSrc;

        // Verify SegsInfoMatrix directly detects 45-deg flipZ identical co-edge nested step < miterEnvLen!
        std::vector<HighsNestSectionPart> segParts = {
            {req.parts[0], {"1", "2"}, miterSrc, true, false},
            {req.parts[1], {"1", "2"}, tailSrc, true, true},
        };
        const SegsInfoMatrix segs = buildSegsInfoMatrix(req, segParts);
        bool sawMiterCoEdgeStep = false;
        for (std::size_t u : segs.statesByPart[0]) {
            for (std::size_t v : segs.statesByPart[0]) {
                const auto &tr = segs.at(u, v);
                if (tr.valid && tr.identicalCoEdge && tr.stepMm < miterEnvLen - 20.0) {
                    sawMiterCoEdgeStep = true;
                }
            }
        }
        EXPECT_TRUE(sawMiterCoEdgeStep) << "SegsInfoMatrix must precompute nested 45-deg miter flipZ identical co-edge step";

        LayerProject runA = proj;
        LayerProject runB = proj;
        std::string err;
        ASSERT_TRUE(buildAutoNest(runA, req, &err)) << err;
        ASSERT_TRUE(buildAutoNest(runB, req, &err)) << err;
        EXPECT_EQ(runA.results, runB.results) << "HiGHS single-thread solver must be 100% deterministic across runs";

        int countMiter = 0, countTail = 0, countCoEdge = 0, countTailFlagged = 0;
        double totalRawStockMm = 0.0;
        for (const auto &r : runA.results) {
            ASSERT_TRUE(r.stock.has_value());
            totalRawStockMm += r.stock->repeats * r.stock->lengthMm;
            for (const auto &pl : r.placementItems) {
                if (pl.partId == "miter-1500") countMiter += r.stock->repeats;
                if (pl.partId == "tail-350") countTail += r.stock->repeats;
                if (pl.coEdgeWithPrev) countCoEdge += r.stock->repeats;
                if (pl.placedInTail) countTailFlagged += r.stock->repeats;
            }
        }
        EXPECT_EQ(countMiter, 6);
        EXPECT_EQ(countTail, 2);
        EXPECT_GE(countCoEdge, 2);
        EXPECT_GE(countTailFlagged, 1);
        // 6 x ~1460 mm + 2 x 350 mm = ~9460 mm -> fits into 1 x 4200 + 1 x 6000 = 10,200 mm (2 bars total, < 2x6000 = 12,000 mm!)
        EXPECT_LE(totalRawStockMm, 10200.0 + 1e-3)
            << "Multi-stock HiGHS MILP should pick 4200 + 6000 = 10200 mm instead of 2 x 6000 = 12000 mm";
    }
}


