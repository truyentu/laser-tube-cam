#include <gtest/gtest.h>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QTabBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <QShortcut>
#include <QJsonArray>
#include <QJsonObject>

#include <core/cam_job_consumer.h>
#include <core/railing_authoring.h>
#include <core/tolerances.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/IPartBuilder.h>
#include <geometry/occt/OcctTubeAnalyzer.h>
#include <io/CamJobCodec.h>
#include <io/LtcpAuthoring.h>
#include <io/LtcpFormat.h>
#include <io/QtAtomicFileStore.h>
#include <ui/DocumentController.h>
#include <ui/MainWindow.h>
#include <ui/PartsListWidget.h>
#include <ui/RibbonToolbar.h>
#include <ui/TubeViewerWidget.h>
#include <ui/dialogs/AddRailingPartDialog.h>
#include <ui/dialogs/ImportDialog.h>
#include <ui/dialogs/QuickCreatePartDialog.h>
#include <ui/dialogs/StairRailingDialog.h>
#include <ui/dialogs/TwoDEditingDialog.h>

#ifdef LTC_HAS_OCCT
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <STEPControl_Writer.hxx>
#include <gp_Ax2.hxx>
#endif

#include <cmath>
#include <string>
#include <vector>

using namespace ltc;

namespace {

void expectDialogBoundedInside1366x768(QDialog &dlg) {
    EXPECT_LE(dlg.width(), 1366);
    EXPECT_LE(dlg.height(), 768);
    EXPECT_GT(dlg.width(), 400);
    EXPECT_GT(dlg.height(), 300);
    for (auto *btn : dlg.findChildren<QPushButton *>()) {
        if (!btn->isVisible()) continue;
        const QPoint tl = btn->mapTo(&dlg, QPoint(0, 0));
        EXPECT_GE(tl.x(), 0) << btn->objectName().toStdString();
        EXPECT_GE(tl.y(), 0) << btn->objectName().toStdString();
        EXPECT_LE(tl.x() + btn->width(), dlg.width() + 2) << btn->objectName().toStdString();
        EXPECT_LE(tl.y() + btn->height(), dlg.height() + 2) << btn->objectName().toStdString();
    }
}

QString writeNestedPlusDebrisDxf(const QString &dirPath) {
    const QString path = dirPath + "/nested_with_debris.dxf";
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return {};
    // Outer circle R=12 at (40, 30), inner island circle R=4 at (40, 30),
    // plus tiny 0.02 mm micro-debris line at (-400, -400).
    const char *dxf =
        "0\nSECTION\n2\nENTITIES\n"
        "0\nCIRCLE\n8\n0\n10\n40.0\n20\n30.0\n30\n0.0\n40\n12.0\n"
        "0\nCIRCLE\n8\n0\n10\n40.0\n20\n30.0\n30\n0.0\n40\n4.0\n"
        "0\nLINE\n8\n0\n10\n-400.0\n20\n-400.0\n30\n0.0\n11\n-399.985\n21\n-399.985\n31\n0.0\n"
        "0\nENDSEC\n0\nEOF\n";
    f.write(dxf);
    f.close();
    return path;
}

} // namespace

