#include <gtest/gtest.h>

#include <QApplication>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include <core/cam_job_assembly.h>
#include <core/cam_job_consumer.h>
#include <core/cam_path_sampling.h>
#include <core/cam_path_scene.h>
#include <core/cam_surface.h>
#include <core/process_differentiation.h>
#include <core/result_scene.h>
#include <core/tolerances.h>
#include <geometry/occt/OcctPartBuilder.h>
#include <geometry/occt/OcctTubeAnalyzer.h>
#include <io/ProjectFile.h>
#include <io/QtAtomicFileStore.h>
#include <ordering/ResultOrderOptimizer.h>
#include <pipeline/CamGeneration.h>
#include <pipeline/PartCorrectionProducer.h>
#include <pipeline/SourceGeometry.h>
#include <postprocessor/custom/CustomPostProcessor.h>
#include <ui/DocumentController.h>
#include <ui/SimulationTrajectory.h>
#include <ui/TubeViewerWidget.h>
#include <ui/ViewPathScene.h>
#include <ui/ViewTools.h>

#ifdef LTC_HAS_OCCT
#include <STEPControl_Writer.hxx>
#endif

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace ltc;

namespace {

PartDrawSpec makeHBeamSmartSpec(double width = 120.0, double height = 120.0,
                                double wall = 8.0, double web = 6.0,
                                double radius = 6.0, double length = 600.0,
                                bool withMiters = true, bool withHoles = true) {
    PartDrawSpec spec;
    spec.profile.type = ProfileType::HBeam;
    spec.profile.width = width;
    spec.profile.height = height;
    spec.profile.wallThickness = wall;
    spec.profile.webThickness = web;
    spec.profile.cornerRadius = radius;
    spec.profile.length = length;
    spec.authoredInSmartDraw = true;

    if (withHoles) {
        SmartBranchHole h1;
        h1.shape = BranchShapeKind::Circle;
        h1.diameterMm = 20.0;
        h1.throughAll = true;
        h1.xMm = 150.0;
        h1.zMm = 32.0;

        SmartBranchHole h2;
        h2.shape = BranchShapeKind::Circle;
        h2.diameterMm = 22.0;
        h2.throughAll = true;
        h2.rxDeg = 90.0; // Web hole
        h2.xMm = 300.0;

        SmartBranchHole h3;
        h3.shape = BranchShapeKind::Rectangle;
        h3.widthMm = 24.0;
        h3.heightMm = 20.0;
        h3.cornerRadiusMm = 3.0;
        h3.throughAll = true;
        h3.xMm = 450.0;
        h3.zMm = -32.0;

        spec.smartFeatures.push_back({"sf-h1", "Flange hole 1", false, h1});
        spec.smartFeatures.push_back({"sf-h2", "Web hole", false, h2});
        spec.smartFeatures.push_back({"sf-h3", "Flange rect", false, h3});
    }
    if (withMiters) {
        SmartPlaneCut leftCut;
        leftCut.cutLeftSide = true;
        leftCut.xMm = 45.0;
        leftCut.ryDeg = 30.0;

        SmartPlaneCut rightCut;
        rightCut.cutLeftSide = false;
        rightCut.xMm = length - 45.0;
        rightCut.ryDeg = -25.0;

        spec.smartFeatures.push_back({"sf-m1", "Left miter", false, leftCut});
        spec.smartFeatures.push_back({"sf-m2", "Right miter", false, rightCut});
    }
    return spec;
}

bool isWebFeature(const CutFeature &f) {
    return !f.sourceCurves.curves.empty() && f.sourceCurves.curves.front().face == CamFace::Web;
}

void verifyWebFilletClimb(const LibraryPart &part, const CamProfile &cp, bool bothEnds) {
    const double r = camOpenWebFilletRadiusMm(cp);
    const double clearance = camOpenWebFilletClearanceMm(cp);
    const double hInner = cp.heightMm * 0.5 - cp.wallMm;
    const double twHalf = effectiveWebThicknessMm(cp) * 0.5;
    int webCutoffsFound = 0;
    for (const auto &f : part.features.features) {
        if (!f.isEndCut() || !isWebFeature(f)) continue;
        ++webCutoffsFound;
        double minY = 1e9, maxY = -1e9, maxZ = -1e9;
        for (const auto &pt : f.boundary3D.points) {
            minY = std::min(minY, pt.y);
            maxY = std::max(maxY, pt.y);
            maxZ = std::max(maxZ, pt.z);
        }
        if (r > 0.0) {
            // Top fillet climbs continuously well past flat tangent (hInner - r) up to hInner - clearance
            EXPECT_GT(maxY, hInner - r + 0.75 * r) << "Web cut stopped short before top R-fillet";
            EXPECT_NEAR(maxY, hInner - clearance, 0.08);
            EXPECT_GT(maxZ, twHalf + 0.5 * r) << "Web cut did not climb curved fillet Z elevation";
            if (bothEnds) {
                EXPECT_LT(minY, -(hInner - r) - 0.75 * r) << "Web cut stopped short before bottom R-fillet";
                EXPECT_NEAR(minY, -(hInner - clearance), 0.08);
            } else {
                // T-steel bottom stem tip is free (reaches -H/2)
                EXPECT_NEAR(minY, -cp.heightMm * 0.5, 0.08);
            }
        } else {
            EXPECT_NEAR(maxY, hInner, 0.08);
            EXPECT_NEAR(maxZ, twHalf, 1e-3);
            if (bothEnds) EXPECT_NEAR(minY, -hInner, 0.08);
        }
    }
    EXPECT_EQ(webCutoffsFound, 2);
}

void verifyPlacementThreePhaseSafeOrder(const TubeDocument &doc, const std::string &resultId) {
    const auto audit = inspectResultCuttingOrderSafety(doc, resultId);
    EXPECT_TRUE(audit.isSafe)
        << "Unsafe order: chuckBeforeInterior=" << audit.chuckEndBeforeInteriorCount
        << " flangeBeforeWeb=" << audit.flangeBeforeWebCount
        << " childAfterParent=" << audit.childAfterParentCount;

    const auto rIt = std::find_if(doc.layerProject.results.begin(), doc.layerProject.results.end(),
                                  [&](const auto &r) { return r.id == resultId; });
    ASSERT_NE(rIt, doc.layerProject.results.end());

    // For every placement, verify strict Phase 1 (Free-end) < Phase 2 (Mark/Hole) < Phase 3 (Chuck-end)
    // and Web BEFORE Flanges on H-beam / T-steel ends.
    for (std::size_t pIdx = 0; pIdx < rIt->placementItems.size(); ++pIdx) {
        const auto &pl = rIt->placementItems[pIdx];
        const auto srcIt = std::find_if(doc.library.begin(), doc.library.end(),
                                        [&](const auto &s) { return s.id == pl.partId; });
        const auto partIt = std::find_if(doc.layerProject.parts.begin(), doc.layerProject.parts.end(),
                                         [&](const auto &p) { return p.id == pl.partId; });
        ASSERT_NE(srcIt, doc.library.end());
        ASSERT_NE(partIt, doc.layerProject.parts.end());

        std::size_t maxFreeIdx = 0;
        bool hasFree = false;
        std::size_t minIntIdx = std::numeric_limits<std::size_t>::max();
        std::size_t maxIntIdx = 0;
        bool hasInt = false;
        std::size_t minChuckIdx = std::numeric_limits<std::size_t>::max();
        bool hasChuck = false;

        std::map<CutoffEnd, std::size_t> maxWebByEnd, minFlangeByEnd;
        const bool disjoint = camIsDisjointOpenProfile(camProfileFor(srcIt->profile, srcIt->seamAngle).kind);

        for (std::size_t idx = 0; idx < rIt->order.size(); ++idx) {
            const std::string prefix = pl.id + "/";
            if (!rIt->order[idx].starts_with(prefix)) continue;
            const std::string lid = rIt->order[idx].substr(prefix.size());
            const auto bIt = std::find_if(partIt->contours.begin(), partIt->contours.end(),
                                          [&](const auto &b) { return b.localId == lid; });
            const auto fIt = std::find_if(srcIt->features.features.begin(), srcIt->features.features.end(),
                                          [&](const auto &f) { return std::to_string(f.id) == lid; });
            ASSERT_NE(bIt, partIt->contours.end());
            ASSERT_NE(fIt, srcIt->features.features.end());

            if (bIt->kind == ContourKind::Cutoff) {
                const bool isFree = (bIt->cutoffEnd != CutoffEnd::Unknown) &&
                                    ((bIt->cutoffEnd == CutoffEnd::End) == pl.flipZ);
                if (isFree) {
                    hasFree = true;
                    maxFreeIdx = std::max(maxFreeIdx, idx);
                } else {
                    hasChuck = true;
                    minChuckIdx = std::min(minChuckIdx, idx);
                }
                if (disjoint) {
                    if (isWebFeature(*fIt)) {
                        maxWebByEnd[bIt->cutoffEnd] = std::max(maxWebByEnd[bIt->cutoffEnd], idx);
                    } else {
                        if (!minFlangeByEnd.contains(bIt->cutoffEnd)) minFlangeByEnd[bIt->cutoffEnd] = idx;
                        else minFlangeByEnd[bIt->cutoffEnd] = std::min(minFlangeByEnd[bIt->cutoffEnd], idx);
                    }
                }
            } else {
                hasInt = true;
                minIntIdx = std::min(minIntIdx, idx);
                maxIntIdx = std::max(maxIntIdx, idx);
            }
        }
        if (hasFree && hasInt) EXPECT_LT(maxFreeIdx, minIntIdx) << "Phase 1 Free-end must precede Phase 2 Holes on " << pl.id;
        if (hasInt && hasChuck) EXPECT_LT(maxIntIdx, minChuckIdx) << "Phase 2 Holes must precede Phase 3 Chuck-end on " << pl.id;
        if (hasFree && hasChuck) EXPECT_LT(maxFreeIdx, minChuckIdx) << "Phase 1 Free-end must precede Phase 3 Chuck-end on " << pl.id;
        for (const auto &[endKey, maxWeb] : maxWebByEnd) {
            if (minFlangeByEnd.contains(endKey)) {
                EXPECT_LT(maxWeb, minFlangeByEnd.at(endKey))
                    << "Web must precede Flanges on placement " << pl.id;
            }
        }
    }
}

} // namespace

TEST(R71HBeamFillet, SmartDrawParametricAndStepWebClimbsFilletContinuouslyAndPasses4Axis) {
    // 1. SmartDraw H-beam 120x120 R=6 with holes + oblique miter cuts
    {
        DocumentController c;
        QString err;
        const auto spec = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 600.0, true, true);
        ASSERT_TRUE(c.createSmartDrawnPart(spec, &err)) << err.toStdString();
        const std::string pid = c.layerWorkspace().partId;
        const auto cp = camProfileFor(c.doc().library.front().profile, c.doc().library.front().seamAngle);
        verifyWebFilletClimb(c.doc().library.front(), cp, true);

        ASSERT_TRUE(c.compileCamPaths(pid, &err)) << err.toStdString();
        const auto paths = c.camPaths(pid);
        ASSERT_NE(paths, nullptr);
        for (const auto &p : paths->paths) {
            for (const auto &seg : p.segments) {
                const auto sampled = sampleCamSegment(paths->profile, seg, p.intent, 50000);
                ASSERT_TRUE(sampled.isOk()) << sampled.error().message;
                for (const auto &sv : sampled.value().nodes) {
                    EXPECT_LT(std::abs(sv.normal.x), 1e-9);
                }
            }
        }

        // Auto anti-collision 4-axis on Web + R-fillet -> 0 collisions in Part Sim
        ContourVectorProfile vecParams;
        vecParams.headName = "BC.BM03E.1002";
        vecParams.followHeightMm = 1.5;
        vecParams.allowanceMm = 2.5;
        ASSERT_TRUE(c.applyAutoAntiCollisionScope(vecParams, false, &err)) << err.toStdString();

        const auto sim = buildPartSimTrajectory(c);
        ASSERT_TRUE(sim.valid);
        EXPECT_EQ(sim.collisionSampleCount, 0) << "Auto anti-collision must clear H-beam R-fillet with 0 collisions";
        for (const auto &smp : sim.samples) {
            EXPECT_LT(std::abs(smp.localNormal.x), 1e-9);
        }
    }

    // 2. Parametric H-beam with begin/end miters
    {
        DocumentController c;
        QString err;
        PartDrawSpec ps;
        ps.profile.type = ProfileType::HBeam;
        ps.profile.width = 100.0;
        ps.profile.height = 100.0;
        ps.profile.wallThickness = 8.0;
        ps.profile.webThickness = 6.0;
        ps.profile.cornerRadius = 5.0;
        ps.profile.length = 300.0;
        ps.beginMiterDeg = 30.0;
        ps.endMiterDeg = 45.0;
        ASSERT_TRUE(c.createStandardPart(ps, &err)) << err.toStdString();
        const std::string pid = c.layerWorkspace().partId;
        verifyWebFilletClimb(c.doc().library.front(), ps.camProfile(), true);
        ASSERT_TRUE(c.compileCamPaths(pid, &err)) << err.toStdString();
    }

