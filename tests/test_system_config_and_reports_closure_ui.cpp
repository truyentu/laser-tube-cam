#include <core/cam_job_consumer.h>
#include <core/railing_authoring.h>
#include <core/report_excel_writer.h>
#include <core/system_config.h>
#include <io/JobFile.h>
#include <io/LtcpAuthoring.h>
#include <io/ProjectFile.h>
#include <io/QtAtomicFileStore.h>
#include <pipeline/PartCorrectionProducer.h>
#include <ui/DocumentController.h>
#include <ui/JobExportFlow.h>
#include <ui/MainWindow.h>
#include <ui/ReportDocumentRenderer.h>
#include <ui/RibbonToolbar.h>
#include <ui/SimulationTrajectory.h>
#include <ui/TubeViewerWidget.h>
#include <ui/dialogs/PartCorrectionDialogs.h>
#include <ui/dialogs/QuotationConfigDialog.h>
#include <ui/dialogs/ReportsDialog.h>
#include <ui/dialogs/StandardPartDialog.h>
#include <ui/dialogs/SystemConfigDialogs.h>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPrinter>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QStyle>
#include <QStyleOptionButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QToolButton>
#include <gtest/gtest.h>
#include <cmath>
#include <filesystem>
#include <utility>

using namespace ltc;

namespace {

std::pair<std::string, std::string> seedLiveRectBenchmarkParts(DocumentController &c) {
    QuickCreateTubeSpec tube;
    tube.isCircle = false;
    tube.widthMm = 80.0;
    tube.heightMm = 40.0;
    tube.cornerRadiusMm = 0.0;
    tube.wallThicknessMm = 2.0;
    tube.stockLengthMm = 6000.0;
    tube.deleteInterference = true;
    tube.markingLayerSlot = 1;

    QuickPartTabSpec tab1;
    tab1.name = "Part1#";
    tab1.basicLengthMm = 200.0;
    tab1.tubeCount = 3;
    tab1.leftEnd = QuickEndCutKind::ConcaveArc;
    tab1.leftArcDiaMm = 80.0;
    syncQuickTabLengthsFromBasic(tube, tab1);

    QuickHoleRow hr;
    hr.shape = QuickHoleShape::Square;
    hr.widthMm = 0.2;
    hr.heightMm = 12.0;
    hr.chamferRMm = 0.0;
    hr.distribution = QuickHoleDistribution::EqualSpacing;
    hr.holeCount = 3;
    hr.depth = QuickHoleDepth::SingleHole;
    hr.isMark = false;
    const auto sp = computeQuickHoleSpacing(tab1.basicLengthMm, hr);
    hr.holeIntervalMm = sp.intervalMm;
    hr.headLengthMm = sp.headLengthMm;
    hr.tailLengthMm = sp.tailLengthMm;
    tab1.holes.push_back(hr);

    QuickPartTabSpec tab2;
    tab2.name = "Part2#";
    tab2.basicLengthMm = 100.0;
    tab2.tubeCount = 1;
    syncQuickTabLengthsFromBasic(tube, tab2);

    CompiledAuthoringPart comp1, comp2;
    std::string compErr;
    EXPECT_TRUE(compileQuickCreatePartTab(tube, tab1, &comp1, &compErr)) << compErr;
    EXPECT_TRUE(compileQuickCreatePartTab(tube, tab2, &comp2, &compErr)) << compErr;

    QString err;
    EXPECT_TRUE(c.createCompiledAuthoringParts({comp1, comp2}, false, &err)) << err.toStdString();
    if (c.doc().library.size() < 2) return {};
    return {c.doc().library[0].id, c.doc().library[1].id};
}

void writeSimpleAsciiStl(const QString &path) {
    QFile f(path);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    const QByteArray stl =
        "solid custom_head\n"
        "  facet normal 0 0 1\n"
        "    outer loop\n"
        "      vertex -12 0 12\n"
        "      vertex 12 0 12\n"
        "      vertex 0 140 12\n"
        "    endloop\n"
        "  endfacet\n"
        "  facet normal 0 0 -1\n"
        "    outer loop\n"
        "      vertex -12 0 -12\n"
        "      vertex 0 140 -12\n"
        "      vertex 12 0 -12\n"
        "    endloop\n"
        "  endfacet\n"
        "endsolid custom_head\n";
    ASSERT_EQ(f.write(stl), stl.size());
}

} // namespace

TEST(SystemConfigAndReportsR63, UserParaConfig_StagedConfirmCancel_Units_CircleExpr_ThicknessDiff) {
    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();

    auto *c = win.findChild<DocumentController *>();
    ASSERT_NE(c, nullptr);
    {
        QString rstErr;
        ASSERT_TRUE(c->setSystemConfig(SystemConfig{}, &rstErr)) << rstErr.toStdString();
        ASSERT_TRUE(c->setReportUserTemplates({}, &rstErr)) << rstErr.toStdString();
    }
    auto *viewer = win.findChild<TubeViewerWidget *>();
    ASSERT_NE(viewer, nullptr);

    // Verify QAT gear button & actions exist on MainWindow
    auto *qatGear = win.findChild<QToolButton *>("qatSettingsButton");
    ASSERT_NE(qatGear, nullptr);
    ASSERT_NE(qatGear->menu(), nullptr);
    EXPECT_GE(qatGear->menu()->actions().size(), 3);

    // Verify Help -> Support action & AboutTubekitDialog
    auto *ribbon = win.findChild<RibbonToolbar *>();
    ASSERT_NE(ribbon, nullptr);
    ASSERT_NE(ribbon->action("help-support"), nullptr);
    {
        AboutTubekitDialog about(&win);
        about.show();
        QApplication::processEvents();
        EXPECT_EQ(about.size(), QSize(646, 430));
        auto *ver = about.findChild<QLabel *>("aboutVersionLabel");
        ASSERT_NE(ver, nullptr);
        EXPECT_TRUE(ver->text().contains("r63"));
        auto *desc = about.findChild<QPlainTextEdit *>("aboutDescriptionBox");
        ASSERT_NE(desc, nullptr);
        EXPECT_TRUE(desc->isReadOnly());
        about.findChild<QPushButton *>("aboutConfirmBtn")->click();
    }

    QString err;
    ASSERT_TRUE(c->createCircle(101.6, 254.0, 2.54, &err)) << err.toStdString();
    ASSERT_TRUE(c->createCircle(101.6, 127.0, 5.08, &err)) << err.toStdString();

    // With default Part thickness differentiation = true, 2 thicknesses nest onto 2 separate stocks
    ASSERT_TRUE(c->autoNest(NestScope::All, {}, 6000.0, 5.0, 10.0, &err)) << err.toStdString();
    EXPECT_EQ(c->layerProject().results.size(), 2u);

    // 1. Staged Cancel in UserParaConfigDialog must leave controller untouched
    {
        UserParaConfigDialog dlg(*c, &win);
        dlg.show();
        QApplication::processEvents();
        dlg.findChild<QCheckBox *>("userPrefThicknessDiff")->setChecked(false);
        dlg.findChild<QRadioButton *>("userPrefCircleRadius")->setChecked(true);
        dlg.findChild<QRadioButton *>("userPrefUnitImperial")->setChecked(true);
        dlg.findChild<QPushButton *>("userParaCancelBtn")->click();
        QApplication::processEvents();
        EXPECT_TRUE(c->systemConfig().partThicknessDifferentiation);
        EXPECT_EQ(c->systemConfig().circleExpression, CircleExpressionMode::Diameter);
        EXPECT_EQ(c->systemConfig().systemUnit, SystemUnitMode::Metric);
    }

    // 2. Confirm commits Radius + Imperial + Algorithm accuracy + Thickness differentiation OFF
    {
        UserParaConfigDialog dlg(*c, &win);
        dlg.show();
        QApplication::processEvents();
        dlg.findChild<QCheckBox *>("userPrefThicknessDiff")->setChecked(false);
        dlg.findChild<QRadioButton *>("userPrefCircleRadius")->setChecked(true);
        dlg.findChild<QRadioButton *>("userPrefUnitImperial")->setChecked(true);

        auto *tabs = dlg.findChild<QTabWidget *>("userParaTabs");
        ASSERT_NE(tabs, nullptr);
        tabs->setCurrentIndex(1);
        dlg.findChild<QSpinBox *>("userAccNonLinePoints")->setValue(140);
        dlg.findChild<QDoubleSpinBox *>("userAccCurveAngle")->setValue(1.5);
        dlg.findChild<QDoubleSpinBox *>("userAccIdenticalCoEdge")->setValue(0.15);
        dlg.findChild<QDoubleSpinBox *>("userAccIslandCoEdge")->setValue(0.12);
        dlg.findChild<QDoubleSpinBox *>("userAccMinCoEdge")->setValue(1.5);

        dlg.findChild<QPushButton *>("userParaConfirmBtn")->click();
        QApplication::processEvents();
    }

    EXPECT_FALSE(c->systemConfig().partThicknessDifferentiation);
    EXPECT_EQ(c->systemConfig().circleExpression, CircleExpressionMode::Radius);
    EXPECT_EQ(c->systemConfig().systemUnit, SystemUnitMode::Imperial);
    EXPECT_EQ(c->systemConfig().accuracy.nonLineSegmentPoints, 140);
    EXPECT_NEAR(c->systemConfig().accuracy.curvePointAngleDeg, 1.5, 1e-6);

    // Status bar & 3D HUD reflect Imperial + Radius immediately
    auto *statusUnits = win.findChild<QLabel *>("camStatusUnits");
    ASSERT_NE(statusUnits, nullptr);
    EXPECT_TRUE(statusUnits->text().contains("inch"));

    c->activatePart(c->doc().library.front().id);
    QApplication::processEvents();
    auto *hud = viewer->findChild<QLabel *>("tubeInfoOverlay");
    ASSERT_NE(hud, nullptr);
    EXPECT_TRUE(hud->text().contains("Circle R2")) << hud->text().toStdString();
    EXPECT_TRUE(hud->text().contains("Unit: inch")) << hud->text().toStdString();

    // StandardPartDialog honors Radius + Imperial and converts back to canonical mm!
    {
        StandardPartDialog stdDlg(*c, &win);
        stdDlg.show();
        stdDlg.findChild<QPushButton *>("profileCircle")->click();
        QApplication::processEvents();
        EXPECT_EQ(stdDlg.findChild<QLabel *>("circleSizeLabel")->text(), "Circle radius:");
        EXPECT_EQ(stdDlg.findChild<QLabel *>("circleSizeUnit")->text(), "inch");
        stdDlg.findChild<QLineEdit *>("circleDiameter")->setText("2"); // R = 2 inch => outerRadius = 50.8 mm
        stdDlg.findChild<QPushButton *>("circleNext")->click();
        stdDlg.findChild<QLineEdit *>("circleLength")->setText("10");  // L = 10 inch => 254.0 mm
        stdDlg.findChild<QLineEdit *>("circleWall")->setText("0.1");   // t = 0.1 inch => 2.54 mm
        stdDlg.findChild<QPushButton *>("circleNext")->click();
        QApplication::processEvents();
        ASSERT_EQ(c->doc().library.size(), 3u);
        EXPECT_NEAR(c->doc().library.back().profile.outerRadius, 50.8, 1e-4);
        EXPECT_NEAR(c->doc().library.back().profile.length, 254.0, 1e-4);
    }

    // With Part thickness differentiation = false, all 3 D101.6 tubes (t2.54 & t5.08) nest onto 1 shared stock!
    ASSERT_TRUE(c->autoNest(NestScope::All, {}, 6000.0, 5.0, 10.0, &err)) << err.toStdString();
    EXPECT_EQ(c->layerProject().results.size(), 1u);
    EXPECT_EQ(c->layerProject().results.front().placements, 3);
    EXPECT_TRUE(c->setSystemConfig(SystemConfig{}, &err));
}

