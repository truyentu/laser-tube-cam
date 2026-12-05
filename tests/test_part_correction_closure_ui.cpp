#include <ui/MainWindow.h>
#include <ui/DocumentController.h>
#include <ui/RibbonToolbar.h>
#include <ui/PartsListWidget.h>
#include <ui/NestingResultsWidget.h>
#include <ui/TubeViewerWidget.h>
#include <ui/PartCorrectionFlow.h>
#include <ui/JobExportFlow.h>
#include <ui/dialogs/PartCorrectionDialogs.h>
#include <pipeline/PartCorrectionProducer.h>
#include <io/QtAtomicFileStore.h>
#include <io/ProjectFile.h>
#include <io/JobFile.h>
#include <core/cam_job_assembly.h>
#include <core/cam_job_consumer.h>
#include <core/cam_project.h>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFontMetrics>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QTemporaryDir>
#include <QToolButton>
#include <gtest/gtest.h>
#include <algorithm>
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
            << dlg.windowTitle().toStdString() << " label out of bounds: " << lbl->text().toStdString();
        if (!lbl->wordWrap()) {
            const int textW = lbl->fontMetrics().horizontalAdvance(lbl->text());
            EXPECT_LE(textW, lbl->width() + 8)
                << dlg.windowTitle().toStdString() << " clipped label: " << lbl->text().toStdString()
                << " (" << textW << " vs " << lbl->width() << ")";
        }
    }
    for (auto *btn : dlg.findChildren<QAbstractButton *>()) {
        if (!btn->isVisible()) continue;
        const QPoint tl = btn->mapTo(&dlg, QPoint(0, 0));
        const QRect r(tl, btn->size());
        EXPECT_TRUE(bounds.adjusted(-2, -2, 2, 2).contains(r))
            << dlg.windowTitle().toStdString() << " button out of bounds: " << btn->text().toStdString();
    }
}

CamTwoDContour makeRect2D(double x0, double s0, double x1, double s1, const std::string &lid = layerId(1)) {
    CamTwoDContour ed;
    ed.layerId = lid;
    ed.isMark = false;
    ed.closed = true;
    const double xm = 0.5 * (x0 + x1);
    ed.primitives.push_back(CamTwoDPrimitive{false, {xm, s0}, {x1, s0}, {0.0, 0.0}, 0.0, 0.0});
    ed.primitives.push_back(CamTwoDPrimitive{false, {x1, s0}, {x1, s1}, {0.0, 0.0}, 0.0, 0.0});
    ed.primitives.push_back(CamTwoDPrimitive{false, {x1, s1}, {x0, s1}, {0.0, 0.0}, 0.0, 0.0});
    ed.primitives.push_back(CamTwoDPrimitive{false, {x0, s1}, {x0, s0}, {0.0, 0.0}, 0.0, 0.0});
    ed.primitives.push_back(CamTwoDPrimitive{false, {x0, s0}, {xm, s0}, {0.0, 0.0}, 0.0, 0.0});
    return ed;
}

} // namespace

// 1. UI Layout Bounds at 1366x768 & Cancel / No-op Invariants across all PC-01..13 Dialogs
TEST(PartCorrectionClosureR61, AllDialogsAndMenusFitAt1366x768AndCancelWithoutMutation) {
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
    EXPECT_EQ(scroll->horizontalScrollBar()->maximum(), 0);
    ASSERT_NE(r->action("select-similar"), nullptr);
    EXPECT_EQ(r->action("select-similar")->text(), QStringLiteral("Selecting similar graphic"));

    QString err;
    PartDrawSpec spec;
    spec.profile.type = ProfileType::Rectangular;
    spec.profile.width = 80.0;
    spec.profile.height = 40.0;
    spec.profile.cornerRadius = 5.0;
    spec.profile.wallThickness = 2.0;
    spec.profile.length = 200.0;
    ASSERT_TRUE(c->createStandardPart(spec, &err)) << err.toStdString();
    QApplication::processEvents();

    const auto revBefore = c->layerProject().contentRevision;
    const auto projBefore = c->captureProject().project;
    const bool canUndoBefore = c->canUndo();

    {
        RCornerAdjustDialog d(5.0, &window);
        verifyDialogNoClipOrOutOfBounds(d);
        d.reject();
    }
    {
        MirrorConfirmDialog d(&window);
        EXPECT_EQ(d.windowTitle(), QStringLiteral("Confirm"));
        verifyDialogNoClipOrOutOfBounds(d);
        d.reject();
    }
    {
        RotatePromptDialog d(QStringLiteral("Please select an irregularly shaped section part that has not been sampled!"),
                             QStringLiteral("prompt"), &window);
        EXPECT_EQ(d.windowTitle(), QStringLiteral("prompt"));
        verifyDialogNoClipOrOutOfBounds(d);
        d.reject();
    }
    {
        TubeProfile lProf;
        lProf.type = ProfileType::Angle;
        lProf.width = 50.0;
        lProf.height = 50.0;
        lProf.wallThickness = 3.0;
        lProf.length = 200.0;
        SectionRotationDialog d(lProf, QStringLiteral("Angle 50x50"), &window);
        verifyDialogNoClipOrOutOfBounds(d);
        d.reject();
    }
    {
        MergeConnectingLineDialog d(&window);
        verifyDialogNoClipOrOutOfBounds(d);
        d.reject();
    }
    {
        ReplaceAsLineDialog d(&window);
        EXPECT_EQ(d.windowTitle(), QStringLiteral("Form_ReplaceWithLine"));
        verifyDialogNoClipOrOutOfBounds(d);
        d.reject();
    }
    {
        AutoAntiCollisionDialog d(&window);
        verifyDialogNoClipOrOutOfBounds(d);
        d.reject();
    }
    for (PartCorrectionOperation op : {PartCorrectionOperation::DrawText,
                                       PartCorrectionOperation::SplitLongHole,
                                       PartCorrectionOperation::ManualContourVector}) {
        PartCorrectionFlow flow(*c);
        ASSERT_TRUE(flow.begin(op, &err)) << err.toStdString();
        PartCorrectionDialog d(flow, op, &window);
        verifyDialogNoClipOrOutOfBounds(d);
        d.reject();
        flow.cancel();
    }

    EXPECT_EQ(c->layerProject().contentRevision, revBefore);
    EXPECT_EQ(c->captureProject().project, projBefore);
    EXPECT_EQ(c->canUndo(), canUndoBefore);
}

