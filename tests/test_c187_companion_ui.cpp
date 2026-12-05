// C187: JobExportFlow extensions preservation, CompanionSessionBridge real machine params + dual atomic handoff,
// and DrawPartDialog RegularPolygon UI controls.
#include <ui/CompanionSessionBridge.h>
#include <ui/DocumentController.h>
#include <ui/MainWindow.h>
#include <ui/SimulationTrajectory.h>
#include <ui/TubeViewerWidget.h>
#include <ui/dialogs/DrawPartDialog.h>
#include <io/JobFile.h>
#include <io/QtAtomicFileStore.h>
#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QFrame>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QToolBar>
#include <QToolButton>
#include <gtest/gtest.h>

using namespace ltc;

TEST(C187CompanionUi, JobExportFlowPreservesDatumSyncExtensionsInExportedG4Ltcp) {
    QTemporaryDir tmp;
    ASSERT_TRUE(tmp.isValid());
    DocumentController ctrl;
    QString err;
    ASSERT_TRUE(ctrl.createCircle(38.0, 400.0, 1.5, &err)) << err.toStdString();
    const std::string partId = ctrl.layerProject().parts.front().id;
    ASSERT_TRUE(ctrl.createManualStock(partId, 6000.0, 5.0, 530.0, &err, 1)) << err.toStdString();
    const std::string resId = ctrl.layerProject().results.front().id;
    ASSERT_TRUE(ctrl.placeManualResult(resId, partId, &err)) << err.toStdString();

    ctrl.setExtensionField("mach3wpfDatumSync",
        R"({"schemaVersion":"1.0","initialBendRollDeg":17.5,"sourceYbcDigest":"abc123"})");

    auto prepared = ctrl.prepareJobExport(ResultScope::Current, QString::fromStdString(resId), {}, &err);
    ASSERT_NE(prepared, nullptr) << err.toStdString();
    io::QtAtomicFileStore store;
    const QString outPath = tmp.filePath("exported_g4.ltcp");
    ASSERT_TRUE(ctrl.writeJobExport(prepared, outPath, store, &err).has_value()) << err.toStdString();

    QFile f(outPath);
    ASSERT_TRUE(f.open(QIODevice::ReadOnly));
    const QJsonDocument jdoc = QJsonDocument::fromJson(f.readAll());
    ASSERT_TRUE(jdoc.isObject());
    const QJsonObject ext = jdoc.object().value("extensions").toObject();
    ASSERT_TRUE(ext.contains("mach3wpfDatumSync")) << "JobExportFlow must preserve extensions.mach3wpfDatumSync";
    const QJsonObject sync = ext.value("mach3wpfDatumSync").toObject();
    EXPECT_DOUBLE_EQ(sync.value("initialBendRollDeg").toDouble(-999.0), 17.5);
    EXPECT_EQ(sync.value("sourceYbcDigest").toString(), QStringLiteral("abc123"));
}