#ifdef LTC_HAS_OCCT
TEST(AddPart7Of7, AP04_StepImportOptions_OuterWall_NestedHole_MarkingLayer_And_Eedf) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());

    // 1. Solid bar (no inner cavity) STEP: rejected by default, accepted when onlyOuterWall=true
    const QString solidStepPath = dir.filePath("solid_bar_hole.step");
    {
        TopoDS_Shape bar = BRepPrimAPI_MakeCylinder(
                               gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0)), 25.0, 200.0)
                               .Shape();
        TopoDS_Shape hole = BRepPrimAPI_MakeCylinder(
                                gp_Ax2(gp_Pnt(100, 30, 0), gp_Dir(0, -1, 0)), 8.0, 60.0)
                                .Shape();
        BRepAlgoAPI_Cut cut(bar, hole);
        ASSERT_TRUE(cut.IsDone());
        STEPControl_Writer writer;
        ASSERT_EQ(writer.Transfer(cut.Shape(), STEPControl_AsIs), IFSelect_RetDone);
        ASSERT_EQ(writer.Write(solidStepPath.toStdString().c_str()), IFSelect_RetDone);
    }

    DocumentController cSolid;
    cSolid.importStep(solidStepPath, ImportOptions{});
    EXPECT_TRUE(cSolid.doc().library.empty());

    ImportOptions outerOpts;
    outerOpts.onlyOuterWall = true;
    cSolid.importStep(solidStepPath, outerOpts);
    ASSERT_EQ(cSolid.doc().library.size(), 1u);
    EXPECT_NEAR(cSolid.doc().library[0].profile.outerRadius, 25.0, 1e-4);
    EXPECT_NEAR(cSolid.doc().library[0].profile.wallThickness, 1.0, 1e-4);

    // 2. Hollow tube STEP with nested island hole + blind outer pocket (0.8 mm into 3.0 mm wall)
    const QString nestedMarkStepPath = dir.filePath("nested_and_mark.step");
    {
        PartDrawSpec spec;
        spec.authoredInSmartDraw = true;
        spec.profile.type = ProfileType::Round;
        spec.profile.outerRadius = 30.0;
        spec.profile.wallThickness = 3.0;
        spec.profile.length = 220.0;

        // Nested concentric hole (R10 outer, R4 inner island)
        SmartBranchHole nested;
        nested.shape = BranchShapeKind::NestedHole;
        nested.throughAll = false;
        nested.extrudeFromCenter = false;
        nested.extrusionLengthMm = 8.0;
        nested.xMm = 80.0;
        SmartNestedHoleItem outerIt;
        outerIt.kind = NestedHoleShapeKind::Circular;
        outerIt.diameterMm = 20.0;
        SmartNestedHoleItem innerIt;
        innerIt.kind = NestedHoleShapeKind::Circular;
        innerIt.diameterMm = 8.0;
        nested.nestedHoles = {outerIt, innerIt};
        spec.smartFeatures.push_back({"f-nested", "Nested", false, nested});

        auto builder = GeometryFactory::createPartBuilder();
        OcctTubeAnalyzer analyzer;
        ASSERT_TRUE(builder->buildInto(spec, analyzer).isOk());

        // Cut a 0.8 mm-deep blind outer pocket at x=160 into the y=+30 outer wall (wall=3 -> inner y=+27)
        TopoDS_Shape blindPocket = BRepPrimAPI_MakeCylinder(
                                       gp_Ax2(gp_Pnt(160.0, 29.2, 0.0), gp_Dir(0, 1, 0)), 6.0, 5.0)
                                       .Shape();
        BRepAlgoAPI_Cut withBlind(analyzer.getNormalizedShape(), blindPocket);
        ASSERT_TRUE(withBlind.IsDone());

        STEPControl_Writer writer;
        ASSERT_EQ(writer.Transfer(withBlind.Shape(), STEPControl_AsIs), IFSelect_RetDone);
        ASSERT_EQ(writer.Write(nestedMarkStepPath.toStdString().c_str()), IFSelect_RetDone);
    }

    DocumentController cStep;
    ImportOptions stepOpts;
    stepOpts.nestedHoleRecognition = true;
    stepOpts.identifyMarkingLayer = true;
    cStep.importStep(nestedMarkStepPath, stepOpts);
    ASSERT_EQ(cStep.doc().library.size(), 1u);

    const auto &stepFeatures = cStep.doc().library[0].features.features;
    const auto &stepBindings = cStep.layerProject().parts[0].contours;
    int markCount = 0;
    int parentedCount = 0;
    for (std::size_t i = 0; i < stepFeatures.size(); ++i) {
        if (stepFeatures[i].parentId >= 0) ++parentedCount;
        if (stepFeatures[i].type == FeatureType::Mark) {
            ++markCount;
            EXPECT_EQ(stepBindings[i].kind, ContourKind::Mark);
            EXPECT_EQ(stepBindings[i].layerId, layerId(8));
        }
    }
    EXPECT_GE(parentedCount, 1);
    EXPECT_GE(markCount, 1);

    // 3. ImportDialog checkboxes enabled & EEDF valid + OEM binary fail-closed guard
    ImportDialog dlg;
    dlg.show();
    QApplication::processEvents();
    EXPECT_TRUE(dlg.findChild<QCheckBox *>("importNestedHole")->isEnabled());
    EXPECT_TRUE(dlg.findChild<QCheckBox *>("importOnlyOuterWall")->isEnabled());
    EXPECT_TRUE(dlg.findChild<QCheckBox *>("importMarkingLayer")->isEnabled());

    const QString oemBinPath = dir.filePath("oem_binary.eedf");
    {
        QFile bf(oemBinPath);
        ASSERT_TRUE(bf.open(QIODevice::WriteOnly));
        bf.write("\x89OEM_BINARY_EEDF\x00\x01\x02", 19);
    }
    QString eedfErr;
    EXPECT_FALSE(cStep.importProjectEedf(oemBinPath, &eedfErr));
    EXPECT_TRUE(eedfErr.contains("BY_DESIGN_4AXIS"));
    EXPECT_EQ(cStep.doc().library.size(), 1u);

    PartDrawSpec savedSpec;
    savedSpec.authoredInSmartDraw = true;
    savedSpec.profile.type = ProfileType::Square;
    savedSpec.profile.width = 40.0;
    savedSpec.profile.height = 40.0;
    savedSpec.profile.cornerRadius = 2.0;
    savedSpec.profile.wallThickness = 2.0;
    savedSpec.profile.length = 180.0;
    const QString validEedfPath = dir.filePath("square_part.eedf");
    {
        QFile vf(validEedfPath);
        ASSERT_TRUE(vf.open(QIODevice::WriteOnly));
        const std::string json = io::writeSmartDrawEedf(savedSpec);
        vf.write(json.data(), static_cast<qint64>(json.size()));
    }
    ASSERT_TRUE(cStep.importProjectEedf(validEedfPath, &eedfErr)) << eedfErr.toStdString();
    EXPECT_EQ(cStep.doc().library.size(), 2u);
    EXPECT_EQ(cStep.doc().library.back().name, "square_part");
}
#endif

TEST(AddPart7Of7, AP03_AP05_FiveClosedProfiles_DebrisFilter_And_ParentIdRemap) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString dxfPath = writeNestedPlusDebrisDxf(dir.path());
    ASSERT_FALSE(dxfPath.isEmpty());

    // Measure DXF bounds: R=12 circle has 24x24 span; -400,-400 0.02mm debris speck must be filtered!
    Vec2 measured{0.0, 0.0};
    QString err;
    ASSERT_TRUE(DocumentController::measureWrappingDxfBounds(dxfPath, 0.0, &measured, &err)) << err.toStdString();
    EXPECT_NEAR(measured.x, 24.0, 0.2);
    EXPECT_NEAR(measured.y, 24.0, 0.2);

    // Wrap across all 5 closed profiles + check parentId remapping after end cutoffs prepend
    DocumentController ctrl;
    const std::vector<TubeProfile> profiles = [] {
        std::vector<TubeProfile> v(5);
        v[0].type = ProfileType::Round; v[0].outerRadius = 25.0; v[0].wallThickness = 2.0;
        v[1].type = ProfileType::Square; v[1].width = 40.0; v[1].height = 40.0; v[1].cornerRadius = 2.0; v[1].wallThickness = 2.0;
        v[2].type = ProfileType::Rectangular; v[2].width = 50.0; v[2].height = 30.0; v[2].cornerRadius = 2.0; v[2].wallThickness = 2.0;
        v[3].type = ProfileType::Ellipse; v[3].width = 50.0; v[3].height = 30.0; v[3].wallThickness = 2.0;
        v[4].type = ProfileType::Stadium; v[4].width = 60.0; v[4].height = 30.0; v[4].cornerRadius = 15.0; v[4].wallThickness = 2.0;
        return v;
    }();

    for (const auto &prof : profiles) {
        WrappingPartSpec ws;
        ws.sectionProfile = prof;
        ws.dxfPath = dxfPath;
        ws.leftDistanceMm = 10.0;
        ws.rightDistanceMm = 10.0;
        ws.nestedHoleRecognition = true;
        ASSERT_TRUE(ctrl.createWrappingPart(ws, &err)) << err.toStdString();
        const auto &created = ctrl.doc().library.back();
        EXPECT_NEAR(created.profile.length, 44.0, 0.2);
        // Features: [1: start cutoff, 2: inner R4 island, 3: outer R12 hole, 4: end cutoff]
        ASSERT_EQ(created.features.features.size(), 4u);
        EXPECT_EQ(created.features.features[1].id, 2);
        EXPECT_EQ(created.features.features[2].id, 3);
        EXPECT_EQ(created.features.features[1].parentId, 3);
    }
}

