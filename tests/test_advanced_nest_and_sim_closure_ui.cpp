#include <gtest/gtest.h>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFontMetrics>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QTemporaryDir>
#include <core/cam_job_consumer.h>
#include <core/cam_surface.h>
#include <core/result_scene.h>
#include <core/tolerances.h>
#include <io/JobFile.h>
#include <io/QtAtomicFileStore.h>
#include <ui/DocumentController.h>
#include <ui/MainWindow.h>
#include <ui/RibbonToolbar.h>
#include <ui/SimulationTrajectory.h>
#include <ui/TubeViewerWidget.h>
#include <ui/dialogs/LayerDialogs.h>
#include <ui/dialogs/QuickCreatePartDialog.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/IPartBuilder.h>
#include <cmath>
#ifdef LTC_HAS_OCCT
#include <geometry/occt/OcctTubeAnalyzer.h>
#include <STEPControl_Writer.hxx>
#endif

using namespace ltc;

namespace {

void verifyDialogNoClipping(QWidget &dlg, int maxW = 1366, int maxH = 768) {
    EXPECT_LE(dlg.width(), maxW) << dlg.objectName().toStdString();
    EXPECT_LE(dlg.height(), maxH) << dlg.objectName().toStdString();
    for (auto *lbl : dlg.findChildren<QLabel *>()) {
        if (!lbl->isVisibleTo(&dlg) || lbl->text().isEmpty() || lbl->wordWrap()) continue;
        if (lbl->text().contains("<span")) continue;
        const QFontMetrics fm(lbl->font());
        const int textW = fm.horizontalAdvance(lbl->text());
        EXPECT_LE(textW, lbl->width() + 8)
            << "Label clipped in " << dlg.objectName().toStdString()
            << ": '" << lbl->text().toStdString() << "' textW=" << textW << " w=" << lbl->width();
    }
    for (auto *cb : dlg.findChildren<QCheckBox *>()) {
        if (!cb->isVisibleTo(&dlg) || cb->text().isEmpty()) continue;
        const QFontMetrics fm(cb->font());
        const int needed = fm.horizontalAdvance(cb->text()) + 20;
        EXPECT_LE(needed, cb->width() + 8)
            << "CheckBox clipped in " << dlg.objectName().toStdString()
            << ": '" << cb->text().toStdString() << "' needed=" << needed << " w=" << cb->width();
    }
}

std::string createConcaveArcPart(DocumentController &c,
                                 bool squareSection,
                                 double widthMm,
                                 double heightMm,
                                 double cornerRMm,
                                 double wallMm,
                                 double totalLenMm,
                                 double arcDiaMm,
                                 double arcDepthMm,
                                 int demand,
                                 const std::string &name) {
    PartDrawSpec spec;
    spec.profile.type = squareSection ? ProfileType::Square : ProfileType::Rectangular;
    spec.profile.width = widthMm;
    spec.profile.height = heightMm;
    spec.profile.cornerRadius = cornerRMm;
    spec.profile.wallThickness = wallMm;
    spec.profile.length = totalLenMm;
    spec.authoredInSmartDraw = true;
    SmartDrawFeature feat;
    feat.id = "left-concave-arc";
    feat.name = "Left Concave Arc";
    SmartArcEnd ae;
    ae.rightEnd = false;
    ae.radiusMm = arcDiaMm * 0.5;
    ae.penetrationMm = arcDepthMm - ae.radiusMm; // tip at x = arcDepthMm, horns at x = 0
    ae.reverseAxis = true;                        // Cylinder axis along vertical Y_cam matching TubeKit AP-06
    ae.endProfileKind = EndCutProfileKind::Arc;
    feat.data = ae;
    spec.smartFeatures.push_back(feat);
    QString err;
    (void)name;
    EXPECT_TRUE(c.createSmartDrawnPart(spec, &err)) << err.toStdString();
    const std::string id = c.layerWorkspace().partId;
    EXPECT_TRUE(c.setPartDemand(id, demand));
    return id;
}

} // namespace

TEST(AdvancedNestAndSimR62, UiBoundsAt1366x768HaveZeroTextClipping) {
    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();

    auto *c = win.findChild<DocumentController *>();
    ASSERT_NE(c, nullptr);
    QString err;
    ASSERT_TRUE(c->createCircle(60.0, 200.0, 2.0, &err)) << err.toStdString();
    const QString partId = QString::fromStdString(c->layerWorkspace().partId);

    {
        NestDialog nestDlg(*c, {partId}, &win);
        nestDlg.show();
        QApplication::processEvents();
        verifyDialogNoClipping(nestDlg);
        EXPECT_TRUE(nestDlg.findChild<QCheckBox *>("nestIslandCommonLine")->isEnabled());
        EXPECT_TRUE(nestDlg.findChild<QCheckBox *>("nestPlaceSpecificTail")->isEnabled());
        nestDlg.close();
    }
    {
        ManualStockDialog manualDlg(*c, partId, &win);
        manualDlg.show();
        QApplication::processEvents();
        verifyDialogNoClipping(manualDlg);
        EXPECT_TRUE(manualDlg.findChild<QCheckBox *>("nestIslandCommonLine")->isEnabled());
        manualDlg.close();
    }
    {
        AutoMergeDialog mergeDlg(*c, &win);
        mergeDlg.show();
        QApplication::processEvents();
        verifyDialogNoClipping(mergeDlg);
        ASSERT_NE(mergeDlg.findChild<QCheckBox *>("mergeChangeCutoffLayer"), nullptr);
        ASSERT_NE(mergeDlg.findChild<QCheckBox *>("mergeAutoMicrojoint"), nullptr);
        mergeDlg.close();
    }
    auto *playbackBar = win.findChild<QWidget *>("camPlayback");
    ASSERT_NE(playbackBar, nullptr);
    EXPECT_LE(playbackBar->width(), 1366);
    verifyDialogNoClipping(*playbackBar);
}