TEST(SystemConfigAndReportsR63, CuttingHeadPara_BuiltInBC9Rows_BD08K10Rows_CustomCopy_3DAssoc_AndCouplingToSimAndPC12) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString stlPath = dir.filePath("custom_head_sim.stl");
    writeSimpleAsciiStl(stlPath);

    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();
    auto *c = win.findChild<DocumentController *>();
    auto *viewer = win.findChild<TubeViewerWidget *>();
    ASSERT_NE(c, nullptr);
    ASSERT_NE(viewer, nullptr);
    {
        QString rstErr;
        ASSERT_TRUE(c->setSystemConfig(SystemConfig{}, &rstErr)) << rstErr.toStdString();
    }

    // 1. Inspect built-in BC.BM03E.1002 (9 rows) & BD08K (10 rows), copy & customize, export/import JSON
    const QString exportedCfgPath = dir.filePath("exported_heads.json");
    {
        CuttingHeadParaDialog hd(c->systemConfig(), &win);
        hd.show();
        QApplication::processEvents();

        ASSERT_TRUE(hd.selectPresetByName("BC.BM03E.1002"));
        EXPECT_EQ(hd.tierRowCount(), 9);
        EXPECT_FALSE(hd.findChild<QLineEdit *>("headNameEdit")->isEnabled());
        EXPECT_FALSE(hd.findChild<QPushButton *>("headPresetDeleteBtn")->isEnabled());
        auto *table = hd.findChild<QTableWidget *>("headTierTable");
        ASSERT_NE(table, nullptr);
        EXPECT_EQ(table->item(0, 0)->text(), "78");
        EXPECT_EQ(table->item(8, 0)->text(), "3.2");
        EXPECT_EQ(table->item(8, 1)->text(), "7");
        EXPECT_EQ(table->item(8, 2)->text(), "10");

        ASSERT_TRUE(hd.selectPresetByName("BD08K"));
        EXPECT_EQ(hd.tierRowCount(), 10);
        EXPECT_EQ(table->item(0, 0)->text(), "70");
        EXPECT_EQ(table->item(3, 1)->text(), "26.29");
        EXPECT_EQ(table->item(9, 0)->text(), "3.2");
        EXPECT_FALSE(hd.findChild<QLineEdit *>("headNameEdit")->isEnabled());

        // Copy BD08K -> editable custom preset, widen middle collar to 36 mm so it collides at 16 mm H-beam flange clearance
        hd.copySelectedPreset();
        EXPECT_EQ(hd.selectedPresetName(), "BD08K_copy");
        EXPECT_TRUE(hd.findChild<QLineEdit *>("headNameEdit")->isEnabled());
        EXPECT_TRUE(hd.findChild<QPushButton *>("headPresetDeleteBtn")->isEnabled());
        ASSERT_TRUE(hd.setTierCellValue(4, 0, 36.0));
        ASSERT_TRUE(hd.setTierCellValue(4, 1, 36.0));
        hd.setAssociated3DFilePath(stlPath);
        EXPECT_TRUE(hd.findChild<QLabel *>("headAssoc3DWarning")->text().contains("not intended for interference detection"));

        ASSERT_TRUE(hd.setActivePresetByName("BD08K_copy"));
        QString expErr;
        ASSERT_TRUE(hd.exportConfigToPath(exportedCfgPath, &expErr)) << expErr.toStdString();
        hd.findChild<QPushButton *>("headConfirmBtn")->click();
        ASSERT_EQ(hd.result(), QDialog::Accepted);

        QString setErr;
        ASSERT_TRUE(c->setSystemConfig(hd.resultConfig(), &setErr)) << setErr.toStdString();
    }

    EXPECT_EQ(c->activeCuttingHeadPreset().name, "BD08K_copy");
    EXPECT_EQ(c->activeCuttingHeadPreset().associated3DFile, stlPath.toStdString());

    // Verify JSON Import config into a fresh SystemConfig
    {
        CuttingHeadParaDialog hdFresh(SystemConfig{}, &win);
        QString impErr;
        ASSERT_TRUE(hdFresh.importConfigFromPath(exportedCfgPath, &impErr)) << impErr.toStdString();
        EXPECT_EQ(hdFresh.activePresetName(), "BD08K_copy");
        ASSERT_TRUE(hdFresh.selectPresetByName("BD08K_copy"));
        EXPECT_EQ(hdFresh.tierRowCount(), 10);
    }

    // 2. Couple active cutting head & Simulate interference toggle directly to H-Beam Web Hole (NS-05 & PC-12)!
    PartDrawSpec hSpec;
    hSpec.authoredInSmartDraw = true;
    hSpec.profile.type = ProfileType::HBeam;
    hSpec.profile.height = 100.0;
    hSpec.profile.width = 70.0;
    hSpec.profile.wallThickness = 8.0;
    hSpec.profile.webThickness = 6.0;
    hSpec.profile.length = 220.0;

    SmartDrawFeature webHole;
    webHole.id = "web-hole-16mm";
    webHole.name = "WebHole16mmClearance";
    SmartBranchHole bh;
    bh.shape = BranchShapeKind::Circle;
    bh.diameterMm = 4.0;
    bh.throughAll = true;
    bh.extrudeFromCenter = true;
    bh.extrusionLengthMm = 30.0;
    bh.xMm = 110.0;
    bh.yMm = 24.0; // Top of D4 hole is y=26 -> 16 mm below top inner flange (y=+42 mm)
    bh.zMm = 0.0;
    bh.rxDeg = 90.0;
    webHole.data = bh;
    hSpec.smartFeatures.push_back(webHole);

    QString err;
    ASSERT_TRUE(c->createSmartDrawnPart(hSpec, &err)) << err.toStdString();
    const std::string hPartId = c->layerWorkspace().partId;
    ASSERT_TRUE(c->compileCamPaths(hPartId, &err)) << err.toStdString();

    // Locate the WebHole ContourRef so we test exact flange clearance (16 mm) independently of H-beam end cutoffs!
    std::vector<ContourRef> webHoleSubset;
    for (const auto &p : c->layerProject().parts) {
        if (p.id != hPartId) continue;
        for (const auto &cb : p.contours) {
            if (cb.kind != ContourKind::Cutoff) {
                webHoleSubset.push_back({hPartId, p.epoch, cb.localId});
            }
        }
    }
    ASSERT_FALSE(webHoleSubset.empty());

    // Wide custom head BD08K_copy (collar R = 34 mm at u=20..32 mm) MUST collide at 16 mm flange clearance!
    const auto trajWide = buildPartSimTrajectory(*c, webHoleSubset);
    const auto trajWideFull = buildPartSimTrajectory(*c);
    ASSERT_TRUE(trajWide.valid);
    EXPECT_EQ(trajWide.headModel, "BD08K_copy");
    EXPECT_GT(trajWide.collisionSampleCount, 0);

    // Apply pose on viewer -> verify associated 3D STL head mesh loaded & collision warning shown!
    double firstColPct = 50.0;
    for (const auto &smp : trajWide.samples) {
        if (smp.headCollision) { firstColPct = smp.pct; break; }
    }
    viewer->applyDynamicSimulationPose(evaluateSimPose(trajWide, firstColPct), trajWide.travelLinks, "BD08K_copy");
    const auto diagWide = viewer->simulationDiagnostics();
    EXPECT_EQ(diagWide.value("headModel").toString(), "BD08K_copy");
    EXPECT_EQ(diagWide.value("headTierCount").toInt(), 10);
    EXPECT_TRUE(diagWide.value("hasHeadShape").toBool());
    EXPECT_TRUE(diagWide.value("headUsingAssociated3DFile").toBool());
    viewer->clearDynamicSimulationPose();

    // Uncheck "Simulate detection of cutting head interference" -> collisionSampleCount drops to 0!
    {
        SystemConfig noCheck = c->systemConfig();
        noCheck.simulateHeadInterference = false;
        ASSERT_TRUE(c->setSystemConfig(noCheck, &err)) << err.toStdString();
        const auto trajMuted = buildPartSimTrajectory(*c, webHoleSubset);
        EXPECT_EQ(trajMuted.collisionSampleCount, 0);

        noCheck.simulateHeadInterference = true;
        ASSERT_TRUE(c->setSystemConfig(noCheck, &err)) << err.toStdString();
    }

    // Built-in BC.BM03E.1002 (cone R = 17 mm + 2 mm = 19 mm > 16 mm) collides, whereas slim built-in BD08K (collar R = 12.5 mm + 2 mm = 14.5 mm < 16 mm) has 0 collisions!
    {
        SystemConfig bmCfg = c->systemConfig();
        bmCfg.activeCuttingHeadName = "BC.BM03E.1002";
        ASSERT_TRUE(c->setSystemConfig(bmCfg, &err)) << err.toStdString();
        const auto trajBm = buildPartSimTrajectory(*c, webHoleSubset);
        EXPECT_EQ(trajBm.headModel, "BC.BM03E.1002");
        EXPECT_GT(trajBm.collisionSampleCount, 0);

        SystemConfig slimCfg = c->systemConfig();
        slimCfg.activeCuttingHeadName = "BD08K";
        ASSERT_TRUE(c->setSystemConfig(slimCfg, &err)) << err.toStdString();
        const auto trajSlim = buildPartSimTrajectory(*c, webHoleSubset);
        EXPECT_EQ(trajSlim.headModel, "BD08K");
        EXPECT_EQ(trajSlim.collisionSampleCount, 0)
            << "Slim BD08K (R=12.5mm at u=20..32mm) clears 16mm flange overhang where BC.BM03E.1002 and BD08K_copy collided";
    }

    // Switch back to wide BD08K_copy and run PC-12 Auto anti-collision -> active head tilts & clears collision!
    {
        SystemConfig wideAgain = c->systemConfig();
        wideAgain.activeCuttingHeadName = "BD08K_copy";
        ASSERT_TRUE(c->setSystemConfig(wideAgain, &err)) << err.toStdString();

        AutoAntiCollisionDialog pc12(&win);
        pc12.setActiveHeadName(QString::fromStdString(c->activeCuttingHeadPreset().name));
        EXPECT_EQ(pc12.findChild<QLabel *>("pcAutoHeadName")->text(), "BD08K_copy");
        EXPECT_EQ(pc12.parameters().headName, "BD08K_copy");

        ContourVectorProfile antiCol = pc12.parameters();
        antiCol.followHeightMm = 1.0;
        antiCol.allowanceMm = 2.0;
        antiCol.deviationDistanceMm = 25.0;
        ASSERT_TRUE(c->applyAutoAntiCollisionScope(antiCol, false, &err)) << err.toStdString();
        ASSERT_TRUE(c->compileCamPaths(hPartId, &err)) << err.toStdString();

        const auto trajSolved = buildPartSimTrajectory(*c, webHoleSubset);
        const auto trajSolvedFull = buildPartSimTrajectory(*c);
        EXPECT_LT(trajSolved.collisionSampleCount, trajWide.collisionSampleCount);
        EXPECT_LT(trajSolvedFull.collisionSampleCount, trajWideFull.collisionSampleCount);
        for (const auto &smp : trajSolvedFull.samples) {
            EXPECT_LT(std::abs(smp.localNormal.x), 1e-9);
        }
    }
    EXPECT_TRUE(c->setSystemConfig(SystemConfig{}, &err));
}