#ifdef LTC_HAS_OCCT
    // 3. STEP H-beam with R=6 + miters + web hole
    {
        PartDrawSpec ss;
        ss.profile.type = ProfileType::HBeam;
        ss.profile.width = 120.0;
        ss.profile.height = 120.0;
        ss.profile.wallThickness = 8.0;
        ss.profile.webThickness = 6.0;
        ss.profile.cornerRadius = 6.0;
        ss.profile.length = 320.0;
        ss.beginMiterDeg = 25.0;
        ss.endMiterDeg = 35.0;
        ss.holes = {{HoleSpec::Round, 160.0, 90.0, 14.0, 0.0, 0.0, true}};
        OcctPartBuilder builder;
        OcctTubeAnalyzer analyzer;
        ASSERT_TRUE(builder.buildInto(ss, analyzer).isOk());
        QTemporaryDir dir;
        ASSERT_TRUE(dir.isValid());
        const QString stepPath = dir.filePath("hbeam-r6-miter.step");
        STEPControl_Writer writer;
        ASSERT_EQ(writer.Transfer(analyzer.getNormalizedShape(), STEPControl_AsIs), IFSelect_RetDone);
        ASSERT_EQ(writer.Write(stepPath.toStdString().c_str()), IFSelect_RetDone);

        DocumentController c;
        ImportOptions opts;
        opts.isProfileSteel = true;
        c.importStep(stepPath, opts);
        ASSERT_EQ(c.doc().library.size(), 1u);
        const std::string pid = c.layerWorkspace().partId;
        verifyWebFilletClimb(c.doc().library.front(), camProfileFor(c.doc().library.front().profile), true);
        QString err;
        ASSERT_TRUE(c.compileCamPaths(pid, &err)) << err.toStdString();
    }
#endif
}

TEST(R71HBeamFillet, CompatibilityTSteelChannelAngleMiterAndZeroRadius) {
    // 1. T-steel with R=5 (SmartDraw + miter): top fillet climbs, bottom stem tip stays free at -H/2
    {
        DocumentController c;
        QString err;
        PartDrawSpec ts;
        ts.profile.type = ProfileType::TSteel;
        ts.profile.width = 100.0;
        ts.profile.height = 100.0;
        ts.profile.wallThickness = 8.0;
        ts.profile.webThickness = 6.0;
        ts.profile.cornerRadius = 5.0;
        ts.profile.length = 320.0;
        ts.authoredInSmartDraw = true;
        SmartPlaneCut pc;
        pc.cutLeftSide = false;
        pc.xMm = 290.0;
        pc.ryDeg = -20.0;
        ts.smartFeatures.push_back({"sf-t-miter", "T miter", false, pc});
        ASSERT_TRUE(c.createSmartDrawnPart(ts, &err)) << err.toStdString();
        const std::string pid = c.layerWorkspace().partId;
        verifyWebFilletClimb(c.doc().library.front(), camProfileFor(c.doc().library.front().profile), false);
        ASSERT_TRUE(c.compileCamPaths(pid, &err)) << err.toStdString();

        ContourVectorProfile vecParams;
        vecParams.headName = "BC.BM03E.1002";
        vecParams.followHeightMm = 1.5;
        vecParams.allowanceMm = 2.0;
        ASSERT_TRUE(c.applyAutoAntiCollisionScope(vecParams, false, &err)) << err.toStdString();
        const auto sim = buildPartSimTrajectory(c);
        ASSERT_TRUE(sim.valid);
        EXPECT_EQ(sim.collisionSampleCount, 0);
    }

    // 2. H-beam with R = 0: full flat web [-hInner, +hInner] & no auto Layer 2 root override
    {
        DocumentController c;
        QString err;
        const auto spec0 = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 0.0, 400.0, true, false);
        ASSERT_TRUE(c.createSmartDrawnPart(spec0, &err)) << err.toStdString();
        const std::string pid = c.layerWorkspace().partId;
        verifyWebFilletClimb(c.doc().library.front(), camProfileFor(c.doc().library.front().profile), true);
        ASSERT_TRUE(c.compileCamPaths(pid, &err)) << err.toStdString();
        const auto pres = c.camPathPresentation();
        ASSERT_TRUE(pres.available());
        for (const auto &seg : pres.scene->segments) {
            EXPECT_NE(seg.segmentLayerOverride, layerId(2)) << "R=0 H-beam must not trigger R>0 auto Layer 2 split";
        }
    }

    // 3. Channel & HotRolledAngle with miters remain 100% valid 4-axis
    for (auto pType : {ProfileType::Channel, ProfileType::Angle, ProfileType::HotRolledAngle}) {
        DocumentController c;
        QString err;
        PartDrawSpec ps;
        ps.profile.type = pType;
        ps.profile.width = 80.0;
        ps.profile.height = 60.0;
        ps.profile.wallThickness = 5.0;
        ps.profile.cornerRadius = (pType == ProfileType::Angle) ? 0.0 : 4.0;
        ps.profile.tipRadius = (pType == ProfileType::HotRolledAngle) ? 2.0 : 0.0;
        ps.profile.length = 260.0;
        ps.beginMiterDeg = 20.0;
        ps.endMiterDeg = 30.0;
        ASSERT_TRUE(c.createStandardPart(ps, &err)) << err.toStdString();
        ASSERT_TRUE(c.compileCamPaths(c.layerWorkspace().partId, &err)) << err.toStdString();
    }
}

TEST(R71HBeamFillet, Layer2RootZoneProcessDifferentiationAndThreeCycleLtcpRoundTrip) {
    DocumentController c;
    QString err;
    const auto spec = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 500.0, true, true);
    ASSERT_TRUE(c.createSmartDrawnPart(spec, &err)) << err.toStdString();
    const std::string pid = c.layerWorkspace().partId;

    // Configure distinct Layer 1 vs Layer 2 process params to verify G-code differentiation
    {
        auto edit = c.beginLayerEdit();
        edit.layers[0].feed = "2800";
        edit.layers[0].power = "2200";
        edit.layers[0].pierce = "160";
        edit.layers[1].feed = "1400";
        edit.layers[1].power = "3000";
        edit.layers[1].pierce = "280";
        c.commitLayers(edit);
    }

    // 1. Unsplit H-beam with R=6 automatically tags center L_root = 6 + 2*6 + 2*6 = 30mm (|z| <= 15mm) to Layer 2
    ASSERT_TRUE(c.compileCamPaths(pid, &err)) << err.toStdString();
    auto checkRootHalf = [&](double expectedHalf) {
        const auto pres = c.camPathPresentation();
        ASSERT_TRUE(pres.available());
        int l2Segs = 0;
        double maxAbsZInL2 = 0.0;
        for (const auto &seg : pres.scene->segments) {
            if (seg.rawReference || seg.role != CamPathRole::Cut) continue;
            if (seg.segmentLayerOverride == layerId(2)) {
                ++l2Segs;
                for (const auto &nd : seg.nodes) {
                    maxAbsZInL2 = std::max(maxAbsZInL2, std::abs(nd.position.z));
                }
            }
        }
        EXPECT_GE(l2Segs, 4); // Top + Bottom flanges on both ends
        EXPECT_NEAR(maxAbsZInL2, expectedHalf, 0.25);
    };
    checkRootHalf(15.0);

    // Changing N, x in ProcessLabelsConfig updates L_root = 6 + 3*6 + 2*4 = 32mm (half = 16mm) live!
    auto cfg = c.doc().processLabels;
    cfg.hBeamCustom = true;
    cfg.hBeamCoeffN = 3.0;
    cfg.hBeamExtraXMm = 4.0;
    ASSERT_TRUE(c.setProcessLabels(cfg, &err)) << err.toStdString();
    checkRootHalf(16.0);

    // Nest & verify G-code emits Layer 2 on flange root center with Layer 2 feed/power
    ASSERT_TRUE(c.autoNest(NestScope::All, {}, 3000.0, 2.0, 50.0, &err)) << err.toStdString();
    const std::string resId = c.layerProject().results.front().id;
    PostProcessAuditReport audit;
    const auto gcodeRes = c.compileG4Gcode(
        ResultScope::Current, QString::fromStdString(resId), {}, PostProcessorOptions{}, &audit);
    ASSERT_TRUE(gcodeRes.isOk()) << gcodeRes.error().toStdString();
    EXPECT_TRUE(audit.pureFourAxisXYZA);
    EXPECT_LT(audit.maxAbsLocalNormalX, 1e-9);
    EXPECT_TRUE(gcodeRes.value().find("LAYER=layer-02") != std::string::npos);
    bool sawL2Record = false;
    for (const auto &rec : audit.contourRecords) {
        if (rec.layerId == layerId(2)) {
            sawL2Record = true;
            EXPECT_DOUBLE_EQ(rec.feedMmMin, 1400.0);
            EXPECT_DOUBLE_EQ(rec.powerW, 3000.0);
        }
    }
    EXPECT_TRUE(sawL2Record);

    // 2. Explicit applyProcessDifferentiation + revision integrity + 3-cycle .ltcp round-trip!
    const auto revBefore = c.layerProject().contentRevision;
    const auto epochBefore = c.layerProject().parts.front().epoch;
    ASSERT_TRUE(c.applyProcessDifferentiation(&err)) << err.toStdString();
    EXPECT_EQ(c.layerProject().contentRevision, revBefore + 1);
    EXPECT_EQ(c.layerProject().parts.front().epoch, epochBefore + 1);
    verifyWebFilletClimb(c.doc().library.front(), camProfileFor(c.doc().library.front().profile), true);

    ASSERT_TRUE(c.autoNest(NestScope::All, {}, 3000.0, 2.0, 50.0, &err)) << err.toStdString();
    const auto baseline = c.captureProject();
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    io::QtAtomicFileStore store;
    for (int cycle = 0; cycle < 3; ++cycle) {
        const QString p = dir.filePath(QString("hbeam-l2-cycle-%1.ltcp").arg(cycle));
        ASSERT_TRUE(c.saveProject(p, store, &err)) << err.toStdString();
        ASSERT_TRUE(c.openProject(p, store, &err)) << err.toStdString();
        EXPECT_TRUE(c.lastProjectNotice().isEmpty());
        EXPECT_EQ(c.captureProject().project, baseline.project);
    }
}

