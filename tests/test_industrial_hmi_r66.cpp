#include <gtest/gtest.h>

#include "DocumentController.h"
#include "IndustrialHmiTheme.h"
#include "LayerPanelWidget.h"
#include "MainWindow.h"
#include "NestingResultsWidget.h"
#include "PartsListWidget.h"
#include "PlacementStripWidget.h"
#include "RibbonToolbar.h"
#include "TubeViewerWidget.h"
#include "dialogs/PostProcessorDialog.h"
#include "dialogs/SystemConfigDialogs.h"
#include <io/QtAtomicFileStore.h>

#include <QApplication>
#include <QComboBox>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFrame>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QShortcut>
#include <QSlider>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <iostream>
#include <postprocessor/PostProcessorRegistry.h>
#include <postprocessor/custom/CustomPostProcessor.h>

namespace ltc {
namespace {

void ensureCustomPostRegistered() {
    PostProcessorRegistry::instance().registerPost(
        "custom", [] { return std::make_unique<CustomPostProcessor>(); });
}

TEST(IndustrialHmiR66, ShellHeaderBrandingAndRibbonPolish) {
    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();

    EXPECT_EQ(win.windowTitle(), QStringLiteral("Laser Tube CAM — Untitled.ltcp"));
    EXPECT_FALSE(win.windowTitle().contains(QStringLiteral("laser_asking")));
    EXPECT_FALSE(win.windowIcon().isNull());

    auto *titleBar = win.findChild<QWidget *>(QStringLiteral("camTitleBar"));
    ASSERT_NE(titleBar, nullptr);
    for (auto *tb : titleBar->findChildren<QToolButton *>()) {
        EXPECT_NE(tb->text(), QString::fromUtf8("−"));
        EXPECT_NE(tb->text(), QString::fromUtf8("□"));
        EXPECT_NE(tb->text(), QString::fromUtf8("×"));
    }
    EXPECT_NE(titleBar->findChild<QToolButton *>(QStringLiteral("qatUndoButton")), nullptr);
    EXPECT_NE(titleBar->findChild<QToolButton *>(QStringLiteral("qatRedoButton")), nullptr);
    EXPECT_NE(titleBar->findChild<QToolButton *>(QStringLiteral("qatSettingsButton")), nullptr);
    EXPECT_NE(titleBar->findChild<QToolButton *>(QStringLiteral("projectLayersEntry")), nullptr);

    auto *ribbon = win.findChild<RibbonToolbar *>();
    ASSERT_NE(ribbon, nullptr);
    for (const char *hiddenCap : {"ribbonCaption-Sort", "ribbonCaption-File", "ribbonCaption-Help"}) {
        auto *lbl = ribbon->findChild<QLabel *>(QString::fromLatin1(hiddenCap));
        ASSERT_NE(lbl, nullptr) << hiddenCap;
        EXPECT_FALSE(lbl->isVisibleTo(&win)) << hiddenCap;
    }
    for (const char *visibleCap : {"ribbonCaption-View", "ribbonCaption-Part correction",
                                   "ribbonCaption-Graphic process", "ribbonCaption-Nest",
                                   "ribbonCaption-Process"}) {
        auto *lbl = ribbon->findChild<QLabel *>(QString::fromLatin1(visibleCap));
        ASSERT_NE(lbl, nullptr) << visibleCap;
        EXPECT_TRUE(lbl->isVisibleTo(&win)) << visibleCap;
    }

    const QIcon richIcon = makeIndustrialRibbonIcon(QStringLiteral("hole"), false);
    const QIcon vecIcon = makeIndustrialRibbonIcon(QStringLiteral("edit"), false);
    EXPECT_FALSE(richIcon.pixmap(28, 28, QIcon::Normal).isNull());
    EXPECT_FALSE(richIcon.pixmap(28, 28, QIcon::Disabled).isNull());
    EXPECT_FALSE(vecIcon.pixmap(28, 28, QIcon::Normal).isNull());
    EXPECT_FALSE(vecIcon.pixmap(28, 28, QIcon::Disabled).isNull());
}

TEST(IndustrialHmiR66, EmptyStateContextSelectionBlueStripAndSwatches) {
    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();

    auto *ctrl = win.findChild<DocumentController *>();
    auto *parts = win.findChild<PartsListWidget *>();
    auto *layers = win.findChild<LayerPanelWidget *>();
    ASSERT_NE(ctrl, nullptr);
    ASSERT_NE(parts, nullptr);
    ASSERT_NE(layers, nullptr);

    auto *ctxScroll = parts->findChild<QScrollArea *>(QStringLiteral("currentContext"));
    ASSERT_NE(ctxScroll, nullptr);
    EXPECT_TRUE(ctxScroll->isVisibleTo(&win));
    EXPECT_LE(ctxScroll->height(), 62);
    EXPECT_EQ(ctxScroll->verticalScrollBarPolicy(), Qt::ScrollBarAlwaysOff);

    QString err;
    ASSERT_TRUE(ctrl->createCircle(60.0, 400.0, 2.0, &err)) << err.toStdString();
    const std::string p1 = ctrl->layerWorkspace().partId;
    ASSERT_TRUE(ctrl->createCircle(60.0, 250.0, 2.0, &err)) << err.toStdString();
    const std::string p2 = ctrl->layerWorkspace().partId;
    QApplication::processEvents();

    EXPECT_GT(ctxScroll->maximumHeight(), 1000);
    EXPECT_EQ(ctxScroll->verticalScrollBarPolicy(), Qt::ScrollBarAsNeeded);

    ASSERT_TRUE(ctrl->autoNest(NestScope::All, {}, 1000.0, 2.0, 100.0, &err)) << err.toStdString();
    ASSERT_FALSE(ctrl->layerProject().results.empty());
    ctrl->setLayerResultContext(ctrl->layerProject().results.front().id);
    QApplication::processEvents();

    auto *strip = win.findChild<PlacementStripWidget *>(QStringLiteral("placementStrip"));
    ASSERT_NE(strip, nullptr);
    auto stripButtons = strip->findChildren<QPushButton *>();
    ASSERT_GE(stripButtons.size(), 2);
    EXPECT_NE(stripButtons[0]->property("partBadgeHex").toString(),
              stripButtons[1]->property("partBadgeHex").toString());

    auto *quickCut = layers->findChild<QPushButton *>(QStringLiteral("layerQuickDefaultBtn"));
    auto *quickMark = layers->findChild<QPushButton *>(QStringLiteral("layerQuickMarkBtn"));
    ASSERT_NE(quickCut, nullptr);
    ASSERT_NE(quickMark, nullptr);
    EXPECT_EQ(layers->findChildren<QToolButton *>().size(), 8);

    quickMark->click();
    QApplication::processEvents();
    EXPECT_EQ(layers->activeLayer(), 7);

    quickCut->click();
    QApplication::processEvents();
    EXPECT_EQ(layers->activeLayer(), 0);
    (void)p1;
    (void)p2;
}

TEST(IndustrialHmiR66, ViewportGradientFloatingBarAnd3DChuckDeadZone) {
    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();

    auto *ctrl = win.findChild<DocumentController *>();
    auto *viewer = win.findChild<TubeViewerWidget *>();
    auto *ribbon = win.findChild<RibbonToolbar *>();
    ASSERT_NE(ctrl, nullptr);
    ASSERT_NE(viewer, nullptr);
    ASSERT_NE(ribbon, nullptr);

    EXPECT_TRUE(viewer->isViewportGradientEnabled());
    auto *classicBlackAct = ribbon->action(QStringLiteral("viewport-classic-black"));
    ASSERT_NE(classicBlackAct, nullptr);
    classicBlackAct->trigger();
    EXPECT_FALSE(viewer->isViewportGradientEnabled());
    classicBlackAct->trigger();
    EXPECT_TRUE(viewer->isViewportGradientEnabled());

    auto *floatingBar = viewer->findChild<QFrame *>(QStringLiteral("floatingViewBar"));
    ASSERT_NE(floatingBar, nullptr);
    EXPECT_TRUE(floatingBar->isVisibleTo(viewer));
    for (const char *btnId : {"quickViewFit", "quickViewIso", "quickViewTop",
                              "quickViewFront", "quickViewRight", "quickViewRapid", "quickViewChuck"}) {
        EXPECT_NE(floatingBar->findChild<QToolButton *>(QString::fromLatin1(btnId)), nullptr) << btnId;
    }

    QString err;
    ASSERT_TRUE(ctrl->createCircle(60.0, 450.0, 2.0, &err)) << err.toStdString();
    ASSERT_TRUE(ctrl->autoNest(NestScope::All, {}, 1200.0, 2.0, 110.0, &err)) << err.toStdString();
    ASSERT_FALSE(ctrl->layerProject().results.empty());
    ctrl->setLayerResultContext(ctrl->layerProject().results.front().id);
    QApplication::processEvents();

    const QJsonObject diagOn = viewer->camSceneDiagnostics();
    EXPECT_TRUE(diagOn.value(QStringLiteral("chuckDisplayed")).toBool());
    EXPECT_TRUE(diagOn.value(QStringLiteral("deadZoneDisplayed")).toBool());
    EXPECT_NEAR(diagOn.value(QStringLiteral("deadZoneLengthMm")).toDouble(), 110.0, 1e-6);

    auto *chuckAct = ribbon->action(QStringLiteral("display-chuck"));
    ASSERT_NE(chuckAct, nullptr);
    chuckAct->setChecked(false);
    QApplication::processEvents();
    const QJsonObject diagOff = viewer->camSceneDiagnostics();
    EXPECT_FALSE(diagOff.value(QStringLiteral("chuckDisplayed")).toBool());
    EXPECT_FALSE(diagOff.value(QStringLiteral("deadZoneDisplayed")).toBool());

    chuckAct->setChecked(true);
    QApplication::processEvents();
    EXPECT_TRUE(viewer->camSceneDiagnostics().value(QStringLiteral("chuckDisplayed")).toBool());
}

TEST(IndustrialHmiR66, PostProcessorSafetyBadgesHighlighterAndHeadCatalogWidth) {
    ensureCustomPostRegistered();
    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();

    auto *ctrl = win.findChild<DocumentController *>();
    ASSERT_NE(ctrl, nullptr);
    QString err;
    ASSERT_TRUE(ctrl->createCircle(60.0, 300.0, 2.0, &err)) << err.toStdString();
    ASSERT_TRUE(ctrl->compileCamPaths(ctrl->layerWorkspace().partId, &err)) << err.toStdString();
    ASSERT_TRUE(ctrl->autoNest(NestScope::All, {}, 1000.0, 2.0, 80.0, &err)) << err.toStdString();
    ctrl->setLayerResultContext(ctrl->layerProject().results.front().id);
    QApplication::processEvents();

    {
        PostProcessorDialog postDlg(ctrl, &win);
        postDlg.show();
        QApplication::processEvents();

        auto *b4 = postDlg.findChild<QLabel *>(QStringLiteral("postSafetyBadge4Axis"));
        auto *bChuck = postDlg.findChild<QLabel *>(QStringLiteral("postSafetyBadgeChuck"));
        auto *bRot = postDlg.findChild<QLabel *>(QStringLiteral("postSafetyBadgeRotary"));
        auto *bComp = postDlg.findChild<QLabel *>(QStringLiteral("postSafetyBadgeCompress"));
        auto *preview = postDlg.findChild<QPlainTextEdit *>(QStringLiteral("postGcodePreview"));
        ASSERT_NE(b4, nullptr);
        ASSERT_NE(bChuck, nullptr);
        ASSERT_NE(bRot, nullptr);
        ASSERT_NE(bComp, nullptr);
        ASSERT_NE(preview, nullptr);
        EXPECT_NE(preview->document()->findChild<GCodeSyntaxHighlighter *>(), nullptr);
        EXPECT_TRUE(b4->text().contains(QStringLiteral("4-Axis")));

        auto *dialect = postDlg.findChild<QComboBox *>(QStringLiteral("postDialectCombo"));
        ASSERT_NE(dialect, nullptr);
        dialect->setCurrentIndex(1); // Empower YXZU
        QApplication::processEvents();
        EXPECT_TRUE(b4->text().contains(QStringLiteral("YXZU"))) << b4->text().toStdString();
    }

    {
        CuttingHeadParaDialog headDlg(ctrl->systemConfig(), &win);
        headDlg.show();
        QApplication::processEvents();
        auto *list = headDlg.findChild<QListWidget *>(QStringLiteral("headPresetList"));
        auto *assoc = headDlg.findChild<QLineEdit *>(QStringLiteral("headAssoc3DPathEdit"));
        ASSERT_NE(list, nullptr);
        ASSERT_NE(assoc, nullptr);
        EXPECT_GE(list->width(), 240);
        EXPECT_TRUE(assoc->placeholderText().contains(QStringLiteral(".igs")));
    }
}

TEST(IndustrialHmiR66, LanguageSwitchUnitToggleAndDragDropProjectOpen) {
    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();

    auto *ctrl = win.findChild<DocumentController *>();
    auto *ribbon = win.findChild<RibbonToolbar *>();
    auto *langBtn = win.findChild<QToolButton *>(QStringLiteral("statusLangToggleBtn"));
    auto *unitBtn = win.findChild<QToolButton *>(QStringLiteral("statusUnitToggleBtn"));
    auto *statusUnits = win.findChild<QLabel *>(QStringLiteral("camStatusUnits"));
    ASSERT_NE(ctrl, nullptr);
    ASSERT_NE(ribbon, nullptr);
    ASSERT_NE(langBtn, nullptr);
    ASSERT_NE(unitBtn, nullptr);
    ASSERT_NE(statusUnits, nullptr);

    langBtn->click();
    QApplication::processEvents();
    EXPECT_EQ(win.uiLanguage(), UiLanguage::Vietnamese);
    EXPECT_TRUE(statusUnits->text().contains(QString::fromUtf8("Tiếng Việt")));
    EXPECT_EQ(ribbon->findChild<QLabel *>(QStringLiteral("ribbonCaption-View"))->text(),
              QString::fromUtf8("Hiển thị"));
    EXPECT_TRUE(win.windowTitle().contains(QString::fromUtf8("Chưa đặt tên.ltcp")));

    langBtn->click();
    QApplication::processEvents();
    EXPECT_EQ(win.uiLanguage(), UiLanguage::English);
    EXPECT_TRUE(statusUnits->text().contains(QStringLiteral("English")));
    EXPECT_EQ(ribbon->findChild<QLabel *>(QStringLiteral("ribbonCaption-View"))->text(),
              QStringLiteral("View"));

    unitBtn->click();
    QApplication::processEvents();
    EXPECT_TRUE(statusUnits->text().contains(QStringLiteral("inch")));
    unitBtn->click();
    QApplication::processEvents();
    EXPECT_TRUE(statusUnits->text().contains(QStringLiteral("mm")));

    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    const QString ltcpPath = tmpDir.filePath(QStringLiteral("drop-test.ltcp"));
    QString err;
    ASSERT_TRUE(ctrl->createCircle(80.0, 500.0, 3.0, &err)) << err.toStdString();
    io::QtAtomicFileStore store;
    ASSERT_TRUE(ctrl->saveProject(ltcpPath, store, &err)) << err.toStdString();
    EXPECT_EQ(win.windowTitle(), QStringLiteral("Laser Tube CAM — drop-test.ltcp"));

    ASSERT_TRUE(ctrl->newProject(true));
    ASSERT_EQ(ctrl->doc().library.size(), 0u);

    ASSERT_TRUE(win.handleDroppedFilePaths({ltcpPath}, &err)) << err.toStdString();
    EXPECT_EQ(ctrl->doc().library.size(), 1u);
    EXPECT_EQ(win.windowTitle(), QStringLiteral("Laser Tube CAM — drop-test.ltcp"));
}

TEST(IndustrialHmiR66, IceSteelLightDefaultPresetFourPresetsAndSmartWireContrast) {
    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();

    auto *ctrl = win.findChild<DocumentController *>();
    auto *viewer = win.findChild<TubeViewerWidget *>();
    auto *ribbon = win.findChild<RibbonToolbar *>();
    auto *playback = win.findChild<QWidget *>(QStringLiteral("camPlayback"));
    auto *floatingBar = viewer ? viewer->findChild<QFrame *>(QStringLiteral("floatingViewBar")) : nullptr;
    ASSERT_NE(ctrl, nullptr);
    ASSERT_NE(viewer, nullptr);
    ASSERT_NE(ribbon, nullptr);
    ASSERT_NE(playback, nullptr);
    ASSERT_NE(floatingBar, nullptr);

    EXPECT_EQ(viewer->viewportBgPreset(), ViewportBgPreset::IceSteelLight);
    EXPECT_TRUE(viewer->isLightViewport());
    EXPECT_TRUE(viewer->isViewportGradientEnabled());
    EXPECT_TRUE(playback->styleSheet().contains(QStringLiteral("#F8FAFC")));
    EXPECT_TRUE(floatingBar->styleSheet().contains(QStringLiteral("#F8FAFC")));

    auto *quickBgBtn = floatingBar->findChild<QToolButton *>(QStringLiteral("quickViewBg"));
    ASSERT_NE(quickBgBtn, nullptr);
    ASSERT_NE(quickBgBtn->menu(), nullptr);
    EXPECT_EQ(quickBgBtn->menu()->actions().size(), 4);

    for (const char *id : {"vp-bg-ice-steel", "vp-bg-horizon", "vp-bg-slate", "viewport-classic-black"}) {
        EXPECT_NE(ribbon->action(QString::fromLatin1(id)), nullptr) << id;
    }
    EXPECT_TRUE(ribbon->action(QStringLiteral("vp-bg-ice-steel"))->isChecked());

    QString err;
    ASSERT_TRUE(ctrl->createCircle(60.0, 320.0, 2.0, &err)) << err.toStdString();
    auto assign = ctrl->beginLayerAssign();
    assign.all = true;
    assign.target = layerId(2); // Neon Yellow #FFFF00 canonical layer
    ctrl->commitAssign(assign);
    auto comp = ctrl->beginCraft(CraftOperation::Compensation);
    comp.request.all = true;
    comp.request.settings = CompensationIntent{0.2, CompensationSide::Outward};
    ctrl->commitCraft(comp);
    ASSERT_TRUE(ctrl->compileCamPaths(ctrl->layerWorkspace().partId, &err)) << err.toStdString();
    QApplication::processEvents();

    const auto projectBefore = ctrl->captureProject().project;
    const QJsonObject diagLight = viewer->camSceneDiagnostics();
    EXPECT_TRUE(diagLight.value(QStringLiteral("viewportLightMode")).toBool());
    const QJsonArray wiresLight = diagLight.value(QStringLiteral("wires")).toArray();
    ASSERT_GT(wiresLight.size(), 0);
    for (const auto &val : wiresLight) {
        const QJsonObject w = val.toObject();
        const QJsonArray logicalCol = w.value(QStringLiteral("color")).toArray();
        const QJsonArray dispCol = w.value(QStringLiteral("displayColor")).toArray();
        ASSERT_EQ(logicalCol.size(), 3);
        ASSERT_EQ(dispCol.size(), 3);
        const double logLum = 0.299 * logicalCol[0].toDouble() + 0.587 * logicalCol[1].toDouble() + 0.114 * logicalCol[2].toDouble();
        const double dispLum = 0.299 * dispCol[0].toDouble() + 0.587 * dispCol[1].toDouble() + 0.114 * dispCol[2].toDouble();
        // Both L2 (#FFFF00) and raw reference (#FFFFFF) have high logical luminance (>0.85),
        // while Ice-Steel Light adapts displayColor to crisp dark shades (<0.55) without mutating logical color!
        EXPECT_GT(logLum, 0.80);
        EXPECT_LT(dispLum, 0.58);
    }

    // Switch through CAD Steel Horizon -> Soft Slate -> Classic Black -> back to Ice-Steel Light
    ribbon->action(QStringLiteral("vp-bg-horizon"))->trigger();
    QApplication::processEvents();
    EXPECT_EQ(viewer->viewportBgPreset(), ViewportBgPreset::SteelHorizon);
    EXPECT_FALSE(viewer->isLightViewport());
    EXPECT_TRUE(playback->styleSheet().contains(QStringLiteral("#0F172A")));

    const QJsonArray wiresDark = viewer->camSceneDiagnostics().value(QStringLiteral("wires")).toArray();
    ASSERT_GT(wiresDark.size(), 0);
    for (const auto &val : wiresDark) {
        const QJsonArray dispCol = val.toObject().value(QStringLiteral("displayColor")).toArray();
        const double dispLum = 0.299 * dispCol[0].toDouble() + 0.587 * dispCol[1].toDouble() + 0.114 * dispCol[2].toDouble();
        EXPECT_GT(dispLum, 0.80);
    }

    ribbon->action(QStringLiteral("vp-bg-slate"))->trigger();
    QApplication::processEvents();
    EXPECT_EQ(viewer->viewportBgPreset(), ViewportBgPreset::SoftSlate);
    EXPECT_FALSE(viewer->isLightViewport());

    ribbon->action(QStringLiteral("viewport-classic-black"))->trigger();
    QApplication::processEvents();
    EXPECT_EQ(viewer->viewportBgPreset(), ViewportBgPreset::ClassicBlack);
    EXPECT_FALSE(viewer->isViewportGradientEnabled());

    ribbon->action(QStringLiteral("vp-bg-ice-steel"))->trigger();
    QApplication::processEvents();
    EXPECT_EQ(viewer->viewportBgPreset(), ViewportBgPreset::IceSteelLight);
    EXPECT_TRUE(viewer->isLightViewport());
    EXPECT_TRUE(viewer->isViewportGradientEnabled());
    EXPECT_EQ(ctrl->captureProject().project, projectBefore);
}

TEST(IndustrialHmiR66, QuickStartsToggleAndFastGpuSimulationParityR68) {
    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();

    auto *ctrl = win.findChild<DocumentController *>();
    auto *viewer = win.findChild<TubeViewerWidget *>();
    auto *ribbon = win.findChild<RibbonToolbar *>();
    ASSERT_NE(ctrl, nullptr);
    ASSERT_NE(viewer, nullptr);
    ASSERT_NE(ribbon, nullptr);

    auto *floatingBar = viewer->findChild<QFrame *>(QStringLiteral("floatingViewBar"));
    ASSERT_NE(floatingBar, nullptr);
    auto *quickStartsBtn = floatingBar->findChild<QToolButton *>(QStringLiteral("quickViewStarts"));
    auto *startsAct = ribbon->action(QStringLiteral("display-starts"));
    ASSERT_NE(quickStartsBtn, nullptr);
    ASSERT_NE(startsAct, nullptr);
    EXPECT_TRUE(quickStartsBtn->isCheckable());
    EXPECT_TRUE(quickStartsBtn->isChecked());
    EXPECT_TRUE(startsAct->isChecked());
    EXPECT_TRUE(viewer->showPathStarts());

    // Build H-beam 120x120 part with flange/web holes and nest 9 placements on a 6000 mm bar
    PartDrawSpec hSpec;
    hSpec.authoredInSmartDraw = true;
    hSpec.profile.type = ProfileType::HBeam;
    hSpec.profile.height = 120.0;
    hSpec.profile.width = 120.0;
    hSpec.profile.wallThickness = 8.0;
    hSpec.profile.webThickness = 6.0;
    hSpec.profile.length = 580.0;
    // 2 end cutoffs + 3 flange through-holes (top & bottom = 6) + 2 web holes = 10 contours/part -> 90 contours across 9 placements!
    for (int i = 0; i < 3; ++i) {
        SmartDrawFeature hole;
        hole.id = "r68-flange-" + std::to_string(i);
        hole.name = "FlangeHole " + std::to_string(i + 1);
        SmartBranchHole bh;
        bh.shape = BranchShapeKind::Circle;
        bh.diameterMm = 14.0;
        bh.throughAll = true;
        bh.extrudeFromCenter = true;
        bh.extrusionLengthMm = 140.0;
        bh.xMm = 100.0 + i * 180.0;
        bh.yMm = 0.0;
        bh.zMm = (i % 2 == 0) ? 32.0 : -32.0;
        bh.rxDeg = 0.0;
        hole.data = bh;
        hSpec.smartFeatures.push_back(hole);
    }
    for (int i = 0; i < 2; ++i) {
        SmartDrawFeature hole;
        hole.id = "r68-web-" + std::to_string(i);
        hole.name = "WebHole " + std::to_string(i + 1);
        SmartBranchHole bh;
        bh.shape = BranchShapeKind::Circle;
        bh.diameterMm = 16.0;
        bh.throughAll = true;
        bh.extrudeFromCenter = true;
        bh.extrusionLengthMm = 40.0;
        bh.xMm = 190.0 + i * 180.0;
        bh.yMm = 0.0;
        bh.zMm = 0.0;
        bh.rxDeg = 90.0;
        hole.data = bh;
        hSpec.smartFeatures.push_back(hole);
    }

    QString err;
    ASSERT_TRUE(ctrl->createSmartDrawnPart(hSpec, &err)) << err.toStdString();
    const std::string partId = ctrl->layerWorkspace().partId;
    ASSERT_TRUE(ctrl->setPartDemand(partId, 9));
    ASSERT_TRUE(ctrl->compileCamPaths(partId, &err)) << err.toStdString();

    NestRequest nReq;
    nReq.scope = NestScope::All;
    nReq.stockRows = {{ctrl->layerProject().parts.front().sectionKey, 6000.0, 10}};
    nReq.gapMm = 2.0;
    nReq.reservedTailMm = 120.0;
    ASSERT_TRUE(ctrl->autoNest(nReq, &err)) << err.toStdString();
    ASSERT_FALSE(ctrl->layerProject().results.empty());
    const std::string resId = ctrl->layerProject().results.front().id;
    ctrl->setLayerResultContext(resId);
    QApplication::processEvents();

    const auto startLabels = viewer->findChildren<QLabel *>(
        QRegularExpression(QStringLiteral("(placedPathStart|boundaryPathStart|camPathStart)-.*")));
    ASSERT_GT(startLabels.size(), 10);

    // Clicking quickViewStarts hides all white start dots & syncs Ribbon Display -> Path starting
    quickStartsBtn->click();
    QApplication::processEvents();
    EXPECT_FALSE(quickStartsBtn->isChecked());
    EXPECT_FALSE(startsAct->isChecked());
    EXPECT_FALSE(viewer->showPathStarts());
    for (QLabel *m : startLabels) {
        EXPECT_TRUE(m->isHidden());
    }

    // Toggling Ribbon action back on syncs quickViewStarts & restores visibility
    startsAct->trigger();
    QApplication::processEvents();
    EXPECT_TRUE(quickStartsBtn->isChecked());
    EXPECT_TRUE(startsAct->isChecked());
    EXPECT_TRUE(viewer->showPathStarts());

    // Verify fast O(log N) evaluateSimPose(includeCompletedTrails=false) exact parity against full build
    const auto traj = buildResultSimTrajectory(*ctrl, resId);
    ASSERT_TRUE(traj.valid);
    ASSERT_GT(traj.samples.size(), 100u);
    ASSERT_EQ(traj.samplePrefixSegCount.size(), traj.samples.size());
    ASSERT_EQ(traj.sampleCompletedContourSegCount.size(), traj.samples.size());
    ASSERT_GT(traj.precomputedKerfSegments.size(), 50u);
    // R69: verify 2-VBO completed-contour prefix monotonicity & smooth rotary transition steps
    for (std::size_t i = 0; i < traj.samples.size(); ++i) {
        EXPECT_LE(traj.sampleCompletedContourSegCount[i], traj.samplePrefixSegCount[i]);
        if (i > 0) {
            EXPECT_GE(traj.sampleCompletedContourSegCount[i], traj.sampleCompletedContourSegCount[i - 1]);
            // Rotary chuck transitions must be finely interpolated (never jumping > 25 deg in one sample)
            if (traj.samples[i].role == SimMotionRole::Travel) {
                const double dTheta = std::abs(traj.samples[i].chuckRotationDeg - traj.samples[i - 1].chuckRotationDeg);
                EXPECT_LE(dTheta, 25.0) << "Coarse rotary jump at sample " << i;
            }
        }
    }
    EXPECT_GT(traj.totalWeightedDistMm, 5000.0);

    for (double pct : {0.0, 17.5, 46.3, 78.9, 100.0}) {
        const auto fastPose = evaluateSimPose(traj, pct, false);
        const auto fullPose = evaluateSimPose(traj, pct, true);
        EXPECT_TRUE(fastPose.valid);
        EXPECT_TRUE(fastPose.completedCutTrails.empty());
        EXPECT_NEAR(fastPose.chuckRotationDeg, fullPose.chuckRotationDeg, 1e-9);
        EXPECT_NEAR(fastPose.surfacePos.x, fullPose.surfacePos.x, 1e-9);
        EXPECT_NEAR(fastPose.surfacePos.y, fullPose.surfacePos.y, 1e-9);
        EXPECT_NEAR(fastPose.surfacePos.z, fullPose.surfacePos.z, 1e-9);
        EXPECT_EQ(fastPose.completedTrailCount, static_cast<int>(fullPose.completedCutTrails.size()))
            << "Mismatch at pct=" << pct;
        std::size_t expectedSegs = 0;
        for (const auto &ch : fullPose.completedCutTrails) {
            if (ch.size() >= 2) expectedSegs += ch.size() - 1;
        }
        const std::size_t fastSegs =
            traj.samplePrefixSegCount[fastPose.sampleIndex] + (fastPose.hasPartialTrailSegment ? 1u : 0u);
        EXPECT_EQ(fastSegs, expectedSegs) << "Segment count mismatch at pct=" << pct;
    }

    // Benchmark 100 live GPU simulation ticks across the full 9-placement H-beam trajectory
    viewer->clearDynamicSimulationPose();
    viewer->setSimulationPlaying(true);
    QElapsedTimer bench;
    bench.start();
    for (int i = 0; i <= 100; ++i) {
        const double pct = static_cast<double>(i);
        const auto pose = evaluateSimPose(traj, pct, false);
        viewer->applyDynamicSimulationPose(traj, pose, QString::fromStdString(traj.headModel));
    }
    const qint64 elapsedMs = bench.elapsed();
    std::cout << "[R68 BENCH] 101 H-beam Result sim pose updates ("
              << traj.totalContours << " contours, "
              << traj.precomputedKerfSegments.size() << " kerf segs): "
              << elapsedMs << " ms (" << (elapsedMs / 101.0) << " ms/frame)\n";

    const auto diagEnd = viewer->simulationDiagnostics();
    std::cout << "[R68 PROF] frames=" << diagEnd.value("profFrames").toInt()
              << " chuckChanges=" << diagEnd.value("profChuckChanges").toInt()
              << " headMs=" << diagEnd.value("profHeadMs").toDouble()
              << " chuckMs=" << diagEnd.value("profChuckMs").toDouble()
              << " trailMs=" << diagEnd.value("profTrailMs").toDouble()
              << " travelMs=" << diagEnd.value("profTravelMs").toDouble()
              << " overlaysMs=" << diagEnd.value("profOverlaysMs").toDouble() << "\n";

    // Also measure 30 real end-to-end frames including Qt paintEvent + OpenGL SwapBuffers!
    QElapsedTimer renderBench;
    renderBench.start();
    for (int i = 0; i < 30; ++i) {
        const double pct = (100.0 * static_cast<double>(i)) / 29.0;
        const auto pose = evaluateSimPose(traj, pct, false);
        viewer->applyDynamicSimulationPose(traj, pose, QString::fromStdString(traj.headModel));
        QApplication::processEvents();
    }
    const qint64 renderMs = renderBench.elapsed();
    const auto diagAfterRender = viewer->simulationDiagnostics();
    std::cout << "[R68 RENDER BENCH] 30 end-to-end frames: "
              << renderMs << " ms (" << (renderMs / 30.0) << " ms/frame, ~"
              << (renderMs > 0 ? (30000.0 / renderMs) : 999.0) << " FPS) | "
              << "redrawCalls=" << diagAfterRender.value("profRedrawCalls").toInt()
              << " redrawMs=" << diagAfterRender.value("profRedrawMs").toDouble()
              << " bodiesMs=" << diagAfterRender.value("profChuckBodiesMs").toDouble()
              << " wiresMs=" << diagAfterRender.value("profChuckWiresMs").toDouble()
              << " bodies=" << diagAfterRender.value("resultBodyCount").toInt()
              << " wires=" << diagAfterRender.value("toolpathShapeCount").toInt() << "\n";

    // Expect dramatic speedup: 101 pose updates must finish in well under 3 seconds even in Debug!
    EXPECT_LT(elapsedMs, 3000);
    EXPECT_TRUE(diagEnd.value(QStringLiteral("active")).toBool());
    EXPECT_TRUE(diagEnd.value(QStringLiteral("hasHeadShape")).toBool());
    EXPECT_TRUE(diagEnd.value(QStringLiteral("hasWhiteTrailShape")).toBool());
    EXPECT_GE(diagEnd.value(QStringLiteral("whiteTrailCount")).toInt(), 1);
    const int allocs = diagEnd.value(QStringLiteral("simDynamicShapeAllocCount")).toInt(-1);
    EXPECT_GE(allocs, 1);
    EXPECT_LE(allocs, 4);

    // Mid-simulation toggle of quickViewStarts must still work cleanly
    quickStartsBtn->click();
    QApplication::processEvents();
    EXPECT_FALSE(viewer->showPathStarts());

    viewer->setSimulationPlaying(false);
    viewer->clearDynamicSimulationPose();
    EXPECT_FALSE(viewer->simulationDiagnostics().value(QStringLiteral("active")).toBool());
}

TEST(IndustrialHmiR66, SlowMotionSpeedAndViewportFullscreenR70) {
    MainWindow win;
    win.resize(1280, 720);
    win.show();
    QApplication::processEvents();

    auto *ctrl = win.findChild<DocumentController *>();
    auto *viewer = win.findChild<TubeViewerWidget *>();
    auto *speed = win.findChild<QComboBox *>(QStringLiteral("reviewSpeed"));
    auto *playBtn = win.findChild<QPushButton *>(QStringLiteral("reviewPlay"));
    auto *stopBtn = win.findChild<QPushButton *>(QStringLiteral("reviewStop"));
    auto *earlierBtn = win.findChild<QPushButton *>(QStringLiteral("reviewMoveEarlier"));
    auto *laterBtn = win.findChild<QPushButton *>(QStringLiteral("reviewMoveLater"));
    auto *progress = win.findChild<QSlider *>(QStringLiteral("reviewProgress"));
    auto *fullBtn = viewer ? viewer->findChild<QToolButton *>(QStringLiteral("quickViewFullscreen")) : nullptr;
    auto *titleBar = win.findChild<QWidget *>(QStringLiteral("camTitleBar"));
    auto *ribbon = win.findChild<RibbonToolbar *>();
    auto *library = win.findChild<QWidget *>(QStringLiteral("camLibrary"));
    auto *layers = win.findChild<LayerPanelWidget *>();
    auto *bottomPanes = win.findChild<QWidget *>(QStringLiteral("camBottomPanes"));
    auto *statusBar = win.findChild<QWidget *>(QStringLiteral("camStatus"));
    auto *playbackBar = win.findChild<QWidget *>(QStringLiteral("camPlayback"));
    auto *placementStrip = win.findChild<PlacementStripWidget *>();
    auto *floatingBar = viewer ? viewer->findChild<QFrame *>(QStringLiteral("floatingViewBar")) : nullptr;
    auto *f11Shortcut = win.findChild<QShortcut *>(QStringLiteral("viewportFullscreenShortcutF11"));

    ASSERT_NE(ctrl, nullptr);
    ASSERT_NE(viewer, nullptr);
    ASSERT_NE(speed, nullptr);
    ASSERT_NE(playBtn, nullptr);
    ASSERT_NE(stopBtn, nullptr);
    ASSERT_NE(earlierBtn, nullptr);
    ASSERT_NE(laterBtn, nullptr);
    ASSERT_NE(progress, nullptr);
    ASSERT_NE(fullBtn, nullptr);
    ASSERT_NE(titleBar, nullptr);
    ASSERT_NE(ribbon, nullptr);
    ASSERT_NE(library, nullptr);
    ASSERT_NE(layers, nullptr);
    ASSERT_NE(bottomPanes, nullptr);
    ASSERT_NE(statusBar, nullptr);
    ASSERT_NE(playbackBar, nullptr);
    ASSERT_NE(placementStrip, nullptr);
    ASSERT_NE(floatingBar, nullptr);
    ASSERT_NE(f11Shortcut, nullptr);

    // 1. Verify slow-motion presets: 0.1x, 0.25x, 0.5x, 1x (default), 2x, 4x
    ASSERT_EQ(speed->count(), 6);
    const std::array<double, 6> expectedMults{0.1, 0.25, 0.5, 1.0, 2.0, 4.0};
    for (int i = 0; i < 6; ++i) {
        EXPECT_DOUBLE_EQ(speed->itemData(i).toDouble(), expectedMults[i]) << "index=" << i;
    }
    EXPECT_EQ(speed->currentIndex(), 3);
    EXPECT_DOUBLE_EQ(speed->currentData().toDouble(), 1.0);
    EXPECT_FALSE(win.isViewportFullscreen());
    EXPECT_FALSE(viewer->isViewportFullscreen());
    EXPECT_FALSE(fullBtn->isChecked());

    // Build a simple Result so simulation + placement strip are both active
    QString err;
    ASSERT_TRUE(ctrl->createCircle(80.0, 200.0, 2.0, &err)) << err.toStdString();
    ASSERT_TRUE(ctrl->autoNest(NestScope::All, {}, 6000.0, 2.0, 0.0, &err)) << err.toStdString();
    ASSERT_FALSE(ctrl->layerProject().results.empty());
    ctrl->setLayerResultContext(ctrl->layerProject().results.front().id);
    QApplication::processEvents();
    const auto beforeProject = ctrl->layerProject();

    const int normalViewerW = viewer->width();
    const int normalViewerH = viewer->height();

    // 2. Start simulation, step speed down below 1x via < button (1x -> 0.5x -> 0.25x), verify slow progression
    playBtn->click();
    QApplication::processEvents();
    ASSERT_TRUE(ctrl->layerWorkspace().busy);
    earlierBtn->click();
    EXPECT_DOUBLE_EQ(speed->currentData().toDouble(), 0.5);
    earlierBtn->click();
    EXPECT_DOUBLE_EQ(speed->currentData().toDouble(), 0.25);

    // Let 0.25x slow-motion run for ~450 ms: on 8s base duration, 0.25x advances ~1.4% (must be >0% and <10%)
    QEventLoop slowLoop;
    QTimer::singleShot(450, &slowLoop, &QEventLoop::quit);
    slowLoop.exec();
    const int slowPct = progress->value();
    EXPECT_GE(slowPct, 1);
    EXPECT_LT(slowPct, 10);
    EXPECT_TRUE(ctrl->layerWorkspace().busy);

    // 3. Toggle Fullscreen Viewport MID-SIMULATION via floatingViewBar button
    fullBtn->click();
    QApplication::processEvents();
    EXPECT_TRUE(win.isViewportFullscreen());
    EXPECT_TRUE(viewer->isViewportFullscreen());
    EXPECT_TRUE(fullBtn->isChecked());
    EXPECT_TRUE(fullBtn->text().contains(QStringLiteral("Exit Full")));
    // Surrounding chrome hidden, while 3D viewport + floatingViewBar + placementStrip + playback remain visible!
    EXPECT_TRUE(titleBar->isHidden());
    EXPECT_TRUE(ribbon->isHidden());
    EXPECT_TRUE(library->isHidden());
    EXPECT_TRUE(layers->isHidden());
    EXPECT_TRUE(bottomPanes->isHidden());
    EXPECT_TRUE(statusBar->isHidden());
    EXPECT_TRUE(viewer->isVisible());
    EXPECT_TRUE(floatingBar->isVisible());
    EXPECT_TRUE(playbackBar->isVisible());
    EXPECT_TRUE(placementStrip->isVisible());
    EXPECT_GT(viewer->width(), normalViewerW);
    EXPECT_GT(viewer->height(), normalViewerH);
    // Simulation must keep running seamlessly without mutating the project
    EXPECT_TRUE(ctrl->layerWorkspace().busy);
    EXPECT_EQ(ctrl->layerProject(), beforeProject);

    // 4. Exit fullscreen via button click -> restores chrome cleanly while simulation still runs
    fullBtn->click();
    QApplication::processEvents();
    EXPECT_FALSE(win.isViewportFullscreen());
    EXPECT_FALSE(viewer->isViewportFullscreen());
    EXPECT_FALSE(fullBtn->isChecked());
    EXPECT_TRUE(fullBtn->text().contains(QStringLiteral("Full")));
    EXPECT_FALSE(titleBar->isHidden());
    EXPECT_FALSE(ribbon->isHidden());
    EXPECT_FALSE(library->isHidden());
    EXPECT_FALSE(layers->isHidden());
    EXPECT_FALSE(bottomPanes->isHidden());
    EXPECT_FALSE(statusBar->isHidden());

    // 5. Verify F11 / setViewportFullscreen toggle & clean simulation stop
    win.setViewportFullscreen(true);
    QApplication::processEvents();
    EXPECT_TRUE(win.isViewportFullscreen());
    win.setViewportFullscreen(false);
    QApplication::processEvents();
    EXPECT_FALSE(win.isViewportFullscreen());

    stopBtn->click();
    QApplication::processEvents();
    EXPECT_FALSE(ctrl->layerWorkspace().busy);
    EXPECT_EQ(ctrl->layerProject(), beforeProject);
}

} // namespace
} // namespace ltc