// 2. Section Correction (PC-01 R corner adjust, PC-02 Mirror YOZ, PC-03 Rotate / Re-rotate) + PC-14 Undo/Redo
TEST(PartCorrectionClosureR61, SectionCorrection_PC01_PC02_PC03_And_PC14_AtomicUndoRedo) {
    MainWindow window;
    window.resize(1366, 768);
    window.show();
    QApplication::processEvents();

    auto *c = window.findChild<DocumentController *>();
    auto *r = window.findChild<RibbonToolbar *>();
    auto *v = window.findChild<TubeViewerWidget *>();
    auto *lib = window.findChild<PartsListWidget *>();
    ASSERT_NE(c, nullptr);
    ASSERT_NE(r, nullptr);
    ASSERT_NE(v, nullptr);
    ASSERT_NE(lib, nullptr);

    QString err;
    PartDrawSpec spec;
    spec.profile.type = ProfileType::Rectangular;
    spec.profile.width = 80.0;
    spec.profile.height = 40.0;
    spec.profile.cornerRadius = 5.0;
    spec.profile.wallThickness = 2.0;
    spec.profile.length = 200.0;
    ASSERT_TRUE(c->createStandardPart(spec, &err)) << err.toStdString();
    // Right face (+Z = +40 mm): fw = 70, q = 2.5*pi = 7.854, fh = 30 -> s in [77.854, 107.854], center s = 92.854
    ASSERT_TRUE(c->applyTwoDEdits(c->layerWorkspace().partId,
                                  {makeRect2D(83.0, 86.0, 97.0, 100.0)}, {}, &err)) << err.toStdString();
    QApplication::processEvents();

    // PC-01: R5 -> R4 (within +-3 mm of current R5; nominal R5 preserved)
    PartCorrectionStep r4;
    r4.kind = PartCorrectionOpKind::RCornerAdjust;
    r4.targetCornerRadiusMm = 4.0;
    r4.nominalCornerRadiusMm = 5.0;
    bool noOp = false;
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(r4, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);
    EXPECT_NEAR(c->doc().profile.cornerRadius, 4.0, 1e-6);
    ASSERT_TRUE(c->doc().library.back().geometry.nominalCornerRadiusMm.has_value());
    EXPECT_NEAR(*c->doc().library.back().geometry.nominalCornerRadiusMm, 5.0, 1e-6);

    // Out-of-step R4 -> R8 (+4 mm jump > +-3 mm around current R4): MUST be pure no-op (PC-01 OBSERVED)!
    const auto revBeforeJump = c->layerProject().contentRevision;
    PartCorrectionStep r8Jump = r4;
    r8Jump.targetCornerRadiusMm = 8.0;
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(r8Jump, &err, &noOp)) << err.toStdString();
    EXPECT_TRUE(noOp);
    EXPECT_EQ(c->layerProject().contentRevision, revBeforeJump);
    EXPECT_NEAR(c->doc().profile.cornerRadius, 4.0, 1e-6);

    // Cumulative steps within +-3 mm per invocation (R4 -> R7 -> R9) SUCCEED while nominal R stays 5.0!
    PartCorrectionStep r7 = r4;
    r7.targetCornerRadiusMm = 7.0;
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(r7, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);
    EXPECT_NEAR(c->doc().profile.cornerRadius, 7.0, 1e-6);

    PartCorrectionStep r9 = r4;
    r9.targetCornerRadiusMm = 9.0;
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(r9, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);
    EXPECT_NEAR(c->doc().profile.cornerRadius, 9.0, 1e-6);
    EXPECT_NEAR(*c->doc().library.back().geometry.nominalCornerRadiusMm, 5.0, 1e-6);

    // Atomic Undo/Redo of R9 -> R7 -> R4 -> R5 -> R4
    ASSERT_TRUE(c->undo(&err)) << err.toStdString();
    EXPECT_NEAR(c->doc().profile.cornerRadius, 7.0, 1e-6);
    ASSERT_TRUE(c->undo(&err)) << err.toStdString();
    EXPECT_NEAR(c->doc().profile.cornerRadius, 4.0, 1e-6);
    ASSERT_TRUE(c->undo(&err)) << err.toStdString();
    EXPECT_NEAR(c->doc().profile.cornerRadius, 5.0, 1e-6);
    ASSERT_TRUE(c->redo(&err)) << err.toStdString();
    EXPECT_NEAR(c->doc().profile.cornerRadius, 4.0, 1e-6);

    // PC-02: Mirror across YOZ plane (z_cam -> -z_cam, Right +Z hole moves to Left -Z)
    auto findHoleMeanZ = [&]() -> double {
        for (const auto &f : c->doc().features.features) {
            if (!f.isEndCut() && !f.boundary3D.points.empty()) {
                double zSum = 0.0;
                for (const auto &pt : f.boundary3D.points) zSum += pt.z;
                return zSum / static_cast<double>(f.boundary3D.points.size());
            }
        }
        return 0.0;
    };
    const double zBeforeMirror = findHoleMeanZ();
    EXPECT_GT(zBeforeMirror, 25.0);

    PartCorrectionStep mir;
    mir.kind = PartCorrectionOpKind::MirrorYoz;
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(mir, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);
    const double zAfterMirror = findHoleMeanZ();
    EXPECT_NEAR(zAfterMirror, -zBeforeMirror, 0.25);

    // Second MirrorYoz is an exact involution!
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(mir, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);
    EXPECT_NEAR(findHoleMeanZ(), zBeforeMirror, 0.25);

    // PC-03: Rotate section & Re-rotate on Circle D60 with single-wall off-seam hole
    PartDrawSpec cSpec;
    cSpec.profile.type = ProfileType::Round;
    cSpec.profile.outerRadius = 30.0;
    cSpec.profile.wallThickness = 2.0;
    cSpec.profile.length = 200.0;
    ASSERT_TRUE(c->createStandardPart(cSpec, &err)) << err.toStdString();
    ASSERT_TRUE(c->applyTwoDEdits(c->layerWorkspace().partId,
                                  {makeRect2D(93.0, 5.0, 107.0, 19.0)}, {}, &err)) << err.toStdString();
    QApplication::processEvents();

    auto holeAngleDeg = [&]() -> double {
        for (const auto &f : c->doc().features.features) {
            if (!f.isEndCut() && !f.boundary3D.points.empty()) {
                Vec3 m{0, 0, 0};
                for (const auto &p : f.boundary3D.points) m = m + p;
                m = m / static_cast<double>(f.boundary3D.points.size());
                return std::atan2(m.z, m.y) * 180.0 / 3.14159265358979323846;
            }
        }
        return 0.0;
    };
    const double ang0 = holeAngleDeg();

    SectionRotationDialog rotDlg(c->doc().profile, QStringLiteral("Circle D60"));
    rotDlg.setStepAngleDeg(30.0);
    rotDlg.applyClockwise();
    rotDlg.setStepAngleDeg(15.0);
    rotDlg.applyClockwise();
    EXPECT_NEAR(rotDlg.totalRotationDeg(), 45.0, 1e-6);
    rotDlg.applyAnticlockwise();
    EXPECT_NEAR(rotDlg.totalRotationDeg(), 30.0, 1e-6);
    rotDlg.applyClockwise();
    EXPECT_NEAR(rotDlg.totalRotationDeg(), 45.0, 1e-6);

    PartCorrectionStep rotStep;
    rotStep.kind = PartCorrectionOpKind::RotateSection;
    rotStep.rotateAngleDeg = rotDlg.totalRotationDeg();
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(rotStep, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);
    const double ang1 = holeAngleDeg();
    EXPECT_NEAR(std::abs(std::remainder(ang1 - ang0, 360.0)), 45.0, 1.0);
    EXPECT_NEAR(c->doc().library.back().geometry.lastRotateStepDeg, 45.0, 1e-6);

    // Direct Ribbon trigger of Re-rotate applies +45 deg immediately without dialog -> 90 deg total!
    r->action("pc-rerotate")->trigger();
    QApplication::processEvents();
    const double ang2 = holeAngleDeg();
    EXPECT_NEAR(std::abs(std::remainder(ang2 - ang0, 360.0)), 90.0, 1.5);

    // Undo Re-rotate -> 45 deg; Undo Rotate -> 0 deg!
    ASSERT_TRUE(c->undo(&err)) << err.toStdString();
    EXPECT_NEAR(std::abs(std::remainder(holeAngleDeg() - ang0, 360.0)), 45.0, 1.5);
    ASSERT_TRUE(c->undo(&err)) << err.toStdString();
    EXPECT_NEAR(std::abs(std::remainder(holeAngleDeg() - ang0, 360.0)), 0.0, 1.0);

    // Non-planar saddle end-cut (e.g. Concave arc rotated 30 deg): MirrorYoz reflects z -> -z without flattening!
    LibraryPart saddlePart = c->doc().library.back();
    LayerPart saddleBind = c->layerProject().parts.back();
    ASSERT_FALSE(saddlePart.features.features.empty());
    auto &frontCut = saddlePart.features.features.front();
    ASSERT_TRUE(frontCut.isEndCut());
    for (auto &pt : frontCut.boundary3D.points) {
        const double th = std::atan2(pt.z, pt.y);
        pt.x = 12.0 * (1.0 + std::sin(th - 0.5235987756));
    }
    double weightedZBefore = 0.0;
    for (const auto &pt : frontCut.boundary3D.points) weightedZBefore += pt.x * pt.z;
    EXPECT_LT(std::abs(weightedZBefore), 1e6);
    ASSERT_GT(std::abs(weightedZBefore), 50.0);

    PartCorrectionStep saddleMir;
    saddleMir.kind = PartCorrectionOpKind::MirrorYoz;
    const auto saddleRes = applyPartCorrectionStep(saddlePart, saddleBind, saddleMir);
    ASSERT_TRUE(saddleRes.success) << saddleRes.diagnostic;
    EXPECT_TRUE(saddleRes.changed);
    double minSaddleX = 1e9, maxSaddleX = -1e9, weightedZAfter = 0.0;
    for (const auto &pt : saddlePart.features.features.front().boundary3D.points) {
        minSaddleX = std::min(minSaddleX, pt.x);
        maxSaddleX = std::max(maxSaddleX, pt.x);
        weightedZAfter += pt.x * pt.z;
    }
    EXPECT_GT(maxSaddleX - minSaddleX, 20.0);
    EXPECT_NEAR(weightedZAfter, -weightedZBefore, 1e-4);
}

// 3. View -> Select ▾ -> Selecting similar graphic (QT-G10)
TEST(PartCorrectionClosureR61, ViewSelectSimilar_QTG10_3DSaddleCongruenceAndFalsePositiveGuard) {
    MainWindow window;
    window.resize(1366, 768);
    window.show();
    QApplication::processEvents();

    auto *c = window.findChild<DocumentController *>();
    auto *r = window.findChild<RibbonToolbar *>();
    ASSERT_NE(c, nullptr);
    ASSERT_NE(r, nullptr);

    QString err;
    PartDrawSpec spec;
    spec.profile.type = ProfileType::Round;
    spec.profile.outerRadius = 30.0;
    spec.profile.wallThickness = 2.0;
    spec.profile.length = 300.0;
    // Two through-holes D18 (produces 4 3D saddle contours across +Y and -Y with opposite phases)
    for (double xPos : {70.0, 190.0}) {
        HoleSpec h;
        h.kind = HoleSpec::Round;
        h.through = true;
        h.x = xPos;
        h.a = 0.0;
        h.diameter = 18.0;
        spec.holes.push_back(h);
    }
    // One distinct D26 through-hole (circumference ~ pi*26 ~ 81.7 mm)
    {
        HoleSpec hBig;
        hBig.kind = HoleSpec::Round;
        hBig.through = true;
        hBig.x = 130.0;
        hBig.a = 90.0;
        hBig.diameter = 26.0;
        spec.holes.push_back(hBig);
    }
    ASSERT_TRUE(c->createStandardPart(spec, &err)) << err.toStdString();
    // Add two equal-perimeter (P=16 mm) shapes: 4x4 square vs 2x6 slot!
    const std::string pid = c->layerWorkspace().partId;
    ASSERT_TRUE(c->applyTwoDEdits(pid, {makeRect2D(30.0, 10.0, 34.0, 14.0),
                                        makeRect2D(45.0, 10.0, 47.0, 16.0)}, {}, &err)) << err.toStdString();
    QApplication::processEvents();

    // Find one D18 saddle hole (circumference ~ pi*18 ~ 56.5 mm)
    int d18Fid = -1;
    int square4x4Fid = -1;
    for (const auto &f : c->doc().features.features) {
        if (f.isEndCut() || f.boundary3D.points.size() < 3) continue;
        double perim = 0.0;
        for (std::size_t i = 1; i < f.boundary3D.points.size(); ++i)
            perim += (f.boundary3D.points[i] - f.boundary3D.points[i - 1]).length();
        if (f.boundary3D.isClosed)
            perim += (f.boundary3D.points.front() - f.boundary3D.points.back()).length();
        if (perim > 50.0 && perim < 65.0 && d18Fid < 0) d18Fid = f.id;
        if (std::abs(perim - 16.0) < 0.5) {
            double xMin = 1e9, xMax = -1e9;
            for (const auto &pt : f.boundary3D.points) {
                xMin = std::min(xMin, pt.x);
                xMax = std::max(xMax, pt.x);
            }
            if (std::abs((xMax - xMin) - 4.0) < 0.3) square4x4Fid = f.id;
        }
    }
    ASSERT_GE(d18Fid, 0);
    ASSERT_GE(square4x4Fid, 0);

    // Trigger Selecting similar graphic on one D18 saddle hole -> selects all 4 D18 saddle holes!
    c->selectFeature(d18Fid);
    QApplication::processEvents();
    r->action("select-similar")->trigger();
    QApplication::processEvents();
    EXPECT_EQ(c->selectedFeatureIds().size(), 4u);

    // Trigger Selecting similar graphic on 4x4 square -> must NOT match equal-perimeter 2x6 slot!
    c->selectFeature(square4x4Fid);
    QApplication::processEvents();
    r->action("select-similar")->trigger();
    QApplication::processEvents();
    EXPECT_EQ(c->selectedFeatureIds().size(), 1u);
    EXPECT_EQ(c->selectedFeatureIds().front(), square4x4Fid);
}