TEST(R71SafeOrder, AllFlowsEnforceThreePhaseOrderWebBeforeFlangeAndFlipZ) {
    DocumentController c;
    QString err;
    const auto spec = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 500.0, true, true);
    ASSERT_TRUE(c.createSmartDrawnPart(spec, &err)) << err.toStdString();
    const std::string pid = c.layerWorkspace().partId;
    ASSERT_TRUE(c.setPartDemand(pid, 4));

    // 1. Part Sim: Free-end Start (Web -> Flanges) -> Holes -> Chuck-end End (Web -> Flanges) LAST
    {
        const auto partSim = buildPartSimTrajectory(c);
        ASSERT_TRUE(partSim.valid);
        std::vector<std::string> simKeys;
        for (const auto &smp : partSim.samples) {
            if (smp.role == SimMotionRole::Travel || smp.contourKey.empty()) continue;
            if (simKeys.empty() || simKeys.back() != smp.contourKey) simKeys.push_back(smp.contourKey);
        }
        ASSERT_GE(simKeys.size(), 9u);
        const auto &src = c.doc().library.front();
        const auto &bind = c.layerProject().parts.front();
        auto findKindEndWeb = [&](const std::string &lid) -> std::tuple<ContourKind, CutoffEnd, bool> {
            const auto b = std::find_if(bind.contours.begin(), bind.contours.end(), [&](const auto &x) { return x.localId == lid; });
            const auto f = std::find_if(src.features.features.begin(), src.features.features.end(), [&](const auto &x) { return std::to_string(x.id) == lid; });
            return {b->kind, b->cutoffEnd, isWebFeature(*f)};
        };
        // First 3 contours must be Start cutoff with Web FIRST
        auto [k0, e0, w0] = findKindEndWeb(simKeys[0]);
        EXPECT_EQ(k0, ContourKind::Cutoff);
        EXPECT_EQ(e0, CutoffEnd::Start);
        EXPECT_TRUE(w0) << "Part Sim Phase 1 must start with Web (with R-fillet)";
        // Last 3 contours must be End cutoff with Web BEFORE its two Flanges
        const std::size_t n = simKeys.size();
        auto [kEndWeb, eEndWeb, wEndWeb] = findKindEndWeb(simKeys[n - 3]);
        EXPECT_EQ(kEndWeb, ContourKind::Cutoff);
        EXPECT_EQ(eEndWeb, CutoffEnd::End);
        EXPECT_TRUE(wEndWeb) << "Part Sim Phase 3 Chuck-end must cut Web before Flanges";
        auto [kLast, eLast, wLast] = findKindEndWeb(simKeys[n - 1]);
        EXPECT_EQ(kLast, ContourKind::Cutoff);
        EXPECT_EQ(eLast, CutoffEnd::End);
        EXPECT_FALSE(wLast);
    }

    // 2. Auto Nest -> 3-phase safe order automatically
    ASSERT_TRUE(c.autoNest(NestScope::All, {}, 3000.0, 2.0, 50.0, &err)) << err.toStdString();
    ASSERT_EQ(c.layerProject().results.size(), 1u);
    verifyPlacementThreePhaseSafeOrder(c.doc(), c.layerProject().results.front().id);

    // 3. Advanced Nest (with identical + island co-edge + flipZ nesting)
    {
        NestRequest req;
        req.scope = NestScope::All;
        req.stockRows = {{c.layerProject().parts.front().sectionKey, 3000.0, 10}};
        req.gapMm = 2.0;
        req.reservedTailMm = 50.0;
        req.identicalCommonLine = true;
        req.islandCommonLine = true;
        req.islandToolpath = IslandToolpathMode::TripleCut;
        ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();
        const std::string advId = c.layerProject().results.front().id;
        verifyPlacementThreePhaseSafeOrder(c.doc(), advId);

        // Sort by face preserves 3-phase order + Web before Flange
        ASSERT_TRUE(c.sortResultByFace(advId, 150.0, &err)) << err.toStdString();
        verifyPlacementThreePhaseSafeOrder(c.doc(), advId);

        // Sort along Y preserves Chuck-end LAST + Web before Flange
        ASSERT_TRUE(c.sortResultAlongY(advId, &err)) << err.toStdString();
        EXPECT_TRUE(inspectResultCuttingOrderSafety(c.doc(), advId).isSafe);
    }

    // 4. Manual Place + FlipZ -> immediate 3-phase safe order with Start/End swapped for flipZ!
    {
        ASSERT_TRUE(c.setPartDemand(pid, 6));
        ASSERT_TRUE(c.createManualStock(pid, 3000.0, 2.0, 50.0, &err)) << err.toStdString();
        const std::string manId = c.layerProject().results.back().id;
        ASSERT_TRUE(c.placeManualResult(manId, pid, &err)) << err.toStdString();
        ASSERT_TRUE(c.placeManualResult(manId, pid, &err)) << err.toStdString();
        verifyPlacementThreePhaseSafeOrder(c.doc(), manId);

        const std::string pl0Id = c.layerProject().results.back().placementItems.front().id;
        ASSERT_TRUE(c.flipManualPlacement(manId, pl0Id, &err)) << err.toStdString();
        EXPECT_TRUE(c.layerProject().results.back().placementItems.front().flipZ);
        verifyPlacementThreePhaseSafeOrder(c.doc(), manId);
    }
}

TEST(R71SafeOrder, OpenLegacyTubeJobLtcpAutoRepairsA2WithLogNoticeAndValidGcode) {
    const QString path = QStringLiteral("tube-job.ltcp");
    ASSERT_TRUE(QFileInfo::exists(path)) << "Workspace tube-job.ltcp must exist for r71 verification";

    DocumentController c;
    QStringList notices;
    QObject::connect(&c, &DocumentController::projectNotice, &c,
                     [&](const QString &msg) { notices.push_back(msg); });

    io::QtAtomicFileStore store;
    QString err;
    ASSERT_TRUE(c.openProject(path, store, &err)) << err.toStdString();

    // A2: Auto-repaired unsafe cutting order with clear log notice!
    ASSERT_EQ(notices.size(), 1);
    EXPECT_TRUE(notices.front().contains("A2"));
    EXPECT_TRUE(notices.front().contains("chuck-end-before-hole"));
    EXPECT_TRUE(notices.front().contains("flange-before-web"));
    EXPECT_EQ(c.lastProjectNotice(), notices.front());

    ASSERT_EQ(c.doc().library.size(), 5u);
    ASSERT_EQ(c.layerProject().results.size(), 1u);
    const std::string resId = c.layerProject().results.front().id;
    ASSERT_EQ(c.layerProject().results.front().placementItems.size(), 9u);

    // Every single one of the 9 placements (including placement-1 with flipZ=true!) is now 3-phase safe!
    EXPECT_TRUE(c.layerProject().results.front().placementItems.front().flipZ);
    verifyPlacementThreePhaseSafeOrder(c.doc(), resId);

    // Every one of the 5 H-beam parts climbs R=6mm fillet continuously AND shows Layer 2 on flange center!
    for (const auto &part : c.doc().library) {
        verifyWebFilletClimb(part, camProfileFor(part.profile, part.seamAngle), true);
        ASSERT_TRUE(c.compileCamPaths(part.id, &err)) << err.toStdString();
    }

    // Check Result ViewPathScene has Layer 2 overrides on flange root zones
    c.setLayerResultContext(resId);
    const auto inv = inspectView(c, {});
    const auto vps = inspectViewPaths(c, inv, 1000000);
    ASSERT_TRUE(vps.available()) << vps.unavailable.toStdString();
    int l2PlacedSegs = 0;
    for (const auto &p : vps.paths) {
        for (const auto &seg : p.segments) {
            if (!seg.rawReference && seg.segmentLayerOverride == layerId(2)) ++l2PlacedSegs;
        }
    }
    EXPECT_GE(l2PlacedSegs, 36); // 9 placements * 2 ends * 2 flanges

    // Result Simulation: 0 collisions across all 9 placements (incl. Web + R-fillet) and strict 4-axis!
    const auto sim = buildResultSimTrajectory(c, resId);
    ASSERT_TRUE(sim.valid);
    EXPECT_EQ(sim.collisionSampleCount, 0) << "tube-job.ltcp Result Sim must have 0 head collisions";
    for (const auto &smp : sim.samples) {
        EXPECT_LT(std::abs(smp.localNormal.x), 1e-9);
    }

    // 4-axis G-code compilation: pure XYZA + Layer 2 root zones + chuck-end last!
    PostProcessAuditReport audit;
    const auto gcodeRes = c.compileG4Gcode(
        ResultScope::Current, QString::fromStdString(resId), {}, PostProcessorOptions{}, &audit);
    ASSERT_TRUE(gcodeRes.isOk()) << gcodeRes.error().toStdString();
    EXPECT_TRUE(audit.pureFourAxisXYZA);
    EXPECT_LT(audit.maxAbsLocalNormalX, 1e-9);
    EXPECT_TRUE(gcodeRes.value().find("LAYER=layer-02") != std::string::npos);

    // Saving the repaired tube-job to temp & reopening produces ZERO further mutation/notices!
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString repairedPath = dir.filePath("tube-job-r71-repaired.ltcp");
    ASSERT_TRUE(c.saveProject(repairedPath, store, &err)) << err.toStdString();
    const auto savedProject = c.captureProject().project;

    DocumentController reopened;
    ASSERT_TRUE(reopened.openProject(repairedPath, store, &err)) << err.toStdString();
    EXPECT_TRUE(reopened.lastProjectNotice().isEmpty());
    EXPECT_EQ(reopened.captureProject().project, savedProject);

    // Live QA regression guard: Auto anti-collision on a project with an existing Fresh Result
    // must mark affected results stale ("PartCorrectionChanged") before portable validation,
    // compile Part Sim with 4-axis chuck tilt avoiding flanges and 0 head collisions!
    ContourVectorProfile acParams;
    acParams.headName = "BC.BM03E.1002";
    acParams.followHeightMm = 1.0;
    acParams.allowanceMm = 1.0;
    acParams.deviationDistanceMm = 20.0;
    ASSERT_TRUE(reopened.applyAutoAntiCollisionScope(acParams, false, &err)) << err.toStdString();
    EXPECT_TRUE(reopened.layerProject().results.front().stale.contains("PartCorrectionChanged"));
    const auto acSim = buildPartSimTrajectory(reopened);
    ASSERT_TRUE(acSim.valid);
    EXPECT_EQ(acSim.collisionSampleCount, 0u) << acSim.firstCollisionSummary;
    bool sawWebTiltAvoidance = false;
    for (const auto &smp : acSim.samples) {
        EXPECT_LT(std::abs(smp.localNormal.x), 1e-9);
        if (smp.role == SimMotionRole::Cut && std::abs(smp.localNormal.z) > 0.5 && std::abs(smp.localNormal.y) > 0.02) {
            sawWebTiltAvoidance = true;
        }
    }
    EXPECT_TRUE(sawWebTiltAvoidance) << "Auto anti-collision must tilt chuck (A = 90 deg +/- theta) near H-beam flanges";
}