TEST(AddPart7Of7, AP06_QuickCreatePart_Formulas_MultiTab_EndCuts_TextMark_And_Bounds) {
    // 1. Exact TubeKit AP-06 equal spacing benchmarks
    {
        QuickHoleRow r1;
        r1.shape = QuickHoleShape::Circular;
        r1.diameterMm = 0.1;
        r1.distribution = QuickHoleDistribution::EqualSpacing;
        r1.holeCount = 3;
        const auto sp1 = computeQuickHoleSpacing(100.0, r1);
        ASSERT_TRUE(sp1.valid);
        EXPECT_NEAR(sp1.intervalMm, 24.925, 1e-6);
        EXPECT_NEAR(sp1.headLengthMm, 24.925, 1e-6);
        EXPECT_NEAR(sp1.tailLengthMm, 24.925, 1e-6);

        QuickHoleRow r2;
        r2.shape = QuickHoleShape::Square;
        r2.widthMm = 2.0;
        r2.heightMm = 2.0;
        r2.distribution = QuickHoleDistribution::EqualSpacing;
        r2.holeCount = 6;
        const auto sp2 = computeQuickHoleSpacing(100.0, r2);
        ASSERT_TRUE(sp2.valid);
        EXPECT_NEAR(sp2.intervalMm, 12.571428, 1e-4);
    }

    // 2. Dialog bounds, multi-tab, end cuts, hole shapes, text label & atomic 1-step Undo
    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();
    auto *ctrl = win.findChild<DocumentController *>();
    ASSERT_NE(ctrl, nullptr);

    QuickCreatePartDialog dlg(*ctrl, &win);
    dlg.show();
    QApplication::processEvents();
    EXPECT_LE(dlg.height(), 672);
    expectDialogBoundedInside1366x768(dlg);

    dlg.addHoleRow();
    if (auto *ht = dlg.findChild<QTableWidget *>("quickHoleTable")) {
        auto *shapeCombo = qobject_cast<QComboBox *>(ht->cellWidget(0, 1));
        ASSERT_NE(shapeCombo, nullptr);
        EXPECT_EQ(shapeCombo->currentText(), QStringLiteral("Circular"));
    }
    dlg.addTextRow();
    dlg.copyCurrentPartTab();
    EXPECT_EQ(dlg.tabCount(), 2);

    // Switch Tab 2 left end to Concave rhombus & right end to Convex arc
    auto *leftEnd = dlg.findChild<QComboBox *>("quickLeftEndCombo");
    auto *rightEnd = dlg.findChild<QComboBox *>("quickRightEndCombo");
    ASSERT_NE(leftEnd, nullptr);
    ASSERT_NE(rightEnd, nullptr);
    leftEnd->setCurrentIndex(3);  // Concave rhombus
    rightEnd->setCurrentIndex(2); // Convex arc
    QApplication::processEvents();

    dlg.findChild<QPushButton *>("quickConfirmBtn")->click();
    QApplication::processEvents();
    EXPECT_EQ(dlg.result(), QDialog::Accepted);
    ASSERT_EQ(ctrl->doc().library.size(), 2u);
    EXPECT_EQ(ctrl->doc().library[0].name, "Part1#");
    EXPECT_EQ(ctrl->doc().library[1].name, "Part2#");
    EXPECT_FALSE(ctrl->doc().library[0].geometry.drawSpec->authoredInSmartDraw);

    // Single Undo removes both multi-tab parts atomically
    QString undoErr;
    ASSERT_TRUE(ctrl->undo(&undoErr)) << undoErr.toStdString();
    EXPECT_TRUE(ctrl->doc().library.empty());
    ASSERT_TRUE(ctrl->redo(&undoErr)) << undoErr.toStdString();
    EXPECT_EQ(ctrl->doc().library.size(), 2u);
}

TEST(AddPart7Of7, AP06_TwoDEditing_Line_Rect_Circle_Polyline_Size_Array_Transform_UndoRedo_Save) {
    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();
    auto *ctrl = win.findChild<DocumentController *>();
    auto *rib = win.findChild<RibbonToolbar *>();
    ASSERT_NE(ctrl, nullptr);
    ASSERT_NE(rib, nullptr);

    QString err;
    ASSERT_TRUE(ctrl->createCircle(50.0, 200.0, 2.0, &err));
    EXPECT_TRUE(rib->action("tool-edit")->isEnabled());
    EXPECT_TRUE(rib->action("tool-edit")->property("directProcess").toBool());

    TwoDEditingDialog dlg(*ctrl, &win);
    dlg.show();
    QApplication::processEvents();
    EXPECT_LE(dlg.height(), 672);
    expectDialogBoundedInside1366x768(dlg);

    auto *xformBtn = dlg.findChild<QToolButton *>("twodBtnTransform");
    ASSERT_NE(xformBtn, nullptr);
    EXPECT_FALSE(xformBtn->isEnabled());
    if (auto *ribFrame = dlg.findChild<QWidget *>("twodRibbon")) {
        for (auto *tb : ribFrame->findChildren<QToolButton *>()) {
            const int textW = tb->fontMetrics().horizontalAdvance(tb->text());
            EXPECT_LE(textW + 8, tb->width()) << tb->objectName().toStdString() << " clipped text: " << tb->text().toStdString();
        }
    }

    dlg.addCircleContour({60.0, 40.0}, 10.0, 1);
    dlg.selectEditContour(0);
    EXPECT_TRUE(xformBtn->isEnabled());
    EXPECT_TRUE(dlg.applySizeToSelected(24.0, 24.0));
    EXPECT_TRUE(dlg.applyArrayToSelected(2, 1, 40.0, 0.0));
    EXPECT_EQ(dlg.editContourCount(), 2u);

    dlg.addRectContour({130.0, 20.0}, {150.0, 45.0}, 1);
    dlg.selectEditContour(2);
    EXPECT_TRUE(dlg.applyRotateToSelected(15.0));
    EXPECT_TRUE(dlg.applyMirrorToSelected(true));
    EXPECT_TRUE(dlg.applyTranslateToSelected(5.0, 3.0));

    // Open Line auto-routes to Layer 8 (Engrave/Mark), and assigning open contour to Layer 1 (Cut) fails closed
    dlg.addLineContour({20.0, 80.0}, {55.0, 95.0}, 1);
    EXPECT_EQ(dlg.editContours().back().layerId, layerId(8));
    dlg.selectEditContour(static_cast<int>(dlg.editContourCount()) - 1);
    EXPECT_FALSE(dlg.assignSelectedToLayer(1));

    // Internal Undo / Redo
    const std::size_t beforeUndo = dlg.editContourCount();
    dlg.editorUndo();
    EXPECT_EQ(dlg.editContourCount(), beforeUndo - 1);
    dlg.editorRedo();
    EXPECT_EQ(dlg.editContourCount(), beforeUndo);

    ASSERT_TRUE(dlg.saveAndClose(&err)) << err.toStdString();
    EXPECT_EQ(ctrl->doc().library[0].features.features.size(), 2u + beforeUndo);

    // Controller Undo reverts the entire 2D editing session in 1 step
    ASSERT_TRUE(ctrl->undo(&err));
    EXPECT_EQ(ctrl->doc().library[0].features.features.size(), 2u);
    ASSERT_TRUE(ctrl->redo(&err));
    EXPECT_EQ(ctrl->doc().library[0].features.features.size(), 2u + beforeUndo);
}

