#include <core/cam_job_assembly.h>
#include <core/cam_job_consumer.h>
#include <core/railing_authoring.h>
#include <core/report_excel_writer.h>
#include <core/result_scene.h>
#include <core/system_config.h>
#include <geometry/api/GeometryFactory.h>
#include <io/JobFile.h>
#include <io/LtcpAuthoring.h>
#include <io/ProjectFile.h>
#include <io/QtAtomicFileStore.h>
#include <machine/KinematicsStage.h>
#include <pipeline/PartCorrectionProducer.h>
#include <postprocessor/custom/CustomPostProcessor.h>
#include <ui/DocumentController.h>
#include <ui/JobExportFlow.h>
#include <ui/MainWindow.h>
#include <ui/PartsListWidget.h>
#include <ui/ReportDocumentRenderer.h>
#include <ui/RibbonToolbar.h>
#include <ui/SimulationTrajectory.h>
#include <ui/dialogs/AddRailingPartDialog.h>
#include <ui/dialogs/CreateNestedHolesDialog.h>
#include <ui/dialogs/DrawPartDialog.h>
#include <ui/dialogs/LayerDialogs.h>
#include <ui/dialogs/PostProcessorDialog.h>
#include <ui/dialogs/ProfileSteelDialog.h>
#include <ui/dialogs/QuickCreatePartDialog.h>
#include <ui/dialogs/QuotationConfigDialog.h>
#include <ui/dialogs/ReportsDialog.h>
#include <ui/dialogs/StairRailingDialog.h>
#include <ui/dialogs/StandardPartDialog.h>
#include <ui/dialogs/TwoDEditingDialog.h>
#include <ui/dialogs/WrappingPartDialog.h>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QFontMetrics>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPrinter>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QToolButton>
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace ltc;

namespace {

void writeValidHeadStl(const QString &path) {
    QFile f(path);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    const QByteArray stl =
        "solid rc64_head\n"
        "  facet normal 0 0 1\n"
        "    outer loop\n"
        "      vertex -14 0 14\n"
        "      vertex 14 0 14\n"
        "      vertex 0 135 14\n"
        "    endloop\n"
        "  endfacet\n"
        "  facet normal 0 0 -1\n"
        "    outer loop\n"
        "      vertex -14 0 -14\n"
        "      vertex 0 135 -14\n"
        "      vertex 14 0 -14\n"
        "    endloop\n"
        "  endfacet\n"
        "endsolid rc64_head\n";
    ASSERT_EQ(f.write(stl), stl.size());
}

void writeSimpleWrapDxf(const QString &path) {
    QFile f(path);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    // Closed 50.8 mm x 25.4 mm (2 in x 1 in) rectangle in DXF
    const QByteArray dxf =
        "0\nSECTION\n2\nENTITIES\n"
        "0\nLINE\n8\nCUT\n10\n0\n20\n0\n11\n50.8\n21\n0\n"
        "0\nLINE\n8\nCUT\n10\n50.8\n20\n0\n11\n50.8\n21\n25.4\n"
        "0\nLINE\n8\nCUT\n10\n50.8\n20\n25.4\n11\n0\n21\n25.4\n"
        "0\nLINE\n8\nCUT\n10\n0\n20\n25.4\n11\n0\n21\n0\n"
        "0\nENDSEC\n0\nEOF\n";
    ASSERT_EQ(f.write(dxf), dxf.size());
}

PartDrawSpec makeSectionSpec(ProfileType type, double lengthMm, double wallMm = 3.0) {
    PartDrawSpec spec;
    spec.profile.type = type;
    spec.profile.length = lengthMm;
    spec.profile.wallThickness = wallMm;
    switch (type) {
    case ProfileType::Round:
        spec.profile.outerRadius = 50.8; // D = 101.6 mm (4 in, R = 2 in)
        break;
    case ProfileType::Square:
        spec.profile.width = 60.0;
        spec.profile.height = 60.0;
        spec.profile.cornerRadius = 6.0;
        break;
    case ProfileType::Rectangular:
        spec.profile.width = 80.0;
        spec.profile.height = 40.0;
        spec.profile.cornerRadius = 4.0;
        break;
    case ProfileType::Stadium:
        spec.profile.width = 90.0;
        spec.profile.height = 40.0;
        spec.profile.cornerRadius = 20.0;
        break;
    case ProfileType::Ellipse:
        spec.profile.width = 90.0;
        spec.profile.height = 50.0;
        spec.profile.cornerRadius = 0.0;
        break;
    case ProfileType::Angle:
        spec.profile.width = 50.0;
        spec.profile.height = 50.0;
        spec.profile.cornerRadius = 4.0;
        break;
    case ProfileType::HotRolledAngle:
        spec.profile.width = 63.0;
        spec.profile.height = 40.0;
        spec.profile.wallThickness = 5.0;
        spec.profile.cornerRadius = 6.0;
        spec.profile.tipRadius = 2.0;
        break;
    case ProfileType::Channel:
        spec.profile.width = 50.0;
        spec.profile.height = 100.0;
        spec.profile.wallThickness = 4.0;
        spec.profile.webThickness = 4.0;
        spec.profile.cornerRadius = 6.0;
        break;
    case ProfileType::HotRolledChannel:
        spec.profile.width = 48.0;
        spec.profile.height = 100.0;
        spec.profile.wallThickness = 8.5;
        spec.profile.webThickness = 5.3;
        spec.profile.cornerRadius = 8.5;
        spec.profile.tipRadius = 4.25;
        spec.profile.flangeSlope = 0.08;
        break;
    case ProfileType::HBeam:
        spec.profile.width = 100.0;
        spec.profile.height = 100.0;
        spec.profile.wallThickness = 8.0;
        spec.profile.webThickness = 6.0;
        spec.profile.cornerRadius = 8.0;
        break;
    case ProfileType::CSteel:
        spec.profile.width = 50.0;
        spec.profile.height = 100.0;
        spec.profile.wallThickness = 2.5;
        spec.profile.webThickness = 2.5;
        spec.profile.flangeLength = 15.0;
        spec.profile.cornerRadius = 4.0;
        break;
    case ProfileType::TSteel:
        spec.profile.width = 80.0;
        spec.profile.height = 80.0;
        spec.profile.wallThickness = 7.0;
        spec.profile.webThickness = 7.0;
        spec.profile.cornerRadius = 6.0;
        break;
    case ProfileType::FlatSteel:
        spec.profile.width = 80.0;
        spec.profile.height = 8.0;
        spec.profile.wallThickness = 8.0;
        break;
    default:
        break;
    }
    return spec;
}

CamTwoDPrimitive makeTwoDLine(Vec2 a, Vec2 b) {
    CamTwoDPrimitive p;
    p.isArc = false;
    p.start = a;
    p.end = b;
    return p;
}

} // namespace

TEST(RcBurnInR64, CrossFeatureAll13SectionsImperialRadiusThicknessHeadCoEdgeAndG4) {
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    const QString stlPath = tmpDir.filePath("rc64_head.stl");
    const QString wrapDxfPath = tmpDir.filePath("wrap_rect.dxf");
    writeValidHeadStl(stlPath);
    writeSimpleWrapDxf(wrapDxfPath);

    DocumentController c;

    // 1. Configure CF-01: Imperial + Radius + Custom multi-tier cutting head + 3D STL + Custom Accuracy
    SystemConfig cfg = c.systemConfig();
    cfg.systemUnit = SystemUnitMode::Imperial;
    cfg.circleExpression = CircleExpressionMode::Radius;
    cfg.partThicknessDifferentiation = false;
    cfg.accuracy.nonLineSegmentPoints = 144;
    cfg.accuracy.curvePointAngleDeg = 1.5;
    cfg.accuracy.identicalCoEdgeAccuracyMm = 0.12;
    cfg.accuracy.islandCoEdgeAccuracyMm = 0.12;
    cfg.accuracy.minCoEdgeAccuracyMm = 1.0;

    CuttingHeadPreset customHead;
    customHead.id = "custom-rc64-head";
    customHead.name = "RC64CustomHead";
    customHead.builtIn = false;
    customHead.tiers = {
        {68.0, 68.0, 45.0},
        {36.0, 48.0, 25.0},
        {16.0, 36.0, 15.0},
        {3.2, 16.0, 10.0}
    };
    customHead.associated3DFile = stlPath.toStdString();
    cfg.customHeadPresets.push_back(customHead);
    cfg.activeCuttingHeadName = "RC64CustomHead";

    QString err;
    ASSERT_TRUE(c.setSystemConfig(cfg, &err)) << err.toStdString();

    // 2. Verify ProfileSteelDialog & WrappingPartDialog honor Imperial + Radius cleanly at 1366x768
    {
        QWidget host;
        host.resize(1366, 768);
        ProfileSteelDialog profDlg(c, &host);
        EXPECT_LE(profDlg.width(), 1366);
        EXPECT_LE(profDlg.height(), 728);
        auto *profWidth = profDlg.findChild<QLineEdit *>("steelWidth");
        ASSERT_NE(profWidth, nullptr);
        // Default Angle width 50 mm in inches (~1.9685 in)
        EXPECT_NEAR(profWidth->text().toDouble() * kMmPerInch, 50.0, 0.05);

        WrappingPartDialog wrapDlg(c, &host);
        EXPECT_LE(wrapDlg.width(), 1366);
        EXPECT_LE(wrapDlg.height(), 728);
        wrapDlg.chooseProfile(ProfileType::Round);
        auto *wrapDia = wrapDlg.findChild<QLineEdit *>("wrapDiameter");
        ASSERT_NE(wrapDia, nullptr);
        // Circle radius default 30 mm -> ~1.1811 in
        EXPECT_NEAR(wrapDia->text().toDouble() * kMmPerInch, 30.0, 0.05);
        wrapDlg.setDxfFilePath(wrapDxfPath);
        auto *dxfSizeLbl = wrapDlg.findChild<QLabel *>("wrapDxfSizeLabel");
        ASSERT_NE(dxfSizeLbl, nullptr);
        EXPECT_TRUE(dxfSizeLbl->text().contains("in")) << dxfSizeLbl->text().toStdString();
        EXPECT_TRUE(dxfSizeLbl->text().contains("2")) << dxfSizeLbl->text().toStdString();
    }

    // 3. Author all 13 canonical profile kinds + thin/thick Circle pair for thickness differentiation
    const std::vector<ProfileType> allTypes = {
        ProfileType::Round,
        ProfileType::Square,
        ProfileType::Rectangular,
        ProfileType::Stadium,
        ProfileType::Ellipse,
        ProfileType::Angle,
        ProfileType::HotRolledAngle,
        ProfileType::Channel,
        ProfileType::HotRolledChannel,
        ProfileType::HBeam,
        ProfileType::CSteel,
        ProfileType::TSteel,
        ProfileType::FlatSteel
    };

    std::map<ProfileType, std::string> partByType;
    for (ProfileType pt : allTypes) {
        PartDrawSpec spec = makeSectionSpec(pt, 260.0);
        if (pt != ProfileType::FlatSteel) {
            HoleSpec h;
            h.kind = HoleSpec::Round;
            h.x = (pt == ProfileType::Rectangular) ? 90.0 : 130.0;
            h.a = (pt == ProfileType::Angle || pt == ProfileType::HotRolledAngle) ? 180.0 : 0.0;
            h.diameter = (pt == ProfileType::CSteel) ? 10.0 : 14.0;
            h.through = true;
            spec.holes.push_back(h);
            if (pt == ProfileType::Rectangular) {
                HoleSpec h2 = h;
                h2.x = 170.0;
                spec.holes.push_back(h2);
            }
        }
        ASSERT_TRUE(c.createStandardPart(spec, &err)) << err.toStdString();
        const std::string pid = c.doc().library.back().id;
        partByType[pt] = pid;
        ASSERT_TRUE(c.setPartDemand(pid, 2));
    }

    // Add a second Round part with same outerRadius (50.8 mm) but thicker wall (5.0 mm vs 3.0 mm)
    PartDrawSpec thickRound = makeSectionSpec(ProfileType::Round, 200.0, 5.0);
    ASSERT_TRUE(c.createStandardPart(thickRound, &err)) << err.toStdString();
    const std::string thickRoundId = c.doc().library.back().id;

    // Add a second HBeam part for multi-part HBeam bar placement
    PartDrawSpec hbeamIslandSpec = makeSectionSpec(ProfileType::HBeam, 220.0);
    hbeamIslandSpec.profile.wallThickness = 8.0;
    hbeamIslandSpec.profile.webThickness = 6.0;
    ASSERT_TRUE(c.createStandardPart(hbeamIslandSpec, &err)) << err.toStdString();

    // Apply Arc Flycut + Lead on Rectangular, and PC-12 AutoAntiCollision on HBeam!
    ASSERT_TRUE(c.activatePart(partByType[ProfileType::Rectangular]));
    c.clearSelection();
    for (const auto &f : c.doc().features.features) {
        if (!f.isEndCut()) c.toggleFeature(f.id);
    }
    EXPECT_NO_THROW((void)c.applyArcFlycut(0.15, 120.0, true, false, 50.0, false));
    c.selectAllFeatures();
    {
        auto leadDraft = c.beginCraft(CraftOperation::Lead);
        leadDraft.request.all = true;
        leadDraft.request.cutoff = false; // Apply leads on interior holes so x=0 bar start cutoff never crosses x<0
        leadDraft.request.hole = true;
        LeadIntent li;
        li.in.type = LeadType::Straight;
        li.in.length = 2.0;
        li.in.angle = 45.0;
        li.out.type = LeadType::Straight;
        li.out.length = 1.5;
        li.out.angle = 45.0;
        leadDraft.request.settings = li;
        EXPECT_NO_THROW((void)c.commitCraft(leadDraft));
    }

    ASSERT_TRUE(c.activatePart(partByType[ProfileType::HBeam]));
    ContourVectorProfile antiColParams;
    antiColParams.headName = "RC64CustomHead";
    ASSERT_TRUE(c.applyAutoAntiCollisionScope(antiColParams, false, &err)) << err.toStdString();

    // 4. Nest ALL parts with Identical + Island co-edge enabled!
    NestRequest nestReq;
    nestReq.scope = NestScope::All;
    nestReq.stockLengthMm = 6000.0;
    nestReq.gapMm = 6.0;
    nestReq.reservedTailMm = 30.0;
    nestReq.identicalCommonLine = true;
    nestReq.islandCommonLine = true;
    nestReq.islandSamePartsOnly = false;
    nestReq.islandToolpath = IslandToolpathMode::ChainingCut;
    ASSERT_TRUE(c.autoNest(nestReq, &err)) << err.toStdString();
    ASSERT_GE(c.layerProject().results.size(), 13u);

    std::string roundResultId;
    std::string hbeamResultId;
    std::string tsteelResultId;
    std::string stadiumResultId;
    for (const auto &res : c.layerProject().results) {
        const bool hasThin = std::find(res.partIds.begin(), res.partIds.end(), partByType[ProfileType::Round]) != res.partIds.end();
        const bool hasThick = std::find(res.partIds.begin(), res.partIds.end(), thickRoundId) != res.partIds.end();
        if (hasThin && hasThick) roundResultId = res.id;
        if (std::find(res.partIds.begin(), res.partIds.end(), partByType[ProfileType::HBeam]) != res.partIds.end()) {
            hbeamResultId = res.id;
        }
        if (std::find(res.partIds.begin(), res.partIds.end(), partByType[ProfileType::TSteel]) != res.partIds.end()) {
            tsteelResultId = res.id;
        }
        if (std::find(res.partIds.begin(), res.partIds.end(), partByType[ProfileType::Stadium]) != res.partIds.end()) {
            stadiumResultId = res.id;
        }
    }
    ASSERT_FALSE(roundResultId.empty()) << "Expected thin+thick D101.6 parts on same bar when differentiation is OFF";
    ASSERT_FALSE(hbeamResultId.empty());
    ASSERT_FALSE(tsteelResultId.empty());
    ASSERT_FALSE(stadiumResultId.empty());

    // Verify HBeam & TSteel co-edge actually engaged on disjoint open-profile end cutoffs!
    auto findResult = [&](const std::string &rid) -> const LayerResult * {
        for (const auto &r : c.layerProject().results) {
            if (r.id == rid) return &r;
        }
        return nullptr;
    };
    const LayerResult *hbRes = findResult(hbeamResultId);
    const LayerResult *tsRes = findResult(tsteelResultId);
    ASSERT_NE(hbRes, nullptr);
    ASSERT_NE(tsRes, nullptr);
    ASSERT_GE(hbRes->placementItems.size(), 2u);
    ASSERT_GE(tsRes->placementItems.size(), 2u);
    EXPECT_TRUE(hbRes->placementItems[1].coEdgeWithPrev || hbRes->placementItems[1].islandCoEdgeWithPrev);
    EXPECT_TRUE(tsRes->placementItems[1].coEdgeWithPrev || tsRes->placementItems[1].islandCoEdgeWithPrev);

    // 5. Verify Part thickness differentiation OFF -> ON -> OFF reversibility!
    SystemConfig cfgDiffOn = c.systemConfig();
    cfgDiffOn.partThicknessDifferentiation = true;
    ASSERT_TRUE(c.setSystemConfig(cfgDiffOn, &err)) << err.toStdString();
    EXPECT_TRUE(findResult(roundResultId)->stale.contains("SectionRuleChanged"));

    cfgDiffOn.partThicknessDifferentiation = false;
    ASSERT_TRUE(c.setSystemConfig(cfgDiffOn, &err)) << err.toStdString();
    EXPECT_FALSE(findResult(roundResultId)->stale.contains("SectionRuleChanged"))
        << "Toggling Part thickness differentiation back OFF must cleanly clear SectionRuleChanged";

    // 6. Verify 4-axis SimTrajectory4Axis + custom cutting head on HBeam bar matches G4 normal law and clears multi-tier head!
    c.setLayerResultContext(hbeamResultId);
    const SimTrajectory4Axis traj = buildResultSimTrajectory(c, hbeamResultId);
    ASSERT_TRUE(traj.valid);
    EXPECT_EQ(traj.headModel, "RC64CustomHead");
    EXPECT_EQ(traj.collisionSampleCount, 0u) << traj.firstCollisionSummary;
    EXPECT_GT(traj.samples.size(), 20u);
    for (const auto &smp : traj.samples) {
        EXPECT_TRUE(std::isfinite(smp.worldHeadTip.x) && std::isfinite(smp.worldHeadTip.y) && std::isfinite(smp.worldHeadTip.z));
        EXPECT_TRUE(std::isfinite(smp.chuckRotationDeg));
        EXPECT_LT(std::abs(smp.localNormal.x), 1e-9);
    }

    // 7. Apply Auto Merge ONLY on Stadium bar, verify All-scope fails closed while Selected unmerged bars export G4 + 4-Axis G-code cleanly!
    c.setLayerResultContext(stadiumResultId);
    AutoMergeRequest mergeReq;
    mergeReq.scope = AutoMergeScope::CurrentResult;
    mergeReq.mergeShortParts = true;
    mergeReq.minPartLengthMm = 800.0;
    ASSERT_TRUE(c.applyAutoMerge(mergeReq, &err)) << err.toStdString();
    EXPECT_FALSE(findResult(stadiumResultId)->mergeGroups.empty());

    const auto failMergedAll = c.compileG4Gcode(ResultScope::All, QString(), QStringList());
    EXPECT_TRUE(failMergedAll.isErr());
    EXPECT_TRUE(failMergedAll.error().contains("Grouped Result export is unsupported"))
        << failMergedAll.error().toStdString();

    QStringList unmergedIds;
    for (const auto &res : c.layerProject().results) {
        if (res.mergeGroups.empty() && res.stale.empty()) {
            unmergedIds << QString::fromStdString(res.id);
        }
    }
    ASSERT_GE(unmergedIds.size(), 12);

    PostProcessAuditReport audit;
    const auto gcodeRes = c.compileG4Gcode(ResultScope::Selected, QString::fromStdString(hbeamResultId),
                                           unmergedIds, PostProcessorOptions{}, &audit);
    ASSERT_TRUE(gcodeRes.isOk()) << gcodeRes.error().toStdString();
    EXPECT_TRUE(audit.allCoordinatesFinite);
    EXPECT_TRUE(audit.pureFourAxisXYZA);
    EXPECT_LT(audit.maxAbsLocalNormalX, 1e-9);
    EXPECT_GT(audit.suppressedIdenticalCutoffs, 0u);
    EXPECT_GE(audit.emittedContours, 30u);
}