TEST(SystemConfigAndReportsR63, QuotationConfig_InlineCalculator_NegativeGuard_AndUndoIndependence) {
    DocumentController c;
    QString err;

    const auto [p1, p2] = seedLiveRectBenchmarkParts(c);
    ASSERT_FALSE(p1.empty());
    ASSERT_FALSE(p2.empty());

    NestRequest req;
    req.scope = NestScope::All;
    req.stockRows = {{c.layerProject().parts.front().sectionKey, 6000.0, 999}};
    req.gapMm = 2.0;
    req.reservedTailMm = 10.0;
    req.identicalCommonLine = true;
    req.islandCommonLine = true;
    req.islandToolpath = IslandToolpathMode::SinglePartCut;
    ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();

    const std::size_t undoDepthBefore = c.undoDepth();

    QuotationConfigDialog qdlg(c);
    qdlg.show();
    QApplication::processEvents();
    ASSERT_EQ(qdlg.partRowCount(), 2);
    EXPECT_EQ(qdlg.findChild<QLabel *>("quoteCurrencyNote")->text(), "*Excluding currency conversion");

    // Test + New currency & USD selection
    ASSERT_TRUE(qdlg.addCustomCurrency("EUR"));
    EXPECT_EQ(qdlg.currentPriceUnit(), "EUR");
    ASSERT_TRUE(qdlg.selectPriceUnit("USD"));
    EXPECT_EQ(qdlg.currentPriceUnit(), "USD");

    // Open inline calculator on Row 0 and compute: 12.5 * 2 + 0.5 = 25.5
    auto *calc = qdlg.openCalculatorForRow(0);
    ASSERT_NE(calc, nullptr);
    EXPECT_TRUE(calc->isVisible());
    for (const QString &tok : {QStringLiteral("C"), QStringLiteral("1"), QStringLiteral("2"),
                               QStringLiteral("."), QStringLiteral("5"), QStringLiteral("*"),
                               QStringLiteral("2"), QStringLiteral("+"), QStringLiteral("0"),
                               QStringLiteral("."), QStringLiteral("5"), QStringLiteral("=")}) {
        calc->pressKey(tok);
    }
    EXPECT_EQ(qdlg.rowPriceText(0), "25.5");

    // Test Memory MS / M+ / MR and Division-by-Zero safe recovery
    calc->pressKey("MS");
    EXPECT_NEAR(calc->memoryValue(), 25.5, 1e-9);
    calc->pressKey("/");
    calc->pressKey("0");
    calc->pressKey("=");
    EXPECT_EQ(calc->displayText(), "Error");
    EXPECT_EQ(qdlg.rowPriceText(0), "25.5"); // Cell protected from NaN/Inf!
    calc->pressKey("MR");
    EXPECT_EQ(qdlg.rowPriceText(0), "25.5");
    calc->hide();

    // Test Escape on Row 1 calculator restores prior cell value
    ASSERT_TRUE(qdlg.setRowPriceText(1, "10"));
    auto *calc1 = qdlg.openCalculatorForRow(1);
    ASSERT_NE(calc1, nullptr);
    calc1->pressKey("9");
    calc1->pressKey("9");
    EXPECT_EQ(qdlg.rowPriceText(1), "99");
    QKeyEvent escKey(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QApplication::sendEvent(calc1, &escKey);
    EXPECT_EQ(qdlg.rowPriceText(1), "10");

    // Negative value lock: entering -5 MUST block Confirm!
    ASSERT_TRUE(qdlg.setRowPriceText(1, "-5"));
    qdlg.findChild<QPushButton *>("quoteConfirmBtn")->click();
    QApplication::processEvents();
    EXPECT_TRUE(qdlg.isVisible());
    EXPECT_FALSE(qdlg.errorText().isEmpty());
    EXPECT_NEAR(c.partUnitPrice(p1), 0.0, 1e-9);

    // Fix Row 1 to 10 and Confirm -> commits USD, 25.5, 10.0 WITHOUT adding to geometry Undo stack!
    ASSERT_TRUE(qdlg.setRowPriceText(1, "10"));
    qdlg.findChild<QPushButton *>("quoteConfirmBtn")->click();
    QApplication::processEvents();
    EXPECT_EQ(qdlg.result(), QDialog::Accepted);

    EXPECT_EQ(c.undoDepth(), undoDepthBefore);
    EXPECT_EQ(c.reportQuotation().priceUnit, "USD");
    EXPECT_NEAR(c.partUnitPrice(p1), 25.5, 1e-9);
    EXPECT_NEAR(c.partUnitPrice(p2), 10.0, 1e-9);

    // Undo & Redo geometry step -> quotation prices remain 100% intact!
    ASSERT_TRUE(c.undo());
    EXPECT_NEAR(c.partUnitPrice(p1), 25.5, 1e-9);
    EXPECT_EQ(c.reportQuotation().priceUnit, "USD");
    ASSERT_TRUE(c.redo());
    EXPECT_NEAR(c.partUnitPrice(p1), 25.5, 1e-9);
    EXPECT_NEAR(c.partUnitPrice(p2), 10.0, 1e-9);

    // Verify live snapshot matches EmpowerTubekit exact math: 3 * 25.5 + 1 * 10 = 86.5 USD!
    const auto snap = c.liveReportSnapshot();
    ASSERT_EQ(snap.status, ReportStatus::Ready);
    EXPECT_EQ(snap.priceUnit, "USD");
    EXPECT_EQ(snap.priceSymbol, "$");
    EXPECT_EQ(snap.totalContourCount, 14);
    EXPECT_NEAR(snap.totalCuttingLengthMm, 1853.615, 0.5);
    EXPECT_NEAR(snap.grandTotalPrice, 86.5, 1e-9);
    ASSERT_EQ(snap.rows.size(), 1u);
    EXPECT_NEAR(snap.rows.front().spanMm, 820.0, 1e-6);
    EXPECT_NEAR(snap.rows.front().remnantMm, 5180.0, 1e-6);
    EXPECT_NEAR(snap.rows.front().cutDistanceMm, 10.0, 1e-6);
    EXPECT_NEAR(snap.rows.front().totalPrice, 86.5, 1e-9);

    const std::filesystem::path parityDir("c:/Users/admin/Documents/coding_project/general_asking/laser_asking/debug_output/boost-config-reports-r63");
    if (std::filesystem::exists(parityDir)) {
        io::QtAtomicFileStore store;
        const QString parityPath = QString::fromStdWString((parityDir / "parity_rect80x40_nest_r63.ltcp").wstring());
        EXPECT_TRUE(c.saveProject(parityPath, store, &err));
    }
}

TEST(SystemConfigAndReportsR63, ReportsDialog_Simple_Detailed_UserTemplate_SaveLock_AndImportExport) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());

    DocumentController c;
    QString err;
    const auto [p1, p2] = seedLiveRectBenchmarkParts(c);
    ASSERT_FALSE(p1.empty());
    ASSERT_FALSE(p2.empty());

    NestRequest req;
    req.scope = NestScope::All;
    req.stockRows = {{c.layerProject().parts.front().sectionKey, 6000.0, 999}};
    req.gapMm = 2.0;
    req.reservedTailMm = 10.0;
    req.identicalCommonLine = true;
    req.islandCommonLine = true;
    req.islandToolpath = IslandToolpathMode::SinglePartCut;
    ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();

    ReportQuotationConfig q;
    q.priceUnit = "USD";
    q.partUnitPrices[p1] = 25.5;
    q.partUnitPrices[p2] = 10.0;
    ASSERT_TRUE(c.setReportQuotation(q, &err)) << err.toStdString();

    ReportsDialog dlg(c);
    dlg.resize(1366, 768);
    dlg.show();
    QApplication::processEvents();

    auto *saveBtn = dlg.findChild<QPushButton *>("reportSaveTemplate");
    ASSERT_NE(saveBtn, nullptr);
    EXPECT_FALSE(saveBtn->isEnabled()) << "Save template must be locked on Simple template";
    EXPECT_EQ(dlg.findChild<QWidget *>("reportSummarySection"), nullptr);

    dlg.findChild<QPushButton *>("reportDetailed")->click();
    QApplication::processEvents();
    EXPECT_FALSE(saveBtn->isEnabled()) << "Save template must remain locked on Detailed template";
    EXPECT_NE(dlg.findChild<QWidget *>("reportSummarySection"), nullptr);
    auto *grandLbl = dlg.findChild<QLabel *>("reportGrandPriceTotal");
    ASSERT_NE(grandLbl, nullptr);
    EXPECT_EQ(grandLbl->text(), "86.5");

    // Save as new template -> enables Save template & shows Report view + Inspector!
    ASSERT_TRUE(dlg.saveAsNewTemplate("Workshop Quote V1", &err)) << err.toStdString();
    EXPECT_FALSE(dlg.isBuiltInTemplateSelected());
    EXPECT_TRUE(saveBtn->isEnabled());
    EXPECT_TRUE(dlg.isReportEditViewMode());
    auto *inspector = dlg.findChild<QWidget *>("reportTemplateInspector");
    ASSERT_NE(inspector, nullptr);
    EXPECT_TRUE(inspector->isVisible());

    // Edit Title, Remark, Module visibility, and Column checkboxes in Report view
    auto *titleEdit = dlg.findChild<QLineEdit *>("reportTitleEdit");
    auto *remarkEdit = dlg.findChild<QLineEdit *>("reportRemarkEdit");
    ASSERT_NE(titleEdit, nullptr);
    ASSERT_NE(remarkEdit, nullptr);
    titleEdit->setText("ACME Laser Quote");
    emit titleEdit->textEdited("ACME Laser Quote");
    remarkEdit->setText("Customer Batch #42");
    emit remarkEdit->textEdited("Customer Batch #42");
    dlg.findChild<QCheckBox *>("inspModTubeInfo")->setChecked(false);
    dlg.findChild<QCheckBox *>("inspSecNumber")->setChecked(true);
    QApplication::processEvents();

    EXPECT_EQ(dlg.findChild<QLabel *>("reportPaperTitle")->text(), "ACME Laser Quote");
    EXPECT_EQ(dlg.findChild<QWidget *>("reportTubeSection"), nullptr);

    ASSERT_TRUE(dlg.saveCurrentUserTemplate(&err)) << err.toStdString();
    ASSERT_EQ(c.reportUserTemplates().size(), 1u);
    EXPECT_EQ(c.reportUserTemplates().front().titleText, "ACME Laser Quote");
    EXPECT_FALSE(c.reportUserTemplates().front().showTubeInfo);
    EXPECT_TRUE(c.reportUserTemplates().front().showSectionNumber);

    // Export template -> Delete user template -> Import template back
    const QString tmplFile = dir.filePath("workshop_quote_v1.json");
    ASSERT_TRUE(dlg.exportTemplateToPath(tmplFile, &err)) << err.toStdString();
    ASSERT_TRUE(dlg.deleteSelectedUserTemplate(&err)) << err.toStdString();
    EXPECT_TRUE(dlg.isBuiltInTemplateSelected());
    EXPECT_FALSE(saveBtn->isEnabled());

    ASSERT_TRUE(dlg.importTemplateFromPath(tmplFile, &err)) << err.toStdString();
    EXPECT_FALSE(dlg.isBuiltInTemplateSelected());
    EXPECT_TRUE(saveBtn->isEnabled());
    EXPECT_EQ(dlg.activeTemplate().titleText, "ACME Laser Quote");
    EXPECT_FALSE(dlg.activeTemplate().showTubeInfo);
    EXPECT_TRUE(dlg.activeTemplate().showSectionNumber);
}