TEST(R71SafeOrder, ChildBeforeParentMarkXMaxProgressionAndCoEdgePreservation) {
    // 1. Verify child-before-parent + Mark + x_max scanning + A2 safety audit on synthetic nested-hole H-beam
    {
        TubeDocument d;
        LibraryPart src;
        src.id = "hb-nested";
        src.name = "H-beam nested";
        src.profile.type = ProfileType::HBeam;
        src.profile.width = 120.0;
        src.profile.height = 120.0;
        src.profile.wallThickness = 8.0;
        src.profile.webThickness = 6.0;
        src.profile.cornerRadius = 6.0;
        src.profile.length = 400.0;
        const auto cp = camProfileFor(src.profile);
        LayerPart bind;
        bind.id = src.id;
        bind.sectionKey = stockSectionKey(src.profile);

        auto addF = [&](int id, double x0, double x1, CamFace face, ContourKind kind,
                        int parent = -1, CutoffEnd end = CutoffEnd::Unknown) {
            const auto iv = camOpenFaceInterval(cp, face).value();
            const double s = 0.5 * (iv.first + iv.second);
            const Vec3 p0 = evaluateCamSurface(cp, {x0, s}, face).value().position;
            const Vec3 p1 = evaluateCamSurface(cp, {x1, s}, face).value().position;
            CutFeature f;
            f.id = id;
            f.parentId = parent;
            f.type = kind == ContourKind::Mark ? FeatureType::Mark
                   : kind == ContourKind::Cutoff ? FeatureType::StraightEndCut
                                                 : FeatureType::CircularHole;
            f.axialPosition = 0.5 * (x0 + x1);
            f.boundary3D.points = {p0, p1, p1};
            f.sourceCurves.curves.push_back({"k:" + std::to_string(id), "", SourceLine2D{{x0, s}, {x1, s}}, face});
            src.features.features.push_back(std::move(f));
            bind.contours.push_back({std::to_string(id), kind,
                                     kind == ContourKind::Mark ? layerId(8) : layerId(1),
                                     kind != ContourKind::Cutoff, true, end});
        };
        // Start cutoffs (Top=1, Bot=2, Web=3)
        addF(1, 0, 0, CamFace::Top, ContourKind::Cutoff, -1, CutoffEnd::Start);
        addF(2, 0, 0, CamFace::Bottom, ContourKind::Cutoff, -1, CutoffEnd::Start);
        addF(3, 0, 0, CamFace::Web, ContourKind::Cutoff, -1, CutoffEnd::Start);
        // End cutoffs (Top=4, Bot=5, Web=6)
        addF(4, 400, 400, CamFace::Top, ContourKind::Cutoff, -1, CutoffEnd::End);
        addF(5, 400, 400, CamFace::Bottom, ContourKind::Cutoff, -1, CutoffEnd::End);
        addF(6, 400, 400, CamFace::Web, ContourKind::Cutoff, -1, CutoffEnd::End);
        // Mark (id=7) + Nested Parent (id=8) containing Child (id=9) + Elongated far slot (id=10, xMax=320) + Near hole (id=11, xMax=120)
        addF(7, 250, 260, CamFace::Top, ContourKind::Mark);
        addF(8, 200, 240, CamFace::Top, ContourKind::Hole, -1);
        addF(9, 210, 230, CamFace::Top, ContourKind::Hole, 8);
        addF(10, 100, 320, CamFace::Top, ContourKind::Hole, -1); // starts early (100), but xMax=320 (closest to chuck!)
        addF(11, 105, 120, CamFace::Top, ContourKind::Hole, -1); // xMax=120 (must come before id=10!)

        d.library = {src};
        d.layerProject.parts = {bind};
        LayerResult r;
        r.id = "r-nested";
        r.sectionPartId = src.id;
        r.placements = 1;
        r.stock = ResultStock{"hb-stock", 1, 1000.0, 2.0, 50.0, 400.0};
        ResultPlacement pl;
        pl.id = "p0";
        pl.partId = src.id;
        pl.lengthMm = 400.0;
        pl.offsetMm = 0.0;
        for (const auto &c : bind.contours) {
            pl.contourIds.push_back(c.localId);
            r.order.push_back("p0/" + c.localId); // Intentionally unsafe: cutoffs first, parent 8 before child 9, flange before web!
        }
        r.partIds = {src.id};
        r.placementItems = {pl};
        d.layerProject.results = {r};

        const auto unsafeAudit = inspectResultCuttingOrderSafety(d, "r-nested");
        EXPECT_FALSE(unsafeAudit.isSafe);
        EXPECT_GT(unsafeAudit.chuckEndBeforeInteriorCount, 0);
        EXPECT_GT(unsafeAudit.flangeBeforeWebCount, 0);
        EXPECT_GT(unsafeAudit.childAfterParentCount, 0);

        std::string errMsg;
        const auto plan = sortResultPhysicallySafe(d, "r-nested", std::nullopt, &errMsg);
        ASSERT_TRUE(plan.has_value()) << errMsg;
        d.layerProject.results[0].order = plan->order;
        EXPECT_TRUE(inspectResultCuttingOrderSafety(d, "r-nested").isSafe);

        const auto posOf = [&](const std::string &id) {
            return static_cast<std::size_t>(std::find(plan->order.begin(), plan->order.end(), "p0/" + id) - plan->order.begin());
        };
        // Phase 1: Start Web (3) before Start Flanges (1, 2)
        EXPECT_EQ(posOf("3"), 0u);
        EXPECT_LT(posOf("3"), posOf("1"));
        EXPECT_LT(posOf("3"), posOf("2"));
        // Phase 2: Mark (7) & Holes strictly after Start cutoffs and before End cutoffs
        EXPECT_GT(posOf("7"), posOf("2"));
        // Child (9) strictly BEFORE Parent (8)!
        EXPECT_LT(posOf("9"), posOf("8"));
        // Near hole xMax=120 (11) strictly BEFORE elongated slot xMax=320 (10)!
        EXPECT_LT(posOf("11"), posOf("10"));
        // Phase 3 (LAST): End Web (6) before End Flanges (4, 5), all strictly AFTER every interior hole
        EXPECT_GT(posOf("6"), posOf("10"));
        EXPECT_LT(posOf("6"), posOf("4"));
        EXPECT_LT(posOf("6"), posOf("5"));
    }

    // 2. Identical Co-Edge preservation on straight-end H-beam (R=6) with safe 3-phase ordering
    {
        DocumentController c;
        QString err;
        const auto spec = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 400.0, false, true);
        ASSERT_TRUE(c.createSmartDrawnPart(spec, &err)) << err.toStdString();
        const std::string pid = c.layerWorkspace().partId;
        ASSERT_TRUE(c.setPartDemand(pid, 3));

        NestRequest req;
        req.scope = NestScope::All;
        req.stockRows = {{c.layerProject().parts.front().sectionKey, 3000.0, 10}};
        req.gapMm = 2.0;
        req.reservedTailMm = 50.0;
        req.identicalCommonLine = true;
        ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();
        const auto &res = c.layerProject().results.front();
        ASSERT_EQ(res.placementItems.size(), 3u);
        EXPECT_TRUE(res.placementItems[1].coEdgeWithPrev);
        EXPECT_TRUE(res.placementItems[2].coEdgeWithPrev);
        verifyPlacementThreePhaseSafeOrder(c.doc(), res.id);

        // Verify G-code suppresses shared facing cutoffs cleanly (no double-cut!)
        PostProcessAuditReport audit;
        const auto gcodeRes = c.compileG4Gcode(
            ResultScope::Current, QString::fromStdString(res.id), {}, PostProcessorOptions{}, &audit);
        ASSERT_TRUE(gcodeRes.isOk()) << gcodeRes.error().toStdString();
        EXPECT_GE(audit.suppressedIdenticalCutoffs, 6u); // 2 shared joins * 3 H-beam faces
        EXPECT_TRUE(audit.pureFourAxisXYZA);
        EXPECT_LT(audit.maxAbsLocalNormalX, 1e-9);
    }
}

TEST(R71Adversarial, FlangeHoleGrazingFilletWebHoleNearRootExtremeRadiusMiterAndObstacleCheck) {
    // 1A. SmartDraw H-beam 120x120 R=6 with vertical flange through-hole grazing/breaking the R-fillet cylinder
    // Flange inner wall starts at z = tw/2 + R = 9; hole D=16 at z=10 spans z in [2, 18] across the fillet [3, 9]!
    {
        DocumentController c;
        QString err;
        auto spec = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 450.0, true, false);
        SmartBranchHole grazeHole;
        grazeHole.shape = BranchShapeKind::Circle;
        grazeHole.diameterMm = 16.0;
        grazeHole.throughAll = false;
        grazeHole.extrusionLengthMm = 11.0; // penetrates 8mm top flange + R=6 fillet root (y in [49, 60]) without slicing flat web
        grazeHole.xMm = 225.0;
        grazeHole.zMm = 10.0; // spans z in [2, 18], breaking across top R-fillet cylinder [3, 9]
        spec.smartFeatures.push_back({"sf-flange-graze", "Flange hole grazing R-fillet", false, grazeHole});

        ASSERT_TRUE(c.createSmartDrawnPart(spec, &err)) << "Flange hole grazing R-fillet failed: " << err.toStdString();
        const std::string pid = c.layerWorkspace().partId;
        verifyWebFilletClimb(c.doc().library.front(), camProfileFor(c.doc().library.front().profile), true);
        ASSERT_TRUE(c.compileCamPaths(pid, &err)) << err.toStdString();

        ContourVectorProfile vecParams;
        vecParams.headName = "BC.BM03E.1002";
        vecParams.followHeightMm = 1.5;
        vecParams.allowanceMm = 2.0;
        ASSERT_TRUE(c.applyAutoAntiCollisionScope(vecParams, false, &err)) << err.toStdString();
        const auto sim = buildPartSimTrajectory(c);
        ASSERT_TRUE(sim.valid);
        EXPECT_EQ(sim.collisionSampleCount, 0u) << sim.firstCollisionSummary;
        for (const auto &smp : sim.samples) EXPECT_LT(std::abs(smp.localNormal.x), 1e-9);

#ifdef LTC_HAS_OCCT
        // 1B. STEP round-trip of the SAME H-beam with flange hole grazing R-fillet + miters!
        std::string bErr;
        const TopoDS_Shape solid = OcctPartBuilder::buildSolidShape(spec, bErr);
        ASSERT_FALSE(solid.IsNull()) << bErr;
        QTemporaryDir dir;
        ASSERT_TRUE(dir.isValid());
        const QString stepPath = dir.filePath("hbeam-r6-flange-graze.step");
        STEPControl_Writer writer;
        ASSERT_EQ(writer.Transfer(solid, STEPControl_AsIs), IFSelect_RetDone);
        ASSERT_EQ(writer.Write(stepPath.toStdString().c_str()), IFSelect_RetDone);

        DocumentController cStep;
        ImportOptions opts;
        opts.isProfileSteel = true;
        cStep.importStep(stepPath, opts);
        ASSERT_EQ(cStep.doc().library.size(), 1u) << "STEP import failed when flange hole grazes R-fillet";
        verifyWebFilletClimb(cStep.doc().library.front(), camProfileFor(cStep.doc().library.front().profile), true);
        ASSERT_TRUE(cStep.compileCamPaths(cStep.layerWorkspace().partId, &err)) << err.toStdString();
#endif
    }

    // 1C. Web hole climbing legally into R-fillet (y in [31, 49] < activeHi=51.298) vs encroaching past activeHi (y in [32, 52])
    {
        DocumentController cOk;
        QString err;
        auto specOk = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 450.0, true, false);
        SmartBranchHole webNear;
        webNear.shape = BranchShapeKind::Circle;
        webNear.diameterMm = 18.0;
        webNear.throughAll = true;
        webNear.rxDeg = 90.0;
        webNear.xMm = 225.0;
        webNear.zMm = 40.0; // rotated 90 deg -> y = 40, spans [31, 49] inside top fillet [46, 51.298]
        specOk.smartFeatures.push_back({"sf-web-near", "Web hole near fillet", false, webNear});
        ASSERT_TRUE(cOk.createSmartDrawnPart(specOk, &err)) << err.toStdString();
        ASSERT_TRUE(cOk.compileCamPaths(cOk.layerWorkspace().partId, &err)) << err.toStdString();

        // Encroaching web hole reaching y = 51.8 > activeHi = 51.298:
        // Must NEVER admit uncompilable broken geometry (either compile succeeds OR creation fails closed cleanly).
        DocumentController cClip;
        auto specClip = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 450.0, false, false);
        SmartBranchHole webEncroach = webNear;
        webEncroach.diameterMm = 18.0;
        webEncroach.zMm = 42.8; // spans y in [33.8, 51.8], crosses activeHi=51.298
        specClip.smartFeatures.push_back({"sf-web-encroach", "Web hole encroaching clearance", false, webEncroach});
        if (cClip.createSmartDrawnPart(specClip, &err)) {
            EXPECT_TRUE(cClip.compileCamPaths(cClip.layerWorkspace().partId, &err))
                << "Admitted web hole broke CAM path continuity: " << err.toStdString();
        }
    }

    // 1D. Extreme R near 0.48 * min(flangeLeg, webSpan) + steep 45 deg miters
    {
        DocumentController c;
        QString err;
        // H120x120 t=8 tw=6 -> flangeLeg=57, webSpan=104, 0.48*57=27.36 -> R=26.0!
        auto spec = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 26.0, 600.0, false, false);
        SmartPlaneCut leftCut;
        leftCut.cutLeftSide = true;
        leftCut.xMm = 90.0;
        leftCut.ryDeg = 45.0;
        SmartPlaneCut rightCut;
        rightCut.cutLeftSide = false;
        rightCut.xMm = 510.0;
        rightCut.ryDeg = -45.0;
        spec.smartFeatures.push_back({"sf-m45-l", "Left 45", false, leftCut});
        spec.smartFeatures.push_back({"sf-m45-r", "Right 45", false, rightCut});

        ASSERT_TRUE(c.createSmartDrawnPart(spec, &err)) << err.toStdString();
        const std::string pid = c.layerWorkspace().partId;
        verifyWebFilletClimb(c.doc().library.front(), camProfileFor(c.doc().library.front().profile), true);
        ASSERT_TRUE(c.compileCamPaths(pid, &err)) << err.toStdString();

        ContourVectorProfile vecParams;
        vecParams.headName = "BC.BM03E.1002";
        vecParams.followHeightMm = 1.5;
        vecParams.allowanceMm = 1.0;
        ASSERT_TRUE(c.applyAutoAntiCollisionScope(vecParams, false, &err)) << err.toStdString();
        const auto sim = buildPartSimTrajectory(c);
        ASSERT_TRUE(sim.valid);
        EXPECT_EQ(sim.collisionSampleCount, 0u) << sim.firstCollisionSummary;
        for (const auto &smp : sim.samples) EXPECT_LT(std::abs(smp.localNormal.x), 1e-9);
    }

    // 1E. Oversized R clipped to sharp corner by OCCT 0.48 rule: obstacle check MUST NOT leave phantom gap!
    {
        CamProfile p;
        p.kind = CamProfileKind::HBeam;
        p.widthMm = 60.0;
        p.heightMm = 100.0;
        p.wallMm = 8.0;
        p.webThicknessMm = 6.0;
        p.cornerRadiusMm = 14.0; // flangeLeg=27, 0.48*27=12.96 -> OCCT builds SHARP inner corner (effective R=0)!
        p.lengthMm = 300.0;
        ASSERT_DOUBLE_EQ(camOpenWebFilletRadiusMm(p), 0.0);
        const auto head = builtinCuttingHeadPresets().front();
        // Surface point on flat web near inner top flange (y=41, z=3), vertical head n=(0,0,1) passes through
        // z in [3+1+2, 3+1+14] = [6, 18] right across y=42 where solid top flange inner wall exists from z=3 to z=30!
        std::string detail;
        EXPECT_TRUE(checkCuttingHeadObstacleCollision(p, head, {150.0, 41.0, 3.0}, {0.0, 0.0, 1.0}, 1.0, 0.0, 1.0, &detail))
            << "Obstacle check missed solid flange inner wall due to unclipped cornerRadiusMm!";
    }
}