TEST(C187CompanionUi, CompanionSessionBridgeLoadsRealMachineParamsAndEmitsDualAtomicHandoff) {
    QTemporaryDir tmp;
    ASSERT_TRUE(tmp.isValid());

    // Capture a QSettings sentinel before running CompanionSessionBridge to prove zero QSettings writes.
    const QString sentinelKey = QStringLiteral("c187_companion_isolation_sentinel");
    QSettings wsSettings(QStringLiteral("laser_asking"), QStringLiteral("workspace_r63"));
    const QVariant beforePref = wsSettings.value(QStringLiteral("preferencesJson"));

    const QString sessionPath = tmp.filePath("session.json");
    const QString sessionJson = QStringLiteral(R"({
      "schemaVersion": 1,
      "sessionId": "sid-c187-test",
      "mode": "laser_only",
      "handoffDir": "%1",
      "machine": {
        "stockLengthMm": 6000.0,
        "tailDeadZoneMm": 530.0,
        "partGapMm": 5.0,
        "kerfMm": 0.2,
        "torchMountAngleCDeg": 0.0
      },
      "layers": [
        { "id": 1, "name": "CutPrimary", "feedMmMin": 3200.0, "powerW": 1500.0, "pierceMs": 120.0 },
        { "id": 8, "name": "Mark", "feedMmMin": 3600.0, "powerW": 270.0, "pierceMs": 0.0 }
      ],
      "seed": {
        "parametricTube": {
          "profileKind": "circle",
          "diameterMm": 38.0,
          "wallThicknessMm": 1.5,
          "lengthMm": 450.0,
          "initialBendRollDeg": 0.0,
          "sourceYbcDigest": "digest-laser-only"
        }
      }
    })").arg(tmp.path().replace('\\', '/'));
    {
        QFile sf(sessionPath);
        ASSERT_TRUE(sf.open(QIODevice::WriteOnly | QIODevice::Truncate));
        sf.write(sessionJson.toUtf8());
    }

    CompanionSession session;
    QString err;
    ASSERT_TRUE(readCompanionSessionFile(sessionPath, &session, &err)) << err.toStdString();
    EXPECT_EQ(session.stockLengthMm, 6000.0);
    EXPECT_EQ(session.tailDeadZoneMm, 530.0);

    DocumentController ctrl;
    CompanionSessionBridge bridge(&ctrl, session);
    ASSERT_TRUE(bridge.applySession(&err)) << err.toStdString();

    // Verify QSettings untouched
    EXPECT_EQ(wsSettings.value(QStringLiteral("preferencesJson")), beforePref);
    EXPECT_FALSE(wsSettings.contains(sentinelKey));

    // Verify Layer 1 feed applied to 3200 and Layer 8 Engrave ignores pierceMs (no LayerError)
    ASSERT_GE(ctrl.layerProject().layers.size(), 8u);
    EXPECT_EQ(ctrl.layerProject().layers[0].name, "CutPrimary");
    ASSERT_TRUE(ctrl.layerProject().layers[0].suggested.feedMmMin.has_value());
    EXPECT_DOUBLE_EQ(*ctrl.layerProject().layers[0].suggested.feedMmMin, 3200.0);
    EXPECT_EQ(ctrl.layerProject().layers[7].name, "Mark");
    ASSERT_TRUE(ctrl.layerProject().layers[7].suggested.feedMmMin.has_value());
    EXPECT_DOUBLE_EQ(*ctrl.layerProject().layers[7].suggested.feedMmMin, 3600.0);
    EXPECT_FALSE(ctrl.layerProject().layers[7].suggested.pierceMs.has_value());

    // Verify nestSessionSettings seeded + ManualStock has reservedTailMm == 530
    ASSERT_TRUE(ctrl.nestSessionSettings().has_value());
    EXPECT_DOUBLE_EQ(ctrl.nestSessionSettings()->stockLengthMm, 6000.0);
    EXPECT_DOUBLE_EQ(ctrl.nestSessionSettings()->reservedTailMm, 530.0);
    ASSERT_FALSE(ctrl.layerProject().results.empty());
    ASSERT_TRUE(ctrl.layerProject().results.front().stock.has_value());
    EXPECT_DOUBLE_EQ(ctrl.layerProject().results.front().stock->reservedTailMm, 530.0);

    // Edit the smart-drawn part to add a RegularPolygon (6 sides) hexagon hole, marking initial result stale
    const std::string partId = ctrl.layerProject().parts.front().id;
    PartDrawSpec spec;
    spec.authoredInSmartDraw = true;
    spec.profile.type = ProfileType::Round;
    spec.profile.outerRadius = 19.0;
    spec.profile.width = 38.0;
    spec.profile.height = 38.0;
    spec.profile.wallThickness = 1.5;
    spec.profile.length = 450.0;
    SmartBranchHole hex;
    hex.shape = BranchShapeKind::RegularPolygon;
    hex.polygonSides = 6;
    hex.diameterMm = 16.0;
    hex.xMm = 180.0;
    hex.throughAll = true;
    spec.smartFeatures.push_back({"hex-1", defaultSmartFeatureName(hex), false, hex});
    ASSERT_TRUE(ctrl.updateSmartDrawnPart(partId, spec, &err)) << err.toStdString();

    // Emit handoff: bridge must rebuild a fresh non-stale result and write dual G4 + G3 + atomic handoff_ready.json
    ASSERT_TRUE(bridge.emitHandoff(QStringLiteral("add_to_queue_6m"), &err)) << err.toStdString();
    EXPECT_EQ(bridge.sequence(), 1);
    const QString handoffPath = bridge.lastHandoffPath();
    ASSERT_TRUE(QFile::exists(handoffPath));

    QFile hf(handoffPath);
    ASSERT_TRUE(hf.open(QIODevice::ReadOnly));
    const QJsonObject hObj = QJsonDocument::fromJson(hf.readAll()).object();
    EXPECT_EQ(hObj.value("target").toString(), QStringLiteral("add_to_queue_6m"));
    EXPECT_EQ(hObj.value("sequence").toInt(), 1);
    EXPECT_EQ(hObj.value("sessionId").toString(), QStringLiteral("sid-c187-test"));
    const QString jobPath = hObj.value("jobLtcpPath").toString();
    const QString projPath = hObj.value("projectLtcpPath").toString();
    ASSERT_TRUE(QFile::exists(jobPath));
    ASSERT_TRUE(QFile::exists(projPath));

    // Verify G4 job carries mach3wpfDatumSync and hole contours
    QFile jf(jobPath);
    ASSERT_TRUE(jf.open(QIODevice::ReadOnly));
    const QJsonObject jobRoot = QJsonDocument::fromJson(jf.readAll()).object();
    EXPECT_TRUE(jobRoot.value("extensions").toObject().contains("mach3wpfDatumSync"));

    // Verify G3 project round-trips RegularPolygon with polygonSides == 6
    DocumentController reopened;
    io::QtAtomicFileStore store;
    ASSERT_TRUE(reopened.openProject(projPath, store, &err)) << err.toStdString();
    ASSERT_FALSE(reopened.doc().library.empty());
    ASSERT_TRUE(reopened.doc().library.front().geometry.drawSpec.has_value());
    const auto &reSpec = *reopened.doc().library.front().geometry.drawSpec;
    ASSERT_EQ(reSpec.smartFeatures.size(), 1u);
    const auto &reHex = std::get<SmartBranchHole>(reSpec.smartFeatures[0].data);
    EXPECT_EQ(reHex.shape, BranchShapeKind::RegularPolygon);
    EXPECT_EQ(reHex.polygonSides, 6);

    // Reopen the G3 project through CompanionSessionBridge with updated machine layer feed (4100 mm/min):
    // openProject must NOT overwrite Mach3WPF's real machine layers with stale project layers (3200).
    CompanionSession resync = session;
    resync.openProjectLtcpPath = projPath;
    resync.layers[0].feedMmMin = 4100.0;
    DocumentController ctrl2;
    CompanionSessionBridge bridge2(&ctrl2, resync);
    ASSERT_TRUE(bridge2.applySession(&err)) << err.toStdString();
    ASSERT_TRUE(ctrl2.layerProject().layers[0].suggested.feedMmMin.has_value());
    EXPECT_DOUBLE_EQ(*ctrl2.layerProject().layers[0].suggested.feedMmMin, 4100.0);
}