TEST(SystemConfigAndReportsR63, RealExcelXlsxZip_SpreadsheetMl_MultiPageVectorPdf_AndPrintOutput) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());

    DocumentController c;
    QString err;

    // Create 28 parts so PDF & Print exercise genuine multi-page pagination without clipping!
    double expectedGrandTotal = 0.0;
    ReportQuotationConfig q;
    q.priceUnit = "USD";
    for (int i = 0; i < 28; ++i) {
        const double len = 80.0 + (i % 7) * 15.0;
        ASSERT_TRUE(c.createCircle(60.0, len, 2.0, &err)) << err.toStdString();
        const std::string pid = c.layerWorkspace().partId;
        const int qty = (i % 3) + 1;
        ASSERT_TRUE(c.setPartDemand(pid, qty));
        const double unitP = 12.5 + i * 1.25;
        q.partUnitPrices[pid] = unitP;
        expectedGrandTotal += unitP * qty;
    }
    ASSERT_TRUE(c.autoNest(NestScope::All, {}, 6000.0, 5.0, 10.0, &err)) << err.toStdString();
    ASSERT_TRUE(c.setReportQuotation(q, &err)) << err.toStdString();

    ReportsDialog dlg(c);
    ASSERT_TRUE(dlg.saveAsNewTemplate("Full Audit Template", &err)) << err.toStdString();
    dlg.findChild<QLineEdit *>("reportTitleEdit")->setText("Production Quotation Report");
    emit dlg.findChild<QLineEdit *>("reportTitleEdit")->textEdited("Production Quotation Report");
    ASSERT_TRUE(dlg.saveCurrentUserTemplate(&err)) << err.toStdString();

    // 1. Export real OpenXML .xlsx and validate PKZIP + CRC-32 + workbook/worksheets/sharedStrings
    const QString xlsxPath = dir.filePath("nesting_report_r63.xlsx");
    ASSERT_TRUE(dlg.exportExcelToPath(xlsxPath, &err)) << err.toStdString();
    QFile xf(xlsxPath);
    ASSERT_TRUE(xf.open(QIODevice::ReadOnly));
    const QByteArray xlsxRaw = xf.readAll();
    ASSERT_GT(xlsxRaw.size(), 1024);
    EXPECT_EQ(xlsxRaw.left(4), QByteArray("PK\x03\x04", 4));

    std::map<std::string, std::string> zipEntries;
    std::string zipErr;
    ASSERT_TRUE(extractZipEntries(std::string(xlsxRaw.constData(), static_cast<std::size_t>(xlsxRaw.size())),
                                  &zipEntries, &zipErr))
        << zipErr;
    EXPECT_TRUE(zipEntries.contains("[Content_Types].xml"));
    EXPECT_TRUE(zipEntries.contains("xl/workbook.xml"));
    EXPECT_TRUE(zipEntries.contains("xl/sharedStrings.xml"));
    EXPECT_TRUE(zipEntries.contains("xl/worksheets/sheet1.xml"));
    EXPECT_TRUE(zipEntries.contains("xl/worksheets/sheet5.xml"));
    const std::string &sharedStr = zipEntries.at("xl/sharedStrings.xml");
    EXPECT_NE(sharedStr.find("Production Quotation Report"), std::string::npos);
    EXPECT_NE(sharedStr.find("USD"), std::string::npos);
    const std::string &totalsSheet = zipEntries.at("xl/worksheets/sheet5.xml");
    EXPECT_NE(totalsSheet.find(QString::number(expectedGrandTotal, 'g', 10).toStdString()), std::string::npos);

    // 2. Export Excel 2003 SpreadsheetML .xml and verify structure
    const QString xmlPath = dir.filePath("nesting_report_r63.xml");
    ASSERT_TRUE(dlg.exportExcelToPath(xmlPath, &err)) << err.toStdString();
    QFile xmlF(xmlPath);
    ASSERT_TRUE(xmlF.open(QIODevice::ReadOnly));
    const QString xmlText = QString::fromUtf8(xmlF.readAll());
    EXPECT_TRUE(xmlText.startsWith("<?xml"));
    EXPECT_TRUE(xmlText.contains("<Workbook"));
    EXPECT_TRUE(xmlText.contains("Production Quotation Report"));
    EXPECT_TRUE(xmlText.contains(QString::number(expectedGrandTotal, 'g', 10)));

    // 3. Export multi-page Vector PDF via QPdfWriter and verify >= 2 pages & zero clipping
    const QString pdfPath = dir.filePath("nesting_report_r63.pdf");
    ReportRenderStats pdfStats;
    ASSERT_TRUE(exportReportToPdfFile(pdfPath, c.liveReportSnapshot(), dlg.activeTemplate(), &err, &pdfStats))
        << err.toStdString();
    EXPECT_GE(pdfStats.pageCount, 2);
    EXPECT_GT(pdfStats.tableRowCount, 30);
    EXPECT_FALSE(pdfStats.clippedAnyCell);

    QFile pf(pdfPath);
    ASSERT_TRUE(pf.open(QIODevice::ReadOnly));
    const QByteArray pdfBytes = pf.readAll();
    ASSERT_GT(pdfBytes.size(), 4096);
    EXPECT_TRUE(pdfBytes.startsWith("%PDF-1."));
    EXPECT_GE(pdfBytes.count("/Type /Page\n") + pdfBytes.count("/Type /Page "), 2);

    // 4. Render Print job via QPrinter to PDF output file
    const QString printOutPath = dir.filePath("printed_report_r63.pdf");
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(printOutPath);
    ASSERT_TRUE(dlg.renderToPrinter(printer, &err)) << err.toStdString();
    QFile prf(printOutPath);
    ASSERT_TRUE(prf.open(QIODevice::ReadOnly));
    const QByteArray printBytes = prf.readAll();
    ASSERT_GT(printBytes.size(), 4096);
    EXPECT_TRUE(printBytes.startsWith("%PDF-1."));
}

TEST(SystemConfigAndReportsR63, DialogViewportBoundsAndNoClippedTextAt1366x768) {
    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();
    auto *c = win.findChild<DocumentController *>();
    ASSERT_NE(c, nullptr);

    QString err;
    ASSERT_TRUE(c->createCircle(80.0, 200.0, 2.0, &err));
    ASSERT_TRUE(c->autoNest(NestScope::All, {}, 6000.0, 2.0, 10.0, &err));

    auto verifyButtonsInsideAndUnclipped = [](QDialog &dlg) {
        EXPECT_LE(dlg.width(), 1366);
        EXPECT_LE(dlg.height(), 768);
        for (auto *btn : dlg.findChildren<QPushButton *>()) {
            if (!btn->isVisibleTo(&dlg)) continue;
            const QRect r(btn->mapTo(&dlg, QPoint(0, 0)), btn->size());
            EXPECT_TRUE(dlg.rect().contains(r))
                << dlg.objectName().toStdString() << " button out of bounds: " << btn->objectName().toStdString();
            if (btn->text().size() >= 3 && !btn->text().contains('\n') && !btn->text().contains("   ")) {
                btn->ensurePolished();
                QStyleOptionButton opt;
                opt.initFrom(btn);
                const QRect content = btn->style()->subElementRect(QStyle::SE_PushButtonContents, &opt, btn);
                EXPECT_LE(QFontMetrics(btn->font()).horizontalAdvance(btn->text()), content.width() + 4)
                    << dlg.objectName().toStdString() << " clipped button: " << btn->text().toStdString();
            }
        }
    };

    {
        UserParaConfigDialog d1(*c, &win);
        d1.show();
        auto *tabs = d1.findChild<QTabWidget *>("userParaTabs");
        for (int t = 0; t < tabs->count(); ++t) {
            tabs->setCurrentIndex(t);
            QApplication::processEvents();
            verifyButtonsInsideAndUnclipped(d1);
        }
    }
    {
        CuttingHeadParaDialog d2(c->systemConfig(), &win);
        d2.show();
        QApplication::processEvents();
        verifyButtonsInsideAndUnclipped(d2);
    }
    {
        AboutTubekitDialog d3(&win);
        d3.show();
        QApplication::processEvents();
        verifyButtonsInsideAndUnclipped(d3);
    }
    {
        QuotationConfigDialog d4(*c, &win);
        d4.show();
        QApplication::processEvents();
        verifyButtonsInsideAndUnclipped(d4);
    }
    {
        ReportsDialog d5(*c, &win);
        d5.resize(1366, 768);
        d5.show();
        ASSERT_TRUE(d5.saveAsNewTemplate("Bounds Check Template"));
        auto *chkSum = d5.findChild<QCheckBox *>("inspModNestSummary");
        ASSERT_NE(chkSum, nullptr);
        chkSum->setChecked(true);
        auto *chkThumb = d5.findChild<QCheckBox *>("inspColThumb");
        ASSERT_NE(chkThumb, nullptr);
        chkThumb->setChecked(true);
        QApplication::processEvents();
        verifyButtonsInsideAndUnclipped(d5);
        if (auto *paper = d5.findChild<QWidget *>("reportPaper")) {
            const QRegularExpression wsRe(QStringLiteral("\\s+"));
            for (auto *lbl : paper->findChildren<QLabel *>()) {
                if (lbl->text().isEmpty() || lbl->objectName() == "reportSchematicThumbnail") continue;
                if (!lbl->property("header").toBool()) continue;
                const QFontMetrics lfm(lbl->font());
                const QRect br = lfm.boundingRect(
                    QRect(0, 0, std::max(1, lbl->width() - 10), 100000),
                    Qt::AlignCenter | Qt::TextWordWrap, lbl->text());
                EXPECT_LE(br.height() + 8, lbl->height())
                    << "Vertically clipped table header QLabel: " << lbl->text().toStdString()
                    << " (need " << (br.height() + 8) << "px, actual " << lbl->height() << "px)";
                for (const QString &tok : lbl->text().split(wsRe, Qt::SkipEmptyParts)) {
                    EXPECT_LE(lfm.horizontalAdvance(tok) + 8, lbl->width())
                        << "Horizontally clipped table header token '" << tok.toStdString()
                        << "' in header '" << lbl->text().toStdString()
                        << "' (need " << (lfm.horizontalAdvance(tok) + 8)
                        << "px, actual " << lbl->width() << "px)";
                }
            }
        }
        EXPECT_TRUE(c->setReportUserTemplates({}, &err));
    }
    {
        auto *ribbon = win.findChild<RibbonToolbar *>();
        ASSERT_NE(ribbon, nullptr);
        ASSERT_NE(ribbon->action("tool-help"), nullptr);
        auto *helpMenu = ribbon->action("tool-help")->menu();
        ASSERT_NE(helpMenu, nullptr);
        helpMenu->popup(QPoint(0, 0));
        QApplication::processEvents();
        EXPECT_GE(helpMenu->frameGeometry().left(), win.frameGeometry().left());
        EXPECT_LE(helpMenu->frameGeometry().right(), win.frameGeometry().right())
            << "Help dropdown overflowed right edge of 1366x768 MainWindow";
        helpMenu->close();
    }
}