TEST(AdvancedNestAndSimR62, IslandCommonLineAnd3DConcaveArcInterlockZeroDoubleCut) {
    // Part A: NS-01 exact benchmark (Square 50x50 R1.5 t1 L125, Left Concave Arc D50 depth 25, demand 3)
    {
        DocumentController c;
        const std::string pId = createConcaveArcPart(c, true, 50.0, 50.0, 1.5, 1.0, 125.0, 50.0, 25.0, 3, "Arc50");
        ASSERT_FALSE(pId.empty());

        NestRequest req;
        req.scope = NestScope::All;
        req.stockLengthMm = 6000.0;
        req.gapMm = 2.0;
        req.reservedTailMm = 10.0;
        req.identicalCommonLine = true;
        req.islandCommonLine = true;
        req.stockRows = {{c.layerProject().parts.front().sectionKey, 6000.0, 999}};
        QString err;
        ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();
        ASSERT_EQ(c.layerProject().results.size(), 1u);
        const auto &res = c.layerProject().results.front();
        ASSERT_EQ(res.placementItems.size(), 3u);
        // Exact TubeKit.exe 3D rounded-square concave-arc interlock: 375 - (sqrt(25^2 - 23.5^2) - 2.0) = 368.471 mm!
        EXPECT_NEAR(res.stock->usedSpanMm, 368.4706, 0.05);
        EXPECT_TRUE(res.placementItems[1].coEdgeWithPrev);

        double overlapVol = -1.0;
        EXPECT_TRUE(c.verifyResult3DNonOverlap(res.id, &overlapVol, &err)) << err.toStdString();
        EXPECT_LT(overlapVol, 1e-2);
    }

    // Part B: M0 live EmpowerTubekit dataset (Rect 80x40 R0 t2: 3x Part1# L240 Concave Arc D80 + 1x Part2# L100 Straight)
    {
        DocumentController c;
        QString err;
        const std::string p1 = createConcaveArcPart(c, false, 80.0, 40.0, 0.0, 2.0, 240.0, 80.0, 40.0, 3, "Part1");
        PartDrawSpec p2Spec;
        p2Spec.profile.type = ProfileType::Rectangular;
        p2Spec.profile.width = 80.0;
        p2Spec.profile.height = 40.0;
        p2Spec.profile.cornerRadius = 0.0;
        p2Spec.profile.wallThickness = 2.0;
        p2Spec.profile.length = 100.0;
        ASSERT_TRUE(c.createStandardPart(p2Spec, &err)) << err.toStdString();
        const std::string p2 = c.layerWorkspace().partId;
        ASSERT_TRUE(c.setPartDemand(p2, 1));

        // Baseline without co-edge to compare G4 sample counts (proving zero double-cut!)
        NestRequest plainReq;
        plainReq.scope = NestScope::All;
        plainReq.stockLengthMm = 6000.0;
        plainReq.gapMm = 2.0;
        plainReq.reservedTailMm = 10.0;
        plainReq.stockRows = {{c.layerProject().parts.front().sectionKey, 6000.0, 999}};
        ASSERT_TRUE(c.autoNest(plainReq, &err)) << err.toStdString();
        const std::string plainResId = c.layerProject().results.front().id;
        auto plainJob = c.prepareJobExport(ResultScope::Current, QString::fromStdString(plainResId), {}, &err);
        ASSERT_NE(plainJob, nullptr) << err.toStdString();
        const auto plainEval = evaluateCamJob(plainJob->document.job, 500000);
        ASSERT_TRUE(plainEval.isOk()) << plainEval.error().message;

        // Now Nest with Identical + Island co-edge (TripleCut)
        NestRequest islandReq = plainReq;
        islandReq.identicalCommonLine = true;
        islandReq.islandCommonLine = true;
        islandReq.islandToolpath = IslandToolpathMode::TripleCut;
        ASSERT_TRUE(c.autoNest(islandReq, &err)) << err.toStdString();
        const auto &res = c.layerProject().results.front();
        ASSERT_EQ(res.placementItems.size(), 4u);
        // Exact EmpowerTubekit L820, Remnant 5180!
        EXPECT_NEAR(res.stock->usedSpanMm, 820.0, 1e-6);
        EXPECT_NEAR(res.stock->lengthMm - res.stock->usedSpanMm, 5180.0, 1e-6);
        EXPECT_TRUE(res.placementItems[1].coEdgeWithPrev);
        EXPECT_TRUE(res.placementItems[2].islandCoEdgeWithPrev);
        EXPECT_EQ(res.placementItems[2].islandToolpath, IslandToolpathMode::TripleCut);
        EXPECT_TRUE(res.placementItems[3].coEdgeWithPrev);

        // Verify ResultScene decomposes Joint 2-3 into TripleCut island sub-contours (_1, _2, _3)
        std::string sceneErr;
        const auto scene = buildResultScene(c.doc(), res.id, &sceneErr);
        ASSERT_TRUE(scene.has_value()) << sceneErr;
        bool foundTripleIsland = false;
        for (const auto &sc : scene->placements[2].contours) {
            if (!sc.islandSubs.empty()) {
                foundTripleIsland = true;
                EXPECT_GE(sc.islandSubs.size(), 2u);
                EXPECT_NE(sc.islandSubs.front().subLabel.find("_1"), std::string::npos);
            }
        }
        EXPECT_TRUE(foundTripleIsland);

        // Verify G4 evaluateCamJob eliminates shared double-cut samples & maintains |normal.x| < 1e-9!
        auto islandJob = c.prepareJobExport(ResultScope::Current, QString::fromStdString(res.id), {}, &err);
        ASSERT_NE(islandJob, nullptr) << err.toStdString();
        const auto islandEval = evaluateCamJob(islandJob->document.job, 500000);
        ASSERT_TRUE(islandEval.isOk()) << islandEval.error().message;
        EXPECT_LT(islandEval.value().size(), plainEval.value().size());
        for (const auto &pt : islandEval.value()) {
            EXPECT_LT(std::abs(pt.normal.x), 1e-9);
            EXPECT_NEAR(pt.normal.length(), 1.0, 1e-6);
        }

        // Verify applyToSamePartsOnly blocks Island co-edge between distinct parts
        const std::string p3 = createConcaveArcPart(c, false, 80.0, 40.0, 0.0, 2.0, 180.0, 80.0, 40.0, 1, "Part3Diff");
        (void)p3;
        ASSERT_TRUE(c.setPartDemand(p1, 1));
        ASSERT_TRUE(c.setPartDemand(p2, 0));
        NestRequest sameOnlyReq = islandReq;
        sameOnlyReq.islandSamePartsOnly = true;
        ASSERT_TRUE(c.autoNest(sameOnlyReq, &err)) << err.toStdString();
        const auto &resSameOnly = c.layerProject().results.front();
        ASSERT_EQ(resSameOnly.placementItems.size(), 2u);
        EXPECT_FALSE(resSameOnly.placementItems[1].islandCoEdgeWithPrev);
    }
}

TEST(AdvancedNestAndSimR62, PlaceSpecificPartsInTailShortAndLongStrategies) {
    DocumentController c;
    QString err;
    ASSERT_TRUE(c.createCircle(50.0, 400.0, 2.0, &err));
    const std::string idLong = c.layerWorkspace().partId;
    ASSERT_TRUE(c.setPartDemand(idLong, 2));

    ASSERT_TRUE(c.createCircle(50.0, 220.0, 2.0, &err));
    const std::string idMid = c.layerWorkspace().partId;
    ASSERT_TRUE(c.setPartDemand(idMid, 2));

    ASSERT_TRUE(c.createCircle(50.0, 90.0, 2.0, &err));
    const std::string idShort = c.layerWorkspace().partId;
    ASSERT_TRUE(c.setPartDemand(idShort, 2));

    const std::string secKey = c.layerProject().parts.front().sectionKey;

    // 1. Reject invalid min >= max bounds atomically
    {
        NestRequest bad;
        bad.scope = NestScope::All;
        bad.stockRows = {{secKey, 1600.0, 10}};
        bad.gapMm = 2.0;
        bad.tailPolicy.enabled = true;
        bad.tailPolicy.minLengthMm = 200.0;
        bad.tailPolicy.maxLengthMm = 100.0;
        EXPECT_FALSE(c.autoNest(bad, &err));
    }

    // 2. ShortPart Condition strategy with Tail interval = 12 mm
    {
        NestRequest req;
        req.scope = NestScope::All;
        req.stockRows = {{secKey, 1600.0, 10}};
        req.gapMm = 2.0;
        req.reservedTailMm = 10.0;
        req.tailPolicy.enabled = true;
        req.tailPolicy.preference = TailPartPreference::ShortPart;
        req.tailPolicy.minLengthMm = 50.0;
        req.tailPolicy.maxLengthMm = 150.0;
        req.tailPolicy.strategyPrefer = TailStrategyPrefer::Condition;
        req.tailPolicy.tailIntervalMm = 12.0;
        ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();
        const auto &res = c.layerProject().results.front();
        ASSERT_EQ(res.placementItems.size(), 6u);
        EXPECT_EQ(res.placementItems.back().partId, idShort);
        EXPECT_TRUE(res.placementItems.back().placedInTail);
        const auto &prevToLast = res.placementItems[res.placementItems.size() - 2];
        EXPECT_NEAR(res.placementItems.back().offsetMm - (prevToLast.offsetMm + prevToLast.lengthMm), 12.0, 1e-6);
    }

    // 3. LongPart MaterialSave strategy places LongPart at tail end
    {
        NestRequest req;
        req.scope = NestScope::All;
        req.stockRows = {{secKey, 1600.0, 10}};
        req.gapMm = 2.0;
        req.reservedTailMm = 10.0;
        req.tailPolicy.enabled = true;
        req.tailPolicy.preference = TailPartPreference::LongPart;
        req.tailPolicy.minLengthMm = 300.0;
        req.tailPolicy.maxLengthMm = 500.0;
        req.tailPolicy.strategyPrefer = TailStrategyPrefer::MaterialSave;
        ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();
        const auto &res = c.layerProject().results.front();
        ASSERT_EQ(res.placementItems.size(), 6u);
        EXPECT_EQ(res.placementItems.back().partId, idLong);
        EXPECT_TRUE(res.placementItems.back().placedInTail);
    }
}