// 4. Curve Tools PC-04..07 + Disrupt Bridge + SP-01 Intersecting Hole Preservation across Merge
TEST(PartCorrectionClosureR61, CurveTools_PC04_PC05_PC06_PC07_Bridge_And_SP01_MergePreservation) {
    MainWindow window;
    window.resize(1366, 768);
    window.show();
    QApplication::processEvents();

    auto *c = window.findChild<DocumentController *>();
    auto *r = window.findChild<RibbonToolbar *>();
    auto *v = window.findChild<TubeViewerWidget *>();
    ASSERT_NE(c, nullptr);
    ASSERT_NE(r, nullptr);
    ASSERT_NE(v, nullptr);

    QString err;
    PartDrawSpec spec;
    spec.profile.type = ProfileType::Rectangular;
    spec.profile.width = 80.0;
    spec.profile.height = 40.0;
    spec.profile.cornerRadius = 4.0;
    spec.profile.wallThickness = 2.0;
    spec.profile.length = 240.0;
    ASSERT_TRUE(c->createStandardPart(spec, &err)) << err.toStdString();
    ASSERT_TRUE(c->applyTwoDEdits(c->layerWorkspace().partId,
                                  {makeRect2D(80.0, 20.0, 120.0, 44.0)}, {}, &err)) << err.toStdString();
    QApplication::processEvents();

    // PC-04: Draw text with Disrupt OFF -> grouped selection & <G>_1..<G>_m sublabels
    bool noOp = false;
    {
        PartCorrectionStep dtGrp;
        dtGrp.kind = PartCorrectionOpKind::DrawText;
        dtGrp.fontFamily = "Arial";
        dtGrp.text = "AB";
        dtGrp.textHeightMm = 16.0;
        dtGrp.layerId = layerId(2);
        dtGrp.disruptText = false;
        dtGrp.placementChart = {40.0, 25.0};
        dtGrp.groupId = "grp_ab";
        dtGrp.glyphContours = DocumentController::generateDrawTextGlyphContours(
            c->doc().profile, c->doc().seamAngle, "Arial", "AB", 16.0, layerId(2), false, dtGrp.placementChart);
        ASSERT_GE(dtGrp.glyphContours.size(), 2u);
        ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(dtGrp, &err, &noOp)) << err.toStdString();
        EXPECT_FALSE(noOp);

        const auto &part = c->layerProject().parts.back();
        int groupedCount = 0;
        int firstGroupedFid = -1;
        for (const auto &b : part.contours) {
            if (b.groupTag == "text:grp_ab") {
                ++groupedCount;
                if (firstGroupedFid < 0) firstGroupedFid = std::stoi(b.localId);
            }
        }
        EXPECT_GE(groupedCount, 2);
        c->selectFeature(firstGroupedFid);
        EXPECT_EQ(static_cast<int>(c->selectedFeatureIds().size()), groupedCount);
    }

    // PC-04: Draw text with Disrupt ON -> independent contours eligible for Bridge!
    {
        PartCorrectionStep dtDis;
        dtDis.kind = PartCorrectionOpKind::DrawText;
        dtDis.fontFamily = "Arial";
        dtDis.text = "O";
        dtDis.textHeightMm = 20.0;
        dtDis.layerId = layerId(1);
        dtDis.disruptText = true;
        dtDis.placementChart = {150.0, 25.0};
        dtDis.groupId = "grp_o";
        dtDis.glyphContours = DocumentController::generateDrawTextGlyphContours(
            c->doc().profile, c->doc().seamAngle, "Arial", "O", 20.0, layerId(1), false, dtDis.placementChart);
        ASSERT_GE(dtDis.glyphContours.size(), 2u); // Outer + inner island of 'O'
        const std::size_t beforeCount = c->layerProject().parts.back().contours.size();
        ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(dtDis, &err, &noOp)) << err.toStdString();
        const auto &part = c->layerProject().parts.back();
        ASSERT_GE(part.contours.size(), beforeCount + 2);
        const int oOuterFid = std::stoi(part.contours[beforeCount].localId);
        c->selectFeature(oOuterFid);
        EXPECT_EQ(c->selectedFeatureIds().size(), 1u); // Independent!
    }

    // PC-05: Drawing wrapping line via viewport interactive pick mode (Normal vs Shift alternate wrap + Esc exit)
    r->action("pc-wrapping-line")->trigger();
    QApplication::processEvents();
    EXPECT_EQ(v->craftPickMode(), CraftPickMode::WrappingLinePick);
    const std::size_t beforeWrapCount = c->layerProject().parts.back().contours.size();

    // Pair 1 (no Shift): Top face (y=+20, z=0) -> Right face (y=0, z=+40)
    EXPECT_TRUE(v->acceptCraftPoint({50.0, 20.0, 0.0}, std::nullopt, Qt::NoModifier));
    EXPECT_TRUE(v->acceptCraftPoint({70.0, 0.0, 40.0}, std::nullopt, Qt::NoModifier));
    QApplication::processEvents();
    EXPECT_EQ(c->layerProject().parts.back().contours.size(), beforeWrapCount + 1);
    EXPECT_EQ(v->craftPickMode(), CraftPickMode::WrappingLinePick);

    // Pair 2 (Shift held): complementary long wrap around the tube!
    EXPECT_TRUE(v->acceptCraftPoint({50.0, 20.0, 0.0}, std::nullopt, Qt::ShiftModifier));
    EXPECT_TRUE(v->acceptCraftPoint({70.0, 0.0, 40.0}, std::nullopt, Qt::ShiftModifier));
    QApplication::processEvents();
    EXPECT_EQ(c->layerProject().parts.back().contours.size(), beforeWrapCount + 2);

    const auto &fShort = c->doc().features.features[beforeWrapCount];
    const auto &fLong = c->doc().features.features[beforeWrapCount + 1];
    double lenShort = 0.0, lenLong = 0.0;
    for (std::size_t i = 1; i < fShort.boundary3D.points.size(); ++i)
        lenShort += (fShort.boundary3D.points[i] - fShort.boundary3D.points[i - 1]).length();
    for (std::size_t i = 1; i < fLong.boundary3D.points.size(); ++i)
        lenLong += (fLong.boundary3D.points[i] - fLong.boundary3D.points[i - 1]).length();
    EXPECT_GT(lenLong, lenShort + 40.0);

    // Start pending 3rd pair then press Esc -> discards pending 1st point, keeps 2 completed lines!
    EXPECT_TRUE(v->acceptCraftPoint({60.0, 20.0, 0.0}, std::nullopt, Qt::NoModifier));
    EXPECT_TRUE(v->cancelOrStepBackCraftPick());
    EXPECT_EQ(v->craftPickMode(), CraftPickMode::None);
    EXPECT_EQ(c->layerProject().parts.back().contours.size(), beforeWrapCount + 2);

    // PC-06 -> SP-01 -> PC-07: Split closed rectangular hole (first closed Hole), assign layer-3 + SP-01 Vertical on one half, then Merge!
    {
        std::string targetHoleId;
        for (const auto &b : c->layerProject().parts.back().contours) {
            if (b.kind == ContourKind::Hole && b.closed && b.groupTag.empty()) {
                targetHoleId = b.localId;
                break;
            }
        }
        ASSERT_FALSE(targetHoleId.empty());

        // Split closed hole at ratio 0.5 -> produces 2 adjacent open fragments (at idx and idx + 1)!
        PartCorrectionStep sp1;
        sp1.kind = PartCorrectionOpKind::CurveSegment;
        sp1.targetLocalId = targetHoleId;
        sp1.splitRatio = 0.5;
        ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(sp1, &err, &noOp)) << err.toStdString();
        EXPECT_FALSE(noOp);

        // Duplicate endpoint ratio 0.0 must be a clean no-op!
        PartCorrectionStep spDup = sp1;
        spDup.splitRatio = 0.0;
        ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(spDup, &err, &noOp)) << err.toStdString();
        EXPECT_TRUE(noOp);

        const auto &curContours = c->layerProject().parts.back().contours;
        auto segAIt = std::find_if(curContours.begin(), curContours.end(),
                                   [&](const auto &b) { return b.localId == targetHoleId; });
        ASSERT_NE(segAIt, curContours.end());
        ASSERT_NE(std::next(segAIt), curContours.end());
        const std::string segAId = segAIt->localId;
        const std::string segBId = std::next(segAIt)->localId;

        // Assign segA to layer-3 and set SP-01 Vertical intersecting hole on segA!
        c->selectFeature(std::stoi(segAId));
        auto assignDraft = c->beginLayerAssign();
        assignDraft.target = layerId(3);
        ASSERT_NO_THROW(c->commitAssign(assignDraft));
        EXPECT_EQ(c->applyIntersectHole(IntersectHoleMode::Vertical).changed, 1u);

        // Merge segA + segB with onlyMergePath = true -> closes back into 1 contour while preserving layer-3 & SP-01 Vertical!
        PartCorrectionStep mrg;
        mrg.kind = PartCorrectionOpKind::MergeConnectingLine;
        mrg.targetLocalIds = {segAId, segBId};
        mrg.maxDistanceMm = 0.5;
        mrg.applyAll = false;
        mrg.onlyMergePath = true;
        ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(mrg, &err, &noOp)) << err.toStdString();
        EXPECT_FALSE(noOp);

        ASSERT_TRUE(c->compileCamPaths(c->layerWorkspace().partId, &err)) << err.toStdString();
        const auto pres = c->camPathPresentation();
        ASSERT_NE(pres.scene, nullptr);
        bool sawLayer3Subspan = false;
        bool sawVerticalNormalOverride = false;
        for (const auto &seg : pres.scene->segments) {
            if (seg.rawReference) continue;
            if (seg.segmentLayerOverride == layerId(3)) sawLayer3Subspan = true;
            if (seg.displayNormalOverride.has_value() && std::abs(seg.displayNormalOverride->y) > 0.99)
                sawVerticalNormalOverride = true;
        }
        EXPECT_TRUE(sawLayer3Subspan);
        EXPECT_TRUE(sawVerticalNormalOverride);
    }
}