TEST(SystemConfigAndReportsR63, ThreeCycleLtcpG3LosslessRoundTripAndStrict4AxisG4Export) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    io::QtAtomicFileStore store;
    QString err;

    DocumentController c;
    const auto [p1, p2] = seedLiveRectBenchmarkParts(c);
    ASSERT_FALSE(p1.empty());
    ASSERT_FALSE(p2.empty());

    // Configure custom CuttingHeadPreset + User preferences + Algorithm accuracy
    SystemConfig sys = c.systemConfig();
    sys.partThicknessDifferentiation = false;
    sys.circleExpression = CircleExpressionMode::Radius;
    sys.systemUnit = SystemUnitMode::Imperial;
    sys.accuracy.nonLineSegmentPoints = 150;
    sys.accuracy.curvePointAngleDeg = 1.75;
    sys.accuracy.identicalCoEdgeAccuracyMm = 0.08;
    sys.accuracy.islandCoEdgeAccuracyMm = 0.09;
    sys.accuracy.minCoEdgeAccuracyMm = 1.25;
    sys.simulateHeadInterference = false;

    CuttingHeadPreset customHead;
    customHead.id = "custom-r63-head";
    customHead.name = "BM03E_CustomSlim";
    customHead.builtIn = false;
    customHead.tiers = {
        {74.0, 74.0, 46.0},
        {32.0, 46.0, 28.0},
        {14.0, 24.0, 16.0},
        {3.2, 7.0, 10.0}
    };
    customHead.associated3DFile = "C:/models/bm03e_slim.step";
    sys.customHeadPresets.push_back(customHead);
    sys.activeCuttingHeadName = "BM03E_CustomSlim";
    sys.builtinAssociated3DFiles["BD08K"] = "C:/models/bd08k_ref.stl";
    ASSERT_TRUE(c.setSystemConfig(sys, &err)) << err.toStdString();

    // Apply PC-12 Auto anti-collision with custom cutting head BM03E_CustomSlim before nesting!
    c.activatePart(p1);
    ContourVectorProfile customAntiCol;
    customAntiCol.headName = "BM03E_CustomSlim";
    customAntiCol.followHeightMm = 1.0;
    customAntiCol.allowanceMm = 1.5;
    customAntiCol.deviationDistanceMm = 15.0;
    ASSERT_TRUE(c.applyAutoAntiCollisionScope(customAntiCol, false, &err)) << err.toStdString();

    // Nest with Identical + Island co-edge
    NestRequest req;
    req.scope = NestScope::All;
    req.stockRows = {{c.layerProject().parts.front().sectionKey, 6000.0, 999}};
    req.gapMm = 2.0;
    req.reservedTailMm = 10.0;
    req.identicalCommonLine = true;
    req.islandCommonLine = true;
    req.islandToolpath = IslandToolpathMode::SinglePartCut;
    ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();

    // Configure Quotation pricing + custom currency + User report templates
    ReportQuotationConfig quote;
    quote.priceUnit = "USD";
    quote.customCurrencies = {"EUR", "VND"};
    quote.partUnitPrices[p1] = 25.5;
    quote.partUnitPrices[p2] = 10.0;
    ASSERT_TRUE(c.setReportQuotation(quote, &err)) << err.toStdString();

    ReportUserTemplate ut;
    ut.id = "user-tmpl-audit";
    ut.name = "Customer Delivery Quote";
    ut.titleText = "Empower Parity Quote";
    ut.remarkText = "Batch R63";
    ut.showPartInfo = true;
    ut.showTubeInfo = false;
    ut.showNestSummary = true;
    ut.showNestList = true;
    ut.showSectionNumber = true;
    ut.colContourCount = true;
    ut.colCuttingLength = true;
    ut.colPrice = true;
    ASSERT_TRUE(c.setReportUserTemplates({ut}, &err)) << err.toStdString();

    // 3-cycle .ltcp G3 round-trip verification!
    for (int cycle = 1; cycle <= 3; ++cycle) {
        const QString g3Path = dir.filePath(QString("r63_roundtrip_c%1.ltcp").arg(cycle));
        ASSERT_TRUE(c.saveProject(g3Path, store, &err)) << "Cycle " << cycle << ": " << err.toStdString();

        DocumentController loaded;
        ASSERT_TRUE(loaded.openProject(g3Path, store, &err)) << "Cycle " << cycle << ": " << err.toStdString();

        EXPECT_EQ(loaded.systemConfig(), sys) << "Cycle " << cycle;
        EXPECT_EQ(loaded.activeCuttingHeadPreset().name, "BM03E_CustomSlim");
        EXPECT_EQ(loaded.activeCuttingHeadPreset().tiers.size(), 4u);
        EXPECT_EQ(loaded.reportQuotation().priceUnit, "USD");
        EXPECT_EQ(loaded.reportQuotation().customCurrencies, quote.customCurrencies);
        ASSERT_EQ(loaded.doc().library.size(), c.doc().library.size());
        const std::string lp1 = loaded.doc().library[0].id;
        const std::string lp2 = loaded.doc().library[1].id;
        EXPECT_NEAR(loaded.partUnitPrice(lp1), 25.5, 1e-9);
        EXPECT_NEAR(loaded.partUnitPrice(lp2), 10.0, 1e-9);
        ASSERT_EQ(loaded.reportUserTemplates().size(), 1u);
        EXPECT_EQ(loaded.reportUserTemplates().front(), ut);

        const auto snap = loaded.liveReportSnapshot();
        ASSERT_EQ(snap.status, ReportStatus::Ready);
        EXPECT_NEAR(snap.grandTotalPrice, 86.5, 1e-9);
        EXPECT_EQ(snap.totalContourCount, 14);

        // Feed loaded controller into next cycle
        if (cycle < 3) {
            const QString nextPath = dir.filePath(QString("r63_chain_c%1.ltcp").arg(cycle));
            ASSERT_TRUE(loaded.saveProject(nextPath, store, &err)) << err.toStdString();
            ASSERT_TRUE(c.openProject(nextPath, store, &err)) << err.toStdString();
        }
    }

    // Export G4 .ltcp processing package and verify strict 4-axis transverse normal invariant |pt.normal.x| < 1e-9!
    ASSERT_FALSE(c.layerProject().results.empty());
    const QString resId = QString::fromStdString(c.layerProject().results.front().id);
    const QString g4Path = dir.filePath("r63_job_g4.ltcp");

    auto preparedJob = c.prepareJobExport(ResultScope::All, resId, {}, &err);
    ASSERT_NE(preparedJob, nullptr) << err.toStdString();
    ASSERT_TRUE(c.writeJobExport(preparedJob, g4Path, store, &err)) << err.toStdString();

    const auto decodedJob = io::readCamJobFile(store, std::filesystem::path(g4Path.toStdWString()));
    const auto evaluated = evaluateCamJob(decodedJob.job, 1000000);
    ASSERT_TRUE(evaluated.isOk()) << evaluated.error().message;
    ASSERT_FALSE(evaluated.value().empty());
    for (const auto &pt : evaluated.value()) {
        EXPECT_LT(std::abs(pt.normal.x), 1e-9)
            << "ADR-001 4-axis violation on G4 export normal.x";
        EXPECT_NEAR(pt.normal.length(), 1.0, 1.e-6);
    }
    EXPECT_GT(evaluated.value().size(), 50u);
}

TEST(SystemConfigAndReportsR63, AdversarialCalculatorChains_DivByZeroRollback_PendingCommit_AndLargeMoneyFormat) {
    DocumentController c;
    QString err;
    ASSERT_TRUE(c.createCircle(60.0, 150.0, 2.0, &err)) << err.toStdString();
    ASSERT_TRUE(c.createCircle(60.0, 100.0, 2.0, &err)) << err.toStdString();
    ASSERT_TRUE(c.autoNest(NestScope::All, {}, 6000.0, 5.0, 10.0, &err)) << err.toStdString();

    const std::string p1 = c.doc().library[0].id;
    const std::string p2 = c.doc().library[1].id;

    {
        QuotationConfigDialog qdlg(c);
        qdlg.show();
        QApplication::processEvents();
        ASSERT_EQ(qdlg.partRowCount(), 2);

        // 1. Seed Row 0 to 25.5, then type "1 / 0 =" -> display shows "Error" AND Row 0 rolls back to "25.5" (NOT "1"!)
        ASSERT_TRUE(qdlg.setRowPriceText(0, "25.5"));
        auto *calc = qdlg.openCalculatorForRow(0);
        ASSERT_NE(calc, nullptr);
        calc->pressKey("1");
        calc->pressKey("/");
        calc->pressKey("0");
        calc->pressKey("=");
        EXPECT_EQ(calc->displayText(), "Error");
        EXPECT_EQ(qdlg.rowPriceText(0), "25.5") << "Partial operand '1' must never overwrite cell on divide-by-zero";

        // 2. Multiple decimal dots + neg before sqrt domain error + recovery addition
        calc->pressKey("1");
        calc->pressKey("2");
        calc->pressKey(".");
        calc->pressKey(".");
        calc->pressKey("5");
        EXPECT_EQ(calc->displayText(), "12.5");
        calc->pressKey("neg");
        EXPECT_EQ(calc->displayText(), "-12.5");
        calc->pressKey("sqrt");
        EXPECT_EQ(calc->displayText(), "Error");
        // Recover from Error cleanly with 20 + 5.5
        for (const QString &k : {QStringLiteral("2"), QStringLiteral("0"), QStringLiteral("+"),
                                 QStringLiteral("5"), QStringLiteral("."), QStringLiteral("5"), QStringLiteral("=")}) {
            calc->pressKey(k);
        }
        EXPECT_EQ(qdlg.rowPriceText(0), "25.5");
        calc->hide();

        // 3. Pending binary op "10 + 5" committed automatically when Confirm is clicked without pressing "="
        auto *calc1 = qdlg.openCalculatorForRow(1);
        ASSERT_NE(calc1, nullptr);
        for (const QString &k : {QStringLiteral("C"), QStringLiteral("1"), QStringLiteral("0"),
                                 QStringLiteral("+"), QStringLiteral("5")}) {
            calc1->pressKey(k);
        }
        qdlg.findChild<QPushButton *>("quoteConfirmBtn")->click();
        QApplication::processEvents();
        EXPECT_EQ(qdlg.result(), QDialog::Accepted);
    }
    EXPECT_NEAR(c.partUnitPrice(p1), 25.5, 1e-9);
    EXPECT_NEAR(c.partUnitPrice(p2), 15.0, 1e-9);

    // 4. Extreme 1e15 & 1e20 unit prices must format without LLONG_MIN negative overflow in Report, PDF & XLSX!
    ReportQuotationConfig hugeQuote;
    hugeQuote.priceUnit = "USD";
    hugeQuote.partUnitPrices[p1] = 1e15;
    hugeQuote.partUnitPrices[p2] = 1e19;
    ASSERT_TRUE(c.setReportQuotation(hugeQuote, &err)) << err.toStdString();

    ReportsDialog rDlg(c);
    rDlg.show();
    QApplication::processEvents();
    auto *grandLbl = rDlg.findChild<QLabel *>("reportGrandPriceTotal");
    ASSERT_NE(grandLbl, nullptr);
    EXPECT_FALSE(grandLbl->text().startsWith('-'))
        << "Large price overflowed long long into negative text: " << grandLbl->text().toStdString();
    EXPECT_EQ(grandLbl->text(), "10001000000000000000");

    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString xlsxHuge = dir.filePath("huge_price.xlsx");
    ASSERT_TRUE(rDlg.exportExcelToPath(xlsxHuge, &err)) << err.toStdString();
    const QString pdfHuge = dir.filePath("huge_price.pdf");
    ASSERT_TRUE(rDlg.exportPdfToPath(pdfHuge, &err)) << err.toStdString();
}