TEST(AdvancedNestAndSimR62, Sp04MaleFemaleSplicing3DCollisionAndAtomicUndoRedo) {
    DocumentController c;
    QString err;
    auto makeMiterRect = [&](SplicingKind spKind, const QString &label) -> std::string {
        PartDrawSpec spec;
        spec.profile.type = ProfileType::Square;
        spec.profile.width = 50.0;
        spec.profile.height = 50.0;
        spec.profile.cornerRadius = 2.0;
        spec.profile.wallThickness = 3.0;
        spec.profile.length = 150.0;
        spec.beginMiterDeg = 45.0;
        spec.endMiterDeg = 45.0;
        (void)label;
        EXPECT_TRUE(c.createStandardPart(spec, &err)) << err.toStdString();
        const std::string pid = c.layerWorkspace().partId;
        c.selectAllFeatures();
        c.applyMaleFemaleSplicing(spKind, 1.0);
        return pid;
    };

    const std::string maleId = makeMiterRect(SplicingKind::Male, "MalePart");
    const std::string femaleId = makeMiterRect(SplicingKind::Female, "FemalePart");
    const std::string secKey = c.layerProject().parts.front().sectionKey;

    // Case 1: Male + Male (demand 2 on Male, 0 on Female) -> non-complementary tenons stand off safely!
    ASSERT_TRUE(c.setPartDemand(maleId, 2));
    ASSERT_TRUE(c.setPartDemand(femaleId, 0));
    NestRequest reqMM;
    reqMM.scope = NestScope::All;
    reqMM.stockRows = {{secKey, 6000.0, 10}};
    reqMM.gapMm = 2.0;
    ASSERT_TRUE(c.autoNest(reqMM, &err)) << err.toStdString();
    const double spanMaleMale = c.layerProject().results.front().stock->usedSpanMm;

    // Case 2: Male + Female (demand 1 each) -> complementary Male+Female interlocks closer than Male+Male!
    ASSERT_TRUE(c.setPartDemand(maleId, 1));
    ASSERT_TRUE(c.setPartDemand(femaleId, 1));
    ASSERT_TRUE(c.autoNest(reqMM, &err)) << err.toStdString();
    const double spanMaleFemale = c.layerProject().results.front().stock->usedSpanMm;
    EXPECT_LT(spanMaleFemale + 2.0, spanMaleMale)
        << "Complementary Male+Female mộng ghép must interlock closer than colliding Male+Male tenons";
    double overlapVol = -1.0;
    EXPECT_TRUE(c.verifyResult3DNonOverlap(c.layerProject().results.front().id, &overlapVol, &err)) << err.toStdString();

    // Atomic Undo/Redo verification
    ASSERT_TRUE(c.canUndo());
    ASSERT_TRUE(c.undo(&err)) << err.toStdString();
    ASSERT_TRUE(c.canRedo());
    ASSERT_TRUE(c.redo(&err)) << err.toStdString();
    EXPECT_NEAR(c.layerProject().results.front().stock->usedSpanMm, spanMaleFemale, 1e-6);
}

TEST(AdvancedNestAndSimR62, AutoMergeFullParametersPersistAndUndoCleanly) {
    DocumentController c;
    QString err;
    ASSERT_TRUE(c.createCircle(50.0, 200.0, 2.0, &err));
    const std::string pid = c.layerWorkspace().partId;
    ASSERT_TRUE(c.setPartDemand(pid, 3));
    ASSERT_TRUE(c.autoNest(NestScope::All, {}, 6000.0, 2.0, 10.0, &err));
    const std::string resId = c.layerProject().results.front().id;
    c.setLayerResultContext(resId);

    AutoMergeDialog dlg(c, nullptr);
    dlg.findChild<QCheckBox *>("mergeChangeCutoffLayer")->setChecked(true);
    dlg.findChild<QComboBox *>("mergeCutoffLayerCombo")->setCurrentIndex(2); // Layer 3
    dlg.findChild<QCheckBox *>("mergeAutoMicrojoint")->setChecked(true);
    dlg.findChild<QComboBox *>("mergeMicrojointMode")->setCurrentIndex(1);   // By interval
    dlg.findChild<QDoubleSpinBox *>("mergeMicrojointValue")->setValue(45.0);
    dlg.findChild<QDoubleSpinBox *>("mergeMicrojointSize")->setValue(1.5);
    dlg.findChild<QPushButton *>("mergeAutoConfirm") ? void() : dlg.findChild<QPushButton *>("autoMergeConfirm")->click();

    ASSERT_EQ(c.layerProject().results.front().mergeGroups.size(), 1u);
    const auto &mg = c.layerProject().results.front().mergeGroups.front();
    EXPECT_TRUE(mg.changeCutoffLayer);
    EXPECT_EQ(mg.cutoffLayerId, layerId(3));
    EXPECT_TRUE(mg.autoMicrojoint);
    EXPECT_TRUE(mg.microjointByInterval);
    EXPECT_DOUBLE_EQ(mg.microjointIntervalMm, 45.0);
    EXPECT_DOUBLE_EQ(mg.microjointSizeMm, 1.5);

    const auto scene = buildResultScene(c.doc(), resId);
    ASSERT_TRUE(scene.has_value());
    EXPECT_EQ(scene->placements[0].contours.back().color, c.layerProject().layers[2].color);

    // Undo / Redo atomic verification
    ASSERT_TRUE(c.undo(&err)) << err.toStdString();
    EXPECT_TRUE(c.layerProject().results.front().mergeGroups.empty());
    ASSERT_TRUE(c.redo(&err)) << err.toStdString();
    ASSERT_EQ(c.layerProject().results.front().mergeGroups.size(), 1u);
    EXPECT_EQ(c.layerProject().results.front().mergeGroups.front().cutoffLayerId, layerId(3));
}