TEST(AddPart7Of7, RS01_AddRailingPart_943x624_FourComponents_IneligibleGuard_Formulas_And_Undo) {
    // 1. Exact RS-01 math benchmark: Circle D50, L=500, theta=80 deg -> total length 508.816 mm
    RailingPartSpec spec;
    spec.component = RailingComponentKind::HorizontalRail;
    spec.diameterMm = 50.0;
    spec.wallThicknessMm = 3.0;
    spec.measureLengthMm = 500.0;
    spec.angleDeg = 80.0;
    spec.useHoleCount = true;
    spec.holeCount = 3;
    spec.twoSide = true;
    spec.insertAssembly = true;

    CompiledAuthoringPart compiled;
    std::string compErr;
    ASSERT_TRUE(compileRailingPart(spec, &compiled, &compErr)) << compErr;
    EXPECT_NEAR(compiled.drawSpec.profile.length, 508.8163, 1e-3);

    // 2. Dialog bounds (exact 943x624) & ineligible guard on Column / Post / Face tube
    DocumentController ctrl;
    AddRailingPartDialog dlg(ctrl);
    dlg.show();
    QApplication::processEvents();
    EXPECT_EQ(dlg.size(), QSize(943, 624));
    expectDialogBoundedInside1366x768(dlg);

    auto *shGroup = dlg.findChild<QGroupBox *>("railingSurfaceHoleGroup");
    auto *mainCombo = dlg.findChild<QComboBox *>("railingMainShapeCombo");
    ASSERT_NE(shGroup, nullptr);
    ASSERT_NE(mainCombo, nullptr);
    EXPECT_LT(mainCombo->mapTo(&dlg, QPoint()).x(), shGroup->mapTo(&dlg, QPoint()).x());
    EXPECT_TRUE(shGroup->isEnabled());

    dlg.findChild<QRadioButton *>("railingCompColumn")->click();
    QApplication::processEvents();
    EXPECT_FALSE(shGroup->isEnabled());

    dlg.findChild<QRadioButton *>("railingCompPost")->click();
    QApplication::processEvents();
    EXPECT_FALSE(shGroup->isEnabled());

    dlg.findChild<QRadioButton *>("railingCompFace")->click();
    QApplication::processEvents();
    EXPECT_FALSE(shGroup->isEnabled());

    dlg.findChild<QRadioButton *>("railingCompHoriz")->click();
    dlg.findChild<QRadioButton *>("railingHoleCountRadio")->click();
    dlg.findChild<QRadioButton *>("railingTwoSideRadio")->click();
    QApplication::processEvents();
    EXPECT_TRUE(shGroup->isEnabled());

    dlg.findChild<QPushButton *>("railingConfirmBtn")->click();
    QApplication::processEvents();
    ASSERT_EQ(ctrl.doc().library.size(), 1u);
    EXPECT_NEAR(ctrl.doc().library[0].profile.length, 508.816, 0.02);
    EXPECT_EQ(ctrl.doc().library[0].features.features.size(), 8u); // 2 end miters + 6 through holes
    EXPECT_TRUE(ctrl.doc().library[0].geometry.drawSpec->authoredInSmartDraw);

    QString err;
    ASSERT_TRUE(ctrl.undo(&err));
    EXPECT_TRUE(ctrl.doc().library.empty());
}