TEST(SystemConfigAndReportsR63, AdversarialDegenerateThinTierAndInvertedHead_ImperialStadium_UndoAfterThicknessToggle_AndAccuracyGate) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    io::QtAtomicFileStore store;
    QString err;

    // 1. Imperial Stadium default creation in StandardPartDialog must advance cleanly without rounding rejection!
    {
        MainWindow win;
        auto *c = win.findChild<DocumentController *>();
        ASSERT_NE(c, nullptr);
        SystemConfig impCfg = c->systemConfig();
        impCfg.systemUnit = SystemUnitMode::Imperial;
        ASSERT_TRUE(c->setSystemConfig(impCfg, &err)) << err.toStdString();

        StandardPartDialog stdDlg(*c, &win);
        stdDlg.show();
        stdDlg.findChild<QPushButton *>("profileStadium")->click();
        QApplication::processEvents();
        stdDlg.findChild<QPushButton *>("circleNext")->click(); // Page 1 -> Page 2 with default Imperial Stadium!
        QApplication::processEvents();
        EXPECT_TRUE(stdDlg.findChild<QLabel *>("circleError")->text().isEmpty())
            << stdDlg.findChild<QLabel *>("circleError")->text().toStdString();
        stdDlg.findChild<QPushButton *>("circleNext")->click(); // Page 2 -> Commit!
        QApplication::processEvents();
        ASSERT_EQ(c->doc().library.size(), 1u);
        EXPECT_EQ(c->doc().library.front().profile.type, ProfileType::Stadium);
        EXPECT_NEAR(c->doc().library.front().profile.width, 80.0, 1e-2);
        EXPECT_NEAR(c->doc().library.front().profile.height, 40.0, 1e-2);
        EXPECT_NEAR(c->doc().library.front().profile.cornerRadius, 20.0, 1e-2);
        EXPECT_NEAR(c->doc().library.front().profile.length, 100.0, 1e-2);
    }

    // 2. Undo & Redo after toggling Part thickness differentiation OFF -> Nest shared bar -> ON!
    {
        DocumentController c;
        SystemConfig cfg = c.systemConfig();
        cfg.partThicknessDifferentiation = false;
        ASSERT_TRUE(c.setSystemConfig(cfg, &err)) << err.toStdString();
        ASSERT_TRUE(c.createCircle(100.0, 200.0, 2.0, &err));
        ASSERT_TRUE(c.createCircle(100.0, 200.0, 5.0, &err));
        ASSERT_TRUE(c.autoNest(NestScope::All, {}, 6000.0, 5.0, 10.0, &err));
        ASSERT_EQ(c.layerProject().results.size(), 1u);

        // Push another geometry action onto Undo stack while res1 is fresh
        ASSERT_TRUE(c.createCircle(80.0, 150.0, 2.0, &err));
        ASSERT_EQ(c.doc().library.size(), 3u);

        // Now turn Part thickness differentiation ON -> marks res1 stale; Undo & Redo must succeed!
        cfg.partThicknessDifferentiation = true;
        ASSERT_TRUE(c.setSystemConfig(cfg, &err)) << err.toStdString();
        ASSERT_TRUE(c.undo(&err)) << "Undo failed after thickness diff toggle: " << err.toStdString();
        EXPECT_EQ(c.doc().library.size(), 2u);
        EXPECT_TRUE(c.systemConfig().partThicknessDifferentiation);
        EXPECT_FALSE(c.layerProject().results.front().stale.empty());
        ASSERT_TRUE(c.redo(&err)) << "Redo failed after thickness diff toggle: " << err.toStdString();
        EXPECT_EQ(c.doc().library.size(), 3u);
    }

    // 3. Algorithm accuracy Min co-edge accuracy governs Island co-edge joining!
    {
        DocumentController c;
        QuickCreateTubeSpec sqTube;
        sqTube.isCircle = false;
        sqTube.widthMm = 40.0;
        sqTube.heightMm = 40.0;
        sqTube.cornerRadiusMm = 0.0;
        sqTube.wallThicknessMm = 2.0;
        sqTube.stockLengthMm = 6000.0;
        QuickPartTabSpec sqTab;
        sqTab.name = "SqSaddle";
        sqTab.basicLengthMm = 150.0;
        sqTab.tubeCount = 2;
        sqTab.leftEnd = QuickEndCutKind::ConcaveArc;
        sqTab.leftArcDiaMm = 40.0;
        syncQuickTabLengthsFromBasic(sqTube, sqTab);
        CompiledAuthoringPart sqComp;
        std::string compErr;
        ASSERT_TRUE(compileQuickCreatePartTab(sqTube, sqTab, &sqComp, &compErr)) << compErr;
        ASSERT_TRUE(c.createCompiledAuthoringParts({sqComp}, false, &err)) << err.toStdString();

        NestRequest req;
        req.scope = NestScope::All;
        req.stockRows = {{c.layerProject().parts.front().sectionKey, 6000.0, 999}};
        req.gapMm = 5.0;
        req.reservedTailMm = 10.0;
        req.islandCommonLine = true;
        ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();
        ASSERT_EQ(c.layerProject().results.front().placementItems.size(), 2u);
        EXPECT_TRUE(c.layerProject().results.front().placementItems[1].islandCoEdgeWithPrev);

        // Raise Min co-edge accuracy to 120 mm (> 80 mm shared top+bottom flat walls of 40x40 tube) -> blocks Island co-edge!
        SystemConfig strictAcc = c.systemConfig();
        strictAcc.accuracy.minCoEdgeAccuracyMm = 120.0;
        ASSERT_TRUE(c.setSystemConfig(strictAcc, &err)) << err.toStdString();
        ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();
        EXPECT_FALSE(c.layerProject().results.front().placementItems[1].islandCoEdgeWithPrev);
    }

    // 4. Degenerate thin tier (Height = 0.01 mm) + inverted Bottom > Top collar at u = 20.1 mm (slim at u = 25 mm)
    {
        DocumentController c;
        PartDrawSpec hSpec;
        hSpec.authoredInSmartDraw = true;
        hSpec.profile.type = ProfileType::HBeam;
        hSpec.profile.height = 100.0;
        hSpec.profile.width = 70.0;
        hSpec.profile.wallThickness = 8.0;
        hSpec.profile.webThickness = 6.0;
        hSpec.profile.length = 220.0;
        SmartDrawFeature webHole;
        webHole.id = "web-hole-thin-collar";
        SmartBranchHole bh;
        bh.shape = BranchShapeKind::Circle;
        bh.diameterMm = 4.0;
        bh.throughAll = true;
        bh.extrudeFromCenter = true;
        bh.extrusionLengthMm = 30.0;
        bh.xMm = 110.0;
        bh.yMm = 24.0;
        bh.rxDeg = 90.0;
        webHole.data = bh;
        hSpec.smartFeatures.push_back(webHole);
        ASSERT_TRUE(c.createSmartDrawnPart(hSpec, &err)) << err.toStdString();
        const std::string hId = c.layerWorkspace().partId;
        ASSERT_TRUE(c.compileCamPaths(hId, &err)) << err.toStdString();

        std::vector<ContourRef> holeSubset;
        for (const auto &cb : c.layerProject().parts.front().contours) {
            if (cb.kind != ContourKind::Cutoff) {
                holeSubset.push_back({hId, c.layerProject().parts.front().epoch, cb.localId});
            }
        }
        ASSERT_FALSE(holeSubset.empty());

        // Custom head is slim (16 mm) at u = 25 mm, EXCEPT for a 0.01 mm inverted flange of 88 mm (> 84 mm throat) at u = 20.1 mm!
        CuttingHeadPreset thinBulge;
        thinBulge.id = "custom-thin-bulge";
        thinBulge.name = "DegenerateThinCollar";
        thinBulge.builtIn = false;
        thinBulge.tiers = {
            {60.0, 60.0, 40.0},
            {16.0, 16.0, 20.0},
            {88.0, 20.0, 0.01}, // Inverted Bottom > Top, Height = 0.01 mm at u = 20.10..20.11 mm!
            {14.0, 16.0, 10.1},
            {3.2, 7.0, 10.0}
        };
        SystemConfig sys = c.systemConfig();
        sys.customHeadPresets = {thinBulge};
        sys.activeCuttingHeadName = "DegenerateThinCollar";
        ASSERT_TRUE(c.setSystemConfig(sys, &err)) << err.toStdString();

        const auto trajBulge = buildPartSimTrajectory(c, holeSubset);
        EXPECT_GT(trajBulge.collisionSampleCount, 0) << "NS-05 must catch 0.01mm thin collar at u=20.1mm";

        ContourVectorProfile testVec = buildDefaultContourVectorProfile(hSpec.profile, "DegenerateThinCollar", 1.0, 2.0, 20.0);
        std::string failReason;
        EXPECT_FALSE(solveAutoAntiCollision4Axis(hSpec.profile, testVec, &failReason, &thinBulge))
            << "PC-12 must reject 88mm thin collar exceeding 84mm HBeam throat";

        // Reduce inverted thin tier to 34 mm -> PC-12 solves web deflection, round-trips 3x G3, and exports strict 4-axis G4!
        sys.customHeadPresets[0].tiers[2].bottomDiaMm = 34.0;
        ASSERT_TRUE(c.setSystemConfig(sys, &err)) << err.toStdString();
        ContourVectorProfile antiCol;
        antiCol.headName = "DegenerateThinCollar";
        antiCol.followHeightMm = 1.0;
        antiCol.allowanceMm = 1.5;
        antiCol.deviationDistanceMm = 20.0;
        ASSERT_TRUE(c.applyAutoAntiCollisionScope(antiCol, false, &err)) << err.toStdString();
        ASSERT_TRUE(c.autoNest(NestScope::All, {}, 6000.0, 5.0, 10.0, &err)) << err.toStdString();

        for (int cyc = 1; cyc <= 3; ++cyc) {
            const QString p = dir.filePath(QString("thin_tier_c%1.ltcp").arg(cyc));
            ASSERT_TRUE(c.saveProject(p, store, &err)) << err.toStdString();
            ASSERT_TRUE(c.openProject(p, store, &err)) << err.toStdString();
            ASSERT_EQ(c.activeCuttingHeadPreset().tiers.size(), 5u);
            EXPECT_NEAR(c.activeCuttingHeadPreset().tiers[2].heightMm, 0.01, 1e-9);
            EXPECT_NEAR(c.activeCuttingHeadPreset().tiers[2].bottomDiaMm, 34.0, 1e-9);
        }

        const QString g4Out = dir.filePath("thin_tier_g4.ltcp");
        auto prep = c.prepareJobExport(ResultScope::All, QString::fromStdString(c.layerProject().results.front().id), {}, &err);
        ASSERT_NE(prep, nullptr) << err.toStdString();
        ASSERT_TRUE(c.writeJobExport(prep, g4Out, store, &err)) << err.toStdString();
        const auto eval = evaluateCamJob(io::readCamJobFile(store, std::filesystem::path(g4Out.toStdWString())).job, 500000);
        ASSERT_TRUE(eval.isOk()) << eval.error().message;
        for (const auto &pt : eval.value()) {
            EXPECT_LT(std::abs(pt.normal.x), 1e-9);
        }
    }
}