TEST(AdvancedNestAndSimR62, Dynamic4AxisHeadSimulationPartAndResultAndCollisionWarning) {
    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();

    auto *c = win.findChild<DocumentController *>();
    auto *viewer = win.findChild<TubeViewerWidget *>();
    auto *playBtn = win.findChild<QPushButton *>("reviewPlay");
    auto *stopBtn = win.findChild<QPushButton *>("reviewStop");
    auto *speedBox = win.findChild<QComboBox *>("reviewSpeed");
    auto *slider = win.findChild<QSlider *>("reviewProgress");
    ASSERT_NE(c, nullptr);
    ASSERT_NE(viewer, nullptr);
    ASSERT_NE(playBtn, nullptr);
    ASSERT_NE(stopBtn, nullptr);
    ASSERT_NE(speedBox, nullptr);
    ASSERT_NE(slider, nullptr);

    // 1. Part Context Simulation on Rectangular Part with Concave Arc
    const std::string rectId = createConcaveArcPart(*c, false, 80.0, 40.0, 0.0, 2.0, 240.0, 80.0, 40.0, 2, "SimPart");
    QString err;
    ASSERT_TRUE(c->compileCamPaths(rectId, &err)) << err.toStdString();
    QApplication::processEvents();

    EXPECT_FALSE(c->layerWorkspace().resultContext);
    EXPECT_TRUE(playBtn->isEnabled());
    EXPECT_TRUE(slider->isEnabled());

    // Start simulation in Part context -> scrub 0..100% -> verify 4-axis XYZA head & white trail!
    playBtn->click();
    QApplication::processEvents();
    EXPECT_TRUE(c->layerWorkspace().busy);

    slider->setValue(35);
    QApplication::processEvents();
    const auto diag35 = viewer->simulationDiagnostics();
    EXPECT_TRUE(diag35.value("active").toBool());
    EXPECT_EQ(diag35.value("headModel").toString(), "BC.BM03E.1002");
    EXPECT_LT(std::abs(diag35.value("localNormalX").toDouble()), 1e-9);
    EXPECT_GE(diag35.value("whiteTrailCount").toInt(), 1);

    // Test speed adjustment buttons (< and >) while playing
    speedBox->setCurrentIndex(0);
    win.findChild<QPushButton *>("reviewMoveLater")->click();
    EXPECT_EQ(speedBox->currentIndex(), 1);

    // Pause retains slider position & active head pose
    playBtn->click();
    const int pausedVal = slider->value();
    QApplication::processEvents();
    EXPECT_FALSE(c->layerWorkspace().busy);
    EXPECT_GE(pausedVal, 35);
    EXPECT_EQ(slider->value(), pausedVal);
    EXPECT_TRUE(viewer->simulationDiagnostics().value("active").toBool());

    // Stop clears 3D head, resets tube rotation to 0, and resets slider to 0
    stopBtn->click();
    QApplication::processEvents();
    EXPECT_FALSE(c->layerWorkspace().busy);
    EXPECT_EQ(slider->value(), 0);
    EXPECT_FALSE(viewer->simulationDiagnostics().value("active").toBool());
    EXPECT_DOUBLE_EQ(viewer->simulationDiagnostics().value("chuckRotationDeg").toDouble(), 0.0);

    // 2. Nest Result Context Simulation (Island co-edge + Sort by face + Travel links)
    NestRequest nReq;
    nReq.scope = NestScope::All;
    nReq.stockRows = {{c->layerProject().parts.front().sectionKey, 6000.0, 999}};
    nReq.gapMm = 2.0;
    nReq.identicalCommonLine = true;
    nReq.islandCommonLine = true;
    ASSERT_TRUE(c->autoNest(nReq, &err)) << err.toStdString();
    const std::string resId = c->layerProject().results.front().id;
    ASSERT_TRUE(c->sortResultByFace(resId, 120.0, &err)) << err.toStdString();
    c->setLayerResultContext(resId);
    QApplication::processEvents();

    // Verify Result 3D camera aligns +Y_cam screen-up (ADR-001 / Inspire 1:1)
    const auto resCam = viewer->camSceneDiagnostics().value("camera").toObject();
    const auto resUp = resCam.value("up").toArray();
    const auto resEye = resCam.value("eye").toArray();
    const auto resCenter = resCam.value("center").toArray();
    ASSERT_EQ(resUp.size(), 3);
    EXPECT_GT(resUp[1].toDouble(), 0.75) << "+Y_cam must point upward on screen in Result 3D view";
    EXPECT_LT(resEye[0].toDouble(), resCenter[0].toDouble());

    EXPECT_TRUE(playBtn->isEnabled());
    slider->setValue(55);
    QApplication::processEvents();
    const auto resDiag = viewer->simulationDiagnostics();
    EXPECT_TRUE(resDiag.value("active").toBool());
    EXPECT_GE(resDiag.value("travelWireCount").toInt(), 1);
    EXPECT_LT(std::abs(resDiag.value("localNormalX").toDouble()), 1e-9);
    stopBtn->click();
    QApplication::processEvents();
    EXPECT_FALSE(viewer->simulationDiagnostics().value("active").toBool());

    // 3. Dynamic Head-Section Collision Detection on H-Beam Web Hole Before vs After PC-12 Auto Anti-Collision!
    {
        PartDrawSpec hSpec;
        hSpec.profile.type = ProfileType::HBeam;
        hSpec.profile.width = 100.0;
        hSpec.profile.height = 100.0;
        hSpec.profile.wallThickness = 8.0;
        hSpec.profile.webThickness = 6.0;
        hSpec.profile.length = 240.0;
        hSpec.authoredInSmartDraw = true;
        SmartDrawFeature webHole;
        webHole.id = "web-near-flange";
        webHole.name = "Web Hole Near Flange";
        SmartBranchHole bh;
        bh.shape = BranchShapeKind::Circle;
        bh.diameterMm = 14.0;
        bh.throughAll = true;
        bh.extrudeFromCenter = true;
        bh.extrusionLengthMm = 40.0;
        bh.xMm = 120.0;
        bh.yMm = 31.0; // Only 11 mm below top inner flange (y = +42 mm) -> BC.BM03E.1002 collides when horizontal!
        bh.zMm = 0.0;
        bh.rxDeg = 90.0; // Rotate cutter around +X so hole pierces H-beam web horizontally along Z
        webHole.data = bh;
        hSpec.smartFeatures.push_back(webHole);
        ASSERT_TRUE(c->createSmartDrawnPart(hSpec, &err)) << err.toStdString();
        const std::string hId = c->layerWorkspace().partId;
        ASSERT_TRUE(c->compileCamPaths(hId, &err)) << err.toStdString();

        const auto trajBefore = buildPartSimTrajectory(*c);
        ASSERT_TRUE(trajBefore.valid);
        EXPECT_GT(trajBefore.collisionSampleCount, 0)
            << "BC.BM03E.1002 must detect flange interference on H-beam web near top flange";

        // Scrub viewer to first colliding sample and verify visual warning banner activates
        double collidePct = 50.0;
        for (const auto &s : trajBefore.samples) {
            if (s.headCollision) { collidePct = s.pct; break; }
        }
        const auto poseCollide = evaluateSimPose(trajBefore, collidePct);
        EXPECT_TRUE(poseCollide.headCollision);
        viewer->applyDynamicSimulationPose(poseCollide, trajBefore.travelLinks, "BC.BM03E.1002");
        auto *warnBanner = viewer->findChild<QLabel *>("simCollisionWarning");
        ASSERT_NE(warnBanner, nullptr);
        EXPECT_FALSE(warnBanner->isHidden());
        viewer->clearDynamicSimulationPose();

        // Now run PC-12 Auto anti-collision and verify interference count drops!
        ContourVectorProfile antiCol;
        antiCol.headName = "BC.BM03E.1002";
        antiCol.followHeightMm = 1.0;
        antiCol.allowanceMm = 2.0;
        antiCol.deviationDistanceMm = 20.0;
        ASSERT_TRUE(c->applyAutoAntiCollisionScope(antiCol, false, &err)) << err.toStdString();
        ASSERT_TRUE(c->compileCamPaths(hId, &err)) << err.toStdString();
        const auto trajAfter = buildPartSimTrajectory(*c);
        ASSERT_TRUE(trajAfter.valid);
        EXPECT_LT(trajAfter.collisionSampleCount, trajBefore.collisionSampleCount);
        for (const auto &s : trajAfter.samples) {
            EXPECT_LT(std::abs(s.localNormal.x), 1e-9);
        }
    }
}

