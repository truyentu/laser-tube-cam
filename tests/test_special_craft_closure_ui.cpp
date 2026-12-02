#include <ui/MainWindow.h>
#include <ui/DocumentController.h>
#include <ui/RibbonToolbar.h>
#include <ui/PartsListWidget.h>
#include <ui/TubeViewerWidget.h>
#include <ui/dialogs/BasicCraftDialogs.h>
#include <ui/dialogs/GraphicProcessDialogs.h>
#include <io/QtAtomicFileStore.h>
#include <io/ProjectFile.h>
#include <io/JobFile.h>
#include <core/cam_job_consumer.h>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QToolButton>
#include <gtest/gtest.h>
#include <cmath>

using namespace ltc;

namespace {
void verifyDialogNoClipOrOutOfBounds(QDialog &dlg) {
    dlg.show();
    QApplication::processEvents();
    const QRect bounds = dlg.rect();
    for (auto *lbl : dlg.findChildren<QLabel *>()) {
        if (!lbl->isVisible() || lbl->text().isEmpty()) continue;
        const QPoint tl = lbl->mapTo(&dlg, QPoint(0, 0));
        const QRect r(tl, lbl->size());
        EXPECT_TRUE(bounds.adjusted(-2, -2, 2, 2).contains(r))
            << dlg.objectName().toStdString() << " label out of bounds: " << lbl->text().toStdString();
        if (!lbl->wordWrap()) {
            const int textW = lbl->fontMetrics().horizontalAdvance(lbl->text());
            EXPECT_LE(textW, lbl->width() + 6)
                << dlg.objectName().toStdString() << " clipped label: " << lbl->text().toStdString();
        }
    }
    for (auto *btn : dlg.findChildren<QAbstractButton *>()) {
        if (!btn->isVisible()) continue;
        const QPoint tl = btn->mapTo(&dlg, QPoint(0, 0));
        const QRect r(tl, btn->size());
        EXPECT_TRUE(bounds.adjusted(-2, -2, 2, 2).contains(r))
            << dlg.objectName().toStdString() << " button out of bounds: " << btn->text().toStdString();
    }
}

std::vector<ContourRef> partContourRefsByKind(const DocumentController &c, ContourKind kind) {
    std::vector<ContourRef> out;
    const auto w = c.layerWorkspace();
    const auto part = std::find_if(c.layerProject().parts.begin(), c.layerProject().parts.end(),
                                   [&](const auto &p) { return p.id == w.partId; });
    if (part == c.layerProject().parts.end()) return out;
    for (const auto &b : part->contours) {
        if (b.kind == kind) out.push_back({part->id, part->epoch, b.localId});
    }
    return out;
}

CamTwoDContour makeRect2D(double x0, double s0, double x1, double s1) {
    CamTwoDContour ed;
    ed.layerId = layerId(1);
    ed.isMark = false;
    ed.closed = true;
    ed.primitives.push_back(CamTwoDPrimitive{false, {x0, s0}, {x1, s0}, {0.0, 0.0}, 0.0, 0.0});
    ed.primitives.push_back(CamTwoDPrimitive{false, {x1, s0}, {x1, s1}, {0.0, 0.0}, 0.0, 0.0});
    ed.primitives.push_back(CamTwoDPrimitive{false, {x1, s1}, {x0, s1}, {0.0, 0.0}, 0.0, 0.0});
    ed.primitives.push_back(CamTwoDPrimitive{false, {x0, s1}, {x0, s0}, {0.0, 0.0}, 0.0, 0.0});
    return ed;
}

CamTwoDContour makeCircle2D(double cx, double cs, double r) {
    CamTwoDContour ed;
    ed.layerId = layerId(1);
    ed.isMark = false;
    ed.closed = true;
    // Two 180-deg arcs forming an exact closed circle in [0, P] x [0, L]
    ed.primitives.push_back(CamTwoDPrimitive{true, {cx + r, cs}, {cx - r, cs}, {cx, cs}, r, 180.0});
    ed.primitives.push_back(CamTwoDPrimitive{true, {cx - r, cs}, {cx + r, cs}, {cx, cs}, r, 180.0});
    return ed;
}
} // namespace

TEST(SpecialCraftClosureR60, RibbonLayoutMenusAndAllNewDialogsFitAt1366x768AndCancelCleanly) {
    MainWindow window;
    window.resize(1366, 768);
    window.show();
    QApplication::processEvents();

    auto *c = window.findChild<DocumentController *>();
    auto *r = window.findChild<RibbonToolbar *>();
    ASSERT_NE(c, nullptr);
    ASSERT_NE(r, nullptr);

    auto *scroll = r->findChild<QScrollArea *>("camRibbonScroll");
    ASSERT_NE(scroll, nullptr);
    EXPECT_EQ(scroll->horizontalScrollBar()->maximum(), 0)
        << "Ribbon must fit cleanly within 1366px without horizontal scrolling";

    auto *gpGroup = r->findChild<QWidget *>("ribbonGroup-Graphic process");
    ASSERT_NE(gpGroup, nullptr);

    QString err;
    PartDrawSpec spec;
    spec.profile.type = ProfileType::Rectangular;
    spec.profile.width = 80.0;
    spec.profile.height = 80.0;
    spec.profile.cornerRadius = 5.0;
    spec.profile.wallThickness = 2.0;
    spec.profile.length = 200.0;
    spec.beginMiterDeg = 45.0;
    spec.holes = {{HoleSpec::Round, 80.0, 90.0, 16.0, 0.0, 0.0, true},
                  {HoleSpec::Round, 130.0, 90.0, 16.0, 0.0, 0.0, true}};
    ASSERT_TRUE(c->createStandardPart(spec, &err)) << err.toStdString();
    QApplication::processEvents();

    const std::vector<const char *> buttonIds{
        "tool-edit", "tool-clear", "tool-hole", "tool-weldseam",
        "tool-start", "tool-comp", "tool-inner",
        "tool-lead", "tool-outer-inner", "tool-overcut",
        "tool-reverse", "tool-micro", "tool-cutoff",
        "tool-fly", "tool-move", "tool-bridge"};
    std::vector<QRect> buttonRects;
    for (const char *id : buttonIds) {
        auto *act = r->action(id);
        ASSERT_NE(act, nullptr) << id;
        EXPECT_TRUE(act->isEnabled()) << id;
        auto *btn = gpGroup->findChild<QToolButton *>(id);
        ASSERT_NE(btn, nullptr) << id;
        EXPECT_TRUE(btn->isVisible()) << id;
        EXPECT_TRUE(gpGroup->rect().contains(btn->geometry())) << id;
        for (const QRect &prev : buttonRects) {
            EXPECT_FALSE(prev.intersects(btn->geometry())) << "Overlapping Ribbon button: " << id;
        }
        buttonRects.push_back(btn->geometry());
    }

    // Verify EmpowerTubekit 1:1 7-column left-to-right order inside Graphic process
    const std::vector<const char *> colTopIds{
        "tool-edit", "tool-hole", "tool-weldseam", "tool-start", "tool-lead", "tool-reverse", "tool-fly"};
    for (size_t i = 1; i < colTopIds.size(); ++i) {
        auto *prevBtn = gpGroup->findChild<QToolButton *>(colTopIds[i - 1]);
        auto *currBtn = gpGroup->findChild<QToolButton *>(colTopIds[i]);
        ASSERT_NE(prevBtn, nullptr);
        ASSERT_NE(currBtn, nullptr);
        EXPECT_LT(prevBtn->geometry().right(), currBtn->geometry().left())
            << colTopIds[i - 1] << " must precede " << colTopIds[i];
    }

    for (const char *menuActionId : {
             "hole-common", "hole-vertical", "hole-horizontal",
             "weld-compensate-all", "weld-splicing", "weld-avoidance",
             "inner-clear", "inner-clear-all",
             "cutoff-grid", "cutoff-corner", "cutoff-manual",
             "fly-arc", "fly-square",
             "clear-cutoff", "clear-arc-flycut", "clear-square-flycut",
             "clear-bridge", "clear-intersect-hole", "clear-weldseam"}) {
        EXPECT_NE(r->action(menuActionId), nullptr) << menuActionId;
    }
    EXPECT_TRUE(r->action("tool-inner")->property("directProcess").toBool())
        << "SP-02 Inner contour main button must apply directly like TubeKit";
    ASSERT_NE(r->action("tool-inner")->menu(), nullptr);
    EXPECT_EQ(r->action("tool-inner")->menu()->actions().size(), 2)
        << "SP-02 Inner contour dropdown must contain exact 2 items (Clear inner contour, Clear all inner contour)";
    EXPECT_EQ(r->action("inner-set"), nullptr);

    c->selectAllFeatures();
    const auto beforeBytes = io::encodeProject(c->captureProject());
    const auto beforeRev = c->layerProject().contentRevision;

    MaleFemaleSplicingDialog dSplicing(*c, &window);
    WeldseamAvoidanceDialog dWeld(*c, &window);
    GridCutoffDialog dGrid(*c, &window);
    CornerCutoffDialog dCorner(*c, &window);
    ArcFlycutDialog dArc(*c, &window);
    SquareFlycutDialog dSquare(*c, &window);
    BridgeDialog dBridge(*c, &window);

    EXPECT_EQ(dSplicing.windowTitle(), "Weldseam compensation");
    EXPECT_EQ(dGrid.windowTitle(), "Grid");
    EXPECT_EQ(dCorner.windowTitle(), "Conner cutoff");
    EXPECT_EQ(dArc.windowTitle(), "Arc flycut");
    EXPECT_EQ(dSquare.windowTitle(), "Square hole flycut");
    EXPECT_EQ(dBridge.windowTitle(), "Bridge para");

    for (QDialog *dlg : {static_cast<QDialog *>(&dSplicing), static_cast<QDialog *>(&dWeld),
                         static_cast<QDialog *>(&dGrid), static_cast<QDialog *>(&dCorner),
                         static_cast<QDialog *>(&dArc), static_cast<QDialog *>(&dSquare),
                         static_cast<QDialog *>(&dBridge)}) {
        verifyDialogNoClipOrOutOfBounds(*dlg);
        auto *cancel = dlg->findChild<QPushButton *>("processCancel");
        ASSERT_NE(cancel, nullptr) << dlg->objectName().toStdString();
        cancel->click();
        EXPECT_EQ(dlg->result(), QDialog::Rejected);
        EXPECT_EQ(io::encodeProject(c->captureProject()), beforeBytes);
        EXPECT_EQ(c->layerProject().contentRevision, beforeRev);
    }
}