TEST(RcBurnInR64, PreHardwareG4LtcpAndFourAxisPostProcessorGate) {
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());

    DocumentController c;
    QString err;

    // 1. Configure Layer 1 (Outer/Cutoff), Layer 2 (Inner Hole), and Layer 8 (Mark/Engrave)
    {
        auto layersDraft = c.beginLayerEdit();
        layersDraft.layers[0].feed = "2400";
        layersDraft.layers[0].power = "2400";
        layersDraft.layers[0].pierce = "220";
        layersDraft.layers[1].feed = "1800";
        layersDraft.layers[1].power = "1500";
        layersDraft.layers[1].pierce = "130";
        layersDraft.layers[7].intent = LayerIntent::Engrave;
        layersDraft.layers[7].feed = "5200";
        layersDraft.layers[7].power = "360";
        layersDraft.layers[7].pierce = "";
        EXPECT_NO_THROW((void)c.commitLayers(layersDraft));
    }

    // 2. Author SmartDraw Round D100 part with:
    //    - Nested holes at X=120, rxDeg=180 deg (right across ±180° rotary seam!): outer D28 hole + inner D10 hole!
    //    - Mark feature on L8
    PartDrawSpec smartSpec;
    smartSpec.profile.type = ProfileType::Round;
    smartSpec.profile.outerRadius = 50.0;
    smartSpec.profile.wallThickness = 3.0;
    smartSpec.profile.length = 260.0;
    smartSpec.authoredInSmartDraw = true;

    {
        SmartBranchHole nestedPayload;
        nestedPayload.shape = BranchShapeKind::NestedHole;
        nestedPayload.throughAll = false;
        nestedPayload.extrusionLengthMm = 60.0;
        nestedPayload.xMm = 120.0;
        nestedPayload.rxDeg = 180.0; // Crosses ±180° rotary seam!
        nestedPayload.isMark = false;

        SmartNestedHoleItem outerItem;
        outerItem.kind = NestedHoleShapeKind::Circular;
        outerItem.diameterMm = 28.0;
        outerItem.isMark = false;

        SmartNestedHoleItem innerItem;
        innerItem.kind = NestedHoleShapeKind::Circular;
        innerItem.diameterMm = 10.0;
        innerItem.isMark = false;

        nestedPayload.nestedHoles = {outerItem, innerItem};
        recomputeNestedHoleContainment(nestedPayload.nestedHoles);

        SmartDrawFeature nestedFeat;
        nestedFeat.id = "sd-nested-seam";
        nestedFeat.name = "NestedSeamHole";
        nestedFeat.data = nestedPayload;
        smartSpec.smartFeatures.push_back(nestedFeat);

        SmartBranchHole markPayload;
        markPayload.shape = BranchShapeKind::Circle;
        markPayload.diameterMm = 8.0;
        markPayload.throughAll = false;
        markPayload.extrusionLengthMm = 60.0;
        markPayload.xMm = 60.0;
        markPayload.rxDeg = 0.0;
        markPayload.isMark = true;
        SmartDrawFeature markFeat;
        markFeat.id = "sd-mark-1";
        markFeat.name = "MarkCircle";
        markFeat.data = markPayload;
        smartSpec.smartFeatures.push_back(markFeat);
    }

    ASSERT_TRUE(c.createSmartDrawnPart(smartSpec, &err)) << err.toStdString();

    // Assign inner hole contour to Layer 2 so we verify Layer 1 vs Layer 2 vs Layer 8 parameters!
    {
        const auto &src = c.doc().library.back();
        int innerFeatureId = -1;
        for (const auto &f : src.features.features) {
            if (f.parentId >= 0) {
                innerFeatureId = f.id;
                break;
            }
        }
        ASSERT_GE(innerFeatureId, 0) << "SmartDraw nested hole must populate CutFeature::parentId >= 0";
        c.selectFeature(innerFeatureId);
        auto assign = c.beginLayerAssign();
        assign.target = layerId(2);
        EXPECT_NO_THROW((void)c.commitAssign(assign));
        c.clearSelection();
    }

    // Also add 2D-edited nested holes on a Channel open profile to verify open-profile + 2D editing nested hole order!
    PartDrawSpec chanSpec = makeSectionSpec(ProfileType::Channel, 240.0, 4.0);
    ASSERT_TRUE(c.createStandardPart(chanSpec, &err)) << err.toStdString();
    const std::string chanPartId = c.doc().library.back().id;
    {
        // Channel web center is around s = 100 mm
        CamTwoDContour outer2d;
        outer2d.closed = true;
        outer2d.isMark = false;
        outer2d.layerId = layerId(1);
        outer2d.primitives = {
            makeTwoDLine({90.0, 80.0}, {130.0, 80.0}),
            makeTwoDLine({130.0, 80.0}, {130.0, 120.0}),
            makeTwoDLine({130.0, 120.0}, {90.0, 120.0}),
            makeTwoDLine({90.0, 120.0}, {90.0, 80.0})
        };
        CamTwoDContour inner2d;
        inner2d.closed = true;
        inner2d.isMark = false;
        inner2d.layerId = layerId(2);
        inner2d.primitives = {
            makeTwoDLine({102.0, 92.0}, {118.0, 92.0}),
            makeTwoDLine({118.0, 92.0}, {118.0, 108.0}),
            makeTwoDLine({118.0, 108.0}, {102.0, 108.0}),
            makeTwoDLine({102.0, 108.0}, {102.0, 92.0})
        };
        CamTwoDContour mark2d;
        mark2d.closed = false;
        mark2d.isMark = true;
        mark2d.layerId = layerId(8);
        mark2d.primitives = {
            makeTwoDLine({45.0, 90.0}, {70.0, 110.0})
        };
        ASSERT_TRUE(c.applyTwoDEdits(chanPartId, {outer2d, inner2d, mark2d}, {}, &err)) << err.toStdString();
    }

    // 3. Nest both parts and run Sort along Y axis so Mark -> Inner Hole -> Hole -> Outer Cutoff is applied
    NestRequest nreq;
    nreq.scope = NestScope::All;
    nreq.stockLengthMm = 3000.0;
    nreq.gapMm = 8.0;
    nreq.reservedTailMm = 20.0;
    ASSERT_TRUE(c.autoNest(nreq, &err)) << err.toStdString();
    ASSERT_EQ(c.layerProject().results.size(), 2u);
    for (const auto &res : c.layerProject().results) {
        ASSERT_TRUE(c.sortResultAlongY(res.id, &err)) << err.toStdString();
    }

    // 4. Export G4 .ltcp job to disk via QtAtomicFileStore, read back from disk, and verify evaluateCamJob
    const auto prepared = c.prepareJobExport(ResultScope::All, QString(), QStringList(), &err);
    ASSERT_NE(prepared, nullptr) << err.toStdString();
    io::QtAtomicFileStore store;
    const QString g4Path = tmpDir.filePath("rc64_mixed_job.ltcp");
    const auto receipt = c.writeJobExport(prepared, g4Path, store, &err);
    ASSERT_TRUE(receipt.has_value()) << err.toStdString();
    EXPECT_GT(receipt->bytes, 512u);

    const io::CamJobDocument diskJobDoc =
        io::readCamJobFile(store, std::filesystem::path(g4Path.toStdWString()));
    const auto evalPts = evaluateCamJob(diskJobDoc.job, 500000);
    ASSERT_TRUE(evalPts.isOk()) << evalPts.error().message;
    ASSERT_GT(evalPts.value().size(), 100u);
    for (const auto &pt : evalPts.value()) {
        EXPECT_TRUE(std::isfinite(pt.position.x) && std::isfinite(pt.position.y) && std::isfinite(pt.position.z));
        EXPECT_TRUE(std::isfinite(pt.normal.x) && std::isfinite(pt.normal.y) && std::isfinite(pt.normal.z));
        EXPECT_LT(std::abs(pt.normal.x), 1e-9);
    }

    // 5. Compile G4 -> 4-Axis G-code via PostProcessorDialog & verify every pre-hardware invariant!
    QWidget host;
    host.resize(1366, 768);
    PostProcessorDialog postDlg(&c, &host);
    EXPECT_LE(postDlg.width(), 1366);
    EXPECT_LE(postDlg.height(), 728);
    auto *preview = postDlg.findChild<QPlainTextEdit *>("postGcodePreview");
    ASSERT_NE(preview, nullptr);
    EXPECT_FALSE(preview->toPlainText().isEmpty());

    const QString ngcPath = tmpDir.filePath("rc64_mixed_4axis.ngc");
    ASSERT_TRUE(postDlg.exportG4GcodeToPath(ngcPath, &err)) << err.toStdString();

    PostProcessAuditReport audit;
    const auto gcodeRes = CustomPostProcessor::generateFromCamJob(
        diskJobDoc.job, postDlg.options(), &audit);
    ASSERT_TRUE(gcodeRes.isOk()) << gcodeRes.error();
    EXPECT_TRUE(audit.allCoordinatesFinite);
    EXPECT_TRUE(audit.pureFourAxisXYZA);
    EXPECT_LT(audit.maxAbsLocalNormalX, 1e-9);
    // Seam-crossing circular holes at rx=180° + sharp channel corners must NEVER jump ~360°!
    EXPECT_LE(audit.maxAdjacentRotaryStepDeg, 15.05);

    // Verify per-placement ordering: MARK (0) -> INNER_HOLE (1) -> HOLE (2) -> OUTER_CUTOFF (3)
    auto roleTier = [](const std::string &roleTag) -> int {
        if (roleTag == "MARK") return 0;
        if (roleTag == "INNER_HOLE") return 1;
        if (roleTag == "HOLE") return 2;
        if (roleTag == "OUTER_CUTOFF") return 3;
        return 99;
    };
    std::map<std::pair<std::string, std::string>, int> maxTierSeenByPlacement;
    bool sawMark = false, sawInnerHole = false, sawHole = false, sawOuterCutoff = false;
    bool sawLayer1 = false, sawLayer2 = false, sawLayer8 = false;
    for (const auto &rec : audit.contourRecords) {
        const int t = roleTier(rec.roleTag);
        ASSERT_LT(t, 99) << "Unexpected roleTag: " << rec.roleTag;
        auto &prevMax = maxTierSeenByPlacement[{rec.resultId, rec.placementId}];
        EXPECT_GE(t, prevMax) << "Technology ordering violated on placement " << rec.placementId
                              << " contour " << rec.localId << " (" << rec.roleTag << ")";
        prevMax = std::max(prevMax, t);

        if (rec.roleTag == "MARK") sawMark = true;
        if (rec.roleTag == "INNER_HOLE") sawInnerHole = true;
        if (rec.roleTag == "HOLE") sawHole = true;
        if (rec.roleTag == "OUTER_CUTOFF") sawOuterCutoff = true;

        if (rec.layerId == layerId(1)) {
            sawLayer1 = true;
            EXPECT_DOUBLE_EQ(rec.feedMmMin, 2400.0);
            EXPECT_DOUBLE_EQ(rec.powerW, 2400.0);
            EXPECT_DOUBLE_EQ(rec.pierceMs, 220.0);
        } else if (rec.layerId == layerId(2)) {
            sawLayer2 = true;
            EXPECT_DOUBLE_EQ(rec.feedMmMin, 1800.0);
            EXPECT_DOUBLE_EQ(rec.powerW, 1500.0);
            EXPECT_DOUBLE_EQ(rec.pierceMs, 130.0);
        } else if (rec.layerId == layerId(8)) {
            sawLayer8 = true;
            EXPECT_EQ(rec.intent, LayerIntent::Engrave);
            EXPECT_DOUBLE_EQ(rec.feedMmMin, 5200.0);
            EXPECT_DOUBLE_EQ(rec.powerW, 360.0);
            EXPECT_DOUBLE_EQ(rec.pierceMs, 0.0);
        }
    }
    EXPECT_TRUE(sawMark);
    EXPECT_TRUE(sawInnerHole);
    EXPECT_TRUE(sawHole);
    EXPECT_TRUE(sawOuterCutoff);
    EXPECT_TRUE(sawLayer1);
    EXPECT_TRUE(sawLayer2);
    EXPECT_TRUE(sawLayer8);

    // Parse the actual written .ngc file line-by-line to prove pure XYZA, finite numbers, and <=180° rotary continuity everywhere
    QFile ngcFile(ngcPath);
    ASSERT_TRUE(ngcFile.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString ngcText = QString::fromUtf8(ngcFile.readAll());
    EXPECT_FALSE(ngcText.contains("nan", Qt::CaseInsensitive));
    EXPECT_FALSE(ngcText.contains("inf", Qt::CaseInsensitive));

    const QRegularExpression forbiddenFiveAxisRe(R"((?:^|\s)[BCUVW][-+]?\d)");
    const QRegularExpression rotaryWordRe(R"((?:^|\s)A([-+]?\d+(?:\.\d+)?))");
    bool hasPrevFileA = false;
    double prevFileA = 0.0;
    int aWordCount = 0;
    for (const QString &rawLine : ngcText.split('\n')) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(';') || line.startsWith('(') || line.startsWith('%') || line.startsWith('O')) {
            continue;
        }
        EXPECT_FALSE(forbiddenFiveAxisRe.match(line).hasMatch())
            << "5-axis tilt word found in 4-axis G-code line: " << line.toStdString();
        const auto m = rotaryWordRe.match(line);
        if (m.hasMatch()) {
            bool ok = false;
            const double aVal = m.captured(1).toDouble(&ok);
            ASSERT_TRUE(ok && std::isfinite(aVal));
            if (hasPrevFileA) {
                EXPECT_LE(std::abs(aVal - prevFileA), 180.0 + 1e-6)
                    << "Rotary seam jump detected in file between A=" << prevFileA << " and A=" << aVal;
            }
            prevFileA = aVal;
            hasPrevFileA = true;
            ++aWordCount;
        }
    }
    EXPECT_GT(aWordCount, 80);

    // Also verify DocumentController::exportGcode(path) directly writes G4 4-axis G-code when Nest results exist!
    const QString directExportPath = tmpDir.filePath("direct_export.nc");
    bool exportSuccess = false;
    QString exportMsg;
    QObject::connect(&c, &DocumentController::exportComplete, [&](bool ok, const QString &msg) {
        exportSuccess = ok;
        exportMsg = msg;
    });
    c.exportGcode(directExportPath);
    EXPECT_TRUE(exportSuccess) << exportMsg.toStdString();
    EXPECT_GT(QFileInfo(directExportPath).size(), 1000);

    // 6. Verify fail-closed rejection of 5-axis B/C tilt options and tampered normalLocal.x != 0!
    PostProcessorOptions badFiveAxis = PostProcessorOptions{};
    badFiveAxis.rotaryAxis = "B";
    std::string optErr;
    EXPECT_FALSE(validatePostProcessorOptions(badFiveAxis, &optErr));
    EXPECT_TRUE(CustomPostProcessor::generateFromCamJob(diskJobDoc.job, badFiveAxis).isErr());

    PostProcessorOptions dupAxis = PostProcessorOptions{};
    dupAxis.transverseAxis = "X";
    EXPECT_FALSE(validatePostProcessorOptions(dupAxis, &optErr));

    CamJob tamperedJob = diskJobDoc.job;
    ASSERT_FALSE(tamperedJob.paths.empty());
    ASSERT_FALSE(tamperedJob.paths.front().paths.empty());
    ASSERT_FALSE(tamperedJob.paths.front().paths.front().segments.empty());
    std::visit(
        [](auto &curve) {
            curve.start.normalLocal = Vec3{0.05, 0.9987, 0.0};
        },
        tamperedJob.paths.front().paths.front().segments.front().curve);
    const auto tamperedRes = CustomPostProcessor::generateFromCamJob(tamperedJob, PostProcessorOptions{});
    EXPECT_TRUE(tamperedRes.isErr()) << "Must reject non-zero normalLocal.x fail-closed per ADR-001";

    // 7. Verify KinematicsStage::unwrapAngles across ±180° / 0..360° seam and across consecutive paths
    {
        KinematicsStage kin;
        TubeProfile roundTube;
        roundTube.type = ProfileType::Round;
        roundTube.outerRadius = 40.0;
        roundTube.length = 500.0;
        roundTube.wallThickness = 2.0;
        MachineConfig mcfg;
        mcfg.type = MachineType::XA;
        auto mapper = GeometryFactory::createSurfaceMapper();
        mapper->setTubeProfile(roundTube);

        ToolpathSet tpSet;
        Toolpath p1;
        p1.featureId = 1;
        for (double deg : {170.0, 176.0, -178.0, -172.0}) {
            CLPoint pt;
            pt.x = 50.0;
            pt.a = deg;
            pt.feedrate = 2000.0;
            pt.power = 1500.0;
            pt.pointType = CLPoint::Cut;
            p1.points.push_back(pt);
        }
        Toolpath p2;
        p2.featureId = 2;
        for (double deg : {-166.0, -160.0}) {
            CLPoint pt;
            pt.x = 80.0;
            pt.a = deg;
            pt.feedrate = 2000.0;
            pt.power = 1500.0;
            pt.pointType = CLPoint::Cut;
            p2.points.push_back(pt);
        }
        tpSet.paths = {p1, p2};
        const auto mOut = kin.execute(tpSet, roundTube, mcfg, *mapper);
        ASSERT_TRUE(mOut.success) << mOut.errorMessage;
        ASSERT_EQ(mOut.machinePaths.paths.size(), 2u);
        ASSERT_EQ(mOut.machinePaths.paths[0].points.size(), 4u);
        for (std::size_t i = 1; i < mOut.machinePaths.paths[0].points.size(); ++i) {
            EXPECT_NEAR(mOut.machinePaths.paths[0].points[i].A - mOut.machinePaths.paths[0].points[i - 1].A, 6.0, 1e-6);
        }
        // Continuous unwrap carried across path 1 -> path 2 (188 deg -> 194 deg -> 200 deg)
        EXPECT_NEAR(mOut.machinePaths.paths[1].points[0].A - mOut.machinePaths.paths[0].points.back().A, 6.0, 1e-6);
    }
}