TEST(AdvancedNestAndSimR62, ThreeCycleLtcpG3RoundTripAndG4Strict4AxisExport) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    io::QtAtomicFileStore store;
    QString err;

    DocumentController c;
    const std::string p1 = createConcaveArcPart(c, false, 80.0, 40.0, 0.0, 2.0, 240.0, 80.0, 40.0, 3, "ArcMain");
    PartDrawSpec shortSpec;
    shortSpec.profile.type = ProfileType::Rectangular;
    shortSpec.profile.width = 80.0;
    shortSpec.profile.height = 40.0;
    shortSpec.profile.cornerRadius = 0.0;
    shortSpec.profile.wallThickness = 2.0;
    shortSpec.profile.length = 95.0;
    ASSERT_TRUE(c.createStandardPart(shortSpec, &err)) << err.toStdString();
    const std::string p2 = c.layerWorkspace().partId;
    ASSERT_TRUE(c.setPartDemand(p2, 2));

    // Apply Part Correction (PC-12 contour vector) + Craft (Lead) on p1 before Advanced Nest
    c.activatePart(p1);
    ContourVectorProfile vp1;
    vp1.headName = "BC.BM03E.1002";
    vp1.followHeightMm = 1.2;
    vp1.allowanceMm = 2.0;
    vp1.deviationDistanceMm = 20.0;
    ASSERT_TRUE(c.applyAutoAntiCollisionScope(vp1, false, &err)) << err.toStdString();

    NestRequest req;
    req.scope = NestScope::All;
    req.stockRows = {{c.layerProject().parts.front().sectionKey, 6000.0, 999}};
    req.gapMm = 2.0;
    req.reservedTailMm = 10.0;
    req.identicalCommonLine = true;
    req.islandCommonLine = true;
    req.islandToolpath = IslandToolpathMode::ChainingCut;
    req.tailPolicy.enabled = true;
    req.tailPolicy.preference = TailPartPreference::ShortPart;
    req.tailPolicy.minLengthMm = 50.0;
    req.tailPolicy.maxLengthMm = 150.0;
    req.tailPolicy.strategyPrefer = TailStrategyPrefer::Condition;
    req.tailPolicy.tailIntervalMm = 8.0;
    ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();

    const std::string resId = c.layerProject().results.front().id;
    ASSERT_TRUE(c.sortResultByFace(resId, 100.0, &err)) << err.toStdString();
    const auto original = c.captureProject();

    for (int cycle = 0; cycle < 3; ++cycle) {
        SCOPED_TRACE("G3/G4 Cycle " + std::to_string(cycle));
        const QString g3Path = dir.filePath(QString("r62-adv-nest-sim-%1.ltcp").arg(cycle));
        ASSERT_TRUE(c.saveProject(g3Path, store, &err)) << err.toStdString();
        ASSERT_TRUE(c.openProject(g3Path, store, &err)) << err.toStdString();

        const auto reopened = c.captureProject();
        EXPECT_EQ(reopened.project, original.project);
        EXPECT_EQ(reopened.assets, original.assets);

        const auto &restoredRes = c.layerProject().results.front();
        EXPECT_TRUE(restoredRes.stock->allowIslandCoEdge);
        EXPECT_TRUE(restoredRes.stock->tailPolicy.enabled);
        EXPECT_DOUBLE_EQ(restoredRes.stock->tailPolicy.tailIntervalMm, 8.0);
        EXPECT_TRUE(restoredRes.placementItems.back().placedInTail);

        // Verify simulation trajectory builds cleanly after reopen
        const auto simTraj = buildResultSimTrajectory(c, restoredRes.id);
        ASSERT_TRUE(simTraj.valid);
        for (const auto &smp : simTraj.samples) {
            EXPECT_LT(std::abs(smp.localNormal.x), 1e-9);
        }

        // Export .ltcp G4 job and verify strict 4-axis |pt.normal.x| < 1e-9 across 100% of samples
        auto job = c.prepareJobExport(ResultScope::All, QString::fromStdString(restoredRes.id), {}, &err);
        ASSERT_NE(job, nullptr) << err.toStdString();
        const QString g4Path = dir.filePath(QString("r62-job-%1.ltcp").arg(cycle));
        ASSERT_TRUE(c.writeJobExport(job, g4Path, store, &err)) << err.toStdString();
        const auto decoded = io::readCamJobFile(store, std::filesystem::path(g4Path.toStdWString()));
        const auto evaluated = evaluateCamJob(decoded.job, 1000000);
        ASSERT_TRUE(evaluated.isOk()) << evaluated.error().message;
        ASSERT_FALSE(evaluated.value().empty());
        for (const auto &pt : evaluated.value()) {
            EXPECT_LT(std::abs(pt.normal.x), 1e-9);
            EXPECT_NEAR(pt.normal.length(), 1.0, 1e-6);
        }
    }
}