TEST(SpecialCraftClosureR60, SpecialProcessSP01ToSP04GeometryLengthDisplayFailClosedAndUndoRedo) {
    MainWindow window;
    window.resize(1366, 768);
    window.show();
    QApplication::processEvents();

    auto *c = window.findChild<DocumentController *>();
    auto *v = window.findChild<TubeViewerWidget *>();
    auto *lib = window.findChild<PartsListWidget *>("camLibrary");
    ASSERT_NE(c, nullptr);
    ASSERT_NE(v, nullptr);
    ASSERT_NE(lib, nullptr);

    QString err;
    // 1. SP-01 Intersect hole on round tube (top hole + side hole)
    {
        PartDrawSpec roundSpec;
        roundSpec.profile.type = ProfileType::Round;
        roundSpec.profile.outerRadius = 40.0;
        roundSpec.profile.wallThickness = 4.0;
        roundSpec.profile.length = 200.0;
        roundSpec.holes = {
            {HoleSpec::Round, 70.0, 90.0, 20.0, 0.0, 0.0, true},
            {HoleSpec::Round, 140.0, 0.0, 20.0, 0.0, 0.0, true}
        };
        ASSERT_TRUE(c->createStandardPart(roundSpec, &err)) << err.toStdString();
        ASSERT_TRUE(c->compileCamPaths(c->layerWorkspace().partId, &err)) << err.toStdString();
        const auto holes = partContourRefsByKind(*c, ContourKind::Hole);
        ASSERT_GE(holes.size(), 2u);

        // Determine which hole faces predominantly Y vs Z from actual sampled normal!
        const auto initScene = c->camPathPresentation().scene;
        ASSERT_NE(initScene, nullptr);
        int yHoleIdx = -1, zHoleIdx = -1;
        for (int hi = 0; hi < static_cast<int>(holes.size()); ++hi) {
            Vec3 sumN{0.0, 0.0, 0.0};
            for (const auto &seg : initScene->segments) {
                if (seg.contour == holes[hi] && !seg.rawReference) {
                    for (const auto &nd : seg.nodes) sumN = sumN + nd.normal;
                }
            }
            if (std::abs(sumN.y) > std::abs(sumN.z) * 1.5 && yHoleIdx < 0) yHoleIdx = hi;
            if (std::abs(sumN.z) > std::abs(sumN.y) * 1.5 && zHoleIdx < 0) zHoleIdx = hi;
        }
        ASSERT_GE(yHoleIdx, 0);
        ASSERT_GE(zHoleIdx, 0);

        // Y-facing hole accepts Vertical, rejects Horizontal fail-closed
        c->selectFeature(std::stoi(holes[yHoleIdx].localId));
        const auto revBefore = c->layerProject().contentRevision;
        EXPECT_THROW(c->applyIntersectHole(IntersectHoleMode::Horizontal), LayerError);
        EXPECT_EQ(c->layerProject().contentRevision, revBefore);

        EXPECT_EQ(c->applyIntersectHole(IntersectHoleMode::Vertical).changed, 1u);
        const auto pres = c->camPathPresentation();
        ASSERT_TRUE(pres.available());
        bool sawOverride = false;
        for (const auto &seg : pres.scene->segments) {
            for (const auto &n : seg.nodes) EXPECT_LT(std::abs(n.normal.x), 1e-9);
            if (seg.contour == holes[yHoleIdx] && !seg.rawReference && seg.displayNormalOverride) {
                sawOverride = true;
                EXPECT_NEAR(std::abs(seg.displayNormalOverride->y), 1.0, 1e-6);
            }
        }
        EXPECT_TRUE(sawOverride);

        // Z-facing hole accepts Horizontal, rejects Vertical
        c->selectFeature(std::stoi(holes[zHoleIdx].localId));
        EXPECT_THROW(c->applyIntersectHole(IntersectHoleMode::Vertical), LayerError);
        EXPECT_EQ(c->applyIntersectHole(IntersectHoleMode::Horizontal).changed, 1u);

        // Clear intersecting hole + Undo/Redo
        EXPECT_EQ(c->clearCraft(CraftClearKind::IntersectHole).changed, 1u);
        ASSERT_TRUE(c->undo(&err)) << err.toStdString();
        EXPECT_TRUE(c->doc().library.back().craft.contours.at(holes[zHoleIdx].localId).intersectHole.has_value());
        ASSERT_TRUE(c->redo(&err)) << err.toStdString();
        EXPECT_FALSE(c->doc().library.back().craft.contours.contains(holes[zHoleIdx].localId));
    }

    // 2. SP-02 Inner contour + Clear all inner contour (without selection) + SP-03 Weldseam section 200 -> 198 -> 200 + SP-04 Splicing
    {
        PartDrawSpec rectSpec;
        rectSpec.profile.type = ProfileType::Rectangular;
        rectSpec.profile.width = 80.0;
        rectSpec.profile.height = 80.0;
        rectSpec.profile.cornerRadius = 5.0;
        rectSpec.profile.wallThickness = 2.0;
        rectSpec.profile.length = 160.0; // Outer miter envelope [-40, +160] = 200.0 mm!
        rectSpec.beginMiterDeg = 45.0;
        rectSpec.endMiterDeg = 0.0;
        rectSpec.holes = {{HoleSpec::Rect, 110.0, 90.0, 0.0, 24.0, 18.0, true}};
        ASSERT_TRUE(c->createStandardPart(rectSpec, &err)) << err.toStdString();
        ASSERT_TRUE(c->compileCamPaths(c->layerWorkspace().partId, &err)) << err.toStdString();
        QApplication::processEvents();

        const auto holes = partContourRefsByKind(*c, ContourKind::Hole);
        const auto cutoffs = partContourRefsByKind(*c, ContourKind::Cutoff);
        ASSERT_GE(holes.size(), 1u);
        ASSERT_EQ(cutoffs.size(), 2u);

        // SP-02 Inner contour on slanted cutoff + hole
        c->selectFeature(std::stoi(cutoffs[0].localId));
        c->toggleFeature(std::stoi(holes[0].localId));
        EXPECT_EQ(c->applyInnerContour().changed, 2u);
        EXPECT_TRUE(c->camPathPresentation().scene->compensationReferences.contains(cutoffs[0]));

        // Clear all inner contour WITH EMPTY SELECTION (SP-02 step 16)
        c->clearSelection();
        ASSERT_TRUE(c->layerWorkspace().selected.empty());
        EXPECT_EQ(c->clearInnerContour(true).changed, 2u);
        EXPECT_TRUE(c->doc().library.back().craft.contours.empty());
        ASSERT_TRUE(c->undo(&err)) << err.toStdString();
        EXPECT_EQ(c->doc().library.back().craft.contours.size(), 2u);
        ASSERT_TRUE(c->undo(&err)) << err.toStdString();
        EXPECT_TRUE(c->doc().library.back().craft.contours.empty());

        // SP-03 Compensate all section -> Length 200 -> 198 mm in controller, viewport overlay & library!
        c->selectAllFeatures();
        EXPECT_EQ(c->compensateAllSections(false).changed, 1u);
        QApplication::processEvents();
        EXPECT_NEAR(c->effectivePartLengthMm(c->layerWorkspace().partId), 198.0, 0.15);
        auto *infoLbl = v->findChild<QLabel *>("tubeInfoOverlay");
        ASSERT_NE(infoLbl, nullptr);
        EXPECT_TRUE(infoLbl->text().contains("198")) << infoLbl->text().toStdString();

        // Clear weldseam compensation -> restores 200 mm; Undo -> 198 mm; Undo -> 200 mm!
        EXPECT_EQ(c->clearCraft(CraftClearKind::WeldseamCompensation).changed, 1u);
        QApplication::processEvents();
        EXPECT_NEAR(c->effectivePartLengthMm(c->layerWorkspace().partId), 200.0, 1e-3);
        EXPECT_TRUE(infoLbl->text().contains("200")) << infoLbl->text().toStdString();

        ASSERT_TRUE(c->undo(&err)) << err.toStdString();
        QApplication::processEvents();
        EXPECT_NEAR(c->effectivePartLengthMm(c->layerWorkspace().partId), 198.0, 0.15);
        ASSERT_TRUE(c->undo(&err)) << err.toStdString();
        QApplication::processEvents();
        EXPECT_NEAR(c->effectivePartLengthMm(c->layerWorkspace().partId), 200.0, 1e-3);

        // SP-04 Male & female splicing: perpendicular 0° end alone fails closed; angled 45° end succeeds across all 4 kinds!
        c->selectFeature(std::stoi(cutoffs[1].localId));
        EXPECT_THROW(c->applyMaleFemaleSplicing(SplicingKind::Male, 1.0), LayerError);

        c->selectFeature(std::stoi(cutoffs[0].localId));
        for (SplicingKind sk : {SplicingKind::Male, SplicingKind::Female,
                                SplicingKind::HalfWeldHalfMale, SplicingKind::HalfWeldHalfFemale}) {
            EXPECT_EQ(c->applyMaleFemaleSplicing(sk, 1.0).changed, 1u);
            ASSERT_TRUE(c->camPathPresentation().available());
        }
        ASSERT_TRUE(c->undo(&err)) << err.toStdString();
        EXPECT_EQ(c->doc().library.back().craft.contours.at(cutoffs[0].localId).splicing->kind,
                  SplicingKind::HalfWeldHalfMale);
    }

    // 3. QuickCreate Enable weldseam & StairRailing Cutting line / Pipe face auto-craft integration
    {
        QuickCreateTubeSpec qcTube;
        qcTube.isCircle = false;
        qcTube.widthMm = 60.0;
        qcTube.heightMm = 40.0;
        qcTube.cornerRadiusMm = 3.0;
        qcTube.wallThicknessMm = 2.0;
        QuickPartTabSpec qcTab;
        qcTab.totalLengthMm = 300.0;
        syncQuickTabLengthsFromBasic(qcTube, qcTab);
        qcTab.enableWeldseam = true;
        qcTab.weldseamAngleDeg = 0.0;

        CompiledAuthoringPart compiledQc;
        std::string stdErr;
        ASSERT_TRUE(compileQuickCreatePartTab(qcTube, qcTab, &compiledQc, &stdErr)) << stdErr;
        const std::vector<CompiledAuthoringPart> qcParts{compiledQc};
        ASSERT_TRUE(c->createCompiledAuthoringParts(qcParts, false, &err)) << err.toStdString();
        EXPECT_FALSE(c->doc().library.back().craft.contours.empty());

        StairRailingSpec stair;
        stair.cuttingLineProcess = 1; // Weldseam compensation
        stair.pipeFaceProcess = 1;    // Vertical cutting
        std::vector<CompiledAuthoringPart> stairParts;
        ASSERT_TRUE(compileStairAssemblyParts(stair, &stairParts, &stdErr)) << stdErr;
        ASSERT_TRUE(c->createCompiledAuthoringParts(stairParts, false, &err)) << err.toStdString();
        bool anyCraftedInStair = false;
        for (std::size_t i = c->doc().library.size() - stairParts.size(); i < c->doc().library.size(); ++i) {
            if (!c->doc().library[i].craft.contours.empty()) anyCraftedInStair = true;
        }
        EXPECT_TRUE(anyCraftedInStair);
    }
}