TEST(R71Adversarial, PartCorrectionNoOpAndMixedFreshLockedResults) {
    DocumentController c;
    QString err;
    // Part 1: H-beam 120x120 R=6 with long slot on flange (for PC-09, PC-02, PC-03, PC-12, PC-13)
    auto hbSpec = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 500.0, false, false);
    SmartBranchHole longSlot;
    longSlot.shape = BranchShapeKind::Rectangle;
    longSlot.widthMm = 120.0;
    longSlot.heightMm = 14.0;
    longSlot.throughAll = false;
    longSlot.xMm = 250.0;
    longSlot.zMm = 34.0;
    hbSpec.smartFeatures.push_back({"sf-slot", "Long flange slot", false, longSlot});
    ASSERT_TRUE(c.createSmartDrawnPart(hbSpec, &err)) << err.toStdString();
    const std::string pH = c.layerWorkspace().partId;

    // Part 2: Rectangle 60x40 R=5 (placed in a LOCKED result)
    PartDrawSpec rectSpec;
    rectSpec.profile.type = ProfileType::Rectangular;
    rectSpec.profile.width = 60.0;
    rectSpec.profile.height = 40.0;
    rectSpec.profile.wallThickness = 2.0;
    rectSpec.profile.cornerRadius = 5.0;
    rectSpec.profile.length = 300.0;
    ASSERT_TRUE(c.createStandardPart(rectSpec, &err)) << err.toStdString();
    const std::string pRect = c.layerWorkspace().partId;

    // Create 2 results: resH (Fresh, unlocked) and resRect (Fresh, LOCKED)
    ASSERT_TRUE(c.setPartDemand(pH, 2));
    ASSERT_TRUE(c.createManualStock(pH, 2000.0, 2.0, 50.0, &err)) << err.toStdString();
    const std::string resH = c.layerProject().results.back().id;
    ASSERT_TRUE(c.placeManualResult(resH, pH, &err)) << err.toStdString();

    ASSERT_TRUE(c.createManualStock(pRect, 2000.0, 2.0, 50.0, &err)) << err.toStdString();
    const std::string resRect = c.layerProject().results.back().id;
    ASSERT_TRUE(c.placeManualResult(resRect, pRect, &err)) << err.toStdString();
    ASSERT_TRUE(c.setResultLocked(resRect, true, &err)) << err.toStdString();

    auto findRes = [&](const std::string &rid) -> const LayerResult & {
        return *std::find_if(c.layerProject().results.begin(), c.layerProject().results.end(),
                             [&](const auto &r) { return r.id == rid; });
    };

    // 1. Locked result MUST block PC-01, PC-02, PC-03, PC-12 on pRect with zero mutation
    ASSERT_TRUE(c.activatePart(pRect));
    const auto snapLocked = c.captureProject().project;
    {
        PartCorrectionStep rAdj;
        rAdj.kind = PartCorrectionOpKind::RCornerAdjust;
        rAdj.targetCornerRadiusMm = 3.0;
        EXPECT_FALSE(c.applyPartCorrectionToCurrentPart(rAdj, &err));
        PartCorrectionStep mir;
        mir.kind = PartCorrectionOpKind::MirrorYoz;
        EXPECT_FALSE(c.applyPartCorrectionToCurrentPart(mir, &err));
        PartCorrectionStep rot;
        rot.kind = PartCorrectionOpKind::RotateSection;
        rot.rotateAngleDeg = 180.0;
        EXPECT_FALSE(c.applyPartCorrectionToCurrentPart(rot, &err));
        ContourVectorProfile ac;
        ac.headName = "BC.BM03E.1002";
        ac.followHeightMm = 1.0;
        ac.allowanceMm = 1.0;
        EXPECT_FALSE(c.applyAutoAntiCollisionScope(ac, false, &err));
        EXPECT_EQ(c.captureProject().project, snapLocked);
    }

    // 2. Activate pH (in unlocked Fresh resH, NOT in locked resRect): PC-12 succeeds & marks ONLY resH stale!
    ASSERT_TRUE(c.activatePart(pH));
    ContourVectorProfile ac;
    ac.headName = "BC.BM03E.1002";
    ac.followHeightMm = 1.5;
    ac.allowanceMm = 2.0;
    ac.deviationDistanceMm = 20.0;
    ASSERT_TRUE(c.applyAutoAntiCollisionScope(ac, false, &err)) << err.toStdString();
    EXPECT_TRUE(findRes(resH).stale.contains("PartCorrectionChanged"));
    EXPECT_TRUE(findRes(resRect).stale.empty());

    // Create a fresh result resH2 for pH, then re-apply IDENTICAL PC-12 AutoAntiCollision -> TRUE NO-OP!
    ASSERT_TRUE(c.createManualStock(pH, 2000.0, 2.0, 50.0, &err)) << err.toStdString();
    const std::string resH2 = c.layerProject().results.back().id;
    ASSERT_TRUE(c.placeManualResult(resH2, pH, &err)) << err.toStdString();
    ASSERT_TRUE(findRes(resH2).stale.empty());

    const auto revBeforeNoOp = c.layerProject().contentRevision;
    const auto epochBeforeNoOp = c.layerProject().parts[0].epoch;
    const auto pcCountBeforeNoOp = c.doc().library[0].geometry.partCorrections.size();
    ASSERT_TRUE(c.applyAutoAntiCollisionScope(ac, false, &err)) << err.toStdString();
    EXPECT_EQ(c.layerProject().contentRevision, revBeforeNoOp) << "Identical AutoAntiCollision re-apply must be a no-op";
    EXPECT_EQ(c.layerProject().parts[0].epoch, epochBeforeNoOp);
    EXPECT_EQ(c.doc().library[0].geometry.partCorrections.size(), pcCountBeforeNoOp);
    EXPECT_TRUE(findRes(resH2).stale.empty()) << "No-op AutoAntiCollision must NOT mark Fresh Result stale!";

    // Re-applying identical PC-13 ManualContourVector must also be a true no-op!
    PartCorrectionStep manualNoOp;
    manualNoOp.kind = PartCorrectionOpKind::ManualContourVector;
    manualNoOp.vectorProfile = *c.doc().library[0].geometry.contourVectors;
    bool wasNoOp = false;
    ASSERT_TRUE(c.applyPartCorrectionToCurrentPart(manualNoOp, &err, &wasNoOp)) << err.toStdString();
    EXPECT_TRUE(wasNoOp) << "Identical ManualContourVector must report outNoOp=true";
    EXPECT_EQ(c.layerProject().contentRevision, revBeforeNoOp);
    EXPECT_TRUE(findRes(resH2).stale.empty());

    // 3. PC-02 Mirror, PC-03 Rotate, PC-09 SplitLongHole on pH with Fresh resH2 & unrelated Locked resRect!
    PartCorrectionStep mir;
    mir.kind = PartCorrectionOpKind::MirrorYoz;
    ASSERT_TRUE(c.applyPartCorrectionToCurrentPart(mir, &err)) << err.toStdString();
    EXPECT_TRUE(findRes(resH2).stale.contains("PartCorrectionChanged"));
    EXPECT_TRUE(findRes(resRect).stale.empty());

    PartCorrectionStep rot;
    rot.kind = PartCorrectionOpKind::RotateSection;
    rot.rotateAngleDeg = 180.0;
    ASSERT_TRUE(c.applyPartCorrectionToCurrentPart(rot, &err)) << err.toStdString();
    EXPECT_TRUE(findRes(resRect).stale.empty());

    DocumentController::SplitLongHoleScopeRequest splitReq;
    splitReq.applyCurrentDisplayed = true;
    splitReq.currentAll = true;
    splitReq.equalParts = true;
    splitReq.segmentLengthMm = 40.0;
    ASSERT_TRUE(c.applySplitLongHoleScopes(splitReq, &err)) << err.toStdString();
    EXPECT_TRUE(findRes(resRect).stale.empty());
}

TEST(R71Adversarial, Layer2ProcessLabelsColorIntentAndUndoSync) {
    DocumentController c;
    QString err;
    const auto spec = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 500.0, false, false);
    ASSERT_TRUE(c.createSmartDrawnPart(spec, &err)) << err.toStdString();
    const std::string pid = c.layerWorkspace().partId;
    ASSERT_TRUE(c.compileCamPaths(pid, &err)) << err.toStdString();

    auto measureRootHalfZ = [&]() -> std::pair<int, double> {
        const auto pres = c.camPathPresentation();
        if (!pres.available()) return {0, 0.0};
        int cnt = 0;
        double maxZ = 0.0;
        for (const auto &seg : pres.scene->segments) {
            if (seg.rawReference || seg.role != CamPathRole::Cut) continue;
            if (seg.segmentLayerOverride == layerId(2)) {
                ++cnt;
                for (const auto &nd : seg.nodes) maxZ = std::max(maxZ, std::abs(nd.position.z));
            }
        }
        return {cnt, maxZ};
    };

    // Baseline default L_root = 6 + 2*6 + 2*6 = 30mm (half = 15mm)
    {
        const auto [cnt, hz] = measureRootHalfZ();
        EXPECT_GE(cnt, 4);
        EXPECT_NEAR(hz, 15.0, 0.25);
    }

    // 1. Edit Layer 1 color (#00CC66) & Layer 2 color (#00BFFF) -> camPathPresentation() MUST reflect new Layer 2 color!
    {
        auto edit = c.beginLayerEdit();
        edit.layers[0].color = "#00CC66";
        edit.layers[1].color = "#00BFFF";
        c.commitLayers(edit);
        ASSERT_TRUE(c.compileCamPaths(pid, &err)) << err.toStdString();
        const auto pres = c.camPathPresentation();
        ASSERT_TRUE(pres.available());
        EXPECT_EQ(pres.scene->layers[1].color, "#00BFFF")
            << "Cached presentationScene_ must update when Layer 2 color changes!";
    }

    // 2. Edit ProcessLabelsConfig (N=3, x=4 -> half=16mm), then UNDO -> presentationScene_ MUST revert to 15mm!
    {
        auto cfg = c.doc().processLabels;
        cfg.hBeamCustom = true;
        cfg.hBeamCoeffN = 3.0;
        cfg.hBeamExtraXMm = 4.0;
        ASSERT_TRUE(c.setProcessLabels(cfg, &err)) << err.toStdString();
        EXPECT_NEAR(measureRootHalfZ().second, 16.0, 0.25);

        ASSERT_TRUE(c.undo(&err)) << err.toStdString();
        EXPECT_NEAR(measureRootHalfZ().second, 15.0, 0.25)
            << "Undo of setProcessLabels left stale presentationScene_ cache!";
    }

    // 2B. Verify TubeViewerWidget::applyHBeamRootLayer2VisualSplit does not leak toolpathShapes on repeated refresh calls!
    {
        TubeViewerWidget viewer;
        viewer.resize(400, 300);
        viewer.show();
        QApplication::processEvents();
        viewer.displayFeatureBoundaries(c.doc().features);
        std::map<int, QColor> cols;
        std::set<int> l1Ids;
        for (const auto &f : c.doc().features.features) {
            cols[f.id] = QColor("#00CC66");
            l1Ids.insert(f.id);
        }
        viewer.setSourceLayerColors(cols);
        viewer.applyHBeamRootLayer2VisualSplit(
            c.doc().profile, c.doc().features, cols, c.doc().processLabels, l1Ids, QColor("#00BFFF"));
        const int countAfterFirst = viewer.simulationDiagnostics().value("toolpathShapeCount").toInt();
        for (int rep = 0; rep < 6; ++rep) {
            viewer.setSourceLayerColors(cols);
            viewer.applyHBeamRootLayer2VisualSplit(
                c.doc().profile, c.doc().features, cols, c.doc().processLabels, l1Ids,
                rep % 2 == 0 ? QColor("#00BFFF") : QColor("#FFFF00"));
        }
        const int countAfterRepeated = viewer.simulationDiagnostics().value("toolpathShapeCount").toInt();
        EXPECT_EQ(countAfterRepeated, countAfterFirst)
            << "Repeated applyHBeamRootLayer2VisualSplit calls leaked toolpathShapes slots!";
    }

    // 3. Change Layer 2 intent to Engrave -> auto Layer 2 root override must turn OFF across CamPathScene & G-code!
    ASSERT_TRUE(c.autoNest(NestScope::All, {}, 2000.0, 2.0, 50.0, &err)) << err.toStdString();
    const std::string resId = c.layerProject().results.front().id;
    {
        auto edit = c.beginLayerEdit();
        edit.layers[1].intent = LayerIntent::Engrave;
        c.commitLayers(edit);
        ASSERT_TRUE(c.compileCamPaths(pid, &err)) << err.toStdString();
        EXPECT_EQ(measureRootHalfZ().first, 0);

        // Rebuild result fresh so G-code can compile with updated Layer 2 Engrave intent
        ASSERT_TRUE(c.autoNest(NestScope::All, {}, 2000.0, 2.0, 50.0, &err)) << err.toStdString();
        const std::string resEngr = c.layerProject().results.front().id;
        PostProcessAuditReport audit;
        const auto gcodeRes = c.compileG4Gcode(
            ResultScope::Current, QString::fromStdString(resEngr), {}, PostProcessorOptions{}, &audit);
        ASSERT_TRUE(gcodeRes.isOk()) << gcodeRes.error().toStdString();
        EXPECT_EQ(gcodeRes.value().find("LAYER=layer-02"), std::string::npos);
    }
}