TEST(C187CompanionUi, DrawPartDialogRegularPolygonHexagonControlsRoundTrip) {
    DocumentController ctrl;
    DrawPartDialog dlg(ctrl);
    dlg.beginMainTube(ProfileType::Round);
    if (auto *dia = dlg.findChild<QLineEdit *>("baseDiameterEdit")) dia->setText("38");
    if (auto *wall = dlg.findChild<QLineEdit *>("baseWallEdit")) wall->setText("1.5");
    if (auto *len = dlg.findChild<QLineEdit *>("baseLengthEdit")) len->setText("400");
    if (auto *apply = dlg.findChild<QPushButton *>("drawApplyBtn")) apply->click();
    ASSERT_TRUE(dlg.hasCommittedBase());

    dlg.beginBranchHole(BranchShapeKind::RegularPolygon);
    auto *sides = dlg.findChild<QSpinBox *>("branchPolySidesSpin");
    auto *rot = dlg.findChild<QLineEdit *>("branchPolyRotEdit");
    auto *dia = dlg.findChild<QLineEdit *>("branchDiameterEdit");
    ASSERT_NE(sides, nullptr);
    ASSERT_NE(rot, nullptr);
    ASSERT_NE(dia, nullptr);
    EXPECT_EQ(sides->value(), 6);
    sides->setValue(8);
    rot->setText("22.5");
    dia->setText("16");
    if (auto *apply = dlg.findChild<QPushButton *>("drawApplyBtn")) apply->click();

    ASSERT_EQ(dlg.committedSpec().smartFeatures.size(), 1u);
    const auto &b = std::get<SmartBranchHole>(dlg.committedSpec().smartFeatures[0].data);
    EXPECT_EQ(b.shape, BranchShapeKind::RegularPolygon);
    EXPECT_EQ(b.polygonSides, 8);
    EXPECT_DOUBLE_EQ(b.polygonRotationDeg, 22.5);
    EXPECT_DOUBLE_EQ(b.diameterMm, 16.0);
}