TEST(SpecialCraftClosureR60, AdvancedCraftCutoffFlycutBridgeAndTwoPointViewportGestures) {
    MainWindow window;
    window.resize(1366, 768);
    window.show();
    QApplication::processEvents();

    auto *c = window.findChild<DocumentController *>();
    auto *v = window.findChild<TubeViewerWidget *>();
    auto *r = window.findChild<RibbonToolbar *>();
    ASSERT_NE(c, nullptr);
    ASSERT_NE(v, nullptr);
    ASSERT_NE(r, nullptr);

    QString err;
    const std::vector<std::pair<std::string, std::string>> noAssign;

    // 1. GP-08 Arc flycut on 2x4 Ø12 array (exact pitch 40 mm on flat face [0..80])
    {
        PartDrawSpec arcSpec;
        arcSpec.profile.type = ProfileType::Rectangular;
        arcSpec.profile.width = 80.0;
        arcSpec.profile.height = 80.0;
        arcSpec.profile.cornerRadius = 0.0;
        arcSpec.profile.wallThickness = 2.0;
        arcSpec.profile.length = 200.0;
        ASSERT_TRUE(c->createStandardPart(arcSpec, &err)) << err.toStdString();
        const std::string pid = c->layerWorkspace().partId;

        std::vector<CamTwoDContour> circles;
        for (double x : {40.0, 80.0, 120.0, 160.0}) {
            for (double s : {20.0, 60.0}) {
                circles.push_back(makeCircle2D(x, s, 6.0));
            }
        }
        ASSERT_TRUE(c->applyTwoDEdits(pid, circles, noAssign, &err)) << err.toStdString();
        c->selectAllFeatures();

        // Max interval 30 mm < 40 mm pitch -> fail-closed!
        EXPECT_THROW(c->applyArcFlycut(0.001, 30.0, false, false, 200.0, false), LayerError);

        // Max interval 50 mm -> groups all 8 circular holes with 7 cyan link connectors!
        EXPECT_EQ(c->applyArcFlycut(0.001, 50.0, false, false, 200.0, false).changed, 8u);
        const auto presX = c->camPathPresentation();
        ASSERT_TRUE(presX.available());
        int cyanLinks = 0;
        for (const auto &seg : presX.scene->segments) {
            if (seg.cyanLink) ++cyanLinks;
        }
        EXPECT_EQ(cyanLinks, 7);

        // Segment = 100 mm -> splits into 2 groups!
        EXPECT_EQ(c->applyArcFlycut(0.001, 50.0, false, true, 100.0, false).changed, 8u);
        std::set<std::string> groupIds;
        for (const auto &[cid, ci] : c->doc().library.back().craft.contours) {
            if (ci.flycut) groupIds.insert(ci.flycut->groupId);
        }
        EXPECT_EQ(groupIds.size(), 2u);

        // Selecting just ONE hole of a flycut group and running Clear arc flycut ungroups the entire group atomically!
        const auto holes = partContourRefsByKind(*c, ContourKind::Hole);
        c->selectFeature(std::stoi(holes.front().localId));
        EXPECT_GT(c->clearCraft(CraftClearKind::ArcFlycut).changed, 1u);
        ASSERT_TRUE(c->undo(&err)) << err.toStdString();
        EXPECT_EQ(c->doc().library.back().craft.contours.size(), 8u);
    }

    // 2. GP-08 Square hole flycut + GP-06 Grid / Conner / Manual cutoff
    {
        PartDrawSpec sqSpec;
        sqSpec.profile.type = ProfileType::Rectangular;
        sqSpec.profile.width = 80.0;
        sqSpec.profile.height = 80.0;
        sqSpec.profile.cornerRadius = 5.0;
        sqSpec.profile.wallThickness = 2.0;
        sqSpec.profile.length = 240.0;
        ASSERT_TRUE(c->createStandardPart(sqSpec, &err)) << err.toStdString();
        const std::string pid = c->layerWorkspace().partId;

        // holes[0] wraps right across the R5 rounded corner [70, 77.854]; holes[1..6] are 6 sharp flat rectangles!
        std::vector<CamTwoDContour> rects;
        rects.push_back(makeRect2D(190.0, 62.0, 210.0, 86.0));
        for (double x : {40.0, 90.0, 140.0}) {
            rects.push_back(makeRect2D(x - 8.0, 18.0, x + 8.0, 30.0));
            rects.push_back(makeRect2D(x - 8.0, 42.0, x + 8.0, 54.0));
        }
        ASSERT_TRUE(c->applyTwoDEdits(pid, rects, noAssign, &err)) << err.toStdString();

        const auto holes = partContourRefsByKind(*c, ContourKind::Hole);
        ASSERT_EQ(holes.size(), 7u);
        // holes[0] is the parametric R5 corner-spanning hole; holes[1..6] are the 6 sharp 2D rectangles!

        c->clearSelection();
        for (int i = 1; i <= 6; ++i) c->toggleFeature(std::stoi(holes[i].localId));
        EXPECT_EQ(c->applySquareFlycut(1.0, false, false, 200.0, false).changed, 6u);

        // Clear square hole flycut on 1st rect hole -> ungroups all 6!
        c->selectFeature(std::stoi(holes[1].localId));
        EXPECT_EQ(c->clearCraft(CraftClearKind::SquareHoleFlycut).changed, 6u);

        // GP-06 Grid cutoff on hole 1
        c->selectFeature(std::stoi(holes[1].localId));
        EXPECT_EQ(c->applyGridCutoff(true, 2.0, 2, 1).changed, 1u);
        EXPECT_EQ(c->clearCraft(CraftClearKind::Cutoff).changed, 1u);

        // GP-06 Conner cutoff on corner-spanning hole 0 (Single & Double)
        c->selectFeature(std::stoi(holes[0].localId));
        EXPECT_EQ(c->applyCornerCutoff(false, 0.0, false, 0.0).changed, 1u);
        EXPECT_EQ(c->applyCornerCutoff(true, 1.5, true, 1.0).changed, 1u);

        // GP-06 Manual cutoff interactive 2-point pick + Esc 1st-point abort + Right-click Cancel cutoff!
        r->action("cutoff-manual")->trigger();
        EXPECT_EQ(v->craftPickMode(), CraftPickMode::ManualCutoffPick);
        const auto revBeforeAbort = c->layerProject().contentRevision;

        // Sample actual 3D points on opposite edges of holes[1] so chord crosses cleanly!
        Vec3 ptEdgeA{32.0, -40.0, 0.0}, ptEdgeB{48.0, -40.0, 0.0};
        for (const auto &seg : c->camPathPresentation().scene->segments) {
            if (seg.contour == holes[1] && !seg.rawReference && seg.nodes.size() >= 2) {
                ptEdgeA = seg.nodes.front().position;
                ptEdgeB = seg.nodes[seg.nodes.size() / 2].position;
                break;
            }
        }
        // Obtain diametrically opposite points across holes[1]
        Vec3 minPt = ptEdgeA, maxPt = ptEdgeB;
        for (const auto &seg : c->camPathPresentation().scene->segments) {
            if (seg.contour == holes[1] && !seg.rawReference) {
                for (const auto &nd : seg.nodes) {
                    if (nd.position.x < minPt.x) minPt = nd.position;
                    if (nd.position.x > maxPt.x) maxPt = nd.position;
                }
            }
        }

        const bool acceptedAbort = v->acceptCraftPoint(minPt, holes[1]);
        ASSERT_TRUE(acceptedAbort);
        QKeyEvent esc1(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
        QApplication::sendEvent(v, &esc1);
        EXPECT_EQ(v->craftPickMode(), CraftPickMode::ManualCutoffPick);
        EXPECT_EQ(c->layerProject().contentRevision, revBeforeAbort);

        const bool okP1 = v->acceptCraftPoint(minPt, holes[1]);
        const bool okP2 = v->acceptCraftPoint(maxPt, holes[1]);
        ASSERT_TRUE(okP1);
        ASSERT_TRUE(okP2);
        EXPECT_GT(c->layerProject().contentRevision, revBeforeAbort);
        ASSERT_TRUE(c->doc().library.back().craft.contours.at(holes[1].localId).cutoff.has_value());
        EXPECT_EQ(c->doc().library.back().craft.contours.at(holes[1].localId).cutoff->manualLines.size(), 1u);

        QContextMenuEvent ctx(QContextMenuEvent::Mouse, QPoint(50, 50), v->mapToGlobal(QPoint(50, 50)));
        QApplication::sendEvent(v, &ctx);
        auto *cancelAct = window.findChild<QAction *>("cancelCraftPickAction");
        ASSERT_NE(cancelAct, nullptr);
        cancelAct->trigger();
        EXPECT_EQ(v->craftPickMode(), CraftPickMode::None);
    }

    // 3. GP-10 Bridge on concentric outer + inner stencil 'O' loops (1 bridge keyhole + 2nd bridge R113 split!)
    {
        PartDrawSpec baseSpec;
        baseSpec.profile.type = ProfileType::Rectangular;
        baseSpec.profile.width = 80.0;
        baseSpec.profile.height = 80.0;
        baseSpec.profile.cornerRadius = 0.0;
        baseSpec.profile.wallThickness = 2.0;
        baseSpec.profile.length = 200.0;
        ASSERT_TRUE(c->createStandardPart(baseSpec, &err)) << err.toStdString();
        const std::string pid = c->layerWorkspace().partId;

        const std::vector<CamTwoDContour> oEdits{
            makeRect2D(70.0, 20.0, 110.0, 60.0),
            makeRect2D(80.0, 30.0, 100.0, 50.0)};
        ASSERT_TRUE(c->applyTwoDEdits(pid, oEdits, noAssign, &err)) << err.toStdString();

        const Vec2 gLeft0{65.0, 40.0}, gLeft1{85.0, 40.0};
        const Vec2 gRight0{95.0, 40.0}, gRight1{115.0, 40.0};

        // Gap between outer (x=70) and inner (x=80) is 10 mm -> Max=5 mm fails closed!
        EXPECT_THROW(c->applyBridgeGesture(gLeft0, gLeft1, 5.0, 1.5), LayerError);

        // Max=15 mm, Width=1.5 mm -> merges outer & inner!
        EXPECT_EQ(c->applyBridgeGesture(gLeft0, gLeft1, 15.0, 1.5).changed, 2u);
        ASSERT_TRUE(c->camPathPresentation().available());

        // Second bridge on right side -> splits into 2 closed C-loops (R113)!
        EXPECT_EQ(c->applyBridgeGesture(gRight0, gRight1, 15.0, 2.0).changed, 2u);
        ASSERT_TRUE(c->camPathPresentation().available());

        // One Undo removes ONLY the 2nd bridge!
        ASSERT_TRUE(c->undo(&err)) << err.toStdString();
        const auto holes = partContourRefsByKind(*c, ContourKind::Hole);
        ASSERT_EQ(holes.size(), 2u);
        EXPECT_EQ(c->doc().library.back().craft.contours.at(holes[0].localId).bridge->links.size(), 1u);

        // Selecting just ONE partner and running Clear bridge clears BOTH partners cleanly!
        c->selectFeature(std::stoi(holes[0].localId));
        EXPECT_EQ(c->clearCraft(CraftClearKind::Bridge).changed, 2u);
        EXPECT_TRUE(c->doc().library.back().craft.contours.empty());
    }
}

TEST(SpecialCraftClosureR60, ThreeCycleLtcpRoundTripAutoNestSortAndFourAxisG4ExportNormalLaw) {
    DocumentController c;
    QString err;
    const std::vector<std::pair<std::string, std::string>> noAssign;

    // Part 1: Rectangular 80x80 R5 t2 L220, Left 45°, Right 30°, with SP-03 Weldseam, SP-04 Splicing,
    // SP-01 Intersect hole, SP-02 Inner contour, GP-06 Grid & Conner cutoff, GP-11 Kerf + Lead + Microjoint + Overcut
    PartDrawSpec p1;
    p1.profile.type = ProfileType::Rectangular;
    p1.profile.width = 80.0;
    p1.profile.height = 80.0;
    p1.profile.cornerRadius = 5.0;
    p1.profile.wallThickness = 2.0;
    p1.profile.length = 220.0;
    p1.beginMiterDeg = 45.0;
    p1.endMiterDeg = 30.0;
    ASSERT_TRUE(c.createStandardPart(p1, &err)) << err.toStdString();
    const std::string part1Id = c.layerWorkspace().partId;
    c.setPartDemand(part1Id, 2);
    const std::vector<CamTwoDContour> p1Edits{
        makeCircle2D(60.0, 35.0, 8.0),            // SP-01 Intersect hole
        makeRect2D(100.0, 25.0, 120.0, 41.0),     // SP-02 Inner + Kerf + Lead + Overcut + Microjoint
        makeRect2D(144.0, 24.0, 166.0, 42.0),     // GP-06 Grid
        makeRect2D(180.0, 62.0, 200.0, 86.0)      // GP-06 Conner (across R5 corner [70, 77.854])
    };
    ASSERT_TRUE(c.applyTwoDEdits(part1Id, p1Edits, noAssign, &err)) << err.toStdString();
    c.setPartDemand(part1Id, 2);
    ASSERT_TRUE(c.compileCamPaths(part1Id, &err)) << err.toStdString();

    const auto p1Cutoffs = partContourRefsByKind(c, ContourKind::Cutoff);
    const auto p1Holes = partContourRefsByKind(c, ContourKind::Hole);
    ASSERT_EQ(p1Cutoffs.size(), 2u);
    ASSERT_EQ(p1Holes.size(), 4u);

    c.selectFeature(std::stoi(p1Cutoffs[0].localId));
    EXPECT_EQ(c.compensateAllSections(false).changed, 1u);

    c.selectFeature(std::stoi(p1Cutoffs[1].localId));
    EXPECT_EQ(c.applyMaleFemaleSplicing(SplicingKind::Male, 1.0).changed, 1u);

    c.selectFeature(std::stoi(p1Holes[0].localId));
    EXPECT_EQ(c.applyIntersectHole(IntersectHoleMode::Common).changed, 1u);

    c.selectFeature(std::stoi(p1Holes[1].localId));
    EXPECT_EQ(c.applyInnerContour().changed, 1u);
    {
        auto comp = c.beginCraft(CraftOperation::Compensation);
        comp.request.all = false;
        comp.request.cutoff = false;
        CompensationIntent ci;
        ci.distance = 0.5;
        ci.corner = CompensationCorner::Round;
        comp.request.settings = ci;
        c.commitCraft(comp);

        c.placeContourStart(p1Holes[1], 0.125);

        auto lead = c.beginCraft(CraftOperation::Lead);
        lead.request.all = false;
        lead.request.cutoff = false;
        auto &li = std::get<LeadIntent>(lead.request.settings);
        li.in.length = 2.0;
        li.out.length = 2.0;
        c.commitCraft(lead);

        c.setCraftClosure(ClosureMode::Overcut, 2.0);
        c.placeContourMicrojoint(p1Holes[1], {0.5, 1.5, false});
    }

    c.selectFeature(std::stoi(p1Holes[2].localId));
    EXPECT_EQ(c.applyGridCutoff(false, 0.0, 1, 1).changed, 1u);

    c.selectFeature(std::stoi(p1Holes[3].localId));
    EXPECT_EQ(c.applyCornerCutoff(false, 0.0, true, 0.5).changed, 1u);

    // Part 2: Same section (80x80 R5 t2) with Arc flycut + Square hole flycut + Bridge!
    PartDrawSpec p2;
    p2.profile = p1.profile;
    p2.profile.length = 260.0;
    ASSERT_TRUE(c.createStandardPart(p2, &err)) << err.toStdString();
    const std::string part2Id = c.layerWorkspace().partId;
    c.setPartDemand(part2Id, 2);

    std::vector<CamTwoDContour> p2Edits{
        makeCircle2D(40.0, 22.0, 6.0),
        makeCircle2D(80.0, 22.0, 6.0),
        makeCircle2D(40.0, 52.0, 6.0),
        makeCircle2D(80.0, 52.0, 6.0),
        makeRect2D(122.0, 22.0, 138.0, 34.0),
        makeRect2D(158.0, 22.0, 174.0, 34.0),
        makeRect2D(200.0, 20.0, 236.0, 56.0),
        makeRect2D(208.0, 28.0, 228.0, 48.0)};
    ASSERT_TRUE(c.applyTwoDEdits(part2Id, p2Edits, noAssign, &err)) << err.toStdString();

    const auto p2Holes = partContourRefsByKind(c, ContourKind::Hole);
    ASSERT_EQ(p2Holes.size(), 8u);

    c.clearSelection();
    for (int i = 0; i < 4; ++i) c.toggleFeature(std::stoi(p2Holes[i].localId));
    EXPECT_EQ(c.applyArcFlycut(0.001, 50.0, false, false, 200.0, false).changed, 4u);

    c.clearSelection();
    c.toggleFeature(std::stoi(p2Holes[4].localId));
    c.toggleFeature(std::stoi(p2Holes[5].localId));
    EXPECT_EQ(c.applySquareFlycut(1.0, false, false, 200.0, false).changed, 2u);

    const Vec2 bStart{196.0, 38.0}, bEnd{212.0, 38.0};
    EXPECT_EQ(c.applyContourBridge(p2Holes[6], p2Holes[7], bStart, bEnd, 15.0, 1.2).changed, 2u);

    // Auto-Nest both parts onto 6000 mm stock + Sort along Y + Sort by face!
    const std::vector<std::string> nestIds{part1Id, part2Id};
    ASSERT_TRUE(c.autoNest(NestScope::All, nestIds, 6000.0, 5.0, 20.0, &err)) << err.toStdString();
    ASSERT_EQ(c.layerProject().results.size(), 1u);
    const std::string resId = c.layerProject().results.front().id;
    ASSERT_TRUE(c.sortResultAlongY(resId, &err)) << err.toStdString();
    ASSERT_TRUE(c.sortResultByFace(resId, 150.0, &err)) << err.toStdString();

    // Verify Flycut group members stayed adjacent in sequenceIndex order after Sort!
    {
        const auto &order = c.layerProject().results.front().order;
        const auto &p2Craft = c.doc().library[1].craft;
        std::map<std::string, std::vector<int>> seenSeqByPlacementGroup;
        for (std::size_t idx = 0; idx < order.size(); ++idx) {
            const auto slash = order[idx].find('/');
            if (slash == std::string::npos) continue;
            const std::string plId = order[idx].substr(0, slash);
            const std::string cid = order[idx].substr(slash + 1);
            const auto it = p2Craft.contours.find(cid);
            if (it != p2Craft.contours.end() && it->second.flycut) {
                seenSeqByPlacementGroup[plId + ":" + it->second.flycut->groupId].push_back(static_cast<int>(idx));
            }
        }
        EXPECT_FALSE(seenSeqByPlacementGroup.empty());
        for (const auto &[k, indices] : seenSeqByPlacementGroup) {
            for (std::size_t j = 1; j < indices.size(); ++j) {
                EXPECT_EQ(indices[j], indices[j - 1] + 1)
                    << "Flycut group split by Sort: " << k;
            }
        }
    }

    // 3-Cycle G3 .ltcp Save/Open lossless round-trip!
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    io::QtAtomicFileStore store;
    const auto baselineProject = c.captureProject().project;
    const auto baselinePart1Craft = c.doc().library[0].craft;
    const auto baselinePart2Craft = c.doc().library[1].craft;

    DocumentController currentCtrl;
    {
        const QString p0 = tmpDir.filePath("cycle-0.ltcp");
        ASSERT_TRUE(c.saveProject(p0, store, &err)) << err.toStdString();
        ASSERT_TRUE(currentCtrl.openProject(p0, store, &err)) << err.toStdString();
    }
    for (int cycle = 1; cycle <= 3; ++cycle) {
        const QString path = tmpDir.filePath(QString("cycle-%1.ltcp").arg(cycle));
        ASSERT_TRUE(currentCtrl.saveProject(path, store, &err)) << err.toStdString();

        DocumentController reopened;
        ASSERT_TRUE(reopened.openProject(path, store, &err)) << err.toStdString();
        ASSERT_EQ(reopened.doc().library.size(), 2u);
        EXPECT_EQ(reopened.doc().library[0].craft, baselinePart1Craft) << "Cycle " << cycle;
        EXPECT_EQ(reopened.doc().library[1].craft, baselinePart2Craft) << "Cycle " << cycle;
        EXPECT_EQ(reopened.captureProject().project, baselineProject) << "Cycle " << cycle;

        const QString pNext = tmpDir.filePath(QString("cycle-%1-copy.ltcp").arg(cycle));
        ASSERT_TRUE(reopened.saveProject(pNext, store, &err)) << err.toStdString();
        ASSERT_TRUE(currentCtrl.openProject(pNext, store, &err)) << err.toStdString();
    }

    // Export G4 .ltcp processing package and verify |pt.normal.x| < 1e-9 on EVERY exported node!
    const QString resultIdQ = QString::fromStdString(currentCtrl.layerProject().results.front().id);
    const QStringList selRes{resultIdQ};
    const auto preparedJob = currentCtrl.prepareJobExport(ResultScope::All, resultIdQ, selRes, &err);
    ASSERT_NE(preparedJob, nullptr) << err.toStdString();
    const QString g4Path = tmpDir.filePath("special-craft-g4.ltcp");
    const auto receipt = currentCtrl.writeJobExport(preparedJob, g4Path, store, &err);
    ASSERT_TRUE(receipt.has_value()) << err.toStdString();

    const auto decodedG4 = io::readCamJobFile(store, g4Path.toStdWString());
    const auto &job = decodedG4.job;
    EXPECT_EQ(job.sources.size(), 2u);
    EXPECT_EQ(job.paths.size(), 2u);
    EXPECT_EQ(job.results.size(), 1u);

    std::size_t totalCheckedNodes = 0;
    auto checkSurfaceNode4Axis = [&](const SurfaceNode &node) {
        ASSERT_TRUE(std::isfinite(node.chart.xMm) && std::isfinite(node.chart.sMm));
        ASSERT_TRUE(std::isfinite(node.normalLocal.x) && std::isfinite(node.normalLocal.y) && std::isfinite(node.normalLocal.z));
        EXPECT_NEAR(node.normalLocal.length(), 1.0, 1e-6);
        EXPECT_LT(std::abs(node.normalLocal.x), 1e-9)
            << "ADR-001 4-axis law violated on SurfaceNode: normalLocal.x = " << node.normalLocal.x;
        ++totalCheckedNodes;
    };

    for (const auto &partPaths : job.paths) {
        for (const auto &cp : partPaths.paths) {
            for (const auto &seg : cp.segments) {
                if (const auto *ln = std::get_if<ChartLine>(&seg.curve)) {
                    checkSurfaceNode4Axis(ln->start);
                    checkSurfaceNode4Axis(ln->end);
                } else if (const auto *ar = std::get_if<ChartArc>(&seg.curve)) {
                    checkSurfaceNode4Axis(ar->start);
                    checkSurfaceNode4Axis(ar->end);
                }
            }
        }
    }
    EXPECT_GT(totalCheckedNodes, 80u);

    const auto evalRes = evaluateCamJob(job, 500000);
    ASSERT_TRUE(evalRes.isOk()) << evalRes.error().message;
    ASSERT_GT(evalRes.value().size(), 150u);
    for (const auto &pt : evalRes.value()) {
        ASSERT_TRUE(std::isfinite(pt.position.x) && std::isfinite(pt.position.y) && std::isfinite(pt.position.z));
        ASSERT_TRUE(std::isfinite(pt.normal.x) && std::isfinite(pt.normal.y) && std::isfinite(pt.normal.z));
        ASSERT_TRUE(std::isfinite(pt.aDeg));
        EXPECT_NEAR(pt.normal.length(), 1.0, 1e-6);
        EXPECT_LT(std::abs(pt.normal.x), 1e-9)
            << "ADR-001 4-axis law violated on evaluated G4 point: pt.normal.x = " << pt.normal.x;
    }
}

TEST(SpecialCraftClosureR60, ReviewAdversarialEdgeCasesSeamBridgeFlycutRoundedComboAndManualClip) {
    MainWindow window;
    window.resize(1366, 768);
    window.show();
    QApplication::processEvents();

    auto *c = window.findChild<DocumentController *>();
    auto *r = window.findChild<RibbonToolbar *>();
    ASSERT_NE(c, nullptr);
    ASSERT_NE(r, nullptr);

    QString err;
    const std::vector<std::pair<std::string, std::string>> noAssign;

    // 1. Seam-crossing (s = 0 / s = P) Square hole flycut + Seam-crossing Bridge + 180-deg flipZ + Sort by face + G4
    {
        PartDrawSpec seamSpec;
        seamSpec.profile.type = ProfileType::Rectangular;
        seamSpec.profile.width = 80.0;
        seamSpec.profile.height = 80.0;
        seamSpec.profile.cornerRadius = 0.0;
        seamSpec.profile.wallThickness = 2.0;
        seamSpec.profile.length = 280.0;
        ASSERT_TRUE(c->createStandardPart(seamSpec, &err)) << err.toStdString();
        const std::string pid = c->layerWorkspace().partId;
        c->setPartDemand(pid, 2);

        // Perimeter P = 320 mm:
        // - Holes 0 & 1 straddle s = 0 / s = 320 using opposite periodic branches [-6..+6] vs [314..326]
        // - Holes 2 & 4 sit across the seam s = 310..318 and s = 2..10 (gap = 4 mm across seam!), with
        //   unrelated Hole 3 at intermediate x = 185 to test that Sort keeps the 1-bridge keyhole contiguous!
        // - Holes 5 & 6 at identical axial x = 235 (coincident x tie-breaker stress test for strict weak ordering)
        const std::vector<CamTwoDContour> edits{
            makeRect2D(40.0, -6.0, 56.0, 12.0),     // Hole 0: straddles s=0
            makeRect2D(90.0, 314.0, 106.0, 332.0),  // Hole 1: straddles s=P (collinear with Hole 0 mod P!)
            makeRect2D(150.0, 306.0, 170.0, 318.0), // Hole 2: just below s=P
            makeRect2D(185.0, 30.0, 198.0, 46.0),   // Hole 3: intermediate axial x (must NOT split Bridge!)
            makeRect2D(205.0, 2.0, 225.0, 14.0),    // Hole 4: just above s=0 (across seam & x from Hole 2)
            makeCircle2D(245.0, 25.0, 6.0),         // Hole 5
            makeCircle2D(245.0, 55.0, 6.0)          // Hole 6
        };
        ASSERT_TRUE(c->applyTwoDEdits(pid, edits, noAssign, &err)) << err.toStdString();
        const auto holes = partContourRefsByKind(*c, ContourKind::Hole);
        ASSERT_EQ(holes.size(), 7u);

        // Square hole flycut across opposite periodic seam branches with bySurface = true!
        c->clearSelection();
        c->toggleFeature(std::stoi(holes[0].localId));
        c->toggleFeature(std::stoi(holes[1].localId));
        EXPECT_EQ(c->applySquareFlycut(1.0, false, false, 200.0, true).changed, 2u);

        // Arc flycut with Y-direction reversed localId vs sequenceIndex at identical axial x = 245
        c->clearSelection();
        c->toggleFeature(std::stoi(holes[5].localId));
        c->toggleFeature(std::stoi(holes[6].localId));
        EXPECT_EQ(c->applyArcFlycut(0.001, 60.0, true, false, 200.0, true).changed, 2u);

        // 2-point Bridge gesture crossing the periodic seam (s = 317 -> s = 3, 4 mm apart in 3D, 40 mm in X)
        EXPECT_EQ(c->applyBridgeGesture({168.0, 317.0}, {207.0, 3.0}, 50.0, 1.2).changed, 2u);
        ASSERT_TRUE(c->camPathPresentation().available());

        // Auto-Nest + 180-deg flipZ on 2nd placement + Sort by face + Sort along Y!
        ASSERT_TRUE(c->autoNest(NestScope::All, {pid}, 6000.0, 5.0, 20.0, &err)) << err.toStdString();
        ASSERT_EQ(c->layerProject().results.size(), 1u);
        const std::string resId = c->layerProject().results.front().id;
        ASSERT_GE(c->layerProject().results.front().placementItems.size(), 2u);
        const std::string pl2Id = c->layerProject().results.front().placementItems[1].id;
        ASSERT_TRUE(c->flipManualPlacement(resId, pl2Id, &err)) << err.toStdString();
        ASSERT_TRUE(c->sortResultByFace(resId, 120.0, &err)) << err.toStdString();
        ASSERT_TRUE(c->sortResultAlongY(resId, &err)) << err.toStdString();

        // Verify BOTH the seam-bridged keyhole pair AND Flycut groups stay strictly contiguous on BOTH placements!
        const auto &order = c->layerProject().results.front().order;
        for (const auto &pl : c->layerProject().results.front().placementItems) {
            const std::string keyA = pl.id + "/" + holes[2].localId;
            const std::string keyB = pl.id + "/" + holes[4].localId;
            const auto itA = std::find(order.begin(), order.end(), keyA);
            const auto itB = std::find(order.begin(), order.end(), keyB);
            ASSERT_NE(itA, order.end());
            ASSERT_NE(itB, order.end());
            EXPECT_EQ(std::distance(itA, itB), 1)
                << "1-bridge keyhole pair split or inverted by Sort on placement " << pl.id;
        }

        // Export G4 .ltcp and verify ADR-001 |pt.normal.x| < 1e-9 across all evaluated points!
        QTemporaryDir tmpDir;
        ASSERT_TRUE(tmpDir.isValid());
        io::QtAtomicFileStore store;
        const QString resQ = QString::fromStdString(resId);
        const auto prep = c->prepareJobExport(ResultScope::Current, resQ, {resQ}, &err);
        ASSERT_NE(prep, nullptr) << err.toStdString();
        const QString g4File = tmpDir.filePath("seam-bridge-flycut-g4.ltcp");
        ASSERT_TRUE(c->writeJobExport(prep, g4File, store, &err).has_value()) << err.toStdString();
        const auto decoded = io::readCamJobFile(store, g4File.toStdWString());
        const auto eval = evaluateCamJob(decoded.job, 500000);
        ASSERT_TRUE(eval.isOk()) << eval.error().message;
        for (const auto &pt : eval.value()) {
            EXPECT_LT(std::abs(pt.normal.x), 1e-9);
        }
    }

    // 2. Rounded-corner hole with Inner contour (SP-02) + Compensate > R_hole (GP-11) + Lead + Conner cutoff
    //    + Selective Clear ▾ + Multi-step Undo/Redo + Manual cutoff clipping & preselection clear!
    {
        PartDrawSpec rectSpec;
        rectSpec.profile.type = ProfileType::Rectangular;
        rectSpec.profile.width = 80.0;
        rectSpec.profile.height = 40.0;
        rectSpec.profile.cornerRadius = 5.0;
        rectSpec.profile.wallThickness = 2.0;
        rectSpec.profile.length = 180.0; // Miter 45 deg across H=40 (halfH=20) => total envelope = 200.0 mm!
        rectSpec.beginMiterDeg = 45.0;
        ASSERT_TRUE(c->createStandardPart(rectSpec, &err)) << err.toStdString();
        const std::string pid = c->layerWorkspace().partId;
        auto makeRoundedRect2D = [](double x0, double s0, double x1, double s1, double r) {
            CamTwoDContour ed;
            ed.layerId = layerId(1);
            ed.isMark = false;
            ed.closed = true;
            // CCW rounded rectangle: bottom -> BR arc -> right -> TR arc -> top -> TL arc -> left -> BL arc
            ed.primitives.push_back(CamTwoDPrimitive{false, {x0 + r, s0}, {x1 - r, s0}, {0.0, 0.0}, 0.0, 0.0});
            ed.primitives.push_back(CamTwoDPrimitive{true, {x1 - r, s0}, {x1, s0 + r}, {x1 - r, s0 + r}, r, 90.0});
            ed.primitives.push_back(CamTwoDPrimitive{false, {x1, s0 + r}, {x1, s1 - r}, {0.0, 0.0}, 0.0, 0.0});
            ed.primitives.push_back(CamTwoDPrimitive{true, {x1, s1 - r}, {x1 - r, s1}, {x1 - r, s1 - r}, r, 90.0});
            ed.primitives.push_back(CamTwoDPrimitive{false, {x1 - r, s1}, {x0 + r, s1}, {0.0, 0.0}, 0.0, 0.0});
            ed.primitives.push_back(CamTwoDPrimitive{true, {x0 + r, s1}, {x0, s1 - r}, {x0 + r, s1 - r}, r, 90.0});
            ed.primitives.push_back(CamTwoDPrimitive{false, {x0, s1 - r}, {x0, s0 + r}, {0.0, 0.0}, 0.0, 0.0});
            ed.primitives.push_back(CamTwoDPrimitive{true, {x0, s0 + r}, {x0 + r, s0}, {x0 + r, s0 + r}, r, 90.0});
            return ed;
        };
        const std::vector<CamTwoDContour> extraHoles{
            makeRoundedRect2D(72.0, 18.0, 96.0, 38.0, 2.0),  // Hole 0: R2 rounded-corner hole (Comp 2.5 > R2!)
            makeRoundedRect2D(102.0, 62.0, 128.0, 86.0, 2.0), // Hole 1: R2 rounded-corner hole across R5 tube corner!
            makeRect2D(32.0, -15.0, 48.0, 15.0)               // Hole 2: Wide seam-crossing hole (vertices outside +-2!)
        };
        ASSERT_TRUE(c->applyTwoDEdits(pid, extraHoles, noAssign, &err)) << err.toStdString();
        const auto holes = partContourRefsByKind(*c, ContourKind::Hole);
        const auto cutoffs = partContourRefsByKind(*c, ContourKind::Cutoff);
        ASSERT_EQ(holes.size(), 3u);
        ASSERT_EQ(cutoffs.size(), 2u);

        // Apply Inner contour via direct Ribbon action trigger on R2 rounded hole[0], PLUS Compensate 2.5 mm (> R2!)
        c->selectFeature(std::stoi(holes[0].localId));
        r->action("tool-inner")->trigger();
        EXPECT_TRUE(c->doc().library.back().craft.contours.at(holes[0].localId).innerContour.has_value());
        {
            auto comp = c->beginCraft(CraftOperation::Compensation);
            comp.request.all = false;
            comp.request.cutoff = false;
            CompensationIntent ci;
            ci.distance = 2.5; // Exceeds R2 fillet radius -> exercises consumed-chord trimming!
            ci.side = CompensationSide::Inward;
            ci.corner = CompensationCorner::Round;
            comp.request.settings = ci;
            c->commitCraft(comp);
        }
        ASSERT_TRUE(c->camPathPresentation().available());

        // Combine Inner contour + Compensate + Lead + Conner cutoff on corner-crossing hole[1], then selective Clear + Undo/Redo!
        c->selectFeature(std::stoi(holes[1].localId));
        EXPECT_EQ(c->applyInnerContour().changed, 1u);
        {
            auto comp = c->beginCraft(CraftOperation::Compensation);
            comp.request.all = false;
            comp.request.cutoff = false;
            CompensationIntent ci;
            ci.distance = 1.5;
            ci.corner = CompensationCorner::Round;
            comp.request.settings = ci;
            c->commitCraft(comp);

            auto lead = c->beginCraft(CraftOperation::Lead);
            lead.request.all = false;
            lead.request.cutoff = false;
            auto &li = std::get<LeadIntent>(lead.request.settings);
            li.in.length = 2.0;
            li.out.length = 2.0;
            c->commitCraft(lead);
        }
        EXPECT_EQ(c->applyCornerCutoff(true, 1.0, true, 1.0).changed, 1u);
        ASSERT_TRUE(c->camPathPresentation().available());

        // Selective Clear one layer at a time without losing sibling crafts!
        EXPECT_EQ(c->clearCraft(CraftClearKind::Cutoff).changed, 1u);
        EXPECT_TRUE(c->doc().library.back().craft.contours.at(holes[1].localId).innerContour.has_value());
        EXPECT_TRUE(c->doc().library.back().craft.contours.at(holes[1].localId).compensation.has_value());
        EXPECT_TRUE(c->doc().library.back().craft.contours.at(holes[1].localId).lead.has_value());

        EXPECT_EQ(c->clearCraft(CraftClearKind::Compensation).changed, 1u);
        EXPECT_TRUE(c->doc().library.back().craft.contours.at(holes[1].localId).innerContour.has_value());
        EXPECT_TRUE(c->doc().library.back().craft.contours.at(holes[1].localId).lead.has_value());

        EXPECT_EQ(c->clearInnerContour(false).changed, 1u);
        EXPECT_FALSE(c->doc().library.back().craft.contours.at(holes[1].localId).innerContour.has_value());
        EXPECT_TRUE(c->doc().library.back().craft.contours.at(holes[1].localId).lead.has_value());

        // Multi-step Undo/Redo restores Inner -> Comp -> Cutoff cleanly!
        for (int step = 0; step < 3; ++step) ASSERT_TRUE(c->undo(&err)) << err.toStdString();
        EXPECT_TRUE(c->doc().library.back().craft.contours.at(holes[1].localId).cutoff.has_value());
        EXPECT_TRUE(c->doc().library.back().craft.contours.at(holes[1].localId).compensation.has_value());
        EXPECT_TRUE(c->doc().library.back().craft.contours.at(holes[1].localId).innerContour.has_value());
        for (int step = 0; step < 3; ++step) ASSERT_TRUE(c->redo(&err)) << err.toStdString();
        EXPECT_FALSE(c->doc().library.back().craft.contours.at(holes[1].localId).cutoff.has_value());

        // Manual cutoff: triggering cutoff-manual clears preselection; overshooting chord clips to [32, 48]; off-hole chord fails closed!
        c->selectFeature(std::stoi(cutoffs[0].localId));
        ASSERT_FALSE(c->layerWorkspace().selected.empty());
        r->action("cutoff-manual")->trigger();
        EXPECT_TRUE(c->layerWorkspace().selected.empty())
            << "GP-06 R86: entering Manual cutoff must clear unrelated preselection";

        EXPECT_THROW(c->addManualCutoffChord(holes[2], {65.0, 0.0}, {80.0, 0.0}), LayerError)
            << "Off-hole Manual cutoff chord on solid wall must fail closed";
        EXPECT_EQ(c->addManualCutoffChord(holes[2], {20.0, 0.0}, {60.0, 0.0}).changed, 1u);
        const auto &craftedHole2 = *std::find_if(
            c->camPaths(pid)->paths.begin(), c->camPaths(pid)->paths.end(),
            [&](const CamContourPath &p) { return p.contour == holes[2]; });
        for (const auto &seg : craftedHole2.segments) {
            if (seg.sourceKey.find(":cutoff_chop:") != std::string::npos) {
                const auto *ln = std::get_if<ChartLine>(&seg.curve);
                ASSERT_NE(ln, nullptr);
                EXPECT_GE(ln->start.chart.xMm, 32.0 - 0.1);
                EXPECT_LE(ln->end.chart.xMm, 48.0 + 0.1);
            }
        }
        ASSERT_TRUE(c->undo(&err)) << err.toStdString();

        // Weldseam avoidance on wide hole[2] (s in [-15, +15], vertices outside halfW=2.0!) detects edge crossing!
        c->selectFeature(std::stoi(holes[2].localId));
        EXPECT_EQ(c->applyWeldseamAvoidance(0.0, 4.0, 1.5, false).changed, 1u);
        EXPECT_TRUE(c->camPathPresentation().available());

        // SP-03 Compensate all section on asymmetric 80x40 miter + 6 mm scrap Lead-in keeps effectivePartLengthMm == 198 mm (warm & cold cache)!
        c->selectFeature(std::stoi(cutoffs[0].localId));
        EXPECT_EQ(c->compensateAllSections(false).changed, 1u);
        {
            auto lead = c->beginCraft(CraftOperation::Lead);
            lead.request.all = false;
            lead.request.hole = false;
            lead.request.cutoff = true;
            auto &li = std::get<LeadIntent>(lead.request.settings);
            li.in.length = 6.0;
            li.out.type = LeadType::None;
            c->commitCraft(lead);
        }
        EXPECT_NEAR(c->effectivePartLengthMm(pid), 198.0, 0.15)
            << "Scrap Lead-in must not inflate SP-03 effectivePartLengthMm";

        QTemporaryDir tmpDir;
        ASSERT_TRUE(tmpDir.isValid());
        io::QtAtomicFileStore store;
        const QString savedPath = tmpDir.filePath("asymmetric-weld-lead.ltcp");
        ASSERT_TRUE(c->saveProject(savedPath, store, &err)) << err.toStdString();
        DocumentController coldReopened;
        ASSERT_TRUE(coldReopened.openProject(savedPath, store, &err)) << err.toStdString();
        const std::string coldPid = coldReopened.doc().library.back().id;
        EXPECT_NEAR(coldReopened.effectivePartLengthMm(coldPid), 198.0, 0.25)
            << "Cold-cache effectivePartLengthMm after reopen must match 198 mm on 80x40 miter";
    }

    // 3. StairRailingSpec with cuttingLineProcess=1 & pipeFaceProcess=1 compiles CAM paths cleanly on 100% of parts!
    {
        StairRailingSpec stair;
        stair.cuttingLineProcess = 1;
        stair.pipeFaceProcess = 1;
        std::vector<CompiledAuthoringPart> stairParts;
        std::string stdErr;
        ASSERT_TRUE(compileStairAssemblyParts(stair, &stairParts, &stdErr)) << stdErr;
        const std::size_t beforeCount = c->doc().library.size();
        ASSERT_TRUE(c->createCompiledAuthoringParts(stairParts, false, &err)) << err.toStdString();
        for (std::size_t i = beforeCount; i < c->doc().library.size(); ++i) {
            EXPECT_TRUE(c->compileCamPaths(c->doc().library[i].id, &err))
                << "Part " << c->doc().library[i].name << " failed CAM compilation: " << err.toStdString();
        }
    }
}