TEST(R71Adversarial, TSteelAndHBeamIslandCoEdgeTripleAndChainingCutAndFlipZ) {
    // 1. T-steel R=5: flipZ must be rejected, Island Co-edge TripleCut & ChainingCut must pass safe order + Sim + G-code
    for (auto mode : {IslandToolpathMode::TripleCut, IslandToolpathMode::ChainingCut}) {
        DocumentController c;
        QString err;
        PartDrawSpec tsA;
        tsA.profile.type = ProfileType::TSteel;
        tsA.profile.width = 100.0;
        tsA.profile.height = 100.0;
        tsA.profile.wallThickness = 8.0;
        tsA.profile.webThickness = 6.0;
        tsA.profile.cornerRadius = 5.0;
        tsA.profile.length = 300.0;
        tsA.authoredInSmartDraw = true;
        ASSERT_TRUE(c.createSmartDrawnPart(tsA, &err)) << err.toStdString();
        const std::string idA = c.layerWorkspace().partId;

        PartDrawSpec tsB = tsA;
        SmartPlaneCut rightMiter;
        rightMiter.cutLeftSide = true;
        rightMiter.xMm = 30.0;
        rightMiter.ryDeg = 20.0; // Mitered left end touches straight right end of tsA along partial flange/web -> Island co-edge!
        tsB.smartFeatures.push_back({"sf-t-isl-m", "Left miter", false, rightMiter});
        ASSERT_TRUE(c.createSmartDrawnPart(tsB, &err)) << err.toStdString();
        const std::string idB = c.layerWorkspace().partId;

        ContourVectorProfile ac;
        ac.headName = "BC.BM03E.1002";
        ac.followHeightMm = 1.5;
        ac.allowanceMm = 1.5;
        ASSERT_TRUE(c.applyAutoAntiCollisionScope(ac, true, &err)) << err.toStdString();

        ASSERT_TRUE(c.createManualStock(idA, 2000.0, 2.0, 50.0, &err, 1, true, true, false, mode)) << err.toStdString();
        const std::string rid = c.layerProject().results.back().id;
        ASSERT_TRUE(c.placeManualResult(rid, idA, &err)) << err.toStdString();
        ASSERT_TRUE(c.placeManualResult(rid, idB, &err)) << err.toStdString();

        // T-steel flipZ is asymmetric and must fail closed
        EXPECT_FALSE(c.flipManualPlacement(rid, c.layerProject().results.back().placementItems.front().id, &err));

        verifyPlacementThreePhaseSafeOrder(c.doc(), rid);
        const auto sim = buildResultSimTrajectory(c, rid);
        ASSERT_TRUE(sim.valid);
        EXPECT_EQ(sim.collisionSampleCount, 0u) << sim.firstCollisionSummary;
        for (const auto &smp : sim.samples) EXPECT_LT(std::abs(smp.localNormal.x), 1e-9);

        PostProcessAuditReport audit;
        const auto gcodeRes = c.compileG4Gcode(ResultScope::Current, QString::fromStdString(rid), {}, PostProcessorOptions{}, &audit);
        ASSERT_TRUE(gcodeRes.isOk()) << gcodeRes.error().toStdString();
        EXPECT_TRUE(audit.pureFourAxisNoTilt);
        EXPECT_LT(audit.maxAbsLocalNormalX, 1e-9);
        EXPECT_TRUE(gcodeRes.value().find("LAYER=layer-02") != std::string::npos);
    }

    // 2. H-beam R=6 with flipZ=true + Island Co-edge TripleCut & ChainingCut
    for (auto mode : {IslandToolpathMode::TripleCut, IslandToolpathMode::ChainingCut}) {
        DocumentController c;
        QString err;
        auto hbA = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 400.0, false, true);
        ASSERT_TRUE(c.createSmartDrawnPart(hbA, &err)) << err.toStdString();
        const std::string idA = c.layerWorkspace().partId;

        auto hbB = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 400.0, true, true);
        ASSERT_TRUE(c.createSmartDrawnPart(hbB, &err)) << err.toStdString();
        const std::string idB = c.layerWorkspace().partId;

        ContourVectorProfile ac;
        ac.headName = "BC.BM03E.1002";
        ac.followHeightMm = 1.5;
        ac.allowanceMm = 1.5;
        ASSERT_TRUE(c.applyAutoAntiCollisionScope(ac, true, &err)) << err.toStdString();

        ASSERT_TRUE(c.createManualStock(idA, 2000.0, 2.0, 50.0, &err, 1, true, true, false, mode)) << err.toStdString();
        const std::string rid = c.layerProject().results.back().id;
        ASSERT_TRUE(c.placeManualResult(rid, idA, &err)) << err.toStdString();
        ASSERT_TRUE(c.placeManualResult(rid, idB, &err)) << err.toStdString();
        ASSERT_TRUE(c.flipManualPlacement(rid, c.layerProject().results.back().placementItems.back().id, &err)) << err.toStdString();

        verifyPlacementThreePhaseSafeOrder(c.doc(), rid);
        const auto sim = buildResultSimTrajectory(c, rid);
        ASSERT_TRUE(sim.valid);
        EXPECT_EQ(sim.collisionSampleCount, 0u) << sim.firstCollisionSummary;
        for (const auto &smp : sim.samples) EXPECT_LT(std::abs(smp.localNormal.x), 1e-9);

        PostProcessAuditReport audit;
        const auto gcodeRes = c.compileG4Gcode(ResultScope::Current, QString::fromStdString(rid), {}, PostProcessorOptions{}, &audit);
        ASSERT_TRUE(gcodeRes.isOk()) << gcodeRes.error().toStdString();
        EXPECT_TRUE(audit.pureFourAxisNoTilt);
        EXPECT_LT(audit.maxAbsLocalNormalX, 1e-9);
        EXPECT_TRUE(gcodeRes.value().find("LAYER=layer-02") != std::string::npos);
    }
}

TEST(R71Adversarial, FlangeHoleGrazingFilletCylinderAndSteepMiterSmartDrawAndStep) {
    // 1. SmartDraw H-beam 120x120 R=6 with steep miters (45/-50 deg) and vertical flange bolt hole
    //    centered at z=15, D=20 (z in [5,25]: clears flat web z=3, stays inside flange [-60,60],
    //    and grazes +Z root fillet cylinder z in [3,9] across its inner flange tangent boundary!)
    {
        PartDrawSpec spec = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 500.0, false, false);
        SmartBranchHole flangeBolt;
        flangeBolt.shape = BranchShapeKind::Circle;
        flangeBolt.diameterMm = 20.0;
        flangeBolt.throughAll = true;
        flangeBolt.xMm = 250.0;
        flangeBolt.zMm = 15.0; // inner edge z=5 < tw/2+R=9, clears flat web z=3!

        SmartPlaneCut steepL;
        steepL.cutLeftSide = true;
        steepL.xMm = 70.0;
        steepL.ryDeg = 45.0;

        SmartPlaneCut steepR;
        steepR.cutLeftSide = false;
        steepR.xMm = 430.0;
        steepR.ryDeg = -50.0;

        spec.smartFeatures.push_back({"sf-bolt-graze", "Flange bolt near fillet", false, flangeBolt});
        spec.smartFeatures.push_back({"sf-steep-l", "Steep left miter", false, steepL});
        spec.smartFeatures.push_back({"sf-steep-r", "Steep right miter", false, steepR});

        DocumentController c;
        QString err;
        ASSERT_TRUE(c.createSmartDrawnPart(spec, &err))
            << "SmartDraw must not fail on legal flange hole grazing R-fillet cylinder: " << err.toStdString();
        const std::string pid = c.layerWorkspace().partId;
        verifyWebFilletClimb(c.doc().library.front(), camProfileFor(c.doc().library.front().profile), true);
        ASSERT_TRUE(c.compileCamPaths(pid, &err)) << err.toStdString();

        ContourVectorProfile vecParams;
        vecParams.headName = "BC.BM03E.1002";
        vecParams.followHeightMm = 1.5;
        vecParams.allowanceMm = 2.0;
        ASSERT_TRUE(c.applyAutoAntiCollisionScope(vecParams, false, &err)) << err.toStdString();
        const auto sim = buildPartSimTrajectory(c);
        ASSERT_TRUE(sim.valid);
        EXPECT_EQ(sim.collisionSampleCount, 0u) << sim.firstCollisionSummary;
        for (const auto &smp : sim.samples) {
            EXPECT_LT(std::abs(smp.localNormal.x), 1e-9);
        }

#ifdef LTC_HAS_OCCT
        // Export exact same H-beam with fillet-grazing flange hole to STEP and re-import!
        OcctPartBuilder builder;
        OcctTubeAnalyzer analyzer;
        auto extracted = builder.buildAndExtractSmartDraw(spec, 0.0, analyzer);
        ASSERT_TRUE(extracted.isOk()) << extracted.error();
        QTemporaryDir dir;
        ASSERT_TRUE(dir.isValid());
        const QString stepPath = dir.filePath("hbeam-flange-graze-fillet.step");
        STEPControl_Writer writer;
        ASSERT_EQ(writer.Transfer(analyzer.getNormalizedShape(), STEPControl_AsIs), IFSelect_RetDone);
        ASSERT_EQ(writer.Write(stepPath.toStdString().c_str()), IFSelect_RetDone);

        DocumentController stepCtrl;
        ImportOptions opts;
        opts.isProfileSteel = true;
        stepCtrl.importStep(stepPath, opts);
        ASSERT_EQ(stepCtrl.doc().library.size(), 1u)
            << "STEP import must not fail on legal flange hole grazing R-fillet cylinder";
        verifyWebFilletClimb(stepCtrl.doc().library.front(),
                             camProfileFor(stepCtrl.doc().library.front().profile), true);
        ASSERT_TRUE(stepCtrl.compileCamPaths(stepCtrl.layerWorkspace().partId, &err)) << err.toStdString();
#endif
    }

    // 2. T-steel 100x100 R=6 with flange bolt hole grazing fillet cylinder (z=14, D=18 -> z in [5,23]) + 45 deg miter
    {
        PartDrawSpec ts;
        ts.profile.type = ProfileType::TSteel;
        ts.profile.width = 100.0;
        ts.profile.height = 100.0;
        ts.profile.wallThickness = 8.0;
        ts.profile.webThickness = 6.0;
        ts.profile.cornerRadius = 6.0;
        ts.profile.length = 400.0;
        ts.authoredInSmartDraw = true;

        SmartBranchHole flangeBolt;
        flangeBolt.shape = BranchShapeKind::Circle;
        flangeBolt.diameterMm = 18.0;
        flangeBolt.throughAll = false;
        flangeBolt.extrusionLengthMm = 20.0;
        flangeBolt.xMm = 180.0;
        flangeBolt.zMm = 14.0;

        SmartPlaneCut steep;
        steep.cutLeftSide = false;
        steep.xMm = 350.0;
        steep.ryDeg = -45.0;

        ts.smartFeatures.push_back({"sf-t-bolt", "T flange bolt", false, flangeBolt});
        ts.smartFeatures.push_back({"sf-t-miter", "T steep miter", false, steep});

        DocumentController c;
        QString err;
        ASSERT_TRUE(c.createSmartDrawnPart(ts, &err))
            << "T-steel SmartDraw must not fail on legal flange hole grazing R-fillet: " << err.toStdString();
        verifyWebFilletClimb(c.doc().library.front(), camProfileFor(c.doc().library.front().profile), false);
        ASSERT_TRUE(c.compileCamPaths(c.layerWorkspace().partId, &err)) << err.toStdString();
    }
}

