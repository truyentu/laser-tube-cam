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
#include <QFrame>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QToolButton>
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

} // namespace
} // namespace ltc