TEST(AdvancedNestAndSimR62, AdversarialNs02Ns04RoundCircleIslandAndFreeRotate3D) {
    // 1. Exact NS-02 & NS-04 EmpowerTubekit benchmark:
    //    Circle D50 t1, straight body 100 mm, Left = Concave arc D50.1 (depth = 25.05 - sqrt(25.05^2 - 25^2) = 23.46807 mm)
    const double rTube = 25.0;
    const double rArc = 25.05;
    const double arcDepth = rArc - std::sqrt(rArc * rArc - rTube * rTube);
    const double totalLen = 100.0 + arcDepth; // 123.46807 mm

    auto addRoundSaddlePart = [&](DocumentController &c, double rotXDeg, int demand) -> std::string {
        PartDrawSpec spec;
        spec.profile.type = ProfileType::Round;
        spec.profile.outerRadius = rTube;
        spec.profile.wallThickness = 1.0;
        spec.profile.length = totalLen;
        spec.authoredInSmartDraw = true;
        SmartDrawFeature feat;
        feat.id = "round-concave-arc";
        feat.name = "Round Concave Arc";
        SmartArcEnd ae;
        ae.rightEnd = false;
        ae.radiusMm = rArc;
        ae.penetrationMm = arcDepth - rArc;
        ae.rotateXDeg = rotXDeg;
        ae.reverseAxis = true;
        ae.endProfileKind = EndCutProfileKind::Arc;
        feat.data = ae;
        spec.smartFeatures.push_back(feat);
        QString err;
        EXPECT_TRUE(c.createSmartDrawnPart(spec, &err)) << err.toStdString();
        const std::string id = c.layerWorkspace().partId;
        EXPECT_TRUE(c.setPartDemand(id, demand));
        return id;
    };

    // NS-02 multi-stock (250 x 1 + 200 x 1, gap = 2, tail = 10, Identical = ON, Island = ON, Free rotate = ON)
    {
        DocumentController c;
        QString err;
        ASSERT_FALSE(addRoundSaddlePart(c, 0.0, 3).empty());
        const std::string secKey = c.layerProject().parts.front().sectionKey;
        NestRequest req;
        req.scope = NestScope::All;
        req.gapMm = 2.0;
        req.reservedTailMm = 10.0;
        req.freeCircleRotation = true;
        req.identicalCommonLine = true;
        req.islandCommonLine = true;
        req.prioritizeUtilization = true;
        req.stockRows = {{secKey, 250.0, 1}, {secKey, 200.0, 1}};
        ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();
        ASSERT_EQ(c.layerProject().results.size(), 2u);
        const auto &r1 = c.layerProject().results[0];
        const auto &r2 = c.layerProject().results[1];
        EXPECT_EQ(r1.placementItems.size(), 2u);
        EXPECT_NEAR(r1.stock->usedSpanMm, 223.468, 0.02);
        EXPECT_NEAR(r1.stock->lengthMm - r1.stock->usedSpanMm, 26.532, 0.02);
        EXPECT_TRUE(r1.placementItems[1].islandCoEdgeWithPrev);
        EXPECT_EQ(r2.placementItems.size(), 1u);
        EXPECT_NEAR(r2.stock->usedSpanMm, 123.468, 0.02);

        double overlapVol = -1.0;
        EXPECT_TRUE(c.verifyResult3DNonOverlap(r1.id, &overlapVol, &err)) << err.toStdString();
        EXPECT_LT(overlapVol, 1e-2);
    }

    // NS-04 single-stock (500 x 1, demand = 3 -> Used = 346.937 mm, 4 lens island sub-arcs)
    {
        DocumentController c;
        QString err;
        ASSERT_FALSE(addRoundSaddlePart(c, 0.0, 3).empty());
        const std::string secKey = c.layerProject().parts.front().sectionKey;
        NestRequest req;
        req.scope = NestScope::All;
        req.gapMm = 2.0;
        req.reservedTailMm = 10.0;
        req.freeCircleRotation = true;
        req.identicalCommonLine = true;
        req.islandCommonLine = true;
        req.stockRows = {{secKey, 500.0, 1}};
        ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();
        ASSERT_EQ(c.layerProject().results.size(), 1u);
        const auto &res = c.layerProject().results.front();
        ASSERT_EQ(res.placementItems.size(), 3u);
        EXPECT_NEAR(res.stock->usedSpanMm, 346.936, 0.03);
        EXPECT_TRUE(res.placementItems[1].coEdgeWithPrev);
        EXPECT_TRUE(res.placementItems[2].islandCoEdgeWithPrev);

        const auto scene = buildResultScene(c.doc(), res.id);
        ASSERT_TRUE(scene.has_value());
        std::size_t islandArcCount = 0;
        for (const auto &sc : scene->placements[2].contours) {
            islandArcCount = std::max(islandArcCount, sc.islandSubs.size());
        }
        EXPECT_GE(islandArcCount, 4u);
    }

    // Arbitrary phase-rotated SmartArcEnd (37 deg vs 0 deg) on Circle D50: Free rotate(circle) unlocks deep interlock
    {
        DocumentController c;
        QString err;
        const std::string p0 = addRoundSaddlePart(c, 0.0, 1);
        const std::string p37 = addRoundSaddlePart(c, 37.0, 1);
        (void)p0;
        (void)p37;
        const std::string secKey = c.layerProject().parts.front().sectionKey;
        NestRequest fixedReq;
        fixedReq.scope = NestScope::All;
        fixedReq.gapMm = 2.0;
        fixedReq.reservedTailMm = 10.0;
        fixedReq.freeCircleRotation = false;
        fixedReq.islandCommonLine = true;
        fixedReq.stockRows = {{secKey, 600.0, 5}};
        ASSERT_TRUE(c.autoNest(fixedReq, &err)) << err.toStdString();
        const double spanNoFreeRot = c.layerProject().results.front().stock->usedSpanMm;

        NestRequest freeReq = fixedReq;
        freeReq.freeCircleRotation = true;
        ASSERT_TRUE(c.autoNest(freeReq, &err)) << err.toStdString();
        const double spanWithFreeRot = c.layerProject().results.front().stock->usedSpanMm;
        EXPECT_LT(spanWithFreeRot + 5.0, spanNoFreeRot)
            << "Free rotate(circle) must align arbitrary 37-deg SmartArcEnd saddle phase on Circle";
    }
}

TEST(AdvancedNestAndSimR62, AdversarialPc02MirrorPc03RotateSectionAndStep3DSaddleNesting) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    io::QtAtomicFileStore store;
    QString err;

    // 1. PC-03 RotateSection(90 deg) on Circle D50 Concave Arc preserves 3D saddle cutoff & 3D nesting!
    {
        DocumentController c;
        PartDrawSpec spec;
        spec.profile.type = ProfileType::Round;
        spec.profile.outerRadius = 25.0;
        spec.profile.wallThickness = 1.5;
        spec.profile.length = 140.0;
        spec.authoredInSmartDraw = true;
        SmartDrawFeature feat;
        feat.id = "left-saddle";
        feat.name = "Left Saddle";
        SmartArcEnd ae;
        ae.rightEnd = false;
        ae.radiusMm = 25.1;
        ae.penetrationMm = (25.1 - std::sqrt(25.1 * 25.1 - 25.0 * 25.0)) - 25.1;
        ae.reverseAxis = true;
        feat.data = ae;
        spec.smartFeatures.push_back(feat);
        ASSERT_TRUE(c.createSmartDrawnPart(spec, &err)) << err.toStdString();
        const std::string pid = c.layerWorkspace().partId;
        ASSERT_TRUE(c.setPartDemand(pid, 2));

        PartCorrectionStep rotStep;
        rotStep.kind = PartCorrectionOpKind::RotateSection;
        rotStep.rotateAngleDeg = 90.0;
        ASSERT_TRUE(c.applyPartCorrectionToCurrentPart(rotStep, &err)) << err.toStdString();
        const auto &src = c.doc().library.front();
        double maxSpanX = 0.0;
        for (const auto &f : src.features.features) {
            if (!f.isEndCut()) continue;
            double lo = 1e9, hi = -1e9;
            for (const auto &pt : f.boundary3D.points) { lo = std::min(lo, pt.x); hi = std::max(hi, pt.x); }
            maxSpanX = std::max(maxSpanX, hi - lo);
        }
        EXPECT_GT(maxSpanX, 20.0) << "PC-03 RotateSection must preserve non-planar 3D saddle cutoff!";

        NestRequest req;
        req.scope = NestScope::All;
        req.stockRows = {{c.layerProject().parts.front().sectionKey, 600.0, 5}};
        req.gapMm = 2.0;
        req.freeCircleRotation = true;
        req.islandCommonLine = true;
        ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();
        const std::string resId = c.layerProject().results.front().id;
        double overlapVol = -1.0;
        EXPECT_TRUE(c.verifyResult3DNonOverlap(resId, &overlapVol, &err)) << err.toStdString();
        EXPECT_LT(overlapVol, 1e-2);

        const QString g3 = dir.filePath("pc03-saddle.ltcp");
        ASSERT_TRUE(c.saveProject(g3, store, &err)) << err.toStdString();
        ASSERT_TRUE(c.openProject(g3, store, &err)) << err.toStdString();
        auto job = c.prepareJobExport(ResultScope::All, QString::fromStdString(resId), {}, &err);
        ASSERT_NE(job, nullptr) << err.toStdString();
        const auto eval = evaluateCamJob(job->document.job, 500000);
        ASSERT_TRUE(eval.isOk()) << eval.error().message;
        for (const auto &pt : eval.value()) EXPECT_LT(std::abs(pt.normal.x), 1e-9);
    }

    // 2. PC-02 MirrorYoz on Rect 80x40 SmartPlaneCut (+45 deg Z-miter) + un-mirrored mate interlocks with zero 3D overlap!
    {
        DocumentController c;
        auto makeZPlaneMiter = [&]() -> std::string {
            PartDrawSpec spec;
            spec.profile.type = ProfileType::Rectangular;
            spec.profile.width = 80.0;
            spec.profile.height = 40.0;
            spec.profile.wallThickness = 2.0;
            spec.profile.length = 200.0;
            spec.authoredInSmartDraw = true;
            SmartDrawFeature feat;
            feat.id = "right-z-miter";
            feat.name = "Right Z Miter";
            SmartPlaneCut pc;
            pc.xMm = 160.0;
            pc.ryDeg = 45.0; // Normal tilted in (X, Z) plane -> 80 mm Z-miter span!
            pc.cutLeftSide = false;
            feat.data = pc;
            spec.smartFeatures.push_back(feat);
            EXPECT_TRUE(c.createSmartDrawnPart(spec, &err)) << err.toStdString();
            return c.layerWorkspace().partId;
        };
        const std::string unmirrored = makeZPlaneMiter();
        const std::string mirrored = makeZPlaneMiter();
        (void)unmirrored;
        c.activatePart(mirrored);
        PartCorrectionStep mirStep;
        mirStep.kind = PartCorrectionOpKind::MirrorYoz;
        ASSERT_TRUE(c.applyPartCorrectionToCurrentPart(mirStep, &err)) << err.toStdString();

        NestRequest req;
        req.scope = NestScope::All;
        req.stockRows = {{c.layerProject().parts.front().sectionKey, 1000.0, 5}};
        req.gapMm = 2.0;
        req.disableZRotation = true; // Keep both facing right->left without Z flip to test mirror slope directly
        ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();
        const std::string resId = c.layerProject().results.front().id;
        double overlapVol = -1.0;
        EXPECT_TRUE(c.verifyResult3DNonOverlap(resId, &overlapVol, &err)) << err.toStdString();
        EXPECT_LT(overlapVol, 1e-2);
    }