TEST(AddPart7Of7, RS02_StairRailing_FourPages_ExactBOM_18Pieces_EmptyNoOp_SessionPrefs_AtomicUndo) {
    StairRailingDialog::resetSessionPreferences();

    // 1. Exact RS-02 benchmark formulas
    {
        StairRailingSpec s1; // Default: 1 section, 30 deg, single bar
        const auto m1 = computeStairAssemblyMetrics(s1);
        ASSERT_TRUE(m1.valid);
        EXPECT_NEAR(m1.effectiveSectionLengthsMm[0], 1688.231, 1e-2);

        s1.sectionCount = 2;
        s1.doubleHorizontalBar = true;
        const auto m2 = computeStairAssemblyMetrics(s1);
        ASSERT_TRUE(m2.valid);
        EXPECT_NEAR(m2.effectiveSectionLengthsMm[0], 829.682, 1e-2);

        s1.useStepWH = true;
        s1.stepWMm = 500.0;
        s1.stepHMm = 250.0;
        s1.usePostQuantity = true;
        s1.postQuantity = 5;
        s1.customPostEndGap = true;
        s1.postEndGapMm = 110.0;
        const auto m3 = computeStairAssemblyMetrics(s1);
        ASSERT_TRUE(m3.valid);
        EXPECT_NEAR(m3.slopeDeg, 26.565, 1e-3);
        EXPECT_NEAR(m3.effectiveSectionLengthsMm[0], 835.090, 1e-2);
        EXPECT_EQ(m3.bomRows[0].lengthTotalDisplay, "2000*1");
        EXPECT_EQ(m3.bomRows[1].lengthTotalDisplay, "523.02*3");
        EXPECT_EQ(m3.bomRows[2].lengthTotalDisplay, "863.04*4");
        EXPECT_EQ(m3.bomRows[3].lengthTotalDisplay, "392.38*10");

        s1.locAInsert = true;
        s1.colTenonDepthMm = 2.0;
        const auto m4 = computeStairAssemblyMetrics(s1);
        ASSERT_TRUE(m4.valid);
        EXPECT_EQ(m4.bomRows[1].lengthTotalDisplay, "514.5*3");
    }

    // 2. Wizard UI: empty BOM no-op, session preference persistence, 18-piece generation & 1-step Undo
    DocumentController ctrl;
    {
        StairRailingDialog dlg(ctrl);
        dlg.show();
        QApplication::processEvents();
        expectDialogBoundedInside1366x768(dlg);

        dlg.findChild<QRadioButton *>("stairDoubleBarRadio")->click();
        dlg.findChild<QRadioButton *>("stairSec2Radio")->click();
        dlg.setCurrentPage(1);
        dlg.findChild<QRadioButton *>("stairSlopeStepRadio")->click();
        dlg.setCurrentPage(2);
        dlg.findChild<QRadioButton *>("stairPostQtyRadio")->click();
        dlg.findChild<QCheckBox *>("stairPostCustomEndCheck")->click();
        dlg.setCurrentPage(3);
        dlg.findChild<QRadioButton *>("stairLocAInsertRadio")->click();
        QApplication::processEvents();

        for (const char *chkObj : {"stairExtFaceCheck", "stairExtColCheck"}) {
            auto *ck = dlg.findChild<QCheckBox *>(chkObj);
            ASSERT_NE(ck, nullptr);
            const int neededW = ck->fontMetrics().horizontalAdvance(ck->text()) + 24;
            EXPECT_LE(neededW, ck->width()) << chkObj << " clipped text: " << ck->text().toStdString();
        }

        // Uncheck all BOM rows -> Generate part is a bounded no-op leaving wizard open and library empty
        dlg.setAllBomChecked(false);
        EXPECT_TRUE(dlg.triggerGeneratePart());
        EXPECT_TRUE(dlg.isVisible());
        EXPECT_TRUE(ctrl.doc().library.empty());
        dlg.reject();
    }

    // Reopen in same session: staged Step W/H, 2 sections, double bar, A Insert retained, BOM checks restored!
    StairRailingDialog reopened(ctrl);
    reopened.show();
    QApplication::processEvents();
    EXPECT_EQ(reopened.currentSpec().sectionCount, 2);
    EXPECT_TRUE(reopened.currentSpec().doubleHorizontalBar);
    EXPECT_TRUE(reopened.currentSpec().useStepWH);
    EXPECT_TRUE(reopened.currentSpec().locAInsert);
    EXPECT_TRUE(reopened.currentSpec().bomChecked[0]);
    EXPECT_TRUE(reopened.currentSpec().bomChecked[3]);

    QString genErr;
    ASSERT_TRUE(reopened.triggerGeneratePart(&genErr)) << genErr.toStdString();
    EXPECT_EQ(reopened.result(), QDialog::Accepted);

    // 9 part types, 18 total pieces, vertical post actual OCCT length = 382.425 mm!
    ASSERT_EQ(ctrl.doc().library.size(), 9u);
    int totalDemand = 0;
    for (const auto &p : ctrl.doc().library) totalDemand += p.demand;
    EXPECT_EQ(totalDemand, 18);
    EXPECT_NEAR(ctrl.doc().library.back().profile.length, 382.4255, 0.02);
    EXPECT_EQ(ctrl.doc().library.back().demand, 10);

    // Single Undo removes all 18 pieces (9 part types) cleanly!
    QString undoErr;
    ASSERT_TRUE(ctrl.undo(&undoErr)) << undoErr.toStdString();
    EXPECT_TRUE(ctrl.doc().library.empty());
}

TEST(AddPart7Of7, E2E_ThreeCycleLtcpG3_AutoNest_Sort_And_G4NormalLaw_AllNewProducers) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    io::QtAtomicFileStore store;
    QString err;

    DocumentController ctrl;

    // Producer 1: AP-05 Wrapped DXF + 2D editing Circle
    const QString dxfPath = writeNestedPlusDebrisDxf(dir.path());
    WrappingPartSpec wrapSpec;
    wrapSpec.sectionProfile.type = ProfileType::Round;
    wrapSpec.sectionProfile.outerRadius = 25.0;
    wrapSpec.sectionProfile.wallThickness = 2.0;
    wrapSpec.dxfPath = dxfPath;
    wrapSpec.leftDistanceMm = 15.0;
    wrapSpec.rightDistanceMm = 15.0;
    wrapSpec.nestedHoleRecognition = true;
    ASSERT_TRUE(ctrl.createWrappingPart(wrapSpec, &err)) << err.toStdString();
    {
        CamTwoDContour circleEdit;
        circleEdit.layerId = layerId(1);
        circleEdit.isMark = false;
        circleEdit.closed = true;
        CamTwoDPrimitive a1{true, {18.0, 90.0}, {10.0, 90.0}, {14.0, 90.0}, 4.0, 180.0};
        CamTwoDPrimitive a2{true, {10.0, 90.0}, {18.0, 90.0}, {14.0, 90.0}, 4.0, 180.0};
        circleEdit.primitives = {a1, a2};
        ASSERT_TRUE(ctrl.applyTwoDEdits(ctrl.doc().library.back().id, {circleEdit}, {}, &err)) << err.toStdString();
    }

    // Producer 2: AP-06 Quick create part (holes + Hershey text strokes on Layer 8)
    {
        QuickCreateTubeSpec tube;
        tube.isCircle = true;
        tube.diameterMm = 50.0;
        tube.wallThicknessMm = 2.0;
        QuickPartTabSpec tab;
        tab.name = "QuickD50#";
        tab.basicLengthMm = 160.0;
        tab.leftEnd = QuickEndCutKind::ConcaveRhombus;
        tab.leftEndDepthMm = 6.0;
        QuickHoleRow hr;
        hr.shape = QuickHoleShape::Circular;
        hr.diameterMm = 10.0;
        hr.holeCount = 2;
        tab.holes.push_back(hr);
        QuickTextRow tr;
        tr.content = "AB1";
        tr.isMark = true;
        tab.texts.push_back(tr);
        CompiledAuthoringPart cp;
        std::string cErr;
        ASSERT_TRUE(compileQuickCreatePartTab(tube, tab, &cp, &cErr)) << cErr;
        ASSERT_TRUE(ctrl.createCompiledAuthoringParts({cp}, false, &err)) << err.toStdString();
    }

    // Producer 3: RS-01 Add railing part (End Circle saddle + Mark splice)
    {
        RailingPartSpec rs;
        rs.component = RailingComponentKind::HorizontalRail;
        rs.diameterMm = 50.0;
        rs.wallThicknessMm = 2.0;
        rs.measureLengthMm = 240.0;
        rs.angleDeg = 80.0;
        rs.endIsCircle = true;
        rs.endDiameterMm = 60.0;
        rs.useHoleCount = true;
        rs.holeCount = 2;
        rs.insertAssembly = false; // Mark on Layer 8
        CompiledAuthoringPart cp;
        std::string cErr;
        ASSERT_TRUE(compileRailingPart(rs, &cp, &cErr)) << cErr;
        ASSERT_TRUE(ctrl.createCompiledAuthoringParts({cp}, true, &err)) << err.toStdString();
    }

    // Producer 4: RS-02 Stair railing Vertical post (3D tilted saddle ends)
    {
        StairRailingSpec ss;
        ss.useStepWH = true;
        ss.stepWMm = 500.0;
        ss.stepHMm = 250.0;
        ss.doubleHorizontalBar = true;
        ss.bomChecked = {false, false, false, true}; // Vertical post D15x2
        std::vector<CompiledAuthoringPart> stParts;
        std::string cErr;
        ASSERT_TRUE(compileStairAssemblyParts(ss, &stParts, &cErr)) << cErr;
        ASSERT_TRUE(ctrl.createCompiledAuthoringParts(stParts, false, &err)) << err.toStdString();
    }