TEST(RcBurnInR64, LargeBatchWorkshopOrderStressAndThreeCycleG3LosslessGate) {
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());

    DocumentController c;
    QString err;

    // 12 sections x 9 distinct part specs = 108 unique parts (total requested pieces > 400, multi-bar repeats > 1)
    const std::vector<ProfileType> stressSections = {
        ProfileType::Round,
        ProfileType::Square,
        ProfileType::Rectangular,
        ProfileType::Stadium,
        ProfileType::Ellipse,
        ProfileType::Angle,
        ProfileType::HotRolledAngle,
        ProfileType::Channel,
        ProfileType::HotRolledChannel,
        ProfileType::HBeam,
        ProfileType::CSteel,
        ProfileType::TSteel
    };

    std::vector<CompiledAuthoringPart> bulkOrder;
    bulkOrder.reserve(108);
    int serial = 1;
    for (ProfileType pt : stressSections) {
        for (int k = 0; k < 9; ++k) {
            CompiledAuthoringPart cp;
            const double lenMm = (k == 0) ? 1150.0 : (180.0 + k * 25.0);
            cp.drawSpec = makeSectionSpec(pt, lenMm);
            if (k < 4) {
                HoleSpec h;
                h.kind = (k % 2 == 0) ? HoleSpec::Round : HoleSpec::Rect;
                h.x = 90.0 + k * 10.0;
                h.a = (pt == ProfileType::Angle || pt == ProfileType::HotRolledAngle) ? 180.0 : 0.0;
                h.diameter = 12.0;
                h.width = 14.0;
                h.height = 10.0;
                h.through = true;
                cp.drawSpec.holes.push_back(h);
            }
            cp.name = "RC64_Part_" + std::to_string(serial++);
            cp.demand = (k == 0) ? 24 : 3; // 24 x 1150 mm on 6000 mm stock => 5 per bar x repeats >= 4!
            bulkOrder.push_back(std::move(cp));
        }
    }
    ASSERT_EQ(bulkOrder.size(), 108u);

    QElapsedTimer timer;
    timer.start();
    ASSERT_TRUE(c.createCompiledAuthoringParts(bulkOrder, false, &err)) << err.toStdString();
    const qint64 intakeMs = timer.elapsed();
    ASSERT_EQ(c.doc().library.size(), 108u);
    // Under MSVC Debug (/Od /RTC1), 108 real OCCT 3D solids + 108 G4 CAM path compilations run ~0.5s/part
    EXPECT_LT(intakeMs, 90000) << "108-part workshop intake took too long: " << intakeMs << " ms";

    // Exercise UI widgets (PartsListWidget & QuotationConfigDialog) on 108 parts
    {
        PartsListWidget partsList;
        partsList.resize(260, 700);
        timer.restart();
        partsList.setDocument(c.doc());
        partsList.setLayerContext(c.layerProject(), c.layerWorkspace(), true);
        const qint64 partsListMs = timer.elapsed();
        EXPECT_EQ(partsList.checkedPartIds().size(), 108);
        // Debug Qt6Widgetsd + MSVC /RTC1 constructs ~750 child QWidgets for 108 rows
        EXPECT_LT(partsListMs, 10000) << "PartsListWidget 108-row refresh took too long: " << partsListMs << " ms";
    }

    // Multi-currency quotation setup across all 108 parts (CNY -> USD -> EUR -> custom VND)
    ReportQuotationConfig quote = c.reportQuotation();
    quote.customCurrencies = {"VND"};
    quote.priceUnit = "USD";
    for (std::size_t i = 0; i < c.doc().library.size(); ++i) {
        quote.partUnitPrices[c.doc().library[i].id] = 12.5 + static_cast<double>(i % 15) * 1.75;
    }
    ASSERT_TRUE(c.setReportQuotation(quote, &err)) << err.toStdString();

    {
        QWidget host;
        host.resize(1366, 768);
        timer.restart();
        QuotationConfigDialog quoteDlg(c, &host);
        const qint64 quoteOpenMs = timer.elapsed();
        EXPECT_EQ(quoteDlg.partRowCount(), 108);
        EXPECT_LT(quoteOpenMs, 10000) << "QuotationConfigDialog 108-row open took too long: " << quoteOpenMs << " ms";
    }

    // Add a custom report user template with all columns enabled
    ReportUserTemplate customTpl = builtinDetailedReportTemplate();
    customTpl.id = "tpl-rc64-workshop";
    customTpl.name = "RC64 Workshop Master Sheet";
    customTpl.colPrice = true;
    customTpl.colContourCount = true;
    customTpl.colCuttingLength = true;
    customTpl.colThumbnail = true;
    ASSERT_TRUE(c.setReportUserTemplates({customTpl}, &err)) << err.toStdString();

    // Multi-bar AutoNest across all 108 parts (12 sections)
    NestRequest nreq;
    nreq.scope = NestScope::All;
    nreq.stockLengthMm = 6000.0;
    nreq.gapMm = 6.0;
    nreq.reservedTailMm = 30.0;
    nreq.identicalCommonLine = true;
    timer.restart();
    ASSERT_TRUE(c.autoNest(nreq, &err)) << err.toStdString();
    const qint64 nestMs = timer.elapsed();
    ASSERT_GE(c.layerProject().results.size(), 12u);
    EXPECT_LT(nestMs, 20000) << "108-part multi-section AutoNest took too long: " << nestMs << " ms";

    bool hasMultiRepeatBar = false;
    for (const auto &res : c.layerProject().results) {
        if (res.stock && res.stock->repeats > 1) {
            hasMultiRepeatBar = true;
            break;
        }
    }
    EXPECT_TRUE(hasMultiRepeatBar) << "Large-batch workshop order must exercise repeats > 1 bar accounting";

    // Switch currency EUR and export both .xlsx OpenXML and multi-page .pdf!
    quote.priceUnit = "EUR";
    ASSERT_TRUE(c.setReportQuotation(quote, &err)) << err.toStdString();

    const ReportSnapshot snap = c.liveReportSnapshot();
    ASSERT_EQ(snap.status, ReportStatus::Ready);
    EXPECT_EQ(snap.priceUnit, "EUR");
    EXPECT_EQ(snap.parts.size(), 108u);
    EXPECT_GT(snap.grandTotalPrice, 1000.0);

    const QString xlsxPath = tmpDir.filePath("rc64_workshop_108parts.xlsx");
    std::string xlsxErr;
    ASSERT_TRUE(writeReportExcelFile(std::filesystem::path(xlsxPath.toStdWString()),
                                     snap, customTpl, SystemUnitMode::Metric, &xlsxErr))
        << xlsxErr;
    QFile xlsxFile(xlsxPath);
    ASSERT_TRUE(xlsxFile.open(QIODevice::ReadOnly));
    const QByteArray xlsxBytes = xlsxFile.readAll();
    ASSERT_GT(xlsxBytes.size(), 2048);
    EXPECT_EQ(xlsxBytes.left(4), QByteArray("PK\x03\x04", 4));
    std::map<std::string, std::string> zipEntries;
    ASSERT_TRUE(extractZipEntries(xlsxBytes.toStdString(), &zipEntries, &xlsxErr)) << xlsxErr;
    EXPECT_TRUE(zipEntries.contains("xl/workbook.xml"));
    EXPECT_TRUE(zipEntries.contains("xl/worksheets/sheet1.xml"));

    const QString pdfPath = tmpDir.filePath("rc64_workshop_108parts.pdf");
    ReportRenderStats pdfStats;
    ASSERT_TRUE(exportReportToPdfFile(pdfPath, snap, customTpl, &err, &pdfStats, SystemUnitMode::Metric))
        << err.toStdString();
    EXPECT_GE(pdfStats.pageCount, 2) << "108-part workshop report must paginate across multiple pages";
    EXPECT_FALSE(pdfStats.clippedAnyCell);
    QFile pdfFile(pdfPath);
    ASSERT_TRUE(pdfFile.open(QIODevice::ReadOnly));
    const QByteArray pdfHeader = pdfFile.read(8);
    EXPECT_TRUE(pdfHeader.startsWith("%PDF-"));
    EXPECT_GT(pdfFile.size(), 8000);

    // Verify undo history cap (<= 64) under repeated mutations
    for (int m = 0; m < 70; ++m) {
        ASSERT_TRUE(c.setPartDemand(c.doc().library[static_cast<std::size_t>(m % 10)].id, 8 + (m % 2)));
    }
    EXPECT_LE(c.undoDepth(), 64u);

    // Re-nest fresh before 3-cycle G3 lossless round-trip gate
    ASSERT_TRUE(c.autoNest(nreq, &err)) << err.toStdString();
    const CamProject baselineProject = c.captureProject().project;

    io::QtAtomicFileStore store;
    DocumentController *activeCtrl = &c;
    DocumentController cycleControllers[3];
    for (int cycle = 0; cycle < 3; ++cycle) {
        const QString g3Path = tmpDir.filePath(QStringLiteral("rc64_cycle_%1.ltcp").arg(cycle + 1));
        ASSERT_TRUE(activeCtrl->saveProject(g3Path, store, &err))
            << "Cycle " << (cycle + 1) << " save failed: " << err.toStdString();
        ASSERT_GT(QFileInfo(g3Path).size(), 4096);

        ASSERT_TRUE(cycleControllers[cycle].openProject(g3Path, store, &err))
            << "Cycle " << (cycle + 1) << " open failed: " << err.toStdString();
        const CamProject afterCycle = cycleControllers[cycle].captureProject().project;
        EXPECT_EQ(afterCycle, baselineProject)
            << "G3 .ltcp round-trip drift detected at cycle " << (cycle + 1);
        activeCtrl = &cycleControllers[cycle];
    }
}