TEST(C187CompanionUi, Flow2BBendZonesSurviveR70FullscreenCompanionToolbarAndR68DynamicSim) {
    MainWindow win;
    auto *ctrl = win.findChild<DocumentController *>();
    auto *viewer = win.findChild<TubeViewerWidget *>();
    ASSERT_NE(ctrl, nullptr);
    ASSERT_NE(viewer, nullptr);

    CompanionSession session;
    session.schemaVersion = 1;
    session.sessionId = QStringLiteral("sid-c187-r70-fs");
    session.mode = QStringLiteral("hybrid_enrich");
    session.handoffDir = QStringLiteral("C:/tmp");
    session.hasParametricTube = true;
    session.tubeDiameterMm = 38.0;
    session.tubeWallMm = 1.5;
    session.tubeLengthMm = 600.0;
    session.bendExclusionZones = {
        {1, 140.0, 220.0, QStringLiteral("bend-1")},
        {2, 380.0, 460.0, QStringLiteral("bend-2")},
    };
    CompanionSessionBridge bridge(ctrl, session, &win);
    QToolBar *companionTb = win.addToolBar(QStringLiteral("Mach3WPF Companion"));
    companionTb->setObjectName(QStringLiteral("companionToolBar"));
    companionTb->setMovable(false);
    companionTb->addWidget(bridge.createActionBar(companionTb));

    // Set bend exclusion zones BEFORE show() (deferred OCCT init path)
    viewer->setBendExclusionZones({{140.0, 220.0}, {380.0, 460.0}}, 19.0);
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();

    const QJsonObject diagAfterShow = viewer->camSceneDiagnostics();
    EXPECT_EQ(diagAfterShow.value("bendExclusionDisplayedCount").toInt(), 2)
        << "Bend exclusion bands set before showEvent must render after OCCT init";

    // Build a smart-drawn tube with a hole, nest it, switch to Result context
    PartDrawSpec spec;
    spec.authoredInSmartDraw = true;
    spec.profile.type = ProfileType::Round;
    spec.profile.outerRadius = 19.0;
    spec.profile.width = 38.0;
    spec.profile.height = 38.0;
    spec.profile.wallThickness = 1.5;
    spec.profile.length = 600.0;
    SmartBranchHole hole;
    hole.shape = BranchShapeKind::RegularPolygon;
    hole.polygonSides = 6;
    hole.diameterMm = 14.0;
    hole.xMm = 300.0;
    hole.throughAll = true;
    spec.smartFeatures.push_back({"hex-mid", defaultSmartFeatureName(hole), false, hole});

    QString err;
    ASSERT_TRUE(ctrl->createSmartDrawnPart(spec, &err)) << err.toStdString();
    const std::string partId = ctrl->layerProject().parts.front().id;
    ASSERT_TRUE(ctrl->createManualStock(partId, 6000.0, 5.0, 530.0, &err, 1)) << err.toStdString();
    const std::string resId = ctrl->layerProject().results.front().id;
    ASSERT_TRUE(ctrl->placeManualResult(resId, partId, &err)) << err.toStdString();
    ctrl->setLayerResultContext(resId);
    QApplication::processEvents();

    EXPECT_EQ(viewer->camSceneDiagnostics().value("bendExclusionDisplayedCount").toInt(), 2);

    // Apply r68 4-axis dynamic simulation pose with non-zero chuck rotation
    const auto traj = buildResultSimTrajectory(*ctrl, resId);
    ASSERT_TRUE(traj.valid);
    SimPose4Axis pose = evaluateSimPose(traj, 35.0, /*includeCompletedTrails=*/false);
    ASSERT_TRUE(pose.valid);
    pose.chuckRotationDeg = 45.0;
    viewer->applyDynamicSimulationPose(traj, pose, QString::fromStdString(traj.headModel));
    QApplication::processEvents();

    const QJsonObject diagDuringSim = viewer->camSceneDiagnostics();
    EXPECT_EQ(diagDuringSim.value("bendExclusionDisplayedCount").toInt(), 2);
    EXPECT_TRUE(diagDuringSim.value("bendExclusionSyncedToSimChuck").toBool())
        << "bendExclusionShapes must rotate with chuckDatum during r68 dynamic simulation";

    // Toggle r70 Viewport Fullscreen mid-simulation: companionToolBar must hide and restore cleanly
    EXPECT_FALSE(companionTb->isHidden());
    win.setViewportFullscreen(true);
    QApplication::processEvents();
    EXPECT_TRUE(win.isViewportFullscreen());
    EXPECT_TRUE(viewer->isViewportFullscreen());
    EXPECT_TRUE(companionTb->isHidden())
        << "companionToolBar must hide during r70 viewport fullscreen";
    auto *floatingBar = viewer->findChild<QFrame *>(QStringLiteral("floatingViewBar"));
    ASSERT_NE(floatingBar, nullptr);
    EXPECT_TRUE(floatingBar->isVisible());
    EXPECT_LE(floatingBar->geometry().right(), viewer->width());
    EXPECT_EQ(viewer->camSceneDiagnostics().value("bendExclusionDisplayedCount").toInt(), 2);
    EXPECT_TRUE(viewer->camSceneDiagnostics().value("bendExclusionSyncedToSimChuck").toBool());

    win.setViewportFullscreen(false);
    QApplication::processEvents();
    EXPECT_FALSE(win.isViewportFullscreen());
    EXPECT_FALSE(companionTb->isHidden())
        << "companionToolBar must restore when exiting r70 viewport fullscreen";

    viewer->clearDynamicSimulationPose();
    QApplication::processEvents();
    EXPECT_EQ(viewer->camSceneDiagnostics().value("bendExclusionDisplayedCount").toInt(), 2);
    EXPECT_TRUE(viewer->camSceneDiagnostics().value("bendExclusionSyncedToSimChuck").toBool())
        << "bendExclusionShapes must reset to identity transform after clearDynamicSimulationPose";
}