// 5. Curve Tools PC-08 (Break L/U/H open profiles), PC-09 (Split long hole C-type + Locked Nest + Isolation), PC-10 (Replace as line)
TEST(PartCorrectionClosureR61, CurveTools_PC08_BreakOpenProfiles_PC09_SplitLongHoleAllScopes_PC10_ReplaceAsLine) {
    MainWindow window;
    window.resize(1366, 768);
    window.show();
    QApplication::processEvents();

    auto *c = window.findChild<DocumentController *>();
    auto *lib = window.findChild<PartsListWidget *>();
    ASSERT_NE(c, nullptr);
    ASSERT_NE(lib, nullptr);

    QString err;
    bool noOp = false;

    // PC-08: Break up the curve on L -> 2, U -> 3, H -> 4 open contours; closed Rectangular -> no-op
    struct OpenCase {
        ProfileType type;
        double w, h, web;
        std::size_t expectedStartCutoffsAfterBreak;
    };
    for (const auto &tc : {OpenCase{ProfileType::Angle, 50.0, 50.0, 0.0, 2u},
                           OpenCase{ProfileType::Channel, 80.0, 40.0, 4.0, 3u},
                           OpenCase{ProfileType::HBeam, 100.0, 60.0, 5.0, 4u}}) {
        PartDrawSpec os;
        os.profile.type = tc.type;
        os.profile.width = tc.w;
        os.profile.height = tc.h;
        os.profile.wallThickness = 4.0;
        os.profile.webThickness = tc.web;
        os.profile.length = 200.0;
        ASSERT_TRUE(c->createStandardPart(os, &err)) << err.toStdString();
        const auto &beforeContours = c->layerProject().parts.back().contours;
        ASSERT_FALSE(beforeContours.empty());
        const CutoffEnd targetEnd = beforeContours.front().cutoffEnd;
        const std::string firstCutoffId = beforeContours.front().localId;

        PartCorrectionStep brk;
        brk.kind = PartCorrectionOpKind::BreakCurve;
        brk.targetLocalIds = {firstCutoffId};
        ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(brk, &err, &noOp)) << err.toStdString();
        EXPECT_FALSE(noOp);
        std::size_t brokenEndCount = 0;
        for (const auto &b : c->layerProject().parts.back().contours) {
            if (b.kind == ContourKind::Cutoff && b.cutoffEnd == targetEnd) ++brokenEndCount;
        }
        EXPECT_EQ(brokenEndCount, tc.expectedStartCutoffsAfterBreak);
    }

    // PC-09 + PC-10 on Rectangular part
    PartDrawSpec rSpec;
    rSpec.profile.type = ProfileType::Rectangular;
    rSpec.profile.width = 80.0;
    rSpec.profile.height = 40.0;
    rSpec.profile.cornerRadius = 4.0;
    rSpec.profile.wallThickness = 2.0;
    rSpec.profile.length = 300.0;
    ASSERT_TRUE(c->createStandardPart(rSpec, &err)) << err.toStdString();
    c->setPartDemand(c->layerWorkspace().partId, 2);

    // Add: (1) Long hole 100x12 mm, (2) Narrow slit 40x0.08 mm, (3) Wide slot 40x5.0 mm
    ASSERT_TRUE(c->applyTwoDEdits(
        c->layerWorkspace().partId,
        {makeRect2D(40.0, 15.0, 140.0, 27.0, layerId(3)),
         makeRect2D(170.0, 20.0, 210.0, 20.08, layerId(1)),
         makeRect2D(220.0, 15.0, 260.0, 20.0, layerId(1))},
        {}, &err)) << err.toStdString();

    // PC-10: Replace as line with maxWidthMm = 0.10 -> converts 40x0.08 slit to 1 open centerline, keeps 40x5.0 slot closed!
    PartCorrectionStep rep;
    rep.kind = PartCorrectionOpKind::ReplaceAsLine;
    rep.maxWidthMm = 0.10;
    for (const auto &b : c->layerProject().parts.back().contours) {
        if (b.kind == ContourKind::Hole) rep.targetLocalIds.push_back(b.localId);
    }
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(rep, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);
    std::string longHoleLocalId;
    {
        int openHoleLines = 0;
        for (std::size_t bi = 0; bi < c->layerProject().parts.back().contours.size(); ++bi) {
            const auto &b = c->layerProject().parts.back().contours[bi];
            if (b.kind == ContourKind::Hole && b.openCut && !b.closed) ++openHoleLines;
            if (b.kind == ContourKind::Hole && b.closed && b.layerId == layerId(3)) {
                longHoleLocalId = b.localId;
            }
        }
        EXPECT_EQ(openHoleLines, 1);
    }
    ASSERT_FALSE(longHoleLocalId.empty());

    // Auto-Nest this part (demand 2 -> 2 placements on Result R1) and LOCK Result R1!
    const std::string originPid = c->layerWorkspace().partId;
    ASSERT_TRUE(c->autoNest(NestScope::Checked, {originPid}, 6000.0, 2.0, 0.0, &err)) << err.toStdString();
    ASSERT_FALSE(c->layerProject().results.empty());
    const std::string resId = c->layerProject().results.back().id;
    ASSERT_EQ(c->doc().layerProject.results.back().placementItems.size(), 2u);
    ASSERT_TRUE(c->setResultLocked(resId, true, &err)) << err.toStdString();

    // Switch to LOCKED Result R1 context and split ONLY placement #0's 100x12 long hole (30 mm Equal -> N=4 bays)!
    c->setLayerResultContext(resId);
    QApplication::processEvents();
    const std::string pl0Id = c->doc().layerProject.results.back().placementItems.front().id;
    DocumentController::SplitLongHoleScopeRequest opts;
    opts.applyCurrentDisplayed = true;
    opts.currentAll = false;
    opts.selectedResultContourKeys = {pl0Id + "/" + longHoleLocalId};
    opts.equalParts = true;
    opts.segmentLengthMm = 30.0;
    opts.toleranceMm = 0.1;
    ASSERT_TRUE(c->applySplitLongHoleScopes(opts, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);

    // Verify:
    // (a) Placement 0 now points to an isolated clone with N=4 split C-type contours (3 open + 1 closed, reset to layer-1)!
    // (b) Placement 1 AND original library part originPid remain unsplit!
    const auto &resAfter = c->layerProject().results.back();
    EXPECT_TRUE(resAfter.locked);
    EXPECT_NE(resAfter.placementItems[0].partId, originPid);
    EXPECT_EQ(resAfter.placementItems[1].partId, originPid);

    const auto clonePartIt = std::find_if(c->layerProject().parts.begin(), c->layerProject().parts.end(),
                                          [&](const auto &p) { return p.id == resAfter.placementItems[0].partId; });
    ASSERT_NE(clonePartIt, c->layerProject().parts.end());
    int openBays = 0, closedHoles = 0;
    for (const auto &b : clonePartIt->contours) {
        if (b.kind != ContourKind::Hole) continue;
        if (b.openCut && !b.closed) ++openBays;
        else if (b.closed) ++closedHoles;
    }
    // Clone has: 1 centerline (open) + 3 open C-type bays = 4 open; 1 terminal C-type bay + 1 wide 40x5 slot = 2 closed!
    EXPECT_EQ(openBays, 4);
    EXPECT_EQ(closedHoles, 2);
}