TEST(RcBurnInR64, AdversarialReviewerHardening_GasMarkOff_FlycutNoPrevPierce_IslandMicrojoint_OpenProfilePC13_PostDialogScope_AccuracyG3_AndQuickCreateImperial) {
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());

    QString err;
    io::QtAtomicFileStore store;

    // -------------------------------------------------------------------------
    // 1. Mid-session AlgorithmAccuracyConfig change AFTER miter + PC-07 CurveSegment
    //    must round-trip 100% losslessly across .ltcp G3 Save/Open!
    // -------------------------------------------------------------------------
    {
        DocumentController cAcc;
        PartDrawSpec miterRound = makeSectionSpec(ProfileType::Round, 240.0, 3.0);
        miterRound.beginMiterDeg = 28.0;
        ASSERT_TRUE(cAcc.createStandardPart(miterRound, &err)) << err.toStdString();

        // Apply PC-06 CurveSegment on the angled start cutoff under default accuracy (100, 2.0°)
        PartCorrectionStep segStep;
        segStep.kind = PartCorrectionOpKind::CurveSegment;
        segStep.targetLocalId = "1";
        segStep.splitRatio = 0.5;
        bool noOp = false;
        ASSERT_TRUE(cAcc.applyPartCorrectionToCurrentPart(segStep, &err, &noOp)) << err.toStdString();

        // Now change SystemConfig.accuracy to finer curve discretization (260, 0.6°)
        SystemConfig finerCfg = cAcc.systemConfig();
        finerCfg.accuracy.nonLineSegmentPoints = 260;
        finerCfg.accuracy.curvePointAngleDeg = 0.6;
        ASSERT_TRUE(cAcc.setSystemConfig(finerCfg, &err)) << err.toStdString();

        // Author a second mitered Round part under the new finer accuracy
        PartDrawSpec miterRound2 = makeSectionSpec(ProfileType::Round, 210.0, 3.0);
        miterRound2.endMiterDeg = 22.0;
        ASSERT_TRUE(cAcc.createStandardPart(miterRound2, &err)) << err.toStdString();

        const QString g3AccPath = tmpDir.filePath("rc64_accuracy_mixed.ltcp");
        const CamProject beforeG3 = cAcc.captureProject().project;
        ASSERT_TRUE(cAcc.saveProject(g3AccPath, store, &err)) << err.toStdString();

        DocumentController restoredAcc;
        ASSERT_TRUE(restoredAcc.openProject(g3AccPath, store, &err))
            << "G3 open after mid-session AlgorithmAccuracyConfig change failed: " << err.toStdString();
        EXPECT_EQ(restoredAcc.captureProject().project, beforeG3);
    }

    // -------------------------------------------------------------------------
    // 2. Island Co-Edge (TripleCut & ChainingCut) + MicrojointGap + LeadIn/Out +
    //    TSteel PC-13 ManualContourVector across Sim + G4 + 4-Axis NC!
    // -------------------------------------------------------------------------
    {
        DocumentController cIsl;
        // Part A: TSteel L260 straight right end (placed first by FFD);
        // Part B: TSteel L200 with beginMiterDeg = -18.0 (xL = 0 across full 80 mm Top flange -> shared co-edge,
        // while xL > 0 down Web stem -> residual island!).
        PartDrawSpec tA = makeSectionSpec(ProfileType::TSteel, 260.0, 7.0);
        PartDrawSpec tB = makeSectionSpec(ProfileType::TSteel, 200.0, 7.0);
        tB.beginMiterDeg = -18.0;
        ASSERT_TRUE(cIsl.createStandardPart(tA, &err)) << err.toStdString();
        const std::string idA = cIsl.doc().library.back().id;
        ASSERT_TRUE(cIsl.createStandardPart(tB, &err)) << err.toStdString();
        const std::string idB = cIsl.doc().library.back().id;

        // Apply PC-13 ManualContourVector on TSteel Part B tilting Top flange to 22 deg & Web to 68 deg
        ASSERT_TRUE(cIsl.activatePart(idB));
        {
            ContourVectorProfile manualVec = buildDefaultContourVectorProfile(
                cIsl.doc().library.back().profile, "BC.BM03E.1002", 1.0, 1.5, 5.0);
            ASSERT_GE(manualVec.nodes.size(), 4u);
            // TSteel Top is first two nodes, Web is last two nodes
            manualVec.nodes[0].angleDeg = 22.0;
            manualVec.nodes[1].angleDeg = 22.0;
            manualVec.nodes[2].angleDeg = 68.0;
            manualVec.nodes[3].angleDeg = 68.0;

            PartCorrectionStep vecStep;
            vecStep.kind = PartCorrectionOpKind::ManualContourVector;
            vecStep.vectorProfile = manualVec;
            ASSERT_TRUE(cIsl.applyPartCorrectionToCurrentPart(vecStep, &err)) << err.toStdString();
        }

        // Add Microjoint on Part B's start cutoffs (only selected start cutoffs, NOT Part A's x=0 start!)
        cIsl.clearSelection();
        for (const auto &lp : cIsl.layerProject().parts) {
            if (lp.id == idB) {
                for (const auto &ct : lp.contours) {
                    if (ct.kind == ContourKind::Cutoff && ct.cutoffEnd == CutoffEnd::Start) {
                        cIsl.toggleFeature(std::stoi(ct.localId));
                    }
                }
            }
        }
        {
            auto mjDraft = cIsl.beginCraft(CraftOperation::Microjoint);
            mjDraft.request.all = false;
            mjDraft.request.cutoff = true;
            mjDraft.request.hole = false;
            MicrojointIntent mji;
            mji.batchEnabled = true;
            mji.width = 2.0;
            mji.count = 1;
            mjDraft.request.settings = mji;
            EXPECT_GT(cIsl.commitCraft(mjDraft).changed, 0u);
        }

        NestRequest islNest;
        islNest.scope = NestScope::All;
        islNest.stockLengthMm = 3000.0;
        islNest.gapMm = 6.0;
        islNest.reservedTailMm = 20.0;
        islNest.identicalCommonLine = false;
        islNest.islandCommonLine = true;
        islNest.islandSamePartsOnly = false;
        islNest.islandToolpath = IslandToolpathMode::TripleCut;
        ASSERT_TRUE(cIsl.autoNest(islNest, &err)) << err.toStdString();
        ASSERT_EQ(cIsl.layerProject().results.size(), 1u);
        const auto &islRes = cIsl.layerProject().results.front();
        ASSERT_EQ(islRes.placementItems.size(), 2u);
        EXPECT_TRUE(islRes.placementItems[1].islandCoEdgeWithPrev);

        // Verify 4-axis Simulation on TSteel honors PC-13 tilted vectors (~22 deg / ~68 deg, NOT pure 0/90 deg!)
        const SimTrajectory4Axis islSim = buildResultSimTrajectory(cIsl, islRes.id);
        ASSERT_TRUE(islSim.valid);
        bool simSawTiltedOpenNormal = false;
        for (const auto &smp : islSim.samples) {
            EXPECT_LT(std::abs(smp.localNormal.x), 1e-9);
            if (smp.role == SimMotionRole::Cut &&
                std::abs(smp.localNormal.y) > 0.15 && std::abs(smp.localNormal.z) > 0.15) {
                simSawTiltedOpenNormal = true;
            }
        }
        EXPECT_TRUE(simSawTiltedOpenNormal) << "SimulationTrajectory must honor PC-13 ManualContourVector on TSteel";

        // Verify G4 .ltcp evaluateCamJob preserves both PC-13 tilted normal AND MicrojointGap on Island co-edge!
        const auto prepIsl = cIsl.prepareJobExport(ResultScope::All, QString(), QStringList(), &err);
        ASSERT_NE(prepIsl, nullptr) << err.toStdString();
        const auto evalIsl = evaluateCamJob(prepIsl->document.job, 500000);
        ASSERT_TRUE(evalIsl.isOk()) << evalIsl.error().message;
        bool g4SawTiltedOpenNormal = false;
        bool g4SawIslandMicrojoint = false;
        for (const auto &pt : evalIsl.value()) {
            EXPECT_LT(std::abs(pt.normal.x), 1e-9);
            if (pt.placementId == islRes.placementItems[1].id &&
                std::abs(pt.normal.y) > 0.15 && std::abs(pt.normal.z) > 0.15) {
                g4SawTiltedOpenNormal = true;
            }
            if (pt.placementId == islRes.placementItems[1].id &&
                pt.role == CamPathRole::MicrojointGap) {
                g4SawIslandMicrojoint = true;
            }
        }
        EXPECT_TRUE(g4SawTiltedOpenNormal) << "G4 evaluateCamJob must honor PC-13 ManualContourVector on TSteel";
        EXPECT_TRUE(g4SawIslandMicrojoint) << "G4 evaluateCamJob must preserve MicrojointGap inside Island co-edge residual runs";

        // Verify 4-Axis NC post-processor emits MICROJOINT GAP START/END on Island residual & <= 5 deg rotary steps!
        PostProcessAuditReport islAudit;
        const auto islNgcRes = CustomPostProcessor::generateFromCamJob(
            prepIsl->document.job, PostProcessorOptions{}, &islAudit);
        ASSERT_TRUE(islNgcRes.isOk()) << islNgcRes.error();
        EXPECT_GT(islAudit.decomposedIslandCutoffs, 0u);
        EXPECT_LE(islAudit.maxAdjacentRotaryStepDeg, 5.05);
        EXPECT_NE(islNgcRes.value().find("; MICROJOINT GAP START"), std::string::npos)
            << "Island co-edge NC output must gate laser OFF across MicrojointGap";
        EXPECT_NE(islNgcRes.value().find("; MICROJOINT GAP END"), std::string::npos);
    }

    // -------------------------------------------------------------------------
    // 3. Mark Gas OFF (M63 P2), Flycut zero-prev-pierce, PostProcessorDialog
    //    multi-bar scope + '&' title + Cancel rollback, QuickCreate Imperial+Radius,
    //    and 64-entry undo cap on setProcessLabels!
    // -------------------------------------------------------------------------
    {
        DocumentController cMix;
        SystemConfig impCfg = cMix.systemConfig();
        impCfg.systemUnit = SystemUnitMode::Imperial;
        impCfg.circleExpression = CircleExpressionMode::Radius;
        ASSERT_TRUE(cMix.setSystemConfig(impCfg, &err)) << err.toStdString();

        // Verify QuickCreatePartDialog in Imperial + Radius mode
        {
            QWidget host;
            host.resize(1366, 768);
            QuickCreatePartDialog qDlg(cMix, &host);
            auto *secCombo = qDlg.findChild<QComboBox *>("quickSectionCombo");
            auto *wLbl = qDlg.findChild<QLabel *>("quickWidthLabel");
            auto *wEd = qDlg.findChild<QLineEdit *>("quickWidthEdit");
            auto *basicEd = qDlg.findChild<QLineEdit *>("quickBasicLenEdit");
            auto *confirmBtn = qDlg.findChild<QPushButton *>("quickConfirmBtn");
            ASSERT_NE(secCombo, nullptr);
            ASSERT_NE(wLbl, nullptr);
            ASSERT_NE(wEd, nullptr);
            ASSERT_NE(basicEd, nullptr);
            ASSERT_NE(confirmBtn, nullptr);

            secCombo->setCurrentIndex(1); // Circle
            EXPECT_EQ(wLbl->text(), "Radius:");
            // Set Circle Radius = 1.5 inch => canonical D = 3.0 inch = 76.2 mm, Basic length = 8 inch = 203.2 mm
            wEd->setText("1.5");
            emit wEd->textEdited("1.5");
            basicEd->setText("8");
            emit basicEd->textEdited("8");
            qDlg.addTextRow(); // Adds L8 Mark text
            confirmBtn->click();
            ASSERT_EQ(cMix.doc().library.size(), 1u);
            EXPECT_NEAR(cMix.doc().library.front().profile.outerRadius, 38.1, 0.05);
            EXPECT_NEAR(cMix.doc().library.front().profile.length, 203.2, 0.05);
        }

        // Verify WrappingPartDialog unit labels do not clip "inch" on Page 1 & Page 2
        {
            WrappingPartDialog wDlg(cMix);
            wDlg.show();
            wDlg.chooseProfile(ProfileType::Rectangular);
            QApplication::processEvents();
            for (QLabel *lbl : wDlg.findChildren<QLabel *>()) {
                if (lbl->isVisible() && lbl->text() == "inch") {
                    const int adv = QFontMetrics(lbl->font()).horizontalAdvance("inch");
                    EXPECT_LE(adv, lbl->width()) << "Clipped 'inch' label in WrappingPartDialog";
                }
            }
        }

        // Add a second Rectangular part with 2 sharp 2D rect holes + Square Flycut to test multi-bar + Flycut leading gap!
        PartDrawSpec flyRect = makeSectionSpec(ProfileType::Rectangular, 240.0, 2.5);
        ASSERT_TRUE(cMix.createStandardPart(flyRect, &err)) << err.toStdString();
        const std::string flyPartId = cMix.doc().library.back().id;
        {
            auto makeFlyRect = [&](double x0, double s0, double x1, double s1) {
                CamTwoDContour rc;
                rc.layerId = layerId(1);
                rc.isMark = false;
                rc.closed = true;
                rc.primitives = {
                    makeTwoDLine({x0, s0}, {x1, s0}),
                    makeTwoDLine({x1, s0}, {x1, s1}),
                    makeTwoDLine({x1, s1}, {x0, s1}),
                    makeTwoDLine({x0, s1}, {x0, s0})
                };
                return rc;
            };
            ASSERT_TRUE(cMix.applyTwoDEdits(
                flyPartId,
                {makeFlyRect(50.0, 14.0, 66.0, 26.0), makeFlyRect(100.0, 14.0, 116.0, 26.0)},
                {},
                &err)) << err.toStdString();
        }
        ASSERT_TRUE(cMix.activatePart(flyPartId));
        cMix.clearSelection();
        for (const auto &f : cMix.doc().features.features) {
            if (!f.isEndCut()) cMix.toggleFeature(f.id);
        }
        ASSERT_EQ(cMix.applySquareFlycut(1.0, false, false, 200.0, false).changed, 2u);

        NestRequest mixNest;
        mixNest.scope = NestScope::All;
        mixNest.stockLengthMm = 6000.0;
        mixNest.gapMm = 6.0;
        mixNest.reservedTailMm = 20.0;
        ASSERT_TRUE(cMix.autoNest(mixNest, &err)) << err.toStdString();
        ASSERT_EQ(cMix.layerProject().results.size(), 2u);
        for (const auto &r : cMix.layerProject().results) {
            ASSERT_TRUE(cMix.sortResultAlongY(r.id, &err)) << err.toStdString();
        }

        // Select ONLY the first result in workspace (resultContext == true) and open PostProcessorDialog:
        // Default scope ("All fresh results") MUST compile BOTH bars, NOT drop the second bar!
        cMix.setLayerResultContext(cMix.layerProject().results.front().id);

        PostProcessorOptions savedBefore = PostProcessorDialog::loadStoredOptions();
        {
            QWidget host;
            host.resize(1366, 768);
            PostProcessorDialog pDlg(&cMix, &host, {QString::fromStdString(cMix.layerProject().results.back().id)});
            pDlg.show();
            QApplication::processEvents();

            bool foundEscapedTitle = false;
            for (QGroupBox *gb : pDlg.findChildren<QGroupBox *>()) {
                if (gb->title().contains("Verification")) {
                    EXPECT_TRUE(gb->title().contains("&&"))
                        << "QGroupBox title must escape '&&' so Qt renders literal '&': " << gb->title().toStdString();
                    foundEscapedTitle = true;
                }
            }
            EXPECT_TRUE(foundEscapedTitle);

            const QString multiBarNgc = tmpDir.filePath("rc64_multibar_all.ngc");
            // Temporarily edit decimals to 4, export, then reject() -> QSettings must NOT be overwritten on Cancel!
            auto *decSpin = pDlg.findChild<QSpinBox *>("postDecimals");
            ASSERT_NE(decSpin, nullptr);
            const int origDec = savedBefore.decimals;
            const int tempDec = (origDec == 4) ? 5 : 4;
            decSpin->setValue(tempDec);
            ASSERT_TRUE(pDlg.exportG4GcodeToPath(multiBarNgc, &err)) << err.toStdString();

            QFile fAll(multiBarNgc);
            ASSERT_TRUE(fAll.open(QIODevice::ReadOnly | QIODevice::Text));
            const QString allText = QString::fromUtf8(fAll.readAll());
            EXPECT_EQ(allText.count("=== RESULT "), 2)
                << "Default 'All fresh results' scope in PostProcessorDialog must include BOTH bars even when resultContext is active!";
            EXPECT_TRUE(allText.contains("M62 P2")) << "Must turn Mark Gas ON for L8 mark contours";
            EXPECT_TRUE(allText.contains("M63 P2")) << "Must turn Mark Gas OFF after L8 mark contours (no stuck valve!)";

            // Verify Flycut Hole #2 (starts with leading :flycut_link: gap -> M67 preload with gate OFF,
            // ZERO stationary G4 pierce dwell and ZERO M62 P0 gate-ON before MICROJOINT GAP END!)
            bool sawLeadingFlycutGapHole = false;
            const QStringList contourBlocks = allText.split("; CONTOUR ");
            for (int bi = 1; bi < contourBlocks.size(); ++bi) {
                const QString &blk = contourBlocks[bi];
                if (!blk.startsWith("result=") || !blk.contains("ROLE=HOLE")) continue;
                const int idxGapEnd = blk.indexOf("; MICROJOINT GAP END");
                const int idxGapStart = blk.indexOf("; MICROJOINT GAP START");
                if (idxGapEnd >= 0 && (idxGapStart < 0 || idxGapEnd < idxGapStart)) {
                    sawLeadingFlycutGapHole = true;
                    const QString prefixBeforeGapEnd = blk.left(idxGapEnd);
                    EXPECT_FALSE(prefixBeforeGapEnd.contains("G4 P"))
                        << "Flycut link contour fired stationary G4 pierce dwell on previous kerf:\n"
                        << prefixBeforeGapEnd.toStdString();
                    EXPECT_FALSE(prefixBeforeGapEnd.contains("M62 P0"))
                        << "Flycut link contour turned laser modulation ON before end of link gap:\n"
                        << prefixBeforeGapEnd.toStdString();
                }
            }
            EXPECT_TRUE(sawLeadingFlycutGapHole)
                << "Expected second Square Flycut hole to begin with leading :flycut_link: MicrojointGap!";

            // Switch scopeCombo to "Current result" (index 1) -> must compile exactly 1 bar
            auto *scopeCombo = pDlg.findChild<QComboBox *>("postScopeCombo");
            ASSERT_NE(scopeCombo, nullptr);
            scopeCombo->setCurrentIndex(1);
            const QString curOnlyNgc = tmpDir.filePath("rc64_cur_only.ngc");
            ASSERT_TRUE(pDlg.exportG4GcodeToPath(curOnlyNgc, &err)) << err.toStdString();
            QFile fCur(curOnlyNgc);
            ASSERT_TRUE(fCur.open(QIODevice::ReadOnly | QIODevice::Text));
            EXPECT_EQ(QString::fromUtf8(fCur.readAll()).count("=== RESULT "), 1);

            pDlg.reject();
            EXPECT_EQ(PostProcessorDialog::loadStoredOptions().decimals, origDec)
                << "Rejecting PostProcessorDialog after export must roll back unsaved QSettings edits!";
        }

        // Verify 64-entry undoHistory_ cap on setProcessLabels (previously bypassed pushUndoSnapshot!)
        for (int i = 0; i < 75; ++i) {
            ProcessLabelsConfig plc = cMix.doc().processLabels;
            plc.angleBoundaryMm = 1.0 + 0.1 * static_cast<double>(i + 1);
            ASSERT_TRUE(cMix.setProcessLabels(plc, &err)) << err.toStdString();
        }
        EXPECT_LE(cMix.undoDepth(), 64u);
    }

    // -------------------------------------------------------------------------
    // 4. Verify live E2E multi-bar project (debug_output/boost-rc-burnin-r64/e2e-rc64-project.ltcp)
    //    at 1366x768 with PostProcessorDialog ("All fresh results" -> BOTH Square AND H-beam bars)
    // -------------------------------------------------------------------------
    const QString e2eProjPath = QStringLiteral("debug_output/boost-rc-burnin-r64/e2e-rc64-project.ltcp");
    if (QFileInfo::exists(e2eProjPath)) {
        MainWindow mw;
        mw.resize(1366, 768);
        mw.show();
        QApplication::processEvents();
        auto *ctrl = mw.findChild<DocumentController *>();
        ASSERT_NE(ctrl, nullptr);
        ASSERT_TRUE(ctrl->openProject(e2eProjPath, store, &err)) << err.toStdString();
        ASSERT_EQ(ctrl->layerProject().results.size(), 2u);
        // Activate second result (H-beam) in workspace to prove default "All fresh results" STILL exports BOTH bars!
        ctrl->setLayerResultContext(ctrl->layerProject().results.back().id);
        QApplication::processEvents();

        PostProcessorDialog postDlg(ctrl, &mw);
        postDlg.show();
        QApplication::processEvents();

        const QString tmpHardenedNgc = tmpDir.filePath("e2e-rc64-4axis-hardened.ngc");
        ASSERT_TRUE(postDlg.exportG4GcodeToPath(tmpHardenedNgc, &err)) << err.toStdString();

        QFile fHard(tmpHardenedNgc);
        ASSERT_TRUE(fHard.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString hardNgc = QString::fromUtf8(fHard.readAll());
        EXPECT_EQ(hardNgc.count("=== RESULT "), 2)
            << "Hardened multi-bar export must include BOTH Square (nest-part-1-1) and H-beam (nest-part-2-1)!";
        EXPECT_TRUE(hardNgc.contains("nest-part-1-1"));
        EXPECT_TRUE(hardNgc.contains("nest-part-2-1"));
        EXPECT_TRUE(hardNgc.contains("BAR CHANGE PAUSE BEFORE RESULT"));
        EXPECT_TRUE(hardNgc.contains("M62 P2"));
        EXPECT_TRUE(hardNgc.contains("M63 P2"));

        const QRegularExpression forbidden5Re(R"((?:^|\s)[BCUVW][-+]?\d)");
        const QRegularExpression rotARe(R"((?:^|\s)A([-+]?\d+(?:\.\d+)?))");
        bool hasPrev = false;
        double prevAVal = 0.0;
        double maxStepA = 0.0;
        for (const QString &rawLn : hardNgc.split('\n')) {
            const QString ln = rawLn.trimmed();
            if (ln.isEmpty() || ln.contains(';') || ln.startsWith('%') || ln.contains('(')) continue;
            EXPECT_FALSE(forbidden5Re.match(ln).hasMatch()) << ln.toStdString();
            const auto m = rotARe.match(ln);
            if (m.hasMatch()) {
                const double aVal = m.captured(1).toDouble();
                if (hasPrev) {
                    maxStepA = std::max(maxStepA, std::abs(aVal - prevAVal));
                }
                prevAVal = aVal;
                hasPrev = true;
            }
        }
        EXPECT_LE(maxStepA, 45.05) << "Hardened multi-bar .ngc exceeded 45 deg rapid rotary step";
        postDlg.reject();
    }
}