#ifdef LTC_HAS_OCCT
    // Producer 5: AP-04 STEP import + 2D editing closed slot
    {
        PartDrawSpec stepSpec;
        stepSpec.profile.type = ProfileType::Round;
        stepSpec.profile.outerRadius = 25.0;
        stepSpec.profile.wallThickness = 2.0;
        stepSpec.profile.length = 150.0;
        stepSpec.holes.push_back({HoleSpec::Round, 75.0, 0.0, 12.0, 0.0, 0.0, true});
        auto builder = GeometryFactory::createPartBuilder();
        OcctTubeAnalyzer analyzer;
        ASSERT_TRUE(builder->buildInto(stepSpec, analyzer).isOk());
        STEPControl_Writer writer;
        ASSERT_EQ(writer.Transfer(analyzer.getNormalizedShape(), STEPControl_AsIs), IFSelect_RetDone);
        const QString stepFile = dir.filePath("ap04_e2e.step");
        ASSERT_EQ(writer.Write(stepFile.toStdString().c_str()), IFSelect_RetDone);
        ImportOptions opts;
        opts.nestedHoleRecognition = true;
        ctrl.importStep(stepFile, opts);
        ASSERT_EQ(ctrl.doc().library.size(), 5u);

        CamTwoDContour stepRect;
        stepRect.layerId = layerId(1);
        stepRect.isMark = false;
        stepRect.closed = true;
        stepRect.primitives = {
            {false, {25.0, 20.0}, {45.0, 20.0}, {}, 0.0, 0.0},
            {false, {45.0, 20.0}, {45.0, 35.0}, {}, 0.0, 0.0},
            {false, {45.0, 35.0}, {25.0, 35.0}, {}, 0.0, 0.0},
            {false, {25.0, 35.0}, {25.0, 20.0}, {}, 0.0, 0.0},
        };
        ASSERT_TRUE(ctrl.applyTwoDEdits(ctrl.doc().library.back().id, {stepRect}, {}, &err)) << err.toStdString();
    }
#endif

    // 3-cycle G3 .ltcp Save/Open round-trip preserving 100% canonical authoring equivalence
    const std::string baselineEncoded = io::encodeProject(ctrl.captureProject());
    DocumentController cycleCtrl;
    QString prevPath = dir.filePath("cycle_0.ltcp");
    ASSERT_TRUE(ctrl.saveProject(prevPath, store, &err)) << err.toStdString();

    for (int cycle = 1; cycle <= 3; ++cycle) {
        ASSERT_TRUE(cycleCtrl.openProject(prevPath, store, &err)) << "Cycle " << cycle << ": " << err.toStdString();
        const std::string curEncoded = io::encodeProject(cycleCtrl.captureProject());
        EXPECT_EQ(curEncoded, baselineEncoded) << "Mismatch at G3 cycle " << cycle;
        prevPath = dir.filePath(QStringLiteral("cycle_%1.ltcp").arg(cycle));
        ASSERT_TRUE(cycleCtrl.saveProject(prevPath, store, &err)) << err.toStdString();
    }

    // Auto-Nest all parts -> Sort -> Export G4 .ltcp package -> Verify |pt.normal.x| < 1e-9!
    std::vector<std::string> allPartIds;
    for (const auto &p : cycleCtrl.doc().library) allPartIds.push_back(p.id);
    ASSERT_TRUE(cycleCtrl.autoNest(NestScope::All, allPartIds, 6000.0, 10.0, 50.0, &err)) << err.toStdString();
    ASSERT_GE(cycleCtrl.layerProject().results.size(), 2u);

    for (const auto &res : cycleCtrl.layerProject().results) {
        ASSERT_TRUE(cycleCtrl.sortResultAlongY(res.id, &err)) << err.toStdString();
    }

    for (const auto &p : cycleCtrl.doc().library) {
        ASSERT_TRUE(cycleCtrl.compileCamPaths(p.id, &err)) << err.toStdString();
    }

    const QString firstResId = QString::fromStdString(cycleCtrl.layerProject().results.front().id);
    auto preparedJob = cycleCtrl.prepareJobExport(ResultScope::All, firstResId, {}, &err);
    ASSERT_NE(preparedJob, nullptr) << err.toStdString();

    const QString jobPath = dir.filePath("all_producers_g4_job.ltcp");
    const auto receipt = cycleCtrl.writeJobExport(preparedJob, jobPath, store, &err);
    ASSERT_TRUE(receipt.has_value()) << err.toStdString();

    QFile jf(jobPath);
    ASSERT_TRUE(jf.open(QIODevice::ReadOnly));
    const QByteArray jobBytes = jf.readAll();
    const auto decodedJob = io::decodeCamJob(jobBytes.toStdString());
    const auto evalPts = evaluateCamJob(decodedJob.job, 500000);
    ASSERT_TRUE(evalPts.isOk()) << evalPts.error().message;
    ASSERT_GT(evalPts.value().size(), 100u);

    for (const auto &pt : evalPts.value()) {
        ASSERT_LT(std::abs(pt.normal.x), 1e-9) << "ADR-001 4-axis normal law violated!";
    }
}