TEST(SystemConfigAndReportsR63, AdversarialUserTemplateColumnToggles_ImperialReportConsistency_UnicodeXmlSpecials_AndWorkspacePrefsRoundTrip) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    QString err;

    DocumentController c;
    SystemConfig impSys = c.systemConfig();
    impSys.systemUnit = SystemUnitMode::Imperial;
    ASSERT_TRUE(c.setSystemConfig(impSys, &err)) << err.toStdString();

    ReportQuotationConfig q;
    q.priceUnit = "₫/€<&>";
    q.customCurrencies = {"₫/€<&>"};

    // Create 55 parts with XML/Unicode special characters to span >= 3 A4 pages!
    for (int i = 0; i < 55; ++i) {
        ASSERT_TRUE(c.createCircle(50.8, 101.6 + (i % 5) * 25.4, 2.54, &err)) << err.toStdString();
        auto &libPart = c.docMutable().library.back();
        libPart.name = QStringLiteral("Ống&Hộp<%1>\"Quote\"'₫€").arg(i + 1).toStdString();
        q.partUnitPrices[libPart.id] = 10.0 + i;
    }
    ASSERT_TRUE(c.autoNest(NestScope::All, {}, 6000.0, 5.0, 10.0, &err)) << err.toStdString();
    ASSERT_TRUE(c.setReportQuotation(q, &err)) << err.toStdString();

    ReportsDialog dlg(c);
    dlg.resize(1366, 768);
    dlg.show();
    QApplication::processEvents();

    // Clone to User template, UNCHECK Price & Contour count, then clone THAT user template again!
    ASSERT_TRUE(dlg.saveAsNewTemplate("NoPrice Custom", &err)) << err.toStdString();
    dlg.findChild<QCheckBox *>("inspColPrice")->setChecked(false);
    dlg.findChild<QCheckBox *>("inspColContourCount")->setChecked(false);
    QApplication::processEvents();
    ASSERT_TRUE(dlg.saveCurrentUserTemplate(&err)) << err.toStdString();
    EXPECT_FALSE(dlg.activeTemplate().colPrice);
    EXPECT_FALSE(dlg.activeTemplate().colContourCount);

    // Cloning an existing User template must preserve colPrice == false!
    ASSERT_TRUE(dlg.saveAsNewTemplate("NoPrice Custom Clone", &err)) << err.toStdString();
    EXPECT_FALSE(dlg.activeTemplate().colPrice);
    EXPECT_FALSE(dlg.activeTemplate().colContourCount);

    // Verify Preview uses (inch) in Imperial mode and omits Unit price from Part info!
    auto *paper = dlg.findChild<QWidget *>("reportPaper");
    ASSERT_NE(paper, nullptr);
    bool sawPartLengthInch = false;
    for (auto *lbl : paper->findChildren<QLabel *>()) {
        if (lbl->text() == "Part length(inch)") sawPartLengthInch = true;
    }
    EXPECT_TRUE(sawPartLengthInch) << "ReportsDialog live preview must display (inch) when System unit = Imperial";

    // Export .xlsx, .xml, and .pdf (>= 3 A4 pages) with XML/Unicode specials & colPrice == false!
    const QString xlsxPath = dir.filePath("unicode_imperial_55parts.xlsx");
    ASSERT_TRUE(dlg.exportExcelToPath(xlsxPath, &err)) << err.toStdString();
    QFile xf(xlsxPath);
    ASSERT_TRUE(xf.open(QIODevice::ReadOnly));
    const QByteArray xlsxBytes = xf.readAll();
    std::map<std::string, std::string> entries;
    std::string zErr;
    ASSERT_TRUE(extractZipEntries(std::string(xlsxBytes.constData(), static_cast<std::size_t>(xlsxBytes.size())),
                                  &entries, &zErr))
        << zErr;
    const std::string &sst = entries.at("xl/sharedStrings.xml");
    EXPECT_NE(sst.find("Part length (inch)"), std::string::npos);
    EXPECT_NE(sst.find("&amp;Hộp&lt;1&gt;&quot;Quote&quot;&apos;₫€"), std::string::npos);
    EXPECT_NE(sst.find("₫/€&lt;&amp;&gt;"), std::string::npos);
    const std::string &partInfoXml = entries.at("xl/worksheets/sheet2.xml");
    EXPECT_EQ(partInfoXml.find("r=\"G1\""), std::string::npos)
        << "Part Info worksheet must omit unchecked Contour count and Price columns on User template";

    const QString xmlPath = dir.filePath("unicode_imperial_55parts.xml");
    ASSERT_TRUE(dlg.exportExcelToPath(xmlPath, &err)) << err.toStdString();

    const QString pdfPath = dir.filePath("unicode_imperial_55parts.pdf");
    ReportRenderStats pdfStats;
    ASSERT_TRUE(exportReportToPdfFile(pdfPath, c.liveReportSnapshot(), dlg.activeTemplate(), &err, &pdfStats,
                                      c.systemConfig().systemUnit))
        << err.toStdString();
    EXPECT_GE(pdfStats.pageCount, 3) << "55 parts across Part info + Nest list must paginate cleanly across >= 3 A4 pages";
    EXPECT_FALSE(pdfStats.clippedAnyCell);

    // Verify WorkspacePreferences JSON round-trip (used by QSettings persistence in main.cpp)
    const std::string prefsJson = io::writeWorkspacePreferencesJson(
        c.systemConfig(), c.reportQuotation(), c.reportUserTemplates());
    SystemConfig outSys;
    ReportQuotationConfig outQuote;
    std::vector<ReportUserTemplate> outTmpls;
    std::string prefErr;
    ASSERT_TRUE(io::readWorkspacePreferencesJson(prefsJson, &outSys, &outQuote, &outTmpls, &prefErr)) << prefErr;
    EXPECT_EQ(outSys, c.systemConfig());
    EXPECT_EQ(outQuote, c.reportQuotation());
    EXPECT_EQ(outTmpls, c.reportUserTemplates());
}