TEST(R71Adversarial, UnsortedPlacementsAndPostProcessDiffFlangeCutoffSequence) {
    // 1. Out-of-order placements in a Result (p0 at offset=800, p1 at offset=100):
    //    inspectResultCuttingOrderSafety flags unsafe, and sortResultPhysicallySafe MUST repair it!
    {
        TubeDocument d;
        LibraryPart src;
        src.id = "hb-unsorted";
        src.name = "H-beam unsorted";
        src.profile.type = ProfileType::HBeam;
        src.profile.width = 120.0;
        src.profile.height = 120.0;
        src.profile.wallThickness = 8.0;
        src.profile.webThickness = 6.0;
        src.profile.cornerRadius = 6.0;
        src.profile.length = 400.0;
        const auto cp = camProfileFor(src.profile);
        LayerPart bind;
        bind.id = src.id;
        bind.sectionKey = stockSectionKey(src.profile);

        auto addF = [&](int id, double x0, double x1, CamFace face, ContourKind kind, CutoffEnd end) {
            const auto iv = camOpenFaceInterval(cp, face).value();
            const double s = 0.5 * (iv.first + iv.second);
            const Vec3 p0 = evaluateCamSurface(cp, {x0, s}, face).value().position;
            const Vec3 p1 = evaluateCamSurface(cp, {x1, s}, face).value().position;
            CutFeature f;
            f.id = id;
            f.type = kind == ContourKind::Cutoff ? FeatureType::StraightEndCut : FeatureType::CircularHole;
            f.axialPosition = 0.5 * (x0 + x1);
            f.boundary3D.points = {p0, p1, p1};
            f.sourceCurves.curves.push_back({"k:" + std::to_string(id), "", SourceLine2D{{x0, s}, {x1, s}}, face});
            src.features.features.push_back(std::move(f));
            bind.contours.push_back({std::to_string(id), kind, layerId(1), kind != ContourKind::Cutoff, true, end});
        };
        addF(1, 0, 0, CamFace::Web, ContourKind::Cutoff, CutoffEnd::Start);
        addF(2, 0, 0, CamFace::Top, ContourKind::Cutoff, CutoffEnd::Start);
        addF(3, 200, 220, CamFace::Top, ContourKind::Hole, CutoffEnd::Unknown);
        addF(4, 400, 400, CamFace::Web, ContourKind::Cutoff, CutoffEnd::End);
        addF(5, 400, 400, CamFace::Top, ContourKind::Cutoff, CutoffEnd::End);

        d.library = {src};
        d.layerProject.parts = {bind};
        LayerResult r;
        r.id = "r-unsorted";
        r.sectionPartId = src.id;
        r.placements = 2;
        r.stock = ResultStock{"hb-stock", 1, 2000.0, 2.0, 50.0, 802.0};
        // Valid ascending placements, but legacy r.order puts downstream placement p1 BEFORE upstream placement p0!
        ResultPlacement p0{"p0", src.id, {"1", "2", "3", "4", "5"}, 400.0, 0.0, 0.0, false, false};
        ResultPlacement p1{"p1", src.id, {"1", "2", "3", "4", "5"}, 400.0, 402.0, 0.0, false, false};
        r.partIds = {src.id, src.id};
        r.placementItems = {p0, p1};
        for (const auto &cid : p1.contourIds) r.order.push_back(p1.id + "/" + cid);
        for (const auto &cid : p0.contourIds) r.order.push_back(p0.id + "/" + cid);
        d.layerProject.results = {r};

        EXPECT_FALSE(inspectResultCuttingOrderSafety(d, "r-unsorted").isSafe);
        std::string errMsg;
        const auto plan = sortResultPhysicallySafe(d, "r-unsorted", std::nullopt, &errMsg);
        ASSERT_TRUE(plan.has_value()) << errMsg;
        d.layerProject.results[0].order = plan->order;
        EXPECT_TRUE(inspectResultCuttingOrderSafety(d, "r-unsorted").isSafe)
            << "sortResultPhysicallySafe must repair inter-placement order (p0 before p1)";
    }

    // 2. Straight-end H-beam after applyProcessDifferentiation (14 cutoff features: IDs 8, 9, 10 on End 1 Top flange):
    //    Result order must traverse Top flange monotonically (Left -> Center L2 -> Right), never Right (10) -> Left (8) -> Center (9)!
    {
        DocumentController c;
        QString err;
        const auto spec = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 400.0, false, false);
        ASSERT_TRUE(c.createSmartDrawnPart(spec, &err)) << err.toStdString();
        ASSERT_TRUE(c.applyProcessDifferentiation(&err)) << err.toStdString();
        ASSERT_EQ(c.doc().library.front().features.features.size(), 14u);
        ASSERT_TRUE(c.autoNest(NestScope::All, {}, 3000.0, 2.0, 50.0, &err)) << err.toStdString();

        const auto &res = c.layerProject().results.front();
        const auto &src = c.doc().library.front();
        const auto &bind = c.layerProject().parts.front();
        verifyPlacementThreePhaseSafeOrder(c.doc(), res.id);

        // Extract Start/End Top & Bottom flange cutoff segments in execution order and verify monotonic Z traversal
        for (CutoffEnd endCheck : {CutoffEnd::Start, CutoffEnd::End}) {
            for (CamFace faceCheck : {CamFace::Top, CamFace::Bottom}) {
                std::vector<double> midZs;
                for (const auto &key : res.order) {
                    const auto slash = key.rfind('/');
                    const std::string lid = key.substr(slash + 1);
                    const auto bIt = std::find_if(bind.contours.begin(), bind.contours.end(),
                                                  [&](const auto &b) { return b.localId == lid; });
                    const auto fIt = std::find_if(src.features.features.begin(), src.features.features.end(),
                                                  [&](const auto &f) { return std::to_string(f.id) == lid; });
                    ASSERT_NE(bIt, bind.contours.end());
                    ASSERT_NE(fIt, src.features.features.end());
                    if (bIt->kind == ContourKind::Cutoff && bIt->cutoffEnd == endCheck &&
                        !fIt->sourceCurves.curves.empty() && fIt->sourceCurves.curves.front().face == faceCheck) {
                        double zSum = 0.0;
                        for (const auto &pt : fIt->boundary3D.points) zSum += pt.z;
                        midZs.push_back(zSum / static_cast<double>(fIt->boundary3D.points.size()));
                    }
                }
                ASSERT_EQ(midZs.size(), 3u);
                const bool strictlyAsc = (midZs[0] < midZs[1] && midZs[1] < midZs[2]);
                const bool strictlyDesc = (midZs[0] > midZs[1] && midZs[1] > midZs[2]);
                EXPECT_TRUE(strictlyAsc || strictlyDesc)
                    << "Post-differentiation flange cutoff segments must traverse monotonically across flange, got midZs=("
                    << midZs[0] << ", " << midZs[1] << ", " << midZs[2] << ")";
            }
        }
    }
}

TEST(R71Adversarial, ManualWebLayer2DoesNotSuppressFlangeRootAndTubeJobFullWorkflow) {
    // 1. Unsplit H-beam R=6 where user manually assigns ONLY Start Web cutoff to Layer 2:
    //    Start Top & Bottom flange cutoffs (still on Layer 1) must STILL emit Layer 2 root center in G-code!
    {
        DocumentController c;
        QString err;
        const auto spec = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 400.0, true, true);
        ASSERT_TRUE(c.createSmartDrawnPart(spec, &err)) << err.toStdString();
        const std::string pid = c.layerWorkspace().partId;
        const auto &src = c.doc().library.front();
        const auto &bind = c.layerProject().parts.front();

        std::string startWebLocalId;
        std::string startTopLocalId;
        for (const auto &b : bind.contours) {
            const auto fIt = std::find_if(src.features.features.begin(), src.features.features.end(),
                                          [&](const auto &f) { return std::to_string(f.id) == b.localId; });
            if (fIt == src.features.features.end() || b.kind != ContourKind::Cutoff || b.cutoffEnd != CutoffEnd::Start)
                continue;
            if (!fIt->sourceCurves.curves.empty() && fIt->sourceCurves.curves.front().face == CamFace::Web)
                startWebLocalId = b.localId;
            if (!fIt->sourceCurves.curves.empty() && fIt->sourceCurves.curves.front().face == CamFace::Top)
                startTopLocalId = b.localId;
        }
        ASSERT_FALSE(startWebLocalId.empty());
        ASSERT_FALSE(startTopLocalId.empty());

        // Manually assign Start Web cutoff to Layer 2 (NOT process differentiation!)
        c.selectFeature(std::stoi(startWebLocalId));
        auto assignDraft = c.beginLayerAssign();
        assignDraft.target = layerId(2);
        const auto impact = c.commitAssign(assignDraft);
        ASSERT_GT(impact.changed, 0u);

        ASSERT_TRUE(c.autoNest(NestScope::All, {}, 3000.0, 2.0, 50.0, &err)) << err.toStdString();
        const std::string resId = c.layerProject().results.front().id;

        PostProcessorOptions empowerOpts;
        empowerOpts.dialect = PostControllerDialect::Empower4AxisYXZU;
        empowerOpts.axialAxis = "Y";
        empowerOpts.verticalAxis = "Z";
        empowerOpts.transverseAxis = "X";
        empowerOpts.rotaryAxis = "U";
        PostProcessAuditReport audit;
        const auto gcodeRes = c.compileG4Gcode(
            ResultScope::Current, QString::fromStdString(resId), {}, empowerOpts, &audit);
        ASSERT_TRUE(gcodeRes.isOk()) << gcodeRes.error().toStdString();
        EXPECT_TRUE(audit.pureFourAxisNoTilt);
        EXPECT_LT(audit.maxAbsLocalNormalX, 1e-9);

        bool startTopHasL2Root = false;
        for (const auto &rec : audit.contourRecords) {
            if (rec.localId == startTopLocalId && rec.layerId == layerId(2)) {
                startTopHasL2Root = true;
            }
        }
        EXPECT_TRUE(startTopHasL2Root)
            << "Manual Layer 2 assignment on Start Web must NOT suppress automatic Layer 2 root split on unsplit Start Top flange";
    }

    // 2. Full tube-job.ltcp workflow: Open (A2 auto-repair) -> Auto anti-collision -> applyProcessDifferentiation
    //    -> Re-nest -> Empower4AxisYXZU G-code -> 3-cycle .ltcp round-trip lossless!
    {
        const QString path = QStringLiteral("tube-job.ltcp");
        ASSERT_TRUE(QFileInfo::exists(path));
        DocumentController c;
        io::QtAtomicFileStore store;
        QString err;
        ASSERT_TRUE(c.openProject(path, store, &err)) << err.toStdString();

        ContourVectorProfile acParams;
        acParams.headName = "BC.BM03E.1002";
        acParams.followHeightMm = 1.0;
        acParams.allowanceMm = 1.0;
        acParams.deviationDistanceMm = 20.0;
        ASSERT_TRUE(c.applyAutoAntiCollisionScope(acParams, false, &err)) << err.toStdString();

        ASSERT_TRUE(c.applyProcessDifferentiation(&err)) << err.toStdString();
        ASSERT_TRUE(c.autoNest(NestScope::All, {}, 6000.0, 2.0, 180.0, &err)) << err.toStdString();
        const std::string resId = c.layerProject().results.front().id;
        verifyPlacementThreePhaseSafeOrder(c.doc(), resId);

        PostProcessorOptions empowerOpts;
        empowerOpts.dialect = PostControllerDialect::Empower4AxisYXZU;
        empowerOpts.axialAxis = "Y";
        empowerOpts.verticalAxis = "Z";
        empowerOpts.transverseAxis = "X";
        empowerOpts.rotaryAxis = "U";
        PostProcessAuditReport audit;
        const auto gcodeRes = c.compileG4Gcode(
            ResultScope::Current, QString::fromStdString(resId), {}, empowerOpts, &audit);
        ASSERT_TRUE(gcodeRes.isOk()) << gcodeRes.error().toStdString();
        EXPECT_TRUE(audit.pureFourAxisNoTilt);
        EXPECT_LT(audit.maxAbsLocalNormalX, 1e-9);
        EXPECT_TRUE(gcodeRes.value().find("LAYER=layer-02") != std::string::npos);

        const auto baseline = c.captureProject().project;
        QTemporaryDir dir;
        ASSERT_TRUE(dir.isValid());
        for (int cycle = 0; cycle < 3; ++cycle) {
            const QString p = dir.filePath(QString("tubejob-ac-pd-cycle-%1.ltcp").arg(cycle));
            ASSERT_TRUE(c.saveProject(p, store, &err)) << err.toStdString();
            ASSERT_TRUE(c.openProject(p, store, &err)) << err.toStdString();
            EXPECT_TRUE(c.lastProjectNotice().isEmpty());
            EXPECT_EQ(c.captureProject().project, baseline);
        }
    }
}