TEST(RcBurnInR64, DeepSkepticalGate_WideSeamHoles_ChannelAngleTSteelVectors_CoEdgeNoOvercut_RailingImperial_AndMultiRepeatRapidSubdivision) {
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString err;

    // 1. Wide seam-crossing & opposing HoleSpec::Rect on Round D60 (LastU - FirstU < 6.0 and < pi!) + Ellipse
    {
        DocumentController cHole;
        PartDrawSpec d60Spec;
        d60Spec.profile.type = ProfileType::Round;
        d60Spec.profile.outerRadius = 30.0; // D = 60 mm
        d60Spec.profile.wallThickness = 3.0;
        d60Spec.profile.length = 220.0;
        // 16x20 mm rect hole at a=0 deg trims cylinder U-span to ~5.60 rad (< 6.0!), plus opposing hole at a=180 deg (< pi!)
        HoleSpec hSeam{HoleSpec::Rect, 80.0, 0.0, 0.0, 16.0, 20.0, true};
        HoleSpec hOpp{HoleSpec::Rect, 140.0, 180.0, 0.0, 16.0, 20.0, true};
        d60Spec.holes = {hSeam, hOpp};
        ASSERT_TRUE(cHole.createStandardPart(d60Spec, &err))
            << "Wide seam-crossing & opposing rect holes on Round D60 failed: " << err.toStdString();
        EXPECT_GE(cHole.doc().library.back().features.features.size(), 4u);

        PartDrawSpec ellSpec = makeSectionSpec(ProfileType::Ellipse, 220.0, 3.0);
        ellSpec.holes = {{HoleSpec::Rect, 110.0, 0.0, 0.0, 16.0, 22.0, true}};
        ASSERT_TRUE(cHole.createStandardPart(ellSpec, &err))
            << "Wide seam-crossing rect hole on Ellipse failed: " << err.toStdString();
        EXPECT_GE(cHole.doc().library.back().features.features.size(), 3u);
    }

    // 2. PC-12 AutoAntiCollision on TSteel (stem overhang tilt) + PC-13 ManualContourVector on Channel (U) & Angle (L)
    {
        DocumentController cOpen;
        PartDrawSpec tSpec = makeSectionSpec(ProfileType::TSteel, 200.0, 7.0);
        ASSERT_TRUE(cOpen.createStandardPart(tSpec, &err)) << err.toStdString();
        const std::string tId = cOpen.doc().library.back().id;
        ContourVectorProfile tAutoParams;
        tAutoParams.headName = "BC.BM03E.1002";
        ASSERT_TRUE(cOpen.applyAutoAntiCollisionScope(tAutoParams, false, &err)) << err.toStdString();
        ASSERT_TRUE(cOpen.doc().library.back().geometry.contourVectors.has_value());
        EXPECT_GT(cOpen.doc().library.back().geometry.contourVectors->nodes.back().angleDeg, 105.0)
            << "PC-12 on TSteel must tilt upper stem node away from overhanging T-flange";

        PartDrawSpec uSpec = makeSectionSpec(ProfileType::Channel, 200.0, 4.0);
        ASSERT_TRUE(cOpen.createStandardPart(uSpec, &err)) << err.toStdString();
        const std::string uId = cOpen.doc().library.back().id;
        ASSERT_TRUE(cOpen.activatePart(uId));
        {
            ContourVectorProfile uVec = buildDefaultContourVectorProfile(
                cOpen.doc().library.back().profile, "BC.BM03E.1002", 1.0, 1.5, 5.0);
            for (auto &nd : uVec.nodes) {
                if (std::abs(nd.angleDeg) < 5.0) nd.angleDeg = 20.0; // Tilt Channel Top web by +20 deg
            }
            PartCorrectionStep step;
            step.kind = PartCorrectionOpKind::ManualContourVector;
            step.vectorProfile = uVec;
            ASSERT_TRUE(cOpen.applyPartCorrectionToCurrentPart(step, &err)) << err.toStdString();
        }

        NestRequest nr;
        nr.scope = NestScope::All;
        nr.stockLengthMm = 3000.0;
        nr.gapMm = 6.0;
        nr.reservedTailMm = 20.0;
        ASSERT_TRUE(cOpen.autoNest(nr, &err)) << err.toStdString();
        ASSERT_EQ(cOpen.layerProject().results.size(), 2u);

        const auto prep = cOpen.prepareJobExport(ResultScope::All, QString(), QStringList(), &err);
        ASSERT_NE(prep, nullptr) << err.toStdString();
        const auto evalPts = evaluateCamJob(prep->document.job, 500000);
        ASSERT_TRUE(evalPts.isOk()) << evalPts.error().message;

        bool sawChannelTiltedG4 = false;
        for (const auto &pt : evalPts.value()) {
            EXPECT_LT(std::abs(pt.normal.x), 1e-9);
            if (pt.contour.partId == uId && std::abs(pt.normal.y - std::cos(20.0 * 3.141592653589793 / 180.0)) < 0.05 &&
                std::abs(pt.normal.z - std::sin(20.0 * 3.141592653589793 / 180.0)) < 0.05) {
                sawChannelTiltedG4 = true;
            }
        }
        EXPECT_TRUE(sawChannelTiltedG4) << "G4 evaluateCamJob must honor PC-13 vector tilt on Channel (U steel)";

        PostProcessAuditReport openAudit;
        const auto openNgc = CustomPostProcessor::generateFromCamJob(prep->document.job, PostProcessorOptions{}, &openAudit);
        ASSERT_TRUE(openNgc.isOk()) << openNgc.error();
        const QString openNgcText = QString::fromUtf8(openNgc.value());
        EXPECT_TRUE(openNgcText.contains("BAR CHANGE PAUSE BEFORE RESULT"))
            << "Multi-bar NC output must park at safeY and emit M0 bar-change pause before second bar";
        bool sawMinus20Mod360 = false;
        const QRegularExpression aCheckRe(R"((?:^|\s)A([-+]?\d+(?:\.\d+)?))");
        for (const QString &ln : openNgcText.split('\n')) {
            const auto m = aCheckRe.match(ln.trimmed());
            if (m.hasMatch()) {
                const double aVal = m.captured(1).toDouble();
                if (std::abs(std::remainder(aVal - (-20.0), 360.0)) < 0.05) {
                    sawMinus20Mod360 = true;
                }
            }
        }
        EXPECT_TRUE(sawMinus20Mod360)
            << "4-Axis NC output must rotate chuck to -20 deg (mod 360) for +20 deg tilted Channel Top vector";
    }

    // 3. Co-edge neighbor overcut protection (right-end LeadIn/Out suppressed on shared seam + outward Kerf guard)
    //    AND multi-repeat M0 bar-reload pause + <=45 deg rapid rotary subdivision!
    {
        DocumentController cCo;
        PartDrawSpec sqSpec = makeSectionSpec(ProfileType::Square, 100.0, 2.0);
        sqSpec.profile.cornerRadius = 4.0; // Rounded corners allow perpendicular 90 deg cutoff LeadIn/Out cleanly into +X waste!
        ASSERT_TRUE(cCo.createStandardPart(sqSpec, &err)) << err.toStdString();
        const std::string sqId = cCo.doc().library.back().id;
        ASSERT_TRUE(cCo.setPartDemand(sqId, 6)); // 2 per 250 mm bar x 3 repeats!

        int rightCutoffId = -1;
        for (const auto &lp : cCo.layerProject().parts) {
            if (lp.id == sqId) {
                for (const auto &ct : lp.contours) {
                    if (ct.kind == ContourKind::Cutoff && ct.cutoffEnd == CutoffEnd::End) {
                        rightCutoffId = std::stoi(ct.localId);
                    }
                }
            }
        }
        ASSERT_GE(rightCutoffId, 0);

        // Apply perpendicular 90 deg Lead ONLY on right-end cutoff so x=0 start has no x<0 protrusion, while right end has +2.5 mm lead into x>100!
        cCo.clearSelection();
        cCo.selectFeature(rightCutoffId);
        {
            auto leadDraft = cCo.beginCraft(CraftOperation::Lead);
            leadDraft.request.all = false;
            leadDraft.request.cutoff = true;
            leadDraft.request.hole = false;
            LeadIntent li;
            li.in.type = LeadType::Straight;
            li.in.length = 2.5;
            li.in.angle = 90.0;
            li.out.type = LeadType::Straight;
            li.out.length = 2.5;
            li.out.angle = 90.0;
            leadDraft.request.settings = li;
            ASSERT_GT(cCo.commitCraft(leadDraft).changed, 0u);
        }

        NestRequest coReq;
        coReq.scope = NestScope::All;
        coReq.stockLengthMm = 250.0; // Fits 2 x 100 mm parts per bar -> repeats = 3!
        coReq.gapMm = 4.0;
        coReq.reservedTailMm = 10.0;
        coReq.identicalCommonLine = true;
        ASSERT_TRUE(cCo.autoNest(coReq, &err)) << err.toStdString();
        ASSERT_EQ(cCo.layerProject().results.size(), 1u);
        const auto &coRes = cCo.layerProject().results.front();
        ASSERT_EQ(coRes.placementItems.size(), 2u);
        EXPECT_TRUE(coRes.placementItems[1].coEdgeWithPrev);
        ASSERT_TRUE(coRes.stock.has_value());
        EXPECT_EQ(coRes.stock->repeats, 3);

        // Verify pl[0]'s right-end cutoff (at x = 100.0) has ZERO evaluated points gouging into pl[1] (x > 100.05)!
        const auto prepCo = cCo.prepareJobExport(ResultScope::All, QString(), QStringList(), &err);
        ASSERT_NE(prepCo, nullptr) << err.toStdString();
        const auto evalCo = evaluateCamJob(prepCo->document.job, 500000);
        ASSERT_TRUE(evalCo.isOk()) << evalCo.error().message;
        for (const auto &pt : evalCo.value()) {
            if (pt.placementId == coRes.placementItems[0].id) {
                EXPECT_LE(pt.position.x, 100.02)
                    << "Shared co-edge cutoff on pl[0] gouged LeadIn/Out into pl[1] at x=" << pt.position.x;
            }
        }

        // Verify NC output has M0 bar-reload pauses for repeats 2 & 3 AND max adjacent delta-A <= 45.05 deg across ALL G0+G1 blocks!
        const auto coNgc = CustomPostProcessor::generateFromCamJob(prepCo->document.job, PostProcessorOptions{});
        ASSERT_TRUE(coNgc.isOk()) << coNgc.error();
        const QString ngcStr = QString::fromStdString(coNgc.value());
        const QRegularExpression m0LineRe(R"((?:^|\n)(?:N\d+\s+)?M0(?:\r?\n|$))");
        int m0Count = 0;
        auto m0It = m0LineRe.globalMatch(ngcStr);
        while (m0It.hasNext()) { m0It.next(); ++m0Count; }
        EXPECT_EQ(m0Count, 2) << "3-repeat bar job must emit 2 safe M0 bar-reload stops";

        const QRegularExpression aWordRe(R"((?:^|\s)A([-+]?\d+(?:\.\d+)?))");
        bool hasPrevA = false;
        double prevA = 0.0;
        for (const QString &rawLine : ngcStr.split('\n')) {
            const QString line = rawLine.trimmed();
            if (line.isEmpty() || line.contains(';')) continue;
            const auto m = aWordRe.match(line);
            if (m.hasMatch()) {
                const double aVal = m.captured(1).toDouble();
                if (hasPrevA) {
                    EXPECT_LE(std::abs(aVal - prevA), 45.05)
                        << "Rapid or cut rotary step exceeded 45 deg (risk of 180 deg ambiguity): "
                        << prevA << " -> " << aVal << " on [" << line.toStdString() << "]";
                }
                prevA = aVal;
                hasPrevA = true;
            }
        }

        // Also verify Compensation (kerf = 0.4 mm) on right cutoff refuses zero-gap coEdgeWithPrev so pl[0] never shaves 0.4 mm off pl[1]!
        cCo.clearSelection();
        cCo.selectFeature(rightCutoffId);
        {
            auto compDraft = cCo.beginCraft(CraftOperation::Compensation);
            compDraft.request.all = false;
            compDraft.request.cutoff = true;
            compDraft.request.hole = false;
            CompensationIntent ci;
            ci.distance = 0.4;
            ci.side = CompensationSide::Automatic;
            compDraft.request.settings = ci;
            ASSERT_GT(cCo.commitCraft(compDraft).changed, 0u);
        }
        coReq.stockLengthMm = 600.0;
        ASSERT_TRUE(cCo.autoNest(coReq, &err)) << err.toStdString();
        EXPECT_FALSE(cCo.layerProject().results.front().placementItems[1].coEdgeWithPrev)
            << "Outward kerf-compensated cutoffs must not merge at zero-gap co-edge where +kerf shaves neighbor part";
    }

    // 4. AddRailingPartDialog (RS-01) & StairRailingDialog (RS-02) in Imperial + Radius mode
    {
        StairRailingDialog::resetSessionPreferences();
        DocumentController cRail;
        SystemConfig impCfg = cRail.systemConfig();
        impCfg.systemUnit = SystemUnitMode::Imperial;
        impCfg.circleExpression = CircleExpressionMode::Radius;
        ASSERT_TRUE(cRail.setSystemConfig(impCfg, &err)) << err.toStdString();

        QWidget host;
        host.resize(1366, 768);
        AddRailingPartDialog railDlg(cRail, &host);
        auto *mainDiaLbl = railDlg.findChild<QLabel *>("railingMainDiaLabel");
        auto *mainDiaEd = railDlg.findChild<QLineEdit *>("railingMainDiaEdit");
        auto *measLenEd = railDlg.findChild<QLineEdit *>("railingMeasureLenEdit");
        ASSERT_NE(mainDiaLbl, nullptr);
        ASSERT_NE(mainDiaEd, nullptr);
        ASSERT_NE(measLenEd, nullptr);
        EXPECT_EQ(mainDiaLbl->text(), "Radius:");
        // Default 50 mm diameter => R = 25 mm => ~0.98425 inch; default 500 mm length => ~19.685 inch
        EXPECT_NEAR(mainDiaEd->text().toDouble() * kMmPerInch, 25.0, 0.05);
        EXPECT_NEAR(measLenEd->text().toDouble() * kMmPerInch, 500.0, 0.2);
        EXPECT_NEAR(railDlg.currentSpec().diameterMm, 50.0, 0.1);
        EXPECT_NEAR(railDlg.currentSpec().measureLengthMm, 500.0, 0.2);

        StairRailingDialog stairDlg(cRail, &host);
        auto *faceDiaLbl = stairDlg.findChild<QLabel *>("stairFaceDiaLabel");
        auto *faceDiaEd = stairDlg.findChild<QLineEdit *>("stairFaceDiaEdit");
        ASSERT_NE(faceDiaLbl, nullptr);
        ASSERT_NE(faceDiaEd, nullptr);
        EXPECT_EQ(faceDiaLbl->text(), "Radius:");
        const double origFaceDiaMm = stairDlg.currentSpec().faceTube.diameterMm;
        EXPECT_NEAR(faceDiaEd->text().toDouble() * 2.0 * kMmPerInch, origFaceDiaMm, 0.1);
        StairRailingDialog::resetSessionPreferences();
    }

    // 5. Verify saved E2E project (Square 50x50 + H-beam 100x100) at 1366x768 in MainWindow + PostProcessorDialog
    const QString e2eProjPath = QStringLiteral("debug_output/boost-rc-burnin-r64/e2e-rc64-project.ltcp");
    if (QFileInfo::exists(e2eProjPath)) {
        MainWindow mw;
        mw.setWindowFlag(Qt::FramelessWindowHint);
        mw.resize(1366, 768);
        mw.show();
        QApplication::processEvents();
        auto *ctrl = mw.findChild<DocumentController *>();
        ASSERT_NE(ctrl, nullptr);
        io::QtAtomicFileStore store;
        ASSERT_TRUE(ctrl->openProject(e2eProjPath, store, &err)) << err.toStdString();
        ASSERT_EQ(ctrl->layerProject().results.size(), 2u);
        ctrl->setLayerResultContext(ctrl->layerProject().results.back().id);
        QApplication::processEvents();

        PostProcessorDialog postDlg(ctrl, &mw);
        postDlg.move(mw.mapToGlobal(QPoint((1366 - postDlg.width()) / 2, (768 - postDlg.height()) / 2)));
        postDlg.show();
        QApplication::processEvents();

        const QString outHardenedNgc = tmpDir.filePath("e2e-rc64-4axis-hardened-verify.ngc");
        ASSERT_TRUE(postDlg.exportG4GcodeToPath(outHardenedNgc, &err)) << err.toStdString();
        QFile fHard(outHardenedNgc);
        ASSERT_TRUE(fHard.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString hardText = QString::fromUtf8(fHard.readAll());
        EXPECT_EQ(hardText.count("=== RESULT "), 2) << "Must include BOTH Square and H-beam bars!";
        EXPECT_TRUE(hardText.contains("BAR CHANGE PAUSE BEFORE RESULT"));
        EXPECT_TRUE(hardText.contains("M63 P2"));
        postDlg.reject();
        mw.close();
    }
}

TEST(RcBurnInR64, ReviewerHardening_FlippedHBeamIsland_DrawPartImperialRadius_OpenVectorPartScene_AndZeroLengthG1Gate) {
    QString err;

    // 1. AP-01 DrawPartDialog + CreateNestedHolesDialog under Imperial + Radius mode (Circle + V-groove)
    {
        DocumentController cImp;
        SystemConfig sysCfg = cImp.systemConfig();
        sysCfg.systemUnit = SystemUnitMode::Imperial;
        sysCfg.circleExpression = CircleExpressionMode::Radius;
        ASSERT_TRUE(cImp.setSystemConfig(sysCfg, &err)) << err.toStdString();

        CreateNestedHolesDialog nestedDlg({}, nullptr, SystemUnitMode::Imperial, CircleExpressionMode::Radius);
        nestedDlg.addHole(NestedHoleShapeKind::Circular);
        auto *nDiaEd = nestedDlg.findChild<QLineEdit *>("nestedDiaEdit");
        ASSERT_NE(nDiaEd, nullptr);
        nDiaEd->setText("0.5"); // R = 0.5 in => D = 1.0 in = 25.4 mm
        ASSERT_EQ(nestedDlg.holes().size(), 1u);
        EXPECT_NEAR(nestedDlg.holes().front().diameterMm, 25.4, 0.02);

        DrawPartDialog drawDlg(cImp);
        drawDlg.beginMainTube(ProfileType::Round);
        auto *baseDiaEd = drawDlg.findChild<QLineEdit *>("baseDiameterEdit");
        auto *baseWallEd = drawDlg.findChild<QLineEdit *>("baseWallEdit");
        auto *baseLenEd = drawDlg.findChild<QLineEdit *>("baseLengthEdit");
        auto *applyBtn = drawDlg.findChild<QPushButton *>("drawApplyBtn");
        auto *confirmBtn = drawDlg.findChild<QToolButton *>("drawConfirmBtn");
        ASSERT_NE(baseDiaEd, nullptr);
        ASSERT_NE(baseWallEd, nullptr);
        ASSERT_NE(baseLenEd, nullptr);
        ASSERT_NE(applyBtn, nullptr);
        ASSERT_NE(confirmBtn, nullptr);
        // Default Round outerRadius = 30 mm => R = 30 / 25.4 = 1.1811 in
        EXPECT_NEAR(baseDiaEd->text().toDouble() * kMmPerInch, 30.0, 0.05);
        baseDiaEd->setText("1.5");    // R = 1.5 in => outerRadius = 38.1 mm (D = 76.2 mm)
        baseWallEd->setText("0.125"); // wall = 3.175 mm
        baseLenEd->setText("8.0");    // length = 203.2 mm
        applyBtn->click();
        ASSERT_TRUE(drawDlg.hasCommittedBase());
        EXPECT_NEAR(drawDlg.committedSpec().profile.outerRadius, 38.1, 0.02);
        EXPECT_NEAR(drawDlg.committedSpec().profile.wallThickness, 3.175, 0.02);
        EXPECT_NEAR(drawDlg.committedSpec().profile.length, 203.2, 0.05);

        drawDlg.beginBranchHole(BranchShapeKind::Circle);
        auto *brDiaEd = drawDlg.findChild<QLineEdit *>("branchDiameterEdit");
        auto *brXEd = drawDlg.findChild<QLineEdit *>("branchXEdit");
        auto *brThruChk = drawDlg.findChild<QCheckBox *>("branchThroughAllCheck");
        ASSERT_NE(brDiaEd, nullptr);
        ASSERT_NE(brXEd, nullptr);
        ASSERT_NE(brThruChk, nullptr);
        brDiaEd->setText("0.25"); // R = 0.25 in => D = 12.7 mm
        brXEd->setText("4.0");    // X = 101.6 mm
        brThruChk->setChecked(true);
        applyBtn->click();
        ASSERT_EQ(drawDlg.committedSpec().smartFeatures.size(), 1u);

        drawDlg.beginVGroove(VGrooveKind::Sharp);
        auto *vgXEd = drawDlg.findChild<QLineEdit *>("vgrooveXEdit");
        auto *vgNearEd = drawDlg.findChild<QLineEdit *>("vgrooveNearStartEdit");
        auto *vgClearEd = drawDlg.findChild<QLineEdit *>("vgrooveClearanceEdit");
        ASSERT_NE(vgXEd, nullptr);
        ASSERT_NE(vgNearEd, nullptr);
        ASSERT_NE(vgClearEd, nullptr);
        vgClearEd->setText("0.2"); // 5.08 mm clearance => depth = 76.2 - 5.08 = 71.12 mm (2.8 in)
        vgXEd->setText("5.0");     // 5.0 in center => nearStart = 5.0 - 2.8 = 2.2 in!
        EXPECT_NEAR(vgNearEd->text().toDouble(), 2.2, 0.05);

        confirmBtn->click();
        ASSERT_EQ(cImp.doc().library.size(), 1u);
        EXPECT_NEAR(cImp.doc().library.front().profile.outerRadius, 38.1, 0.02);
        EXPECT_NEAR(cImp.doc().library.front().profile.length, 203.2, 0.05);

        // AP-06 TwoDEditingDialog Imperial Move step nudge (1.0 in = +25.4 mm, not +1.0 mm)
        ASSERT_TRUE(cImp.activatePart(cImp.doc().library.front().id));
        TwoDEditingDialog twoDDlg(cImp);
        twoDDlg.addCircleContour({50.0, 30.0}, 6.0, 1);
        twoDDlg.selectEditContour(0);
        auto *stepEd = twoDDlg.findChild<QLineEdit *>("twodMoveStepEdit");
        ASSERT_NE(stepEd, nullptr);
        EXPECT_NEAR(stepEd->text().toDouble() * kMmPerInch, 10.0, 0.05);
        stepEd->setText("1.0");
        bool clickedUp = false;
        for (QPushButton *btn : twoDDlg.findChildren<QPushButton *>()) {
            if (btn->text() == QStringLiteral("↑")) {
                btn->click();
                clickedUp = true;
                break;
            }
        }
        ASSERT_TRUE(clickedUp);
        ASSERT_FALSE(twoDDlg.editContours().empty());
        EXPECT_NEAR(twoDDlg.editContours().front().primitives.front().center.x, 75.4, 0.05);

        // RS-02 StairRailingDialog Page-4 BOM Length*Total under Imperial
        StairRailingDialog::resetSessionPreferences();
        StairRailingDialog stairDlg(cImp);
        auto *bomTbl = stairDlg.findChild<QTableWidget *>("stairBomTable");
        ASSERT_NE(bomTbl, nullptr);
        ASSERT_NE(bomTbl->item(0, 3), nullptr);
        // Default 2000 mm Face tube => 78.7402*1 in Imperial (not 2000*1)
        EXPECT_TRUE(bomTbl->item(0, 3)->text().startsWith("78.74"))
            << "Imperial Stair BOM Length*Total was: " << bomTbl->item(0, 3)->text().toStdString();
        StairRailingDialog::resetSessionPreferences();
    }

    // 2. PC-13 Open-profile ContourVector parity in CamPathScene & buildPartSimTrajectory
    {
        DocumentController cVec;
        PartDrawSpec uSpec = makeSectionSpec(ProfileType::Channel, 200.0, 4.0);
        ASSERT_TRUE(cVec.createStandardPart(uSpec, &err)) << err.toStdString();
        const std::string uId = cVec.doc().library.back().id;
        ASSERT_TRUE(cVec.activatePart(uId));

        ContourVectorProfile uVec = buildDefaultContourVectorProfile(
            cVec.doc().library.back().profile, "BC.BM03E.1002", 1.0, 1.5, 5.0);
        for (auto &nd : uVec.nodes) {
            if (std::abs(nd.angleDeg) < 5.0) nd.angleDeg = 20.0; // Tilt Channel Top web by +20 deg
        }
        PartCorrectionStep step;
        step.kind = PartCorrectionOpKind::ManualContourVector;
        step.vectorProfile = uVec;
        ASSERT_TRUE(cVec.applyPartCorrectionToCurrentPart(step, &err)) << err.toStdString();

        const SimTrajectory4Axis partTraj = buildPartSimTrajectory(cVec);
        ASSERT_TRUE(partTraj.valid);
        bool sawTiltedPartSample = false;
        for (const auto &smp : partTraj.samples) {
            EXPECT_LT(std::abs(smp.localNormal.x), 1e-9);
            if (smp.role == SimMotionRole::Cut &&
                std::abs(std::remainder(smp.chuckRotationDeg - (-20.0), 360.0)) < 0.25) {
                sawTiltedPartSample = true;
            }
        }
        EXPECT_TRUE(sawTiltedPartSample)
            << "Part 4-Axis Simulation (via CamPathScene::perNodeDisplayNormals) must honor PC-13 vector tilt on Channel!";
    }

    // 3. Flipped HBeam Island co-edge decomposition parity across ResultScene, G4 & 4-Axis PostProcessor
    //    AND zero duplicate zero-length G1 moves!
    {
        DocumentController cHb;
        PartDrawSpec hbBevel = makeSectionSpec(ProfileType::HBeam, 200.0, 8.0);
        hbBevel.endMiterDeg = 10.0; // Top flange (y=+50) reaches max X, Bottom flange (y=-50) recessed!
        ASSERT_TRUE(cHb.createStandardPart(hbBevel, &err)) << err.toStdString();
        const std::string hbBevelId = cHb.doc().library.back().id;

        PartDrawSpec hbStraight = makeSectionSpec(ProfileType::HBeam, 200.0, 8.0);
        ASSERT_TRUE(cHb.createStandardPart(hbStraight, &err)) << err.toStdString();
        const std::string hbStraightId = cHb.doc().library.back().id;

        ASSERT_TRUE(cHb.createManualStock(
            hbBevelId, 1200.0, 5.0, 20.0, &err, 1,
            /*allowIdenticalCoEdge=*/true,
            /*allowIslandCoEdge=*/true,
            /*islandSamePartsOnly=*/false,
            IslandToolpathMode::ChainingCut)) << err.toStdString();
        ASSERT_EQ(cHb.layerProject().results.size(), 1u);
        const std::string resId = cHb.layerProject().results.front().id;
        ASSERT_TRUE(cHb.placeManualResult(resId, hbBevelId, &err)) << err.toStdString();
        ASSERT_TRUE(cHb.placeManualResult(resId, hbStraightId, &err)) << err.toStdString();
        ASSERT_EQ(cHb.layerProject().results.front().placementItems.size(), 2u);
        const std::string pl1Id = cHb.layerProject().results.front().placementItems[1].id;
        // Force second placement to flipZ = true on shared island boundary to exercise flipped HBeam flange matching
        ASSERT_TRUE(cHb.flipManualPlacement(resId, pl1Id, &err)) << err.toStdString();

        const auto &flippedRes = cHb.layerProject().results.front();
        ASSERT_EQ(flippedRes.placementItems.size(), 2u);
        EXPECT_TRUE(flippedRes.placementItems[1].flipZ);
        EXPECT_FALSE(flippedRes.placementItems[1].coEdgeWithPrev);
        EXPECT_TRUE(flippedRes.placementItems[1].islandCoEdgeWithPrev);

        std::string sceneErr;
        const auto rScene = buildResultScene(cHb.doc(), resId, &sceneErr);
        ASSERT_TRUE(rScene.has_value()) << sceneErr;
        ASSERT_EQ(rScene->placements.size(), 2u);

        int suppressedCount = 0;
        int partialOrRemainingStartCutoffs = 0;
        const double joinX = flippedRes.placementItems[1].offsetMm;
        for (const auto &sc : rScene->placements[1].contours) {
            // Under flipZ=true, facing start cutoffs on stock are CutoffEnd::End (ordinal contours on x=joinX)
            bool isFacingAtJoin = !sc.boundary.points.empty() &&
                                  std::all_of(sc.boundary.points.begin(), sc.boundary.points.end(),
                                              [&](const Vec3 &pt) {
                                                  return std::abs(pt.x - joinX) < 0.05;
                                              });
            if (!isFacingAtJoin) continue;
            if (sc.suppressedByCoEdge) ++suppressedCount;
            else ++partialOrRemainingStartCutoffs;
        }
        EXPECT_EQ(suppressedCount, 1)
            << "Flipped HBeam island co-edge must suppress the 1 shared y=+50 flange even when vertex order reverses!";
        EXPECT_EQ(partialOrRemainingStartCutoffs, 2)
            << "Remaining unshared y=-50 flange and partially-shared web must stay active as island sub-chains!";

        // Also verify zero duplicate zero-length G1 moves in generated 4-axis G-code
        PostProcessAuditReport hbAudit;
        const auto hbNgc = cHb.compileG4Gcode(ResultScope::All, QString(), QStringList(), PostProcessorOptions{}, &hbAudit);
        ASSERT_TRUE(hbNgc.isOk()) << hbNgc.error().toStdString();
        const QRegularExpression axisRe(R"(([XYZA])([-+]?\d+(?:\.\d+)?))");
        double curX = 0.0, curY = 0.0, curZ = 0.0, curA = 0.0;
        bool hasX = false, hasY = false, hasZ = false, hasA = false;
        for (const QString &rawLn : QString::fromStdString(hbNgc.value()).split('\n')) {
            const QString ln = rawLn.trimmed();
            if (!(ln.startsWith("G0 ") || ln.startsWith("G1 "))) continue;
            double nx = curX, ny = curY, nz = curZ, na = curA;
            auto it = axisRe.globalMatch(ln);
            while (it.hasNext()) {
                const auto m = it.next();
                const QString ax = m.captured(1);
                const double val = m.captured(2).toDouble();
                if (ax == "X") { nx = val; hasX = true; }
                else if (ax == "Y") { ny = val; hasY = true; }
                else if (ax == "Z") { nz = val; hasZ = true; }
                else if (ax == "A") { na = val; hasA = true; }
            }
            if (ln.startsWith("G1 ") && hasX && hasY && hasZ && hasA) {
                const double disp = std::hypot(std::hypot(nx - curX, ny - curY),
                                               std::hypot(nz - curZ, na - curA));
                EXPECT_GT(disp, 1e-4) << "Redundant zero-length G1 move emitted: " << ln.toStdString();
            }
            curX = nx; curY = ny; curZ = nz; curA = na;
        }
    }
}

TEST(RcBurnInR64, ReviewerAdversarialHardening_MultiTierAntiCol_OpenThicknessCoEdge_ShortMiterHBeam_ImperialNestMerge_AndNestedUnwrap) {
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString err;

    // 1. Disjoint open-profile (HBeam) with Part thickness differentiation = OFF:
    //    Identical co-edge MUST reject mismatched flange/web thickness (no uncut web steel!),
    //    whereas Island co-edge co-edges identical outer flanges while cutting the unshared web!
    {
        DocumentController cDiff;
        SystemConfig sys = cDiff.systemConfig();
        sys.partThicknessDifferentiation = false;
        ASSERT_TRUE(cDiff.setSystemConfig(sys, &err)) << err.toStdString();

        PartDrawSpec hbThick = makeSectionSpec(ProfileType::HBeam, 240.0, 12.0);
        hbThick.profile.webThickness = 9.0;
        hbThick.profile.cornerRadius = 6.0;
        ASSERT_TRUE(cDiff.createStandardPart(hbThick, &err)) << err.toStdString();
        ASSERT_TRUE(cDiff.setPartDemand(cDiff.doc().library.back().id, 1));

        PartDrawSpec hbThin = makeSectionSpec(ProfileType::HBeam, 200.0, 6.0);
        hbThin.profile.webThickness = 4.0;
        hbThin.profile.cornerRadius = 6.0;
        ASSERT_TRUE(cDiff.createStandardPart(hbThin, &err)) << err.toStdString();
        ASSERT_TRUE(cDiff.setPartDemand(cDiff.doc().library.back().id, 1));

        // 1a) Identical co-edge ONLY -> must NOT falsely suppress Part B's wider/shifted web!
        NestRequest identOnly;
        identOnly.scope = NestScope::All;
        identOnly.stockLengthMm = 3000.0;
        identOnly.gapMm = 5.0;
        identOnly.identicalCommonLine = true;
        identOnly.islandCommonLine = false;
        ASSERT_TRUE(cDiff.autoNest(identOnly, &err)) << err.toStdString();
        ASSERT_EQ(cDiff.layerProject().results.size(), 1u);
        ASSERT_EQ(cDiff.layerProject().results.front().placementItems.size(), 2u);
        EXPECT_FALSE(cDiff.layerProject().results.front().placementItems[1].coEdgeWithPrev)
            << "HBeam with different wall/web thickness must NOT join as Identical co-edge";

        // 1b) Island co-edge ON -> suppresses shared outer flanges (y = +-50) while cutting Part B's web in full!
        NestRequest islReq = identOnly;
        islReq.islandCommonLine = true;
        islReq.islandSamePartsOnly = false;
        islReq.islandToolpath = IslandToolpathMode::SinglePartCut;
        ASSERT_TRUE(cDiff.autoNest(islReq, &err)) << err.toStdString();
        ASSERT_EQ(cDiff.layerProject().results.size(), 1u);
        const auto &res = cDiff.layerProject().results.front();
        ASSERT_EQ(res.placementItems.size(), 2u);
        EXPECT_FALSE(res.placementItems[1].coEdgeWithPrev);
        EXPECT_TRUE(res.placementItems[1].islandCoEdgeWithPrev);

        std::string sceneErr;
        const auto scene = buildResultScene(cDiff.doc(), res.id, &sceneErr);
        ASSERT_TRUE(scene.has_value()) << sceneErr;
        int suppressedFlanges = 0;
        int activeWebCutoffs = 0;
        for (const auto &ct : scene->placements[1].contours) {
            if (ct.suppressedByCoEdge) ++suppressedFlanges;
            else ++activeWebCutoffs;
        }
        EXPECT_EQ(suppressedFlanges, 2) << "Top and Bottom outer flanges coincide at y = +-50 and must be suppressed";
        EXPECT_EQ(activeWebCutoffs, 4) << "Part B's start Web cutoff + 3 end cutoffs must remain active (zero uncut steel)";

        PostProcessAuditReport hbIslAudit;
        const auto hbIslNgc = cDiff.compileG4Gcode(ResultScope::All, QString(), QStringList(), PostProcessorOptions{}, &hbIslAudit);
        ASSERT_TRUE(hbIslNgc.isOk()) << hbIslNgc.error().toStdString();
        EXPECT_LT(hbIslAudit.maxAbsLocalNormalX, 1e-9);
    }

    // 2. Short steeply-mitered SmartDraw HBeam (parallel 45 deg planes where Right Top x=85 < Left Bottom x=105):
    //    Per-CamFace Start/End pairing must keep 3 Start + 3 End cutoffs and co-edge all 3 Start cutoffs cleanly!
    {
        DocumentController cShort;
        PartDrawSpec shortHb;
        shortHb.authoredInSmartDraw = true;
        shortHb.profile.type = ProfileType::HBeam;
        shortHb.profile.width = 100.0;
        shortHb.profile.height = 100.0;
        shortHb.profile.wallThickness = 8.0;
        shortHb.profile.webThickness = 6.0;
        shortHb.profile.cornerRadius = 6.0;
        shortHb.profile.length = 200.0;

        SmartDrawFeature leftCut;
        leftCut.id = "left-45";
        leftCut.name = "Left45";
        SmartPlaneCut lPln;
        lPln.xMm = 55.0;
        lPln.rzDeg = 45.0;
        lPln.cutLeftSide = true;
        leftCut.data = lPln;

        SmartDrawFeature rightCut;
        rightCut.id = "right-45";
        rightCut.name = "Right45";
        SmartPlaneCut rPln;
        rPln.xMm = 135.0; // Right Top flange at x = 85 < Left Bottom flange at x = 105!
        rPln.rzDeg = 45.0;
        rPln.cutLeftSide = false;
        rightCut.data = rPln;

        shortHb.smartFeatures = {leftCut, rightCut};
        ASSERT_TRUE(cShort.createSmartDrawnPart(shortHb, &err)) << err.toStdString();
        ASSERT_TRUE(cShort.setPartDemand(cShort.doc().library.back().id, 2));
        const auto &lp = cShort.layerProject().parts.back();
        int nStart = 0, nEnd = 0;
        for (const auto &ct : lp.contours) {
            if (ct.kind == ContourKind::Cutoff && ct.cutoffEnd == CutoffEnd::Start) ++nStart;
            if (ct.kind == ContourKind::Cutoff && ct.cutoffEnd == CutoffEnd::End) ++nEnd;
        }
        EXPECT_EQ(nStart, 3);
        EXPECT_EQ(nEnd, 3);

        NestRequest nr;
        nr.scope = NestScope::All;
        nr.stockLengthMm = 3000.0;
        nr.gapMm = 5.0;
        nr.identicalCommonLine = true;
        ASSERT_TRUE(cShort.autoNest(nr, &err)) << err.toStdString();
        ASSERT_EQ(cShort.layerProject().results.size(), 1u);
        const auto &res = cShort.layerProject().results.front();
        ASSERT_EQ(res.placementItems.size(), 2u);
        EXPECT_TRUE(res.placementItems[1].coEdgeWithPrev)
            << "Parallel 45 deg short HBeam parts must co-edge cleanly at step = 80 mm";
        EXPECT_NEAR(res.placementItems[1].offsetMm - res.placementItems[0].offsetMm, 80.0, 0.25);

        PostProcessAuditReport shortAudit;
        const auto shortNgc = cShort.compileG4Gcode(ResultScope::All, QString(), QStringList(), PostProcessorOptions{}, &shortAudit);
        ASSERT_TRUE(shortNgc.isOk()) << shortNgc.error().toStdString();
        EXPECT_EQ(shortAudit.suppressedIdenticalCutoffs, 3u)
            << "All 3 Start cutoffs of Part 2 (Top, Bottom, Web) must be suppressed without swapping End!";
    }

    // 3. Open-profile OcctSourceCurves::openProfileGeometry with holes on TSteel, HotRolledAngle, HotRolledChannel, CSteel
    {
        for (ProfileType pt : {ProfileType::TSteel, ProfileType::HotRolledAngle, ProfileType::HotRolledChannel, ProfileType::CSteel}) {
            DocumentController cOpenHole;
            PartDrawSpec sp = makeSectionSpec(pt, 220.0, 6.0);
            HoleSpec h;
            h.kind = HoleSpec::Round;
            h.diameter = 10.0;
            h.x = 110.0;
            h.a = (pt == ProfileType::HotRolledAngle) ? 180.0 : 0.0; // Hit flat mold face (+Y Top or -Y Bottom)
            h.through = true;
            sp.holes.push_back(h);
            ASSERT_TRUE(cOpenHole.createStandardPart(sp, &err)) << "ProfileType=" << static_cast<int>(pt) << ": " << err.toStdString();
            const auto &src = cOpenHole.doc().library.back();
            const double perim = src.profile.perimeter();
            int holeCount = 0;
            for (const auto &f : src.features.features) {
                if (!f.isEndCut()) {
                    ++holeCount;
                    for (const auto &p2 : f.boundary2D.points) {
                        EXPECT_GE(p2.y, -1e-2);
                        EXPECT_LE(p2.y, perim + 1e-2);
                    }
                }
            }
            EXPECT_GE(holeCount, 1);
        }
    }

    // 4. Homogeneous second-bar sectionPartId anchor when toggling Part thickness differentiation OFF -> ON
    {
        DocumentController cHomog;
        SystemConfig sys = cHomog.systemConfig();
        sys.partThicknessDifferentiation = false;
        ASSERT_TRUE(cHomog.setSystemConfig(sys, &err)) << err.toStdString();

        ASSERT_TRUE(cHomog.createCircle(50.0, 2800.0, 2.0, &err)) << err.toStdString();
        const std::string p1 = cHomog.doc().library.back().id;
        ASSERT_TRUE(cHomog.setPartDemand(p1, 2));

        ASSERT_TRUE(cHomog.createCircle(50.0, 1500.0, 4.0, &err)) << err.toStdString();
        const std::string p2 = cHomog.doc().library.back().id;
        ASSERT_TRUE(cHomog.setPartDemand(p2, 2));

        ASSERT_TRUE(cHomog.autoNest(NestScope::All, {}, 6000.0, 10.0, 0.0, &err)) << err.toStdString();
        ASSERT_EQ(cHomog.layerProject().results.size(), 2u);
        EXPECT_EQ(cHomog.layerProject().results[0].sectionPartId, p1);
        EXPECT_EQ(cHomog.layerProject().results[1].sectionPartId, p2)
            << "Homogeneous second bar containing only p2 must anchor sectionPartId to p2!";

        sys.partThicknessDifferentiation = true;
        ASSERT_TRUE(cHomog.setSystemConfig(sys, &err)) << err.toStdString();
        EXPECT_TRUE(cHomog.layerProject().results[0].stale.empty());
        EXPECT_TRUE(cHomog.layerProject().results[1].stale.empty())
            << "Homogeneous bar of t=4 parts must NOT become SectionRuleChanged stale when diffThick turns ON!";
    }

    // 5. NestDialog & AutoMergeDialog under SystemUnitMode::Imperial + CircleExpressionMode::Radius
    {
        DocumentController cImp;
        SystemConfig sys = cImp.systemConfig();
        sys.systemUnit = SystemUnitMode::Imperial;
        sys.circleExpression = CircleExpressionMode::Radius;
        ASSERT_TRUE(cImp.setSystemConfig(sys, &err)) << err.toStdString();

        // R = 2 inch (50.8 mm radius => D = 101.6 mm), L = 10 inch (254 mm), t = 0.1 inch (2.54 mm), demand = 3
        ASSERT_TRUE(cImp.createCircle(101.6, 254.0, 2.54, &err)) << err.toStdString();
        ASSERT_TRUE(cImp.setPartDemand(cImp.doc().library.back().id, 3));

        NestDialog nestDlg(cImp, {}, nullptr);
        auto *table = nestDlg.findChild<QTableWidget *>("nestPartsTable");
        ASSERT_NE(table, nullptr);
        ASSERT_EQ(table->rowCount(), 1);
        EXPECT_TRUE(table->item(0, 0)->text().contains("Circle R2")) << table->item(0, 0)->text().toStdString();
        EXPECT_NEAR(table->item(0, 1)->text().toDouble(), 6000.0 / kMmPerInch, 1e-2);

        table->item(0, 1)->setText("100"); // 100 inch = 2540 mm
        auto *gapSpin = nestDlg.findChild<QDoubleSpinBox *>("nestGap");
        ASSERT_NE(gapSpin, nullptr);
        gapSpin->setValue(0.5); // 0.5 inch = 12.7 mm
        nestDlg.findChild<QPushButton *>("nestConfirm")->click();
        ASSERT_EQ(cImp.layerProject().results.size(), 1u);
        EXPECT_NEAR(cImp.layerProject().results[0].stock->lengthMm, 2540.0, 1e-3);
        EXPECT_NEAR(cImp.layerProject().results[0].stock->gapMm, 12.7, 1e-3);

        cImp.setLayerResultContext(cImp.layerProject().results[0].id);
        AutoMergeDialog mergeDlg(cImp, nullptr);
        auto *minLenSpin = mergeDlg.findChild<QDoubleSpinBox *>("minPartLengthMm");
        ASSERT_NE(minLenSpin, nullptr);
        EXPECT_NEAR(minLenSpin->value(), 800.0 / kMmPerInch, 1e-2);
        minLenSpin->setValue(12.0); // 12 inch = 304.8 mm > 254 mm part length!
        mergeDlg.findChild<QPushButton *>("autoMergeConfirm")->click();
        EXPECT_FALSE(cImp.layerProject().results[0].mergeGroups.empty())
            << "AutoMergeDialog in Imperial mode must convert 12 inches -> 304.8 mm and merge 10-inch parts";
    }

    // 6. Wide periodic outer cutout (> 50% tube perimeter) nested-hole containment & INNER_HOLE tier 1 ordering
    {
        DocumentController cWrapNest;
        ASSERT_TRUE(cWrapNest.createCircle(50.0, 220.0, 2.0, &err)) << err.toStdString(); // perim ~= 314.159 mm
        const std::string pId = cWrapNest.doc().library.back().id;

        auto makeRectContour2D = [](double x0, double s0, double x1, double s1) {
            CamTwoDContour ct;
            ct.closed = true;
            ct.layerId = layerId(1);
            ct.isMark = false;
            ct.primitives = {
                makeTwoDLine({x0, s0}, {x1, s0}),
                makeTwoDLine({x1, s0}, {x1, s1}),
                makeTwoDLine({x1, s1}, {x0, s1}),
                makeTwoDLine({x0, s1}, {x0, s0}),
            };
            return ct;
        };
        // Outer spans s in [10, 220] (210 mm > 66% of 314.16 mm); inner sits at s in [185, 200] (|10 - 185| = 175 > perim/2!)
        ASSERT_TRUE(cWrapNest.applyTwoDEdits(
            pId,
            {makeRectContour2D(40.0, 10.0, 160.0, 220.0),
             makeRectContour2D(80.0, 185.0, 110.0, 200.0)},
            {}, &err)) << err.toStdString();

        const auto &feats = cWrapNest.doc().library.back().features.features;
        int outerId = -1, innerParentId = -1;
        for (const auto &f : feats) {
            if (f.isEndCut() || f.boundary2D.points.empty()) continue;
            double minX = f.boundary2D.points.front().x, maxX = minX;
            for (const auto &pt : f.boundary2D.points) {
                minX = std::min(minX, pt.x);
                maxX = std::max(maxX, pt.x);
            }
            if (maxX - minX > 80.0) outerId = f.id;
            else innerParentId = f.parentId;
        }
        EXPECT_GT(outerId, 0);
        EXPECT_EQ(innerParentId, outerId) << "Inner hole inside wide (>50% perim) periodic cutout must resolve parentId!";

        ASSERT_TRUE(cWrapNest.autoNest(NestScope::All, {}, 3000.0, 5.0, 0.0, &err)) << err.toStdString();
        ASSERT_FALSE(cWrapNest.layerProject().results.empty());
        ASSERT_TRUE(cWrapNest.sortResultAlongY(cWrapNest.layerProject().results.front().id, &err)) << err.toStdString();
        PostProcessAuditReport wrapAudit;
        const auto wrapNgc = cWrapNest.compileG4Gcode(ResultScope::All, QString(), QStringList(), PostProcessorOptions{}, &wrapAudit);
        ASSERT_TRUE(wrapNgc.isOk()) << wrapNgc.error().toStdString();
        const QString ngcStr = QString::fromStdString(wrapNgc.value());
        const int idxInner = ngcStr.indexOf("ROLE=INNER_HOLE");
        const int idxOuter = ngcStr.indexOf("ROLE=HOLE");
        EXPECT_GT(idxInner, 0);
        EXPECT_GT(idxOuter, idxInner) << "INNER_HOLE inside wide periodic cutout must cut BEFORE parent HOLE!";
    }
}