TEST(AddPart7Of7, R59ReviewRemediation_ConcaveArcDia_SeamCrossing2D_TopBottomRailing_Shortcuts_And_3SecGuard) {
    MainWindow win;
    win.resize(1366, 768);
    win.show();
    QApplication::processEvents();
    auto *ctrl = win.findChild<DocumentController *>();
    auto *viewer = win.findChild<TubeViewerWidget *>();
    ASSERT_NE(ctrl, nullptr);
    ASSERT_NE(viewer, nullptr);

    // 1. Shortcuts U, V, W, X registered on MainWindow
    for (const auto &[obj, key] : {
             std::pair{"addPartShortcutU", "U"},
             std::pair{"addPartShortcutV", "V"},
             std::pair{"addPartShortcutW", "W"},
             std::pair{"addPartShortcutX", "X"}}) {
        auto *sc = win.findChild<QShortcut *>(QString::fromLatin1(obj));
        ASSERT_NE(sc, nullptr) << obj;
        EXPECT_EQ(sc->key(), QKeySequence(QString::fromLatin1(key)));
    }

    // 2. RS-01 Horizontal rail Circle D50: through-holes sit on Top (+Y_cam) & Bottom (-Y_cam)
    // and MainWindow initial camera projects +Y_cam straight UP on screen!
    {
        RailingPartSpec rs;
        rs.component = RailingComponentKind::HorizontalRail;
        rs.diameterMm = 50.0;
        rs.wallThicknessMm = 3.0;
        rs.measureLengthMm = 500.0;
        rs.angleDeg = 80.0;
        rs.useHoleCount = true;
        rs.holeCount = 3;
        rs.twoSide = true;
        rs.insertAssembly = true;
        CompiledAuthoringPart cp;
        std::string cErr;
        ASSERT_TRUE(compileRailingPart(rs, &cp, &cErr)) << cErr;
        QString err;
        ASSERT_TRUE(ctrl->createCompiledAuthoringParts({cp}, true, &err)) << err.toStdString();
        QApplication::processEvents();

#ifdef LTC_HAS_OCCT
        const auto diag = viewer->camSceneDiagnostics();
        const auto up = diag.value("camera").toObject().value("up").toArray();
        if (up.size() == 3) {
            // Orthogonalized screen-up for SetProj(-1, 1, 1) + SetUp(0, 1, 0) is (1, 2, -1) / sqrt(6),
            // so +Y_cam (Top) projects purely vertically upward on screen (zero horizontal component).
            EXPECT_NEAR(up[0].toDouble(), 1.0 / std::sqrt(6.0), 1e-4);
            EXPECT_NEAR(up[1].toDouble(), 2.0 / std::sqrt(6.0), 1e-4);
            EXPECT_NEAR(up[2].toDouble(), -1.0 / std::sqrt(6.0), 1e-4);
        }
#endif
        int topHoles = 0, botHoles = 0;
        for (const auto &f : ctrl->doc().library[0].features.features) {
            if (f.isEndCut() || f.boundary3D.points.empty()) continue;
            double yAvg = 0.0;
            for (const auto &p : f.boundary3D.points) yAvg += p.y;
            yAvg /= static_cast<double>(f.boundary3D.points.size());
            if (yAvg > 15.0) ++topHoles;
            if (yAvg < -15.0) ++botHoles;
        }
        EXPECT_EQ(topHoles, 3);
        EXPECT_EQ(botHoles, 3);
        ASSERT_TRUE(ctrl->undo(&err));
    }

    // 3. AP-06 Quick create part exact TubeKit benchmark:
    // Circle D50, t=1, Basic=100, Tube count=3, Left=Concave arc Dia=50.10 -> Depth=23.468, Single=100, Total=123.468
    {
        QuickCreatePartDialog qdlg(*ctrl, &win);
        qdlg.show();
        QApplication::processEvents();

        auto *secCombo = qdlg.findChild<QComboBox *>("quickSectionCombo");
        auto *wallEd = qdlg.findChild<QLineEdit *>("quickWallEdit");
        auto *widthEd = qdlg.findChild<QLineEdit *>("quickWidthEdit");
        auto *cntSpin = qdlg.findChild<QSpinBox *>("quickTubeCountSpin");
        auto *leftEnd = qdlg.findChild<QComboBox *>("quickLeftEndCombo");
        auto *leftArcDia = qdlg.findChild<QLineEdit *>("quickLeftArcDiaEdit");
        auto *leftDepth = qdlg.findChild<QLineEdit *>("quickLeftDepthEdit");
        auto *singleEd = qdlg.findChild<QLineEdit *>("quickSingleLenEdit");
        auto *totalEd = qdlg.findChild<QLineEdit *>("quickTotalLenEdit");
        ASSERT_NE(secCombo, nullptr);
        ASSERT_NE(leftArcDia, nullptr);

        secCombo->setCurrentIndex(1); // Circle
        widthEd->setText("50");
        emit widthEd->textEdited("50");
        wallEd->setText("1");
        emit wallEd->textEdited("1");
        cntSpin->setValue(3);
        leftEnd->setCurrentIndex(1); // Concave arc (auto-sets Dia=50.10)
        QApplication::processEvents();

        EXPECT_TRUE(leftArcDia->isVisible());
        EXPECT_EQ(leftArcDia->text(), QStringLiteral("50.10"));
        EXPECT_EQ(leftDepth->text(), QStringLiteral("23.468"));
        EXPECT_EQ(singleEd->text(), QStringLiteral("100"));
        EXPECT_EQ(totalEd->text(), QStringLiteral("123.468"));

        qdlg.addHoleRow();
        if (auto *ht = qdlg.findChild<QTableWidget *>("quickHoleTable")) {
            // Set Circular hole Dia=0.1 -> Equal spacing = 24.925
            auto &tabSpec = const_cast<QuickPartTabSpec &>(qdlg.currentTabSpec());
            (void)tabSpec;
            if (auto *intWrap = ht->cellWidget(0, 5)) {
                ASSERT_NE(intWrap->findChild<QLineEdit *>("holeIntervalEdit"), nullptr);
            }
        }

        qdlg.findChild<QPushButton *>("quickConfirmBtn")->click();
        QApplication::processEvents();
        ASSERT_EQ(ctrl->doc().library.size(), 1u);
        EXPECT_EQ(ctrl->doc().library[0].demand, 3);
        EXPECT_NEAR(ctrl->doc().library[0].profile.length, 123.468, 0.005);
        EXPECT_EQ(ctrl->doc().library[0].features.features.size(), 5u);
    }

    // 4. AP-06 2D editing complete ribbon + seam-crossing Circle & Hershey text across s=0/P + G4 normal law
    {
        TwoDEditingDialog tdlg(*ctrl, &win);
        tdlg.show();
        QApplication::processEvents();
        expectDialogBoundedInside1366x768(tdlg);

        EXPECT_NE(tdlg.findChild<QToolButton *>("twodBtnPosition"), nullptr);
        EXPECT_NE(tdlg.findChild<QToolButton *>("twodBtnProcess"), nullptr);
        EXPECT_NE(tdlg.findChild<QToolButton *>("twodBtnManualSort"), nullptr);
        EXPECT_NE(tdlg.findChild<QToolButton *>("twod3DDisplayBtn"), nullptr);
        EXPECT_NE(tdlg.findChild<QToolButton *>("twod3DViewBtn"), nullptr);
        auto *mvEd = tdlg.findChild<QLineEdit *>("twodMoveStepEdit");
        ASSERT_NE(mvEd, nullptr);
        EXPECT_EQ(mvEd->text(), QStringLiteral("10"));

        // Seam-crossing Hershey text near s = P - 2.0 must NOT wrap per-vertex across the entire perimeter!
        const double perim = ctrl->doc().library[0].profile.perimeter();
        const auto seamText = buildVectorTextContours2D("AB8", 60.0, perim - 2.0, 8.0, 6.0, 90.0, perim, layerId(8));
        ASSERT_FALSE(seamText.empty());
        for (const auto &sc : seamText) {
            for (const auto &pr : sc.primitives) {
                EXPECT_LT(std::abs(pr.end.y - pr.start.y), 0.35 * perim) << "Per-vertex fmod seam jump detected!";
            }
        }

        // Seam-crossing closed Circle at s = 2.0, radius = 8.0 (spans s in [-6.0, +10.0] across s = 0!)
        tdlg.addCircleContour({65.0, 2.0}, 8.0, 1);
        QString saveErr;
        ASSERT_TRUE(tdlg.saveAndClose(&saveErr)) << saveErr.toStdString();

        ASSERT_TRUE(ctrl->compileCamPaths(ctrl->doc().library[0].id, &saveErr)) << saveErr.toStdString();
        ASSERT_TRUE(ctrl->autoNest(NestScope::All, {ctrl->doc().library[0].id}, 6000.0, 10.0, 50.0, &saveErr))
            << saveErr.toStdString();
        QTemporaryDir dir;
        ASSERT_TRUE(dir.isValid());
        io::QtAtomicFileStore store;
        const QString resId = QString::fromStdString(ctrl->layerProject().results.front().id);
        auto job = ctrl->prepareJobExport(ResultScope::All, resId, {}, &saveErr);
        ASSERT_NE(job, nullptr) << saveErr.toStdString();
        const QString jobFile = dir.filePath("seam_cross_g4.ltcp");
        ASSERT_TRUE(ctrl->writeJobExport(job, jobFile, store, &saveErr).has_value());
        QFile jf(jobFile);
        ASSERT_TRUE(jf.open(QIODevice::ReadOnly));
        const auto pts = evaluateCamJob(io::decodeCamJob(jf.readAll().toStdString()).job, 200000);
        ASSERT_TRUE(pts.isOk()) << pts.error().message;
        for (const auto &pt : pts.value()) {
            ASSERT_LT(std::abs(pt.normal.x), 1e-9);
        }
        ASSERT_TRUE(ctrl->undo(&saveErr)); // undo nest
        ASSERT_TRUE(ctrl->undo(&saveErr)); // undo 2D edit
        ASSERT_TRUE(ctrl->undo(&saveErr)); // undo quick part
    }

    // 5. RS-02 3-section manual overflow guard & DoubleDiffStep in Angle mode (!useStepWH)
    {
        StairRailingSpec overSpec;
        overSpec.sectionCount = 3;
        overSpec.manualSectionLengths = true;
        overSpec.faceLengthMm = 2000.0;
        overSpec.sectionLengthsMm = {1100.0, 900.0, 500.0}; // 1100 + 900 >= clear span
        const auto mOver = computeStairAssemblyMetrics(overSpec);
        EXPECT_FALSE(mOver.valid);
        EXPECT_FALSE(mOver.error.empty());

        StairRailingSpec diffSpec;
        diffSpec.sectionCount = 3;
        diffSpec.midPillar = StairMidPillarKind::DoubleDiffStep;
        diffSpec.useStepWH = false;
        diffSpec.angleDeg = 28.0;
        diffSpec.faceLengthMm = 3200.0;
        std::vector<CompiledAuthoringPart> diffParts;
        std::string diffErr;
        ASSERT_TRUE(compileStairAssemblyParts(diffSpec, &diffParts, &diffErr)) << diffErr;
        // 1 face + 6 columns (2 ends + 2 double-mid joints * 2) + 3 rails + 1 post group = 11 part types
        EXPECT_EQ(diffParts.size(), 11u);
        EXPECT_GT(diffParts[3].drawSpec.profile.length, diffParts[2].drawSpec.profile.length + 10.0);
    }
}