// 6. Anti-Collision 4-Axis: PC-11 (R0 Special Toolpath), PC-12 (Auto Scope & 50mm Failure), PC-13 (Manual Vector & 5-Axis Fail-Closed)
TEST(PartCorrectionClosureR61, AntiCollision_PC11_R0Special_PC12_AutoScopeAnd50mmFail_PC13_ManualVectorAnd4AxisGuard) {
    MainWindow window;
    window.resize(1366, 768);
    window.show();
    QApplication::processEvents();

    auto *c = window.findChild<DocumentController *>();
    auto *v = window.findChild<TubeViewerWidget *>();
    ASSERT_NE(c, nullptr);
    ASSERT_NE(v, nullptr);

    QString err;
    bool noOp = false;

    // PC-11: Rounded R5 part -> QuickSpecialToolpath must be no-op!
    PartDrawSpec r5Spec;
    r5Spec.profile.type = ProfileType::Rectangular;
    r5Spec.profile.width = 60.0;
    r5Spec.profile.height = 40.0;
    r5Spec.profile.cornerRadius = 5.0;
    r5Spec.profile.wallThickness = 2.0;
    r5Spec.profile.length = 200.0;
    ASSERT_TRUE(c->createStandardPart(r5Spec, &err)) << err.toStdString();
    PartCorrectionStep qs;
    qs.kind = PartCorrectionOpKind::QuickSpecialToolpath;
    for (const auto &b : c->layerProject().parts.back().contours) {
        if (b.kind == ContourKind::Cutoff) qs.targetLocalIds.push_back(b.localId);
    }
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(qs, &err, &noOp)) << err.toStdString();
    EXPECT_TRUE(noOp);

    // PC-11: Sharp R0 part -> QuickSpecialToolpath marks both ends with "special_r0" and emits 4 yellow 1_1..1_4 sublabels!
    PartDrawSpec r0Spec = r5Spec;
    r0Spec.profile.cornerRadius = 0.0;
    ASSERT_TRUE(c->createStandardPart(r0Spec, &err)) << err.toStdString();
    QApplication::processEvents();
    qs.targetLocalIds.clear();
    for (const auto &b : c->layerProject().parts.back().contours) {
        if (b.kind == ContourKind::Cutoff) qs.targetLocalIds.push_back(b.localId);
    }
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(qs, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);
    window.refreshWave2BDiagnostic();
    QApplication::processEvents();

    for (const auto &b : c->layerProject().parts.back().contours) {
        if (b.kind == ContourKind::Cutoff) {
            EXPECT_EQ(b.groupTag, "special_r0");
        }
    }
    // Repeat QuickSpecialToolpath is idempotent no-op!
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(qs, &err, &noOp)) << err.toStdString();
    EXPECT_TRUE(noOp);

    // PC-12: Auto anti-collision across Current section group vs All section group + 50 mm failure!
    // Add a second part in the SAME R0 60x40 section group:
    ASSERT_TRUE(c->createStandardPart(r0Spec, &err)) << err.toStdString();
    const std::string pSame1 = c->layerProject().parts[1].id;
    const std::string pSame2 = c->layerProject().parts[2].id;
    const std::string pOther = c->layerProject().parts[0].id; // R5 60x40

    ContourVectorProfile params;
    params.followHeightMm = 1.0;
    params.allowanceMm = 1.0;
    params.deviationDistanceMm = 20.0;

    QStringList failedNames;
    ASSERT_TRUE(c->applyAutoAntiCollisionScope(params, false, &err, &failedNames)) << err.toStdString();
    EXPECT_TRUE(failedNames.isEmpty());
    // Current section group updated pSame1 & pSame2, left pOther untouched!
    for (const auto &lp : c->doc().library) {
        if (lp.id == pSame1 || lp.id == pSame2) {
            ASSERT_TRUE(lp.geometry.contourVectors.has_value());
            EXPECT_FALSE(lp.geometry.contourVectors->hasInterference);
            for (const auto &nd : lp.geometry.contourVectors->nodes)
                EXPECT_LT(std::abs(nd.axialTiltDeg), 1e-9);
        } else if (lp.id == pOther) {
            EXPECT_FALSE(lp.geometry.contourVectors.has_value());
        }
    }

    // All section group updates pOther too!
    ASSERT_TRUE(c->applyAutoAntiCollisionScope(params, true, &err, &failedNames)) << err.toStdString();
    for (const auto &lp : c->doc().library) {
        EXPECT_TRUE(lp.geometry.contourVectors.has_value());
    }

    // Impossible 50 mm allowance fails closed with failedNames populated and zero mutation!
    const auto snapBeforeFail = c->captureProject().project;
    ContourVectorProfile badParams = params;
    badParams.allowanceMm = 50.0;
    failedNames.clear();
    EXPECT_FALSE(c->applyAutoAntiCollisionScope(badParams, false, &err, &failedNames));
    EXPECT_FALSE(failedNames.isEmpty());
    EXPECT_EQ(c->captureProject().project, snapBeforeFail);

    // PC-13: Manual modify contour vector interactive canvas + 5-axis axial tilt fail-closed guard!
    PartCorrectionFlow flow(*c);
    ASSERT_TRUE(flow.begin(PartCorrectionOperation::ManualContourVector, &err)) << err.toStdString();
    PartCorrectionDialog vecDlg(flow, PartCorrectionOperation::ManualContourVector, &window);
    auto *confirmBtn = vecDlg.findChild<QPushButton *>("pcConfirm");
    auto *detectBtn = vecDlg.findChild<QPushButton *>("pcDetection");
    auto *restoreBtn = vecDlg.findChild<QPushButton *>("pcRestoreDefault");
    auto *axialSpin = vecDlg.findChild<QDoubleSpinBox *>("pcAxialTilt");
    ASSERT_NE(confirmBtn, nullptr);
    ASSERT_NE(detectBtn, nullptr);
    ASSERT_NE(restoreBtn, nullptr);
    ASSERT_NE(vecDlg.vectorCanvas(), nullptr);
    EXPECT_FALSE(confirmBtn->isEnabled());

    // Drag node, Shift+left add node, Shift+right remove node, then click Interference detection!
    const std::size_t baseNodes = vecDlg.vectorCanvas()->vectorProfile().nodes.size();
    vecDlg.vectorCanvas()->addNodeAtRatio(0.41, 90.0);
    EXPECT_EQ(vecDlg.vectorCanvas()->vectorProfile().nodes.size(), baseNodes + 1);
    vecDlg.vectorCanvas()->dragNodeAngle(0, 175.0);
    vecDlg.vectorCanvas()->removeNodeAt(3);
    EXPECT_EQ(vecDlg.vectorCanvas()->vectorProfile().nodes.size(), baseNodes);

    detectBtn->click();
    QApplication::processEvents();
    EXPECT_TRUE(confirmBtn->isEnabled());

    // Inject non-zero 5-axis axial tilt -> ADR-001 MUST immediately disable Confirm!
    if (axialSpin) {
        axialSpin->setValue(4.0);
        QApplication::processEvents();
        EXPECT_FALSE(confirmBtn->isEnabled());
        detectBtn->click();
        QApplication::processEvents();
        EXPECT_FALSE(confirmBtn->isEnabled());
        axialSpin->setValue(0.0);
    }
    restoreBtn->click();
    detectBtn->click();
    QApplication::processEvents();
    EXPECT_TRUE(confirmBtn->isEnabled());
    confirmBtn->click();
    QApplication::processEvents();

    // Core schema ADR-001 fail-closed check: non-zero axialTiltDeg in CamProject must throw CamProjectError!
    auto poisoned = c->captureProject().project;
    ASSERT_FALSE(poisoned.parts.empty());
    ContourVectorProfile badVp;
    badVp.nodes.push_back({0.25, 45.0, 3.5}); // Illegal 5-axis X-tilt!
    poisoned.parts.back().source.contourVectors = badVp;
    EXPECT_THROW(validateCamProject(poisoned), CamProjectError);
}