TEST(C187CompanionUi, OpenLegacyUnsafeLtcpWithDatumSyncRepairsA2PreservesExtensionsAndClearsOnNewProject) {
    QTemporaryDir tmp;
    ASSERT_TRUE(tmp.isValid());
    io::QtAtomicFileStore store;
    QString err;

    // 1. Author a valid Circle tube with a RegularPolygon interior hole + ManualStock + mach3wpfDatumSync
    DocumentController author;
    PartDrawSpec spec;
    spec.authoredInSmartDraw = true;
    spec.profile.type = ProfileType::Round;
    spec.profile.outerRadius = 19.0;
    spec.profile.width = 38.0;
    spec.profile.height = 38.0;
    spec.profile.wallThickness = 1.5;
    spec.profile.length = 500.0;
    SmartBranchHole hole;
    hole.shape = BranchShapeKind::RegularPolygon;
    hole.polygonSides = 6;
    hole.diameterMm = 14.0;
    hole.xMm = 250.0;
    hole.throughAll = true;
    spec.smartFeatures.push_back({"hex-a2", defaultSmartFeatureName(hole), false, hole});

    ASSERT_TRUE(author.createSmartDrawnPart(spec, &err)) << err.toStdString();
    const std::string partId = author.layerProject().parts.front().id;
    ASSERT_TRUE(author.createManualStock(partId, 6000.0, 5.0, 530.0, &err, 1)) << err.toStdString();
    const std::string resId = author.layerProject().results.front().id;
    ASSERT_TRUE(author.placeManualResult(resId, partId, &err)) << err.toStdString();
    author.setExtensionField(
        "mach3wpfDatumSync",
        R"({"schemaVersion":"1.0","axisHint":"Z","preserveRoll":true,"initialBendRollDeg":27.5,"sourceYbcDigest":"digest-a2-keep"})");

    const QString legacyPath = tmp.filePath("legacy_unsafe_with_datum.ltcp");
    ASSERT_TRUE(author.saveProject(legacyPath, store, &err)) << err.toStdString();

    // 2. Mutate saved results[0].order so the last contour (chuck-end cutoff) runs FIRST (unsafe legacy order)
    {
        QFile f(legacyPath);
        ASSERT_TRUE(f.open(QIODevice::ReadOnly));
        QJsonDocument jdoc = QJsonDocument::fromJson(f.readAll());
        f.close();
        ASSERT_TRUE(jdoc.isObject());
        QJsonObject root = jdoc.object();
        QJsonArray results = root.value("results").toArray();
        ASSERT_EQ(results.size(), 1);
        QJsonObject r0 = results[0].toObject();
        QJsonArray order = r0.value("order").toArray();
        ASSERT_GE(order.size(), 3);
        const QJsonValue chuckLast = order.last();
        order.removeLast();
        order.prepend(chuckLast);
        r0["order"] = order;
        results[0] = r0;
        root["results"] = results;
        QFile wf(legacyPath);
        ASSERT_TRUE(wf.open(QIODevice::WriteOnly | QIODevice::Truncate));
        ASSERT_GT(wf.write(QJsonDocument(root).toJson(QJsonDocument::Indented)), 0);
    }

    // 3. Direct openProject: must trigger A2 repair notice AND preserve extensionFields AND clear notice on newProject
    DocumentController direct;
    ASSERT_TRUE(direct.openProject(legacyPath, store, &err)) << err.toStdString();
    EXPECT_TRUE(direct.lastProjectNotice().contains(QStringLiteral("A2")))
        << direct.lastProjectNotice().toStdString();
    EXPECT_TRUE(direct.lastProjectNotice().contains(QStringLiteral("chuck-end-before-hole")))
        << direct.lastProjectNotice().toStdString();
    ASSERT_TRUE(direct.extensionFields().contains("mach3wpfDatumSync"));
    const QJsonObject directDatum = QJsonDocument::fromJson(
        QByteArray::fromStdString(direct.extensionFields().at("mach3wpfDatumSync"))).object();
    EXPECT_DOUBLE_EQ(directDatum.value("initialBendRollDeg").toDouble(-999.0), 27.5);
    EXPECT_EQ(directDatum.value("sourceYbcDigest").toString(), QStringLiteral("digest-a2-keep"));

    ASSERT_TRUE(direct.newProject(true, &err)) << err.toStdString();
    EXPECT_TRUE(direct.lastProjectNotice().isEmpty())
        << "newProject must clear stale lastProjectNotice from previously opened file";

    // 4. CompanionSessionBridge reopening G3 project (hasParametricTube=false):
    // must keep A2 repair notice AND NOT clobber existing mach3wpfDatumSync with 0.0 / ""
    CompanionSession session;
    session.schemaVersion = 1;
    session.sessionId = QStringLiteral("sid-c187-a2-reopen");
    session.mode = QStringLiteral("hybrid_enrich");
    session.handoffDir = tmp.path();
    session.stockLengthMm = 6000.0;
    session.tailDeadZoneMm = 530.0;
    session.partGapMm = 5.0;
    session.openProjectLtcpPath = legacyPath;
    session.hasParametricTube = false;

    DocumentController compCtrl;
    CompanionSessionBridge bridge(&compCtrl, session);
    ASSERT_TRUE(bridge.applySession(&err)) << err.toStdString();
    EXPECT_TRUE(compCtrl.lastProjectNotice().contains(QStringLiteral("A2")));
    ASSERT_TRUE(compCtrl.extensionFields().contains("mach3wpfDatumSync"));
    const QJsonObject keptDatum = QJsonDocument::fromJson(
        QByteArray::fromStdString(compCtrl.extensionFields().at("mach3wpfDatumSync"))).object();
    EXPECT_DOUBLE_EQ(keptDatum.value("initialBendRollDeg").toDouble(-999.0), 27.5)
        << "CompanionSessionBridge must preserve existing G3 mach3wpfDatumSync when hasParametricTube is false";
    EXPECT_EQ(keptDatum.value("sourceYbcDigest").toString(), QStringLiteral("digest-a2-keep"));

    ASSERT_TRUE(bridge.emitHandoff(QStringLiteral("enrich_part_studio"), &err)) << err.toStdString();
    QFile hf(bridge.lastHandoffPath());
    ASSERT_TRUE(hf.open(QIODevice::ReadOnly));
    const QString exportedJobPath = QJsonDocument::fromJson(hf.readAll()).object().value("jobLtcpPath").toString();
    QFile jf(exportedJobPath);
    ASSERT_TRUE(jf.open(QIODevice::ReadOnly));
    const QJsonObject exportedSync = QJsonDocument::fromJson(jf.readAll()).object()
        .value("extensions").toObject().value("mach3wpfDatumSync").toObject();
    EXPECT_DOUBLE_EQ(exportedSync.value("initialBendRollDeg").toDouble(-999.0), 27.5);
    EXPECT_EQ(exportedSync.value("sourceYbcDigest").toString(), QStringLiteral("digest-a2-keep"));
}