#ifdef LTC_HAS_OCCT
    // 3. Closed-tube STEP import with 3D cylindrical saddle end cut nests with 3D interlock & survives 3-cycle G3/G4!
    {
        PartDrawSpec saddleSpec;
        saddleSpec.profile.type = ProfileType::Round;
        saddleSpec.profile.outerRadius = 25.0;
        saddleSpec.profile.wallThickness = 2.0;
        saddleSpec.profile.length = 150.0;
        saddleSpec.authoredInSmartDraw = true;
        SmartDrawFeature sf;
        sf.id = "step-arc";
        sf.name = "Step Arc";
        SmartArcEnd ae;
        ae.rightEnd = false;
        ae.radiusMm = 25.2;
        ae.penetrationMm = (25.2 - std::sqrt(25.2 * 25.2 - 25.0 * 25.0)) - 25.2;
        ae.reverseAxis = true;
        sf.data = ae;
        saddleSpec.smartFeatures.push_back(sf);

        auto builder = GeometryFactory::createPartBuilder();
        OcctTubeAnalyzer analyzer;
        ASSERT_TRUE(builder->buildInto(saddleSpec, analyzer).isOk());
        STEPControl_Writer writer;
        ASSERT_EQ(writer.Transfer(analyzer.getNormalizedShape(), STEPControl_AsIs), IFSelect_RetDone);
        const QString stepPath = dir.filePath("round-saddle-3d.step");
        ASSERT_EQ(writer.Write(stepPath.toStdString().c_str()), IFSelect_RetDone);

        DocumentController c;
        c.importStep(stepPath, ImportOptions{});
        ASSERT_EQ(c.doc().library.size(), 1u);
        const std::string pid = c.doc().library.front().id;
        ASSERT_TRUE(c.setPartDemand(pid, 2));

        // Non-planar STEP saddle cutoff must have planar == false and populated endBoundary3D
        bool foundNonPlanarStepCutoff = false;
        for (const auto &cb : c.layerProject().parts.front().contours) {
            if (cb.kind == ContourKind::Cutoff && !cb.endBoundary3D.empty()) {
                foundNonPlanarStepCutoff = !cb.planar;
            }
        }
        EXPECT_TRUE(foundNonPlanarStepCutoff);

        NestRequest req;
        req.scope = NestScope::All;
        req.stockRows = {{c.layerProject().parts.front().sectionKey, 600.0, 5}};
        req.gapMm = 2.0;
        req.freeCircleRotation = true;
        req.islandCommonLine = true;
        ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();
        const auto &res = c.layerProject().results.front();
        ASSERT_EQ(res.placementItems.size(), 2u);
        EXPECT_LT(res.stock->usedSpanMm, 2.0 * res.placementItems[0].lengthMm - 15.0)
            << "STEP 3D saddle tube must achieve true 3D saddle interlock!";
        double overlapVol = -1.0;
        EXPECT_TRUE(c.verifyResult3DNonOverlap(res.id, &overlapVol, &err)) << err.toStdString();
        EXPECT_LT(overlapVol, 1e-2);

        const auto orig = c.captureProject();
        for (int cyc = 0; cyc < 3; ++cyc) {
            const QString g3Path = dir.filePath(QString("step-saddle-%1.ltcp").arg(cyc));
            ASSERT_TRUE(c.saveProject(g3Path, store, &err)) << err.toStdString();
            ASSERT_TRUE(c.openProject(g3Path, store, &err)) << err.toStdString();
            EXPECT_EQ(c.captureProject().project, orig.project);
        }
    }
#endif
}