TEST(R71Adversarial, ResultSceneSyncsCustomProcessLabelsAppliedStateLayer2IntentAndIslandModes) {
    // 1. Custom ProcessLabelsConfig + appliedProcessLabels flag + Layer 2 Engrave guard in ResultScene/CamPathScene/Post
    {
        DocumentController c;
        QString err;
        const auto spec = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 450.0, true, true);
        ASSERT_TRUE(c.createSmartDrawnPart(spec, &err)) << err.toStdString();
        const std::string pid = c.layerWorkspace().partId;

        auto cfg = c.doc().processLabels;
        cfg.hBeamCustom = true;
        cfg.hBeamCoeffN = 3.0;
        cfg.hBeamExtraXMm = 10.0; // L_root = 6 + 18 + 20 = 44 mm
        ASSERT_TRUE(c.setProcessLabels(cfg, &err)) << err.toStdString();
        ASSERT_TRUE(c.autoNest(NestScope::All, {}, 3000.0, 2.0, 50.0, &err)) << err.toStdString();
        const std::string resId = c.layerProject().results.front().id;

        std::string sceneErr;
        const auto rScene1 = buildResultScene(c.doc(), resId, &sceneErr);
        ASSERT_TRUE(rScene1.has_value()) << sceneErr;
        EXPECT_EQ(rScene1->processLabels, cfg);
        ASSERT_TRUE(rScene1->layer2CutColor.has_value());
        ASSERT_EQ(rScene1->placements.size(), 1u);
        EXPECT_FALSE(rScene1->placements.front().hasAppliedProcessLabels);
        EXPECT_TRUE(std::any_of(rScene1->placements.front().contours.begin(),
                                rScene1->placements.front().contours.end(),
                                [](const ResultSceneContour &rc) { return rc.layerId == layerId(1); }));

        // Change Layer 2 intent to Engrave -> auto Layer 2 root split disables across ResultScene, CamPathScene & Post!
        {
            auto edit = c.beginLayerEdit();
            edit.layers[1].intent = LayerIntent::Engrave;
            c.commitLayers(edit);
        }
        const auto rSceneEngrave = buildResultScene(c.doc(), resId, &sceneErr);
        ASSERT_TRUE(rSceneEngrave.has_value()) << sceneErr;
        EXPECT_FALSE(rSceneEngrave->layer2CutColor.has_value());
        ASSERT_TRUE(c.compileCamPaths(pid, &err)) << err.toStdString();
        const auto presEngrave = c.camPathPresentation();
        ASSERT_TRUE(presEngrave.available());
        for (const auto &seg : presEngrave.scene->segments) {
            EXPECT_NE(seg.segmentLayerOverride, layerId(2));
        }
        PostProcessAuditReport engAudit;
        const auto engGcode = c.compileG4Gcode(
            ResultScope::Current, QString::fromStdString(resId), {}, PostProcessorOptions{}, &engAudit);
        ASSERT_TRUE(engGcode.isOk()) << engGcode.error().toStdString();
        EXPECT_EQ(engGcode.value().find("LAYER=layer-02"), std::string::npos);

        // Restore Layer 2 to Cut, run applyProcessDifferentiation, re-nest -> hasAppliedProcessLabels must be true!
        {
            auto edit = c.beginLayerEdit();
            edit.layers[1].intent = LayerIntent::Cut;
            c.commitLayers(edit);
        }
        ASSERT_TRUE(c.applyProcessDifferentiation(&err)) << err.toStdString();
        ASSERT_TRUE(c.autoNest(NestScope::All, {}, 3000.0, 2.0, 50.0, &err)) << err.toStdString();
        const auto rSceneApplied = buildResultScene(c.doc(), c.layerProject().results.front().id, &sceneErr);
        ASSERT_TRUE(rSceneApplied.has_value()) << sceneErr;
        ASSERT_EQ(rSceneApplied->placements.size(), 1u);
        EXPECT_TRUE(rSceneApplied->placements.front().hasAppliedProcessLabels);
    }

    // 2. IslandToolpathMode::ChainingCut & TripleCut with flipZ + steep miter H-beam R=6 + Empower4AxisYXZU
    for (auto islandMode : {IslandToolpathMode::ChainingCut, IslandToolpathMode::TripleCut}) {
        DocumentController c;
        QString err;
        const auto spec = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 400.0, true, true);
        ASSERT_TRUE(c.createSmartDrawnPart(spec, &err)) << err.toStdString();
        const std::string pid = c.layerWorkspace().partId;
        ASSERT_TRUE(c.setPartDemand(pid, 3));

        NestRequest req;
        req.scope = NestScope::All;
        req.stockRows = {{c.layerProject().parts.front().sectionKey, 3000.0, 10}};
        req.gapMm = 2.0;
        req.reservedTailMm = 50.0;
        req.identicalCommonLine = true;
        req.islandCommonLine = true;
        req.islandToolpath = islandMode;
        ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();
        const std::string resId = c.layerProject().results.front().id;
        verifyPlacementThreePhaseSafeOrder(c.doc(), resId);

        PostProcessorOptions opts;
        opts.dialect = PostControllerDialect::Empower4AxisYXZU;
        opts.axialAxis = "Y";
        opts.verticalAxis = "Z";
        opts.transverseAxis = "X";
        opts.rotaryAxis = "U";
        PostProcessAuditReport audit;
        const auto gcodeRes = c.compileG4Gcode(
            ResultScope::Current, QString::fromStdString(resId), {}, opts, &audit);
        ASSERT_TRUE(gcodeRes.isOk()) << gcodeRes.error().toStdString();
        EXPECT_TRUE(audit.pureFourAxisNoTilt);
        EXPECT_LT(audit.maxAbsLocalNormalX, 1e-9);
        EXPECT_TRUE(gcodeRes.value().find("LAYER=layer-02") != std::string::npos);
    }
}

TEST(R71Adversarial, InterPlacementLegacyFlipZRepairAndPartSimNumericFlangeSplitOrder) {
    // 1. Legacy .ltcp with inter-placement unsafe order (downstream placement's chuck-end cutoff
    //    precedes upstream placement's interior hole, with flipZ=true) MUST be detected & auto-repaired!
    {
        DocumentController c;
        QString err;
        PartDrawSpec sq;
        sq.profile.type = ProfileType::Square;
        sq.profile.width = 60.0;
        sq.profile.height = 60.0;
        sq.profile.wallThickness = 3.0;
        sq.profile.cornerRadius = 4.0;
        sq.profile.length = 400.0;
        HoleSpec h;
        h.x = 200.0;
        h.a = 0.0;
        h.diameter = 16.0;
        sq.holes.push_back(h);
        sq.authoredInSmartDraw = true;
        ASSERT_TRUE(c.createSmartDrawnPart(sq, &err)) << err.toStdString();
        const std::string pid = c.layerWorkspace().partId;
        ASSERT_TRUE(c.setPartDemand(pid, 2));
        ASSERT_TRUE(c.createManualStock(pid, 2000.0, 2.0, 50.0, &err)) << err.toStdString();
        const std::string resId = c.layerProject().results.front().id;
        ASSERT_TRUE(c.placeManualResult(resId, pid, &err)) << err.toStdString();
        ASSERT_TRUE(c.placeManualResult(resId, pid, &err)) << err.toStdString();
        const std::string pl0Id = c.layerProject().results.front().placementItems[0].id;
        ASSERT_TRUE(c.flipManualPlacement(resId, pl0Id, &err)) << err.toStdString();

        // Save, corrupt order by reversing so downstream chuck-end severs before upstream holes, reopen!
        QTemporaryDir dir;
        ASSERT_TRUE(dir.isValid());
        const QString ltcpPath = dir.filePath("interplacement-unsafe.ltcp");
        io::QtAtomicFileStore store;
        ASSERT_TRUE(c.saveProject(ltcpPath, store, &err)) << err.toStdString();

        auto file = io::readProjectFile(store, std::filesystem::path(ltcpPath.toStdWString()));
        ASSERT_EQ(file.project.results.size(), 1u);
        auto &savedRes = file.project.results.front();
        ASSERT_GE(savedRes.order.size(), 6u);
        std::reverse(savedRes.order.begin(), savedRes.order.end());
        const std::string encoded = io::encodeProject(file);
        QFile out(ltcpPath);
        ASSERT_TRUE(out.open(QIODevice::WriteOnly | QIODevice::Truncate));
        ASSERT_EQ(out.write(encoded.data(), static_cast<qint64>(encoded.size())),
                  static_cast<qint64>(encoded.size()));
        out.close();

        DocumentController reopened;
        QStringList notices;
        QObject::connect(&reopened, &DocumentController::projectNotice,
                         [&](const QString &msg) { notices.push_back(msg); });
        ASSERT_TRUE(reopened.openProject(ltcpPath, store, &err)) << err.toStdString();
        ASSERT_EQ(notices.size(), 1) << "Inter-placement chuck-before-upstream-hole legacy order was NOT auto-repaired!";
        EXPECT_TRUE(notices.front().contains("Auto-repaired unsafe cutting order (A2)"));
        EXPECT_TRUE(inspectResultCuttingOrderSafety(reopened.doc(), resId).isSafe);
        verifyPlacementThreePhaseSafeOrder(reopened.doc(), resId);
    }

    // 2. Part Sim (sortPartFeaturesPhysicallySafe) after applyProcessDifferentiation produces
    //    multi-digit flange split IDs (e.g. 8, 9, 10) -> must traverse monotonically numerically (8 < 9 < 10),
    //    NOT lexicographically ("10" < "8" < "9")!
    {
        DocumentController c;
        QString err;
        const auto spec = makeHBeamSmartSpec(120.0, 120.0, 8.0, 6.0, 6.0, 500.0, false, false);
        ASSERT_TRUE(c.createSmartDrawnPart(spec, &err)) << err.toStdString();
        ASSERT_TRUE(c.applyProcessDifferentiation(&err)) << err.toStdString();
        const auto &src = c.doc().library.front();
        const auto &binding = c.layerProject().parts.front();
        const auto ordered = sortPartFeaturesPhysicallySafe(src, binding, &c.layerProject().layers);

        // Verify within each (cutoffEnd, CamFace::Top/Bottom) flange split group (with IDs spanning <10 and >=10),
        // feature IDs appear in strictly ascending numeric order!
        std::map<std::pair<CutoffEnd, CamFace>, std::vector<int>> flangeSeq;
        for (int fid : ordered) {
            const auto fIt = std::find_if(src.features.features.begin(), src.features.features.end(),
                                          [&](const CutFeature &f) { return f.id == fid; });
            const auto bIt = std::find_if(binding.contours.begin(), binding.contours.end(),
                                          [&](const auto &b) { return b.localId == std::to_string(fid); });
            if (fIt == src.features.features.end() || bIt == binding.contours.end()) continue;
            if (bIt->kind != ContourKind::Cutoff) continue;
            if (fIt->sourceCurves.curves.empty() || !fIt->sourceCurves.curves.front().face.has_value()) continue;
            const CamFace face = *fIt->sourceCurves.curves.front().face;
            if (face == CamFace::Top || face == CamFace::Bottom) {
                flangeSeq[{bIt->cutoffEnd, face}].push_back(fid);
            }
        }
        bool checkedMultiDigitGroup = false;
        for (const auto &[key, ids] : flangeSeq) {
            ASSERT_EQ(ids.size(), 3u);
            if (ids.back() >= 10) checkedMultiDigitGroup = true;
            EXPECT_TRUE(std::is_sorted(ids.begin(), ids.end()))
                << "Part Sim flange split segments were not ordered numerically monotonically!";
        }
        EXPECT_TRUE(checkedMultiDigitGroup) << "Expected at least one split flange group with feature ID >= 10";
    }
}