// 7. Milestone 3 Full Pipeline Composition: PC-01..13 + r60 Craft + 3-Cycle G3 .ltcp + Auto-Nest + Sort + 4-Axis G4 .ltcp
TEST(PartCorrectionClosureR61, EndToEnd_3CycleG3Ltcp_R60Craft_Nest_Sort_And_4AxisG4Export) {
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    io::QtAtomicFileStore store;

    DocumentController c;
    QString err;
    bool noOp = false;

    PartDrawSpec spec;
    spec.profile.type = ProfileType::Rectangular;
    spec.profile.width = 80.0;
    spec.profile.height = 50.0;
    spec.profile.cornerRadius = 5.0;
    spec.profile.wallThickness = 2.0;
    spec.profile.length = 260.0;
    ASSERT_TRUE(c.createStandardPart(spec, &err)) << err.toStdString();
    c.setPartDemand(c.layerWorkspace().partId, 2);

    // Add long hole (80x12), narrow slit (30x0.06), and regular hole (24x20)
    ASSERT_TRUE(c.applyTwoDEdits(
        c.layerWorkspace().partId,
        {makeRect2D(30.0, 15.0, 110.0, 27.0),
         makeRect2D(130.0, 20.0, 160.0, 20.06),
         makeRect2D(180.0, 15.0, 204.0, 35.0)},
        {}, &err)) << err.toStdString();

    // Apply PC-01 (R5 -> R3), PC-02 (Mirror YOZ), PC-04 (DrawText), PC-05 (WrappingLine), PC-09 (SplitLongHole), PC-10 (ReplaceAsLine), PC-12 (AutoAntiCollision)
    {
        PartCorrectionStep s1;
        s1.kind = PartCorrectionOpKind::RCornerAdjust;
        s1.targetCornerRadiusMm = 3.0;
        s1.nominalCornerRadiusMm = 5.0;
        ASSERT_TRUE(c.applyPartCorrectionToCurrentPart(s1, &err, &noOp)) << err.toStdString();
    }
    {
        PartCorrectionStep s2;
        s2.kind = PartCorrectionOpKind::MirrorYoz;
        ASSERT_TRUE(c.applyPartCorrectionToCurrentPart(s2, &err, &noOp)) << err.toStdString();
    }
    {
        PartCorrectionStep s4;
        s4.kind = PartCorrectionOpKind::DrawText;
        s4.fontFamily = "Arial";
        s4.text = "R61";
        s4.textHeightMm = 12.0;
        s4.layerId = layerId(1);
        s4.disruptText = false;
        s4.placementChart = {190.0, 120.0};
        s4.groupId = "txt_r61";
        s4.glyphContours = DocumentController::generateDrawTextGlyphContours(
            c.doc().profile, c.doc().seamAngle, "Arial", "R61", 12.0, layerId(1), false, s4.placementChart);
        ASSERT_TRUE(c.applyPartCorrectionToCurrentPart(s4, &err, &noOp)) << err.toStdString();
    }
    {
        PartCorrectionStep s5;
        s5.kind = PartCorrectionOpKind::WrappingLine;
        s5.startChart = {15.0, 10.0};
        s5.endChart = {245.0, 95.0};
        s5.layerId = layerId(1);
        ASSERT_TRUE(c.applyPartCorrectionToCurrentPart(s5, &err, &noOp)) << err.toStdString();
    }
    {
        PartCorrectionStep s9;
        s9.kind = PartCorrectionOpKind::SplitLongHole;
        s9.applyAll = true;
        s9.equalParts = true;
        s9.segmentLengthMm = 30.0;
        s9.toleranceMm = 0.1;
        ASSERT_TRUE(c.applyPartCorrectionToCurrentPart(s9, &err, &noOp)) << err.toStdString();
        EXPECT_FALSE(noOp);
    }
    {
        PartCorrectionStep s10;
        s10.kind = PartCorrectionOpKind::ReplaceAsLine;
        s10.maxWidthMm = 0.10;
        for (const auto &b : c.layerProject().parts.front().contours) {
            if (b.kind == ContourKind::Hole) s10.targetLocalIds.push_back(b.localId);
        }
        ASSERT_TRUE(c.applyPartCorrectionToCurrentPart(s10, &err, &noOp)) << err.toStdString();
        EXPECT_FALSE(noOp);
    }
    {
        ContourVectorProfile vp;
        vp.followHeightMm = 1.0;
        vp.allowanceMm = 1.0;
        vp.deviationDistanceMm = 20.0;
        ASSERT_TRUE(c.applyAutoAntiCollisionScope(vp, false, &err)) << err.toStdString();
    }

    // Apply Craft (Lead) on all eligible contours (including 12mm R61 text glyphs, split C-type holes & open lines)
    c.selectAllFeatures();
    {
        auto leadDraft = c.beginCraft(CraftOperation::Lead);
        leadDraft.request.cutoff = false;
        LeadIntent li;
        li.in.type = LeadType::Straight;
        li.in.length = 0.4;
        li.in.angle = 90.0;
        li.out.type = LeadType::None;
        leadDraft.request.settings = li;
        ASSERT_NO_THROW(c.commitCraft(leadDraft));
    }

    const std::size_t expectedContours = c.layerProject().parts.front().contours.size();
    const std::size_t expectedCorrections = c.doc().library.front().geometry.partCorrections.size();
    ASSERT_GE(expectedCorrections, 7u);

    // 3 full save/open .ltcp G3 cycles!
    for (int cycle = 1; cycle <= 3; ++cycle) {
        const QString g3Path = tempDir.filePath(QString("r61_cycle_%1.ltcp").arg(cycle));
        ASSERT_TRUE(c.saveProject(g3Path, store, &err)) << "Cycle " << cycle << " save: " << err.toStdString();

        DocumentController restored;
        ASSERT_TRUE(restored.openProject(g3Path, store, &err)) << "Cycle " << cycle << " open: " << err.toStdString();
        ASSERT_EQ(restored.layerProject().parts.size(), 1u);
        EXPECT_EQ(restored.layerProject().parts.front().contours.size(), expectedContours);
        EXPECT_EQ(restored.doc().library.front().geometry.partCorrections.size(), expectedCorrections);
        EXPECT_NEAR(restored.doc().profile.cornerRadius, 3.0, 1e-6);
        ASSERT_TRUE(restored.doc().library.front().geometry.nominalCornerRadiusMm.has_value());
        EXPECT_NEAR(*restored.doc().library.front().geometry.nominalCornerRadiusMm, 5.0, 1e-6);
        EXPECT_TRUE(restored.doc().library.front().geometry.contourVectors.has_value());

        // Feed restored back into c for next cycle!
        ASSERT_TRUE(c.openProject(g3Path, store, &err)) << err.toStdString();
    }

    // Auto-Nest -> Sort -> G4 .ltcp Job Export & Consumer Evaluation!
    ASSERT_TRUE(c.autoNest(NestScope::All, {}, 6000.0, 4.0, 10.0, &err)) << err.toStdString();
    ASSERT_EQ(c.layerProject().results.size(), 1u);
    const std::string resId = c.layerProject().results.front().id;

    ASSERT_TRUE(c.sortResultAlongY(resId, &err)) << err.toStdString();

    c.setLayerResultContext(resId);
    ASSERT_TRUE(c.compileCamPaths(c.layerProject().parts.front().id, &err)) << err.toStdString();

    const QString resQ = QString::fromStdString(resId);
    const auto prep = c.prepareJobExport(ResultScope::Current, resQ, {resQ}, &err);
    ASSERT_NE(prep, nullptr) << err.toStdString();

    const QString g4Path = tempDir.filePath("r61_job_g4.ltcp");
    ASSERT_TRUE(c.writeJobExport(prep, g4Path, store, &err).has_value()) << err.toStdString();

    const auto jobDoc = io::readCamJobFile(store, g4Path.toStdWString());
    ASSERT_FALSE(jobDoc.job.sources.empty());
    EXPECT_TRUE(jobDoc.job.sources.front().captured.contourVectors.has_value());

    const auto evaluated = evaluateCamJob(jobDoc.job, 500000);
    ASSERT_TRUE(evaluated.isOk()) << evaluated.error().path << ": " << evaluated.error().message;
    ASSERT_GT(evaluated.value().size(), 100u);

    for (const auto &pt : evaluated.value()) {
        EXPECT_TRUE(std::isfinite(pt.position.x) && std::isfinite(pt.position.y) && std::isfinite(pt.position.z));
        EXPECT_TRUE(std::isfinite(pt.normal.x) && std::isfinite(pt.normal.y) && std::isfinite(pt.normal.z));
        EXPECT_TRUE(std::isfinite(pt.aDeg));
        // ADR-001 4-axis horizontal normal law: |pt.normal.x| < 1e-9 on EVERY exported G4 point!
        EXPECT_LT(std::abs(pt.normal.x), 1e-9)
            << "ADR-001 violation on contour " << pt.contour.localId << " normal.x=" << pt.normal.x;
    }
}

// 8. Live-UI Fidelity Guard: DrawTextDialog canonical layerId ("L1".."L8"), 1366x768@125% bounds & zero text clipping
TEST(PartCorrectionClosureR61, DrawTextDialogCanonicalLayerIdAnd1366x768ZeroClippingBounds) {
    MainWindow window;
    window.resize(1366, 768);
    window.show();
    QApplication::processEvents();

    auto *c = window.findChild<DocumentController *>();
    auto *ribbon = window.findChild<RibbonToolbar *>();
    auto *partsList = window.findChild<PartsListWidget *>();
    ASSERT_NE(c, nullptr);
    ASSERT_NE(ribbon, nullptr);
    ASSERT_NE(partsList, nullptr);

    // Verify "Toolpath\nanti-collision" button width leaves positive padding on both sides
    auto *collisionBtn = ribbon->findChild<QToolButton *>("tool-collision");
    ASSERT_NE(collisionBtn, nullptr);
    QFont btnFont("Segoe UI");
    btnFont.setPixelSize(11);
    EXPECT_GT(collisionBtn->width() - 2, QFontMetrics(btnFont).horizontalAdvance("anti-collision"));

    // Create Rectangular R3 part and verify PartsListWidget card subtitle fits unclipped
    PartDrawSpec spec;
    spec.profile.type = ProfileType::Rectangular;
    spec.profile.width = 80.0;
    spec.profile.height = 40.0;
    spec.profile.cornerRadius = 3.0;
    spec.profile.wallThickness = 2.0;
    spec.profile.length = 200.0;
    QString err;
    ASSERT_TRUE(c->createStandardPart(spec, &err)) << err.toStdString();
    partsList->setDocument(c->doc());
    QApplication::processEvents();

    bool sawRectDesc = false;
    for (auto *row : partsList->findChildren<QWidget *>("partRow")) {
        for (auto *lbl : row->findChildren<QLabel *>()) {
            if (lbl->text().contains("Rectangle W80")) {
                sawRectDesc = true;
                EXPECT_LE(QFontMetrics(btnFont).horizontalAdvance(lbl->text()), 186)
                    << "Card subtitle risks clipping: " << lbl->text().toStdString();
            }
        }
    }
    EXPECT_TRUE(sawRectDesc);

    // Verify DrawTextDialog emits canonical "L1" (not "layer-1") and commits cleanly through controller
    PartCorrectionFlow flow(*c);
    ASSERT_TRUE(flow.begin(PartCorrectionOperation::DrawText, &err)) << err.toStdString();
    PartCorrectionDialog dtDlg(flow, PartCorrectionOperation::DrawText, &window);
    std::optional<DrawTextPlacementDraft> emittedDraft;
    QObject::connect(&dtDlg, &PartCorrectionDialog::drawTextPlacementRequested,
                     [&](const DrawTextPlacementDraft &d) { emittedDraft = d; });
    auto *txtEdit = dtDlg.findChild<QLineEdit *>("pcText");
    auto *disruptChk = dtDlg.findChild<QCheckBox *>("pcDisrupt");
    auto *confirmBtn = dtDlg.findChild<QPushButton *>("pcConfirm");
    ASSERT_NE(txtEdit, nullptr);
    ASSERT_NE(disruptChk, nullptr);
    ASSERT_NE(confirmBtn, nullptr);
    txtEdit->setText("D");
    disruptChk->setChecked(true);
    ASSERT_TRUE(confirmBtn->isEnabled());
    confirmBtn->click();
    ASSERT_TRUE(emittedDraft.has_value());
    EXPECT_EQ(emittedDraft->layerId, layerId(1));

    PartCorrectionStep step;
    step.kind = PartCorrectionOpKind::DrawText;
    step.fontFamily = emittedDraft->fontFamily.toStdString();
    step.text = emittedDraft->text.toStdString();
    step.textHeightMm = emittedDraft->heightMm;
    step.layerId = emittedDraft->layerId;
    step.disruptText = emittedDraft->disruptText;
    step.placementChart = {100.0, 40.0};
    step.glyphContours = DocumentController::generateDrawTextGlyphContours(
        c->doc().profile, c->doc().seamAngle, emittedDraft->fontFamily, emittedDraft->text,
        emittedDraft->heightMm, emittedDraft->layerId, emittedDraft->rotate90, step.placementChart);
    bool noOp = false;
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(step, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);

    // Verify ManualContourVector dialog fits inside 1366x768 @ 125% DPI work-area (<= 550 logical px incl. frame)
    PartCorrectionFlow vecFlow(*c);
    ASSERT_TRUE(vecFlow.begin(PartCorrectionOperation::ManualContourVector, &err)) << err.toStdString();
    PartCorrectionDialog vecDlg(vecFlow, PartCorrectionOperation::ManualContourVector, &window);
    EXPECT_LE(vecDlg.height(), 530);
    EXPECT_LE(vecDlg.width(), 760);
}