TEST(SystemConfigAndReportsR63, AdversarialAccuracyCoEdgeG3G4_HeadSwitchBackToBM03E_CustomRename_Builtin3DImportExport_AndMultiBarPdf) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    io::QtAtomicFileStore store;
    QString err;

    // --- 1. Bug #1: Relaxed Algorithm accuracy co-edge (2.0 mm on 45.0 deg vs 44.5 deg Square 80x80)
    // must survive 3-cycle .ltcp G3 save/open, manual placement edit, and strict 4-axis G4 .ltcp export! ---
    {
        DocumentController c;
        SystemConfig accSys = c.systemConfig();
        accSys.accuracy.identicalCoEdgeAccuracyMm = 2.0;
        accSys.accuracy.islandCoEdgeAccuracyMm = 0.25;
        accSys.accuracy.minCoEdgeAccuracyMm = 0.5;
        ASSERT_TRUE(c.setSystemConfig(accSys, &err)) << err.toStdString();

        PartDrawSpec pA;
        pA.profile.type = ProfileType::Square;
        pA.profile.width = 80.0;
        pA.profile.height = 80.0;
        pA.profile.wallThickness = 4.0;
        pA.profile.length = 300.0;
        pA.endMiterDeg = 45.0;
        ASSERT_TRUE(c.createStandardPart(pA, &err)) << err.toStdString();
        const std::string idA = c.layerWorkspace().partId;

        PartDrawSpec pB = pA;
        pB.endMiterDeg = 0.0;
        pB.beginMiterDeg = 44.5;
        ASSERT_TRUE(c.createStandardPart(pB, &err)) << err.toStdString();
        const std::string idB = c.layerWorkspace().partId;

        NestRequest req;
        req.scope = NestScope::All;
        req.stockLengthMm = 6000.0;
        req.gapMm = 5.0;
        req.reservedTailMm = 10.0;
        req.identicalCommonLine = true;
        req.disableYRotation = true;
        req.disableZRotation = true;
        ASSERT_TRUE(c.autoNest(req, &err)) << err.toStdString();
        ASSERT_EQ(c.layerProject().results.size(), 1u);
        ASSERT_EQ(c.layerProject().results.front().placementItems.size(), 2u);
        EXPECT_TRUE(c.layerProject().results.front().placementItems[1].coEdgeWithPrev)
            << "45.0 deg and 44.5 deg Square 80x80 ends must form identical co-edge under 2.0 mm accuracy";

        // 3-cycle .ltcp G3 save/open must succeed and preserve coEdgeWithPrev!
        for (int cyc = 1; cyc <= 3; ++cyc) {
            const QString g3Path = dir.filePath(QString("coedge_acc_c%1.ltcp").arg(cyc));
            const bool saved = c.saveProject(g3Path, store, &err);
            EXPECT_TRUE(saved) << "G3 save failed on cycle " << cyc << ": " << err.toStdString();
            if (saved) {
                EXPECT_TRUE(c.openProject(g3Path, store, &err)) << err.toStdString();
                EXPECT_TRUE(c.layerProject().results.front().placementItems[1].coEdgeWithPrev);
            }
        }

        // G4 .ltcp export must also validate and satisfy |pt.normal.x| < 1e-9!
        const QString g4Path = dir.filePath("coedge_acc_g4.ltcp");
        auto prep = c.prepareJobExport(ResultScope::All, QString::fromStdString(c.layerProject().results.front().id), {}, &err);
        EXPECT_NE(prep, nullptr) << "G4 prepareJobExport failed: " << err.toStdString();
        if (prep) {
            EXPECT_TRUE(c.writeJobExport(prep, g4Path, store, &err)) << err.toStdString();
            const auto eval = evaluateCamJob(io::readCamJobFile(store, std::filesystem::path(g4Path.toStdWString())).job, 500000);
            EXPECT_TRUE(eval.isOk());
            if (eval.isOk()) {
                for (const auto &pt : eval.value()) {
                    EXPECT_LT(std::abs(pt.normal.x), 1e-9);
                }
            }
        }

        // Manual stock with allowIdenticalCoEdge=true must also inherit active coEdgeAccuracy (2.0 mm)!
        ASSERT_TRUE(c.setPartDemand(idA, 2));
        ASSERT_TRUE(c.setPartDemand(idB, 2));
        EXPECT_TRUE(c.createManualStock(idA, 6000.0, 5.0, 10.0, &err, 1, true, false, false, IslandToolpathMode::ChainingCut))
            << err.toStdString();
        const std::string manResId = c.layerProject().results.back().id;
        EXPECT_TRUE(c.placeManualResult(manResId, idA, &err)) << err.toStdString();
        EXPECT_TRUE(c.placeManualResult(manResId, idB, &err)) << err.toStdString();
        const auto &manRes = c.layerProject().results.back();
        if (manRes.placementItems.size() == 2u) {
            EXPECT_TRUE(manRes.placementItems[1].coEdgeWithPrev)
                << "Manual placement accounting must honor active identicalCoEdgeAccuracyMm = 2.0 mm";
        }
    }

    // --- 2. Bug #2: Switching active head back to BC.BM03E.1002 after PC-12 with BD08K must immediately update NS-05 Part & Result simulation! ---
    {
        DocumentController c;
        SystemConfig slimSys = c.systemConfig();
        slimSys.activeCuttingHeadName = "BD08K";
        ASSERT_TRUE(c.setSystemConfig(slimSys, &err)) << err.toStdString();

        PartDrawSpec hSpec;
        hSpec.authoredInSmartDraw = true;
        hSpec.profile.type = ProfileType::HBeam;
        hSpec.profile.height = 100.0;
        hSpec.profile.width = 70.0;
        hSpec.profile.wallThickness = 8.0;
        hSpec.profile.webThickness = 6.0;
        hSpec.profile.length = 220.0;
        SmartDrawFeature webHole;
        webHole.id = "web-hole-switch";
        webHole.name = "WebHoleSwitch";
        SmartBranchHole bh;
        bh.shape = BranchShapeKind::Circle;
        bh.diameterMm = 4.0;
        bh.throughAll = true;
        bh.extrudeFromCenter = true;
        bh.extrusionLengthMm = 30.0;
        bh.xMm = 110.0;
        bh.yMm = 24.0;
        bh.rxDeg = 90.0;
        webHole.data = bh;
        hSpec.smartFeatures.push_back(webHole);
        ASSERT_TRUE(c.createSmartDrawnPart(hSpec, &err)) << err.toStdString();
        const std::string hPartId = c.layerWorkspace().partId;

        // Stamp geom.contourVectors->headName = "BD08K" via PC-12 (BD08K clears 16 mm flange -> 0 tilt needed)
        ContourVectorProfile pc12Params;
        pc12Params.headName = "BD08K";
        pc12Params.followHeightMm = 1.0;
        pc12Params.allowanceMm = 2.0;
        pc12Params.deviationDistanceMm = 20.0;
        ASSERT_TRUE(c.applyAutoAntiCollisionScope(pc12Params, false, &err)) << err.toStdString();
        ASSERT_TRUE(c.compileCamPaths(hPartId, &err)) << err.toStdString();
        ASSERT_TRUE(c.autoNest(NestScope::All, {}, 6000.0, 5.0, 10.0, &err)) << err.toStdString();

        // Now user switches active head back to BC.BM03E.1002 in Cutting head para!
        SystemConfig bmSys = c.systemConfig();
        bmSys.activeCuttingHeadName = "BC.BM03E.1002";
        ASSERT_TRUE(c.setSystemConfig(bmSys, &err)) << err.toStdString();

        c.setLayerPartContext();
        const auto partTraj = buildPartSimTrajectory(c);
        EXPECT_EQ(partTraj.headModel, "BC.BM03E.1002")
            << "Part simulation must use active BC.BM03E.1002 even when contourVectors was authored with BD08K";

        c.setLayerResultContext(c.layerProject().results.front().id);
        const auto resTraj = buildResultSimTrajectory(c, c.layerProject().results.front().id);
        EXPECT_EQ(resTraj.headModel, "BC.BM03E.1002")
            << "Result simulation must use active BC.BM03E.1002 even when contourVectors was authored with BD08K";
    }

    // --- 3. Bug #3 & #4: Renaming checked custom head through "" + Built-in 3D file Export/Import ---
    {
        CuttingHeadParaDialog hd(SystemConfig{});
        hd.show();
        QApplication::processEvents();

        // Associate 3D file with built-in BC.BM03E.1002
        ASSERT_TRUE(hd.selectPresetByName("BC.BM03E.1002"));
        const QString builtinStlPath = dir.filePath("bc_bm03e_visual.stl");
        {
            QFile sf(builtinStlPath);
            ASSERT_TRUE(sf.open(QIODevice::WriteOnly));
            sf.write("solid head\nendsolid head\n");
        }
        hd.setAssociated3DFilePath(builtinStlPath);

        // Copy BD08K, check it active, clear nameEdit_ to "" first, then type "ShopCustomHead", and Confirm!
        ASSERT_TRUE(hd.selectPresetByName("BD08K"));
        hd.copySelectedPreset();
        ASSERT_TRUE(hd.setActivePresetByName("BD08K_copy"));
        auto *nameEdit = hd.findChild<QLineEdit *>("headNameEdit");
        ASSERT_NE(nameEdit, nullptr);
        nameEdit->setText("");
        emit nameEdit->textEdited("");
        nameEdit->setText("ShopCustomHead");
        emit nameEdit->textEdited("ShopCustomHead");

        // Export config and import into a fresh dialog -> built-in 3D association + renamed active custom head must survive!
        const QString jsonCfgPath = dir.filePath("head_with_builtin3d.json");
        EXPECT_TRUE(hd.exportConfigToPath(jsonCfgPath, &err)) << err.toStdString();

        hd.findChild<QPushButton *>("headConfirmBtn")->click();
        EXPECT_EQ(hd.result(), QDialog::Accepted);
        EXPECT_EQ(hd.resultConfig().activeCuttingHeadName, "ShopCustomHead")
            << "Clearing nameEdit before typing a new name must not reset checked custom head back to BC.BM03E.1002";

        CuttingHeadParaDialog hdImported(SystemConfig{});
        hdImported.show();
        QApplication::processEvents();
        EXPECT_TRUE(hdImported.importConfigFromPath(jsonCfgPath, &err)) << err.toStdString();
        EXPECT_EQ(hdImported.activePresetName(), "ShopCustomHead");
        ASSERT_TRUE(hdImported.selectPresetByName("BC.BM03E.1002"));
        QApplication::processEvents();
        EXPECT_EQ(hdImported.findChild<QLineEdit *>("headAssoc3DPathEdit")->text(), builtinStlPath)
            << "Built-in cutting head 3D model association must round-trip across Export config / Import config";
        // Bug #6 regression guard: zero orphaned [+] [-] cellWidgets overlapping Column 0 (Bottom dia.)!
        auto *tierTbl = hdImported.findChild<QTableWidget *>("headTierTable");
        ASSERT_NE(tierTbl, nullptr);
        const int opColLeft = tierTbl->columnViewportPosition(3);
        int visibleOpButtons = 0;
        for (auto *btn : tierTbl->viewport()->findChildren<QPushButton *>()) {
            if (!btn->isVisible()) continue;
            ++visibleOpButtons;
            const QPoint posInViewport = btn->mapTo(tierTbl->viewport(), QPoint(0, 0));
            EXPECT_GE(posInViewport.x(), opColLeft)
                << "Orphaned tier operation button overlapped non-Operation column at x=" << posInViewport.x();
        }
        EXPECT_EQ(visibleOpButtons, 18) << "9-tier BC.BM03E.1002 must have exactly 18 visible +/- buttons in Operation column";
        const QString auditDir = qEnvironmentVariable("LTC_R63_EXPORT_AUDIT_DIR");
        if (!auditDir.isEmpty()) {
            hdImported.grab().save(auditDir + "/44c-round3-cutting-head-zero-orphan-verified.png");
        }
    }

    // --- 4. Bug #5a, #5b & #5c: Imperial liveReportSnapshot section label + Multi-repeat PDF Nest list caption + .xlsx applyAlignment ---
    {
        DocumentController c;
        SystemConfig impSys = c.systemConfig();
        impSys.systemUnit = SystemUnitMode::Imperial;
        impSys.circleExpression = CircleExpressionMode::Radius;
        ASSERT_TRUE(c.setSystemConfig(impSys, &err)) << err.toStdString();

        // D = 101.6 mm (4 inch -> R = 2 inch), L = 508 mm (20 inch), t = 2.54 mm (0.1 inch), demand = 4 on 1270 mm (50 inch) stock -> 2 per bar x 2 repeats!
        ASSERT_TRUE(c.createCircle(101.6, 508.0, 2.54, &err)) << err.toStdString();
        const std::string pId = c.layerWorkspace().partId;
        ASSERT_TRUE(c.setPartDemand(pId, 4));
        ReportQuotationConfig q;
        q.priceUnit = "USD";
        q.partUnitPrices[pId] = 15.0; // 4 parts * $15 = $60 total ($30 per bar * 2 repeats)
        ASSERT_TRUE(c.setReportQuotation(q, &err)) << err.toStdString();
        ASSERT_TRUE(c.autoNest(NestScope::All, {}, 1270.0, 5.0, 10.0, &err)) << err.toStdString();
        ASSERT_EQ(c.layerProject().results.size(), 1u);
        EXPECT_EQ(c.layerProject().results.front().stock->repeats, 2);

        const auto liveSnap = c.liveReportSnapshot();
        ASSERT_EQ(liveSnap.parts.size(), 1u);
        EXPECT_EQ(liveSnap.parts[0].source.sectionLabel, "Circle R2 \u00b7 t0.1")
            << "liveReportSnapshot sectionLabel must convert dimensions to inches when System unit = Imperial";
        // Detached V1 reportSnapshot() must stay untouched in Metric + Diameter!
        const auto v1Snap = c.reportSnapshot();
        EXPECT_EQ(v1Snap.parts[0].source.sectionLabel, "Circle D101.6 \u00b7 t2.54");

        // Export PDF and verify Nest list section caption multiplies contourCount by repeats (2 per bar * 2 contours = 4 per bar * 2 repeats = 8 contours, Price = 60.00)!
        const QString pdfPath = dir.filePath("multirepeat_imperial.pdf");
        ReportRenderStats pdfStats;
        ASSERT_TRUE(exportReportToPdfFile(pdfPath, liveSnap, builtinDetailedReportTemplate(), &err, &pdfStats,
                                          SystemUnitMode::Imperial))
            << err.toStdString();
        bool foundMultipliedNestListCaption = false;
        for (const QString &sub : pdfStats.renderedSubtitles) {
            if (sub.contains("Contour count: 8") && sub.contains("100.529") && sub.contains("Price: 60 $")) {
                foundMultipliedNestListCaption = true;
            }
        }
        EXPECT_TRUE(foundMultipliedNestListCaption)
            << "PDF Nest list section caption must sum contourCount * repeats across all bars in section. Subtitles: "
            << pdfStats.renderedSubtitles.join(" | ").toStdString();

        // Export .xlsx and verify applyAlignment="1" on aligned <xf> entries in xl/styles.xml!
        const std::string xlsxBytes = buildReportXlsxBytes(liveSnap, builtinDetailedReportTemplate(), SystemUnitMode::Imperial);
        std::map<std::string, std::string> entries;
        std::string zErr;
        ASSERT_TRUE(extractZipEntries(xlsxBytes, &entries, &zErr)) << zErr;
        const std::string &stylesXml = entries.at("xl/styles.xml");
        EXPECT_NE(stylesXml.find("applyAlignment=\"1\"><alignment horizontal=\"center\""), std::string::npos);
        EXPECT_NE(stylesXml.find("applyAlignment=\"1\"><alignment vertical=\"center\""), std::string::npos);
        EXPECT_NE(stylesXml.find("applyAlignment=\"1\"><alignment horizontal=\"right\""), std::string::npos);

        const QString auditDir = qEnvironmentVariable("LTC_R63_EXPORT_AUDIT_DIR");
        if (!auditDir.isEmpty()) {
            ReportsDialog rd(c);
            rd.resize(1366, 728);
            rd.show();
            QApplication::processEvents();
            rd.grab().save(auditDir + "/44a-round3-imperial-report-preview.png");
            EXPECT_TRUE(rd.exportExcelToPath(auditDir + "/round3-audit-report.xlsx", &err)) << err.toStdString();
            EXPECT_TRUE(exportReportToPdfFile(auditDir + "/round3-audit-report.pdf", liveSnap,
                                              builtinDetailedReportTemplate(), &err, nullptr,
                                              SystemUnitMode::Imperial))
                << err.toStdString();
        }
    }
}