TEST(AdvancedNestAndSimR62, AdversarialSmartPlaneCutSp04AndTripleVsSingleVsChainingG4) {
    QString err;
    // 1. SmartPlaneCut 45-deg miter + SP-04 Male/Female splicing (beginMiterDeg == 0 on CamProfile!)
    {
        DocumentController c;
        auto makeSmartMiterSpliced = [&](SplicingKind kind) -> std::string {
            PartDrawSpec spec;
            spec.profile.type = ProfileType::Square;
            spec.profile.width = 50.0;
            spec.profile.height = 50.0;
            spec.profile.cornerRadius = 2.0;
            spec.profile.wallThickness = 3.0;
            spec.profile.length = 160.0;
            spec.authoredInSmartDraw = true;
            SmartDrawFeature fL, fR;
            fL.id = "smart-miter-l";
            fL.name = "Left Miter";
            SmartPlaneCut pcL;
            pcL.xMm = 25.0;
            pcL.rzDeg = 45.0;
            pcL.cutLeftSide = true;
            fL.data = pcL;
            fR.id = "smart-miter-r";
            fR.name = "Right Miter";
            SmartPlaneCut pcR;
            pcR.xMm = 135.0;
            pcR.rzDeg = 45.0;
            pcR.cutLeftSide = false;
            fR.data = pcR;
            spec.smartFeatures = {fL, fR};
            EXPECT_TRUE(c.createSmartDrawnPart(spec, &err)) << err.toStdString();
            const std::string id = c.layerWorkspace().partId;
            c.selectAllFeatures();
            c.applyMaleFemaleSplicing(kind, 1.0);
            return id;
        };
        const std::string mId = makeSmartMiterSpliced(SplicingKind::Male);
        const std::string fId = makeSmartMiterSpliced(SplicingKind::Female);
        const std::string secKey = c.layerProject().parts.front().sectionKey;

        ASSERT_TRUE(c.setPartDemand(mId, 2));
        ASSERT_TRUE(c.setPartDemand(fId, 0));
        NestRequest req;
        req.scope = NestScope::All;
        req.stockRows = {{secKey, 2000.0, 5}};
        req.gapMm = 2.0;
        ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();
        const double spanMM = c.layerProject().results.front().stock->usedSpanMm;

        ASSERT_TRUE(c.setPartDemand(mId, 1));
        ASSERT_TRUE(c.setPartDemand(fId, 1));
        ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();
        const double spanMF = c.layerProject().results.front().stock->usedSpanMm;
        EXPECT_LT(spanMF + 2.0, spanMM)
            << "SmartPlaneCut + SP-04 Male+Female must interlock closer than Male+Male";
    }

    // 2. TripleCut vs SinglePartCut vs ChainingCut distinct G4 evaluation + Engrave cutoff preservation
    {
        DocumentController c;
        const std::string p1 = createConcaveArcPart(c, false, 80.0, 40.0, 0.0, 2.0, 240.0, 80.0, 40.0, 3, "ArcMode");
        // Assign cutoffs to Layer 8 (Engrave) to prove Engrave island cutoffs are preserved in G4!
        c.activatePart(p1);
        auto aDraft = c.beginLayerAssign();
        aDraft.all = true;
        aDraft.filter = ContourKind::Cutoff;
        aDraft.target = layerId(8);
        c.commitAssign(aDraft);

        auto evalMode = [&](IslandToolpathMode mode) -> std::vector<CamEvaluatedPoint> {
            NestRequest req;
            req.scope = NestScope::All;
            req.stockRows = {{c.layerProject().parts.front().sectionKey, 6000.0, 10}};
            req.gapMm = 2.0;
            req.identicalCommonLine = true;
            req.islandCommonLine = true;
            req.islandToolpath = mode;
            EXPECT_TRUE(c.autoNest(req, &err)) << err.toStdString();
            const std::string rId = c.layerProject().results.front().id;
            auto job = c.prepareJobExport(ResultScope::Current, QString::fromStdString(rId), {}, &err);
            EXPECT_NE(job, nullptr) << err.toStdString();
            auto res = evaluateCamJob(job->document.job, 500000);
            EXPECT_TRUE(res.isOk()) << res.error().message;
            return res.isOk() ? res.value() : std::vector<CamEvaluatedPoint>{};
        };

        const auto singlePts = evalMode(IslandToolpathMode::SinglePartCut);
        const auto triplePts = evalMode(IslandToolpathMode::TripleCut);
        const auto chainPts = evalMode(IslandToolpathMode::ChainingCut);
        ASSERT_FALSE(singlePts.empty());
        ASSERT_FALSE(triplePts.empty());
        ASSERT_FALSE(chainPts.empty());
        EXPECT_GT(triplePts.size(), singlePts.size())
            << "TripleCut must subdivide longest island run with midpoint relief pass in G4!";
        bool anyEngrave = false;
        for (const auto &pt : triplePts) {
            if (pt.role == CamPathRole::Engrave) anyEngrave = true;
            EXPECT_LT(std::abs(pt.normal.x), 1e-9);
        }
        EXPECT_TRUE(anyEngrave) << "Engrave island cutoffs must never be silently dropped in G4!";
    }
}

TEST(AdvancedNestAndSimR62, AdversarialViewportHudBoundsOpaqueSerialAndSmoothNormals) {
    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();

    auto *c = win.findChild<DocumentController *>();
    auto *viewer = win.findChild<TubeViewerWidget *>();
    ASSERT_NE(c, nullptr);
    ASSERT_NE(viewer, nullptr);

    QString err;
    // 1. Verify Result HUD label does NOT stretch full-width across 3D viewport and serials use opaque background
    const std::string p1 = createConcaveArcPart(*c, false, 80.0, 40.0, 0.0, 2.0, 240.0, 80.0, 40.0, 3, "HudPart");
    (void)p1;
    NestRequest nReq;
    nReq.scope = NestScope::All;
    nReq.stockRows = {{c->layerProject().parts.front().sectionKey, 6000.0, 10}};
    nReq.gapMm = 2.0;
    nReq.identicalCommonLine = true;
    nReq.islandCommonLine = true;
    ASSERT_TRUE(c->autoNest(nReq, &err)) << err.toStdString();
    const std::string resId = c->layerProject().results.front().id;
    c->setLayerResultContext(resId);
    QApplication::processEvents();

    auto *hud = viewer->findChild<QLabel *>("tubeInfoOverlay");
    ASSERT_NE(hud, nullptr);
    EXPECT_FALSE(hud->isHidden());
    EXPECT_LT(hud->width(), static_cast<int>(viewer->width() * 0.72))
        << "tubeInfoOverlay must wrap tightly around text rather than stretching full viewport width!";

    int yellowIslandLabels = 0;
    for (auto *lbl : viewer->findChildren<QLabel *>()) {
        if (lbl == hud || lbl->objectName() == "simCollisionWarning" || lbl->text().isEmpty()) continue;
        const QString css = lbl->styleSheet();
        if (css.contains("#B45309", Qt::CaseInsensitive) || css.contains("#ffd800", Qt::CaseInsensitive)) {
            ++yellowIslandLabels;
            EXPECT_FALSE(css.contains("transparent", Qt::CaseInsensitive))
                << "WGL OpenGL serial labels must use opaque background to prevent 30 FPS alpha smearing!";
        }
    }
    EXPECT_GE(yellowIslandLabels, 2);

    // 2. Verify rounded-corner Square R8 smooth fillet normals & TSteel web horizontal normal + long straight trail retention
    {
        c->setLayerPartContext();
        PartDrawSpec rSpec;
        rSpec.profile.type = ProfileType::Square;
        rSpec.profile.width = 60.0;
        rSpec.profile.height = 60.0;
        rSpec.profile.cornerRadius = 8.0;
        rSpec.profile.wallThickness = 3.0;
        rSpec.profile.length = 180.0;
        ASSERT_TRUE(c->createStandardPart(rSpec, &err)) << err.toStdString();
        // Without compiling CAM paths, exercise fallback boundary3D normal & trail builder directly!
        const auto fbTraj = buildPartSimTrajectory(*c);
        ASSERT_TRUE(fbTraj.valid);
        bool sawObliqueFilletNormal = false;
        for (const auto &s : fbTraj.samples) {
            EXPECT_LT(std::abs(s.localNormal.x), 1e-9);
            if (std::abs(s.localNormal.y) > 0.25 && std::abs(s.localNormal.z) > 0.25) {
                sawObliqueFilletNormal = true;
            }
        }
        EXPECT_TRUE(sawObliqueFilletNormal)
            << "Rounded-corner Square R8 fallback simulation must produce smooth fillet normals!";

        const auto pose100 = evaluateSimPose(fbTraj, 100.0);
        double totalTrailLen = 0.0;
        for (const auto &chain : pose100.completedCutTrails) {
            for (std::size_t k = 0; k + 1 < chain.size(); ++k) {
                totalTrailLen += (chain[k + 1] - chain[k]).length();
            }
        }
        EXPECT_GT(totalTrailLen, 400.0)
            << "completedCutTrails must retain long >15 mm straight wall cuts without dropping segments!";
    }
    {
        PartDrawSpec tSpec;
        tSpec.profile.type = ProfileType::TSteel;
        tSpec.profile.width = 80.0;
        tSpec.profile.height = 80.0;
        tSpec.profile.wallThickness = 6.0;
        tSpec.profile.webThickness = 6.0;
        tSpec.profile.length = 180.0;
        ASSERT_TRUE(c->createStandardPart(tSpec, &err)) << err.toStdString();
        const auto tTraj = buildPartSimTrajectory(*c);
        ASSERT_TRUE(tTraj.valid);
        bool sawHorizontalStemNormal = false;
        for (const auto &s : tTraj.samples) {
            if (s.surfacePos.y < 10.0 && s.role == SimMotionRole::Cut) {
                if (std::abs(s.localNormal.z) > 0.9) sawHorizontalStemNormal = true;
            }
        }
        EXPECT_TRUE(sawHorizontalStemNormal)
            << "TSteel stem cut samples must orient normal horizontally along +-Z, never straight through top flange!";
    }
}