// 9. Reviewer Adversarial Regression Suite:
//    - PC-01 cumulative R5 -> R2 -> R0 -> PC-11 QuickSpecialToolpath (yellow 1_1..1_4 + magenta parent 1) -> Auto-Nest Common-Line -> G4
//    - PC-06 (Ctrl-reversed opposite winding) + Assign L3 + SP-01 Vertical -> PC-07 path-only merge -> 3-cycle .ltcp G3 + G4 vertical normal
//    - PC-07 closed-loop restoration on Open Profile (Channel web hole split & re-merge)
//    - PC-09 overlap scopes (Current Selected + Nest Checked, Part All + Nest All) with Locked Nest AND ResultMergeGroup + Undo/Redo + .ltcp G3
//    - QT-G10 Select Similar strict == 1 contour enablement (0 vs 1 vs 2+)
TEST(PartCorrectionClosureR61, ReviewAdversarial_PC01ToR0PC11_PC07G3G4LosslessOppositeDir_OpenLoopMerge_And_PC09OverlapMergeGroups) {
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    io::QtAtomicFileStore store;

    MainWindow window;
    window.resize(1366, 768);
    window.show();
    QApplication::processEvents();

    auto *c = window.findChild<DocumentController *>();
    auto *r = window.findChild<RibbonToolbar *>();
    auto *v = window.findChild<TubeViewerWidget *>();
    ASSERT_NE(c, nullptr);
    ASSERT_NE(r, nullptr);
    ASSERT_NE(v, nullptr);

    QString err;
    bool noOp = false;

    // -------------------------------------------------------------------------
    // Scenario A + E: PC-01 R5 -> R2 -> R0 -> PC-11 + QT-G10 (0 vs 1 vs 2+ sel)
    // -------------------------------------------------------------------------
    PartDrawSpec specA;
    specA.profile.type = ProfileType::Rectangular;
    specA.profile.width = 80.0;
    specA.profile.height = 40.0;
    specA.profile.cornerRadius = 5.0;
    specA.profile.wallThickness = 2.0;
    specA.profile.length = 200.0;
    ASSERT_TRUE(c->createStandardPart(specA, &err)) << err.toStdString();
    c->setPartDemand(c->layerWorkspace().partId, 2);
    ASSERT_TRUE(c->applyTwoDEdits(c->layerWorkspace().partId,
                                  {makeRect2D(60.0, 20.0, 80.0, 32.0),
                                   makeRect2D(120.0, 20.0, 140.0, 32.0)},
                                  {}, &err)) << err.toStdString();
    QApplication::processEvents();

    // QT-G10: 0 selected -> disabled; 1 selected -> enabled; 2 selected -> disabled
    c->clearSelection();
    QApplication::processEvents();
    ASSERT_NE(r->action("select-similar"), nullptr);
    EXPECT_FALSE(r->action("select-similar")->isEnabled());

    const int firstFid = c->doc().features.features.front().id;
    const int secondFid = c->doc().features.features.back().id;
    c->selectFeature(firstFid);
    QApplication::processEvents();
    EXPECT_TRUE(r->action("select-similar")->isEnabled());

    c->toggleFeature(secondFid);
    QApplication::processEvents();
    EXPECT_FALSE(r->action("select-similar")->isEnabled());

    // Direct jump R5 -> R0 (-5 mm > 3 mm) must no-op; cumulative R5 -> R2 -> R0 succeeds!
    PartCorrectionStep r0Direct;
    r0Direct.kind = PartCorrectionOpKind::RCornerAdjust;
    r0Direct.targetCornerRadiusMm = 0.0;
    r0Direct.nominalCornerRadiusMm = 5.0;
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(r0Direct, &err, &noOp)) << err.toStdString();
    EXPECT_TRUE(noOp);
    EXPECT_NEAR(c->doc().profile.cornerRadius, 5.0, 1e-6);

    PartCorrectionStep r2Step = r0Direct;
    r2Step.targetCornerRadiusMm = 2.0;
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(r2Step, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);
    EXPECT_NEAR(c->doc().profile.cornerRadius, 2.0, 1e-6);

    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(r0Direct, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);
    EXPECT_NEAR(c->doc().profile.cornerRadius, 0.0, 1e-6);
    ASSERT_TRUE(c->doc().library.back().geometry.nominalCornerRadiusMm.has_value());
    EXPECT_NEAR(*c->doc().library.back().geometry.nominalCornerRadiusMm, 5.0, 1e-6);

    // PC-11 on newly-stepped R0 part + verify parent serial (magenta when selected) & 4 yellow sublabels (#ffd800 when selected)
    PartCorrectionStep qs;
    qs.kind = PartCorrectionOpKind::QuickSpecialToolpath;
    std::string startCutoffLocalId;
    for (const auto &b : c->layerProject().parts.back().contours) {
        if (b.kind == ContourKind::Cutoff) {
            qs.targetLocalIds.push_back(b.localId);
            if (startCutoffLocalId.empty()) startCutoffLocalId = b.localId;
        }
    }
    ASSERT_FALSE(startCutoffLocalId.empty());
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(qs, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);
    ASSERT_TRUE(c->compileCamPaths(c->layerWorkspace().partId, &err)) << err.toStdString();
    c->selectFeature(std::stoi(startCutoffLocalId));
    window.refreshWave2BDiagnostic();
    QApplication::processEvents();

    auto *parentLbl = v->findChild<QLabel *>(QString("camSerial-%1").arg(QString::fromStdString(startCutoffLocalId)));
    auto *subLbl1 = v->findChild<QLabel *>(QString("camSerial-%1-1").arg(QString::fromStdString(startCutoffLocalId)));
    ASSERT_NE(parentLbl, nullptr);
    ASSERT_NE(subLbl1, nullptr);
    const QString parentCss = parentLbl->styleSheet();
    const QString subCss = subLbl1->styleSheet();
    EXPECT_TRUE(parentCss.contains("#A21CAF", Qt::CaseInsensitive) || parentCss.contains("#ff5aff", Qt::CaseInsensitive))
        << parentCss.toStdString();
    EXPECT_TRUE(subCss.contains("#B45309", Qt::CaseInsensitive) || subCss.contains("#ffd800", Qt::CaseInsensitive))
        << subCss.toStdString();

    // Auto-Nest with identicalCommonLine = true on R5->R0->PC-11 part and export G4!
    NestRequest commonNestReq;
    commonNestReq.scope = NestScope::Checked;
    commonNestReq.stockLengthMm = 6000.0;
    commonNestReq.gapMm = 0.0;
    commonNestReq.reservedTailMm = 10.0;
    commonNestReq.identicalCommonLine = true;
    const std::string r0Pid = c->layerWorkspace().partId;
    commonNestReq.parts.push_back({r0Pid, "PartR0", 200.0, 2, true, 6000.0, 10});
    commonNestReq.profilesByPart[r0Pid] = c->captureProject().project.parts.back().profile;
    commonNestReq.sourcePartsByPart[r0Pid] = c->captureProject().project.parts.back();
    ASSERT_TRUE(c->autoNest(commonNestReq, &err)) << err.toStdString();
    ASSERT_FALSE(c->layerProject().results.empty());
    EXPECT_TRUE(c->layerProject().results.back().placementItems.back().coEdgeWithPrev);

    // -------------------------------------------------------------------------
    // Scenario B: PC-06 (ctrlReverse opposite winding) + L3 + SP-01 -> PC-07 -> 3-cycle G3 + G4 normal
    // -------------------------------------------------------------------------
    ASSERT_TRUE(c->newProject(true, &err)) << err.toStdString();
    PartDrawSpec specB;
    specB.profile.type = ProfileType::Rectangular;
    specB.profile.width = 80.0;
    specB.profile.height = 40.0;
    specB.profile.cornerRadius = 4.0;
    specB.profile.wallThickness = 2.0;
    specB.profile.length = 200.0;
    ASSERT_TRUE(c->createStandardPart(specB, &err)) << err.toStdString();
    // Top face (+Y = +20 mm) rectangular hole -> vertical normal (0, +1, 0)
    // fw = 72, q = 2*pi = 6.283, fh = 32 -> Top face s in [116.566, 188.566]
    ASSERT_TRUE(c->applyTwoDEdits(c->layerWorkspace().partId,
                                  {makeRect2D(70.0, 140.0, 130.0, 164.0)}, {}, &err)) << err.toStdString();
    std::string topHoleId;
    for (const auto &b : c->layerProject().parts.back().contours) {
        if (b.kind == ContourKind::Hole) topHoleId = b.localId;
    }
    ASSERT_FALSE(topHoleId.empty());

    // Split hole with ctrlReverse = true so second half has opposite winding (A->B and C->B)!
    PartCorrectionStep segSplit;
    segSplit.kind = PartCorrectionOpKind::CurveSegment;
    segSplit.targetLocalId = topHoleId;
    segSplit.splitRatio = 0.5;
    segSplit.ctrlReverse = true;
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(segSplit, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);

    std::vector<std::string> openFragIds;
    for (const auto &b : c->layerProject().parts.back().contours) {
        if (b.kind == ContourKind::Hole && !b.closed) openFragIds.push_back(b.localId);
    }
    ASSERT_EQ(openFragIds.size(), 2u);

    // Assign first open fragment to L3 and apply SP-01 Vertical IntersectHole!
    c->selectFeature(std::stoi(openFragIds.front()));
    {
        auto ad = c->beginLayerAssign();
        ad.target = layerId(3);
        c->commitAssign(ad);
    }
    EXPECT_EQ(c->applyIntersectHole(IntersectHoleMode::Vertical).changed, 1u);

    // Merge opposite-winding fragments via PC-07 (Only merge the cutting path = ON)
    PartCorrectionStep mrg;
    mrg.kind = PartCorrectionOpKind::MergeConnectingLine;
    mrg.maxDistanceMm = 0.2;
    mrg.applyAll = true;
    mrg.onlyMergePath = true;
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(mrg, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);

    // Verify 3 full .ltcp G3 Save/Open cycles preserve BOTH :pclayer=L3 AND :pcinorm_v+!
    for (int cyc = 1; cyc <= 3; ++cyc) {
        const QString pth = tempDir.filePath(QString("pc07_sp01_cyc_%1.ltcp").arg(cyc));
        ASSERT_TRUE(c->saveProject(pth, store, &err)) << "Cycle " << cyc << " save: " << err.toStdString();
        ASSERT_TRUE(c->openProject(pth, store, &err)) << "Cycle " << cyc << " open: " << err.toStdString();
    }
    ASSERT_TRUE(c->compileCamPaths(c->layerWorkspace().partId, &err)) << err.toStdString();
    {
        const auto pres = c->camPathPresentation();
        ASSERT_NE(pres.scene, nullptr);
        bool sawL3AfterG3 = false;
        bool sawVertNormAfterG3 = false;
        for (const auto &seg : pres.scene->segments) {
            if (seg.rawReference) continue;
            if (seg.segmentLayerOverride == layerId(3)) sawL3AfterG3 = true;
            if (seg.displayNormalOverride.has_value() && std::abs(seg.displayNormalOverride->y) > 0.99)
                sawVertNormAfterG3 = true;
        }
        EXPECT_TRUE(sawL3AfterG3) << "PC-07 sub-span layer L3 lost on .ltcp G3 Save/Open!";
        EXPECT_TRUE(sawVertNormAfterG3) << "PC-07 SP-01 vertical normal lost on .ltcp G3 Save/Open!";
    }

    // Also verify G4 .ltcp export of PC-07 merged SP-01 sub-span emits exact vertical (0, +1, 0) normal!
    ASSERT_TRUE(c->autoNest(NestScope::All, {}, 6000.0, 2.0, 10.0, &err)) << err.toStdString();
    const QString bResQ = QString::fromStdString(c->layerProject().results.front().id);
    const auto prepB = c->prepareJobExport(ResultScope::Current, bResQ, {bResQ}, &err);
    ASSERT_NE(prepB, nullptr) << err.toStdString();
    const QString g4PathB = tempDir.filePath("pc07_sp01_g4.ltcp");
    ASSERT_TRUE(c->writeJobExport(prepB, g4PathB, store, &err).has_value()) << err.toStdString();
    const auto jobB = io::readCamJobFile(store, g4PathB.toStdWString());
    const auto evalB = evaluateCamJob(jobB.job, 500000);
    ASSERT_TRUE(evalB.isOk()) << evalB.error().message;
    bool sawG4VerticalHoleCut = false;
    for (const auto &pt : evalB.value()) {
        EXPECT_LT(std::abs(pt.normal.x), 1e-9);
        if (pt.contour.localId == openFragIds.front() && pt.role == CamPathRole::Cut && pt.normal.y > 0.999) {
            sawG4VerticalHoleCut = true;
        }
    }
    EXPECT_TRUE(sawG4VerticalHoleCut) << "G4 consumer failed to honor :pcinorm_v+ vertical chuck normal!";

    // -------------------------------------------------------------------------
    // Scenario C: PC-07 loop re-closure on Open Profile (Channel web hole)
    // -------------------------------------------------------------------------
    ASSERT_TRUE(c->newProject(true, &err)) << err.toStdString();
    PartDrawSpec chanSpec;
    chanSpec.profile.type = ProfileType::Channel;
    chanSpec.profile.width = 80.0;
    chanSpec.profile.height = 40.0;
    chanSpec.profile.wallThickness = 4.0;
    chanSpec.profile.webThickness = 4.0;
    chanSpec.profile.length = 200.0;
    ASSERT_TRUE(c->createStandardPart(chanSpec, &err)) << err.toStdString();
    // Web of Channel 80x40 lies in s in [40, 120]
    ASSERT_TRUE(c->applyTwoDEdits(c->layerWorkspace().partId,
                                  {makeRect2D(60.0, 65.0, 110.0, 95.0)}, {}, &err)) << err.toStdString();
    std::string chanHoleId;
    for (const auto &b : c->layerProject().parts.back().contours) {
        if (b.kind == ContourKind::Hole) chanHoleId = b.localId;
    }
    ASSERT_FALSE(chanHoleId.empty());
    PartCorrectionStep chanSplit;
    chanSplit.kind = PartCorrectionOpKind::CurveSegment;
    chanSplit.targetLocalId = chanHoleId;
    chanSplit.splitRatio = 0.5;
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(chanSplit, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);

    PartCorrectionStep chanMerge;
    chanMerge.kind = PartCorrectionOpKind::MergeConnectingLine;
    chanMerge.maxDistanceMm = 0.2;
    chanMerge.applyAll = true;
    chanMerge.onlyMergePath = false;
    ASSERT_TRUE(c->applyPartCorrectionToCurrentPart(chanMerge, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);
    int closedChanHoles = 0;
    for (const auto &b : c->layerProject().parts.back().contours) {
        if (b.kind == ContourKind::Hole && b.closed && !b.openCut) ++closedChanHoles;
    }
    EXPECT_EQ(closedChanHoles, 1) << "Open-profile Channel hole failed to re-close on PC-07 merge!";

    // -------------------------------------------------------------------------
    // Scenario D: PC-09 Overlap Scopes + Locked Nest + ResultMergeGroup + Undo/Redo + G3
    // -------------------------------------------------------------------------
    ASSERT_TRUE(c->newProject(true, &err)) << err.toStdString();
    PartDrawSpec specD;
    specD.profile.type = ProfileType::Rectangular;
    specD.profile.width = 80.0;
    specD.profile.height = 40.0;
    specD.profile.cornerRadius = 4.0;
    specD.profile.wallThickness = 2.0;
    specD.profile.length = 200.0;
    ASSERT_TRUE(c->createStandardPart(specD, &err)) << err.toStdString();
    const std::string pidD = c->layerWorkspace().partId;
    c->setPartDemand(pidD, 4);
    // Add TWO long holes H1 & H2 on P1
    ASSERT_TRUE(c->applyTwoDEdits(pidD,
                                  {makeRect2D(25.0, 12.0, 105.0, 22.0),
                                   makeRect2D(115.0, 12.0, 185.0, 22.0)},
                                  {}, &err)) << err.toStdString();
    std::vector<std::string> dHoles;
    for (const auto &b : c->layerProject().parts.back().contours) {
        if (b.kind == ContourKind::Hole) dHoles.push_back(b.localId);
    }
    ASSERT_EQ(dHoles.size(), 2u);

    // Create 2 manual stocks of 500 mm (2 placements each): Lock Nest 1, Merge placements on Nest 2!
    ASSERT_TRUE(c->createManualStock(pidD, 500.0, 2.0, 10.0, &err, 1)) << err.toStdString();
    const std::string nest1Id = c->layerProject().results.back().id;
    ASSERT_TRUE(c->placeManualResult(nest1Id, pidD, &err)) << err.toStdString();
    ASSERT_TRUE(c->placeManualResult(nest1Id, pidD, &err)) << err.toStdString();
    ASSERT_TRUE(c->setResultLocked(nest1Id, true, &err)) << err.toStdString();

    ASSERT_TRUE(c->createManualStock(pidD, 500.0, 2.0, 10.0, &err, 1)) << err.toStdString();
    const std::string nest2Id = c->layerProject().results.back().id;
    ASSERT_TRUE(c->placeManualResult(nest2Id, pidD, &err)) << err.toStdString();
    ASSERT_TRUE(c->placeManualResult(nest2Id, pidD, &err)) << err.toStdString();
    {
        const auto &r2 = c->layerProject().results.back();
        const auto mDraft = c->prepareManualMerge(nest2Id, {r2.placementItems[0].id, r2.placementItems[1].id}, &err);
        ASSERT_TRUE(mDraft.has_value()) << err.toStdString();
        ASSERT_TRUE(c->commitManualMerge(*mDraft, &err)) << err.toStdString();
        EXPECT_EQ(c->layerProject().results.back().mergeGroups.size(), 1u);
    }

    // D1: Current displayed = Selected (H1 only) + Nest list = Checked (Nest1 locked) -> Nest2 keeps MergeGroup unsplit!
    c->setLayerPartContext();
    c->selectFeature(std::stoi(dHoles[0]));
    DocumentController::SplitLongHoleScopeRequest reqD1;
    reqD1.applyCurrentDisplayed = true;
    reqD1.currentAll = false;
    reqD1.applyPartList = false;
    reqD1.applyNestList = true;
    reqD1.nestListAll = false;
    reqD1.checkedResultIds = {nest1Id};
    reqD1.equalParts = true;
    reqD1.segmentLengthMm = 30.0;
    reqD1.toleranceMm = 0.1;
    ASSERT_TRUE(c->applySplitLongHoleScopes(reqD1, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);
    EXPECT_TRUE(c->layerProject().results[0].locked);
    EXPECT_EQ(c->layerProject().results[1].mergeGroups.size(), 1u);

    // Undo D1 cleanly, then run D2: Part list = All + Nest list = All simultaneously across Locked + Merged Nests!
    ASSERT_TRUE(c->undo(&err)) << err.toStdString();
    EXPECT_EQ(c->layerProject().results[1].mergeGroups.size(), 1u);

    DocumentController::SplitLongHoleScopeRequest reqD2;
    reqD2.applyCurrentDisplayed = false;
    reqD2.applyPartList = true;
    reqD2.partListAll = true;
    reqD2.applyNestList = true;
    reqD2.nestListAll = true;
    reqD2.equalParts = true;
    reqD2.segmentLengthMm = 30.0;
    reqD2.toleranceMm = 0.1;
    ASSERT_TRUE(c->applySplitLongHoleScopes(reqD2, &err, &noOp)) << err.toStdString();
    EXPECT_FALSE(noOp);
    EXPECT_TRUE(c->layerProject().results[0].locked);

    const QString dPath = tempDir.filePath("pc09_all_overlap.ltcp");
    ASSERT_TRUE(c->saveProject(dPath, store, &err)) << err.toStdString();
    ASSERT_TRUE(c->openProject(dPath, store, &err)) << err.toStdString();
    EXPECT_TRUE(c->layerProject().results[0].locked);
}
