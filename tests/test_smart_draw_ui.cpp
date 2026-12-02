#include <ui/DocumentController.h>
#include <ui/MainWindow.h>
#include <ui/NestingResultsWidget.h>
#include <ui/PartsListWidget.h>
#include <ui/RibbonToolbar.h>
#include <ui/TubeViewerWidget.h>
#include <ui/dialogs/CreateNestedHolesDialog.h>
#include <ui/dialogs/DrawPartDialog.h>
#include <ui/dialogs/StandardPartDialog.h>
#include <ui/dialogs/WrappingPartDialog.h>
#include <core/cam_job_consumer.h>
#include <core/tolerances.h>
#include <io/JobFile.h>
#include <io/QtAtomicFileStore.h>
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <cmath>
#include <gtest/gtest.h>

using namespace ltc;

namespace {

void auditDialogWidgetBounds(QWidget *root) {
    ASSERT_NE(root, nullptr);
    const auto widgets = root->findChildren<QWidget *>();
    for (QWidget *w : widgets) {
        if (!w || !w->isVisible() || w->isWindow()) continue;
        QWidget *parent = w->parentWidget();
        if (!parent) continue;

        const bool isScrollContents =
            (qobject_cast<QScrollArea *>(parent->parentWidget()) != nullptr) &&
            (static_cast<QScrollArea *>(parent->parentWidget())->widget() == w);

        const QRect g = w->geometry();
        const QString desc = QString("%1 (%2) in %3 (%4x%5): rect=(%6,%7 %8x%9)")
                                 .arg(w->objectName().isEmpty() ? "<unnamed>" : w->objectName(),
                                      w->metaObject()->className(),
                                      parent->objectName().isEmpty() ? parent->metaObject()->className() : parent->objectName())
                                 .arg(parent->width())
                                 .arg(parent->height())
                                 .arg(g.x())
                                 .arg(g.y())
                                 .arg(g.width())
                                 .arg(g.height());

        EXPECT_GE(g.x(), 0) << desc.toStdString();
        EXPECT_LE(g.x() + g.width(), parent->width()) << desc.toStdString();
        if (!isScrollContents) {
            EXPECT_GE(g.y(), 0) << desc.toStdString();
            EXPECT_LE(g.y() + g.height(), parent->height()) << desc.toStdString();
        }
    }
}

} // namespace

TEST(SmartDrawUi, DrawPartDialogStateQatMenusAndPreviewIsolation) {
    DocumentController controller;
    DrawPartDialog dlg(controller);
    dlg.show();
    QApplication::processEvents();

    EXPECT_EQ(dlg.size(), QSize(1366, 768));

    auto *qatNewBtn = dlg.findChild<QToolButton *>("drawQatNewBtn");
    auto *qatOpenBtn = dlg.findChild<QToolButton *>("drawQatOpenBtn");
    auto *qatSaveBtn = dlg.findChild<QToolButton *>("drawQatSaveBtn");
    auto *mainTubeBtn = dlg.findChild<QToolButton *>("drawMainTubeBtn");
    auto *branchBtn = dlg.findChild<QToolButton *>("drawBranchBtn");
    auto *vgrooveBtn = dlg.findChild<QToolButton *>("drawVGrooveBtn");
    auto *cutBtn = dlg.findChild<QToolButton *>("drawCutBtn");
    auto *confirmBtn = dlg.findChild<QToolButton *>("drawConfirmBtn");
    auto *viewBtn = dlg.findChild<QToolButton *>("drawViewBtn");
    auto *undoBtn = dlg.findChild<QToolButton *>("drawUndoBtn");
    auto *redoBtn = dlg.findChild<QToolButton *>("drawRedoBtn");
    auto *applyBtn = dlg.findChild<QPushButton *>("drawApplyBtn");
    auto *tree = dlg.findChild<QTreeWidget *>("drawResourceTree");
    auto *errorLabel = dlg.findChild<QLabel *>("drawErrorLabel");

    ASSERT_NE(qatNewBtn, nullptr);
    ASSERT_NE(qatOpenBtn, nullptr);
    ASSERT_NE(qatSaveBtn, nullptr);
    ASSERT_NE(mainTubeBtn, nullptr);
    ASSERT_NE(branchBtn, nullptr);
    ASSERT_NE(vgrooveBtn, nullptr);
    ASSERT_NE(cutBtn, nullptr);
    ASSERT_NE(confirmBtn, nullptr);
    ASSERT_NE(viewBtn, nullptr);
    ASSERT_NE(undoBtn, nullptr);
    ASSERT_NE(redoBtn, nullptr);
    ASSERT_NE(applyBtn, nullptr);
    ASSERT_NE(tree, nullptr);
    ASSERT_NE(errorLabel, nullptr);
    ASSERT_NE(dlg.previewViewer(), nullptr);

    // Verify exact menu counts & ordering matching AD-R01-P1
    ASSERT_NE(mainTubeBtn->menu(), nullptr);
    EXPECT_EQ(mainTubeBtn->menu()->actions().size(), 12);
    ASSERT_NE(branchBtn->menu(), nullptr);
    EXPECT_EQ(branchBtn->menu()->actions().size(), 5);
    ASSERT_NE(vgrooveBtn->menu(), nullptr);
    EXPECT_EQ(vgrooveBtn->menu()->actions().size(), 6);
    ASSERT_NE(cutBtn->menu(), nullptr);
    ASSERT_EQ(cutBtn->menu()->actions().size(), 2);
    EXPECT_EQ(cutBtn->menu()->actions().at(0)->text(), "Arc tube top");
    EXPECT_EQ(cutBtn->menu()->actions().at(1)->text(), "Cut");
    ASSERT_NE(viewBtn->menu(), nullptr);
    EXPECT_EQ(viewBtn->menu()->actions().size(), 8);

    // Fresh Create state: only Main tube & View enabled; feature tools & Confirm disabled
    EXPECT_TRUE(mainTubeBtn->isEnabled());
    EXPECT_FALSE(branchBtn->isEnabled());
    EXPECT_FALSE(vgrooveBtn->isEnabled());
    EXPECT_FALSE(cutBtn->isEnabled());
    EXPECT_FALSE(confirmBtn->isEnabled());
    EXPECT_FALSE(undoBtn->isEnabled());
    EXPECT_FALSE(redoBtn->isEnabled());
    ASSERT_EQ(tree->topLevelItemCount(), 1);
    EXPECT_EQ(tree->topLevelItem(0)->text(0), "Part1");
    EXPECT_EQ(tree->topLevelItem(0)->childCount(), 0);

    // Selecting Main tube -> Rectangle updates pending preview WITHOUT enabling Confirm
    dlg.beginMainTube(ProfileType::Rectangular);
    QApplication::processEvents();
    EXPECT_FALSE(dlg.hasCommittedBase());
    EXPECT_FALSE(confirmBtn->isEnabled());
    EXPECT_EQ(tree->topLevelItem(0)->childCount(), 0);

    // Clicking Apply commits Extrusion base--Rectangle and enables tools + Confirm
    applyBtn->click();
    QApplication::processEvents();
    EXPECT_TRUE(dlg.hasCommittedBase());
    EXPECT_FALSE(mainTubeBtn->isEnabled());
    EXPECT_TRUE(branchBtn->isEnabled());
    EXPECT_TRUE(vgrooveBtn->isEnabled());
    EXPECT_TRUE(cutBtn->isEnabled());
    EXPECT_TRUE(confirmBtn->isEnabled());
    EXPECT_TRUE(undoBtn->isEnabled());
    ASSERT_EQ(tree->topLevelItem(0)->childCount(), 1);
    EXPECT_EQ(tree->topLevelItem(0)->child(0)->text(0), "Extrusion base--Rectangle");

    // Undo removes base, disables Confirm, re-enables Main tube, and switching to C steel + Apply works cleanly
    undoBtn->click();
    QApplication::processEvents();
    EXPECT_FALSE(dlg.hasCommittedBase());
    EXPECT_TRUE(mainTubeBtn->isEnabled());
    EXPECT_FALSE(confirmBtn->isEnabled());
    EXPECT_EQ(tree->topLevelItem(0)->childCount(), 0);
    EXPECT_FALSE(dlg.previewViewer()->smartDrawPreviewDiagnostics().value("hasBaseSolid").toBool());

    dlg.beginMainTube(ProfileType::CSteel);
    QApplication::processEvents();
    applyBtn->click();
    QApplication::processEvents();
    EXPECT_TRUE(dlg.hasCommittedBase());
    EXPECT_EQ(dlg.committedSpec().profile.type, ProfileType::CSteel);
    EXPECT_EQ(tree->topLevelItem(0)->child(0)->text(0), "Extrusion base--C steel");
    EXPECT_TRUE(dlg.previewViewer()->smartDrawPreviewDiagnostics().value("hasBaseSolid").toBool());

    // QAT Save / New / Open (.eedf) round-trip
    QTemporaryDir eedfDir;
    ASSERT_TRUE(eedfDir.isValid());
    const QString eedfPath = eedfDir.filePath("csteel-test.eedf");
    QString eedfErr;
    ASSERT_TRUE(dlg.saveEedfFile(eedfPath, &eedfErr)) << eedfErr.toStdString();
    dlg.editorNew();
    EXPECT_FALSE(dlg.hasCommittedBase());
    ASSERT_TRUE(dlg.loadEedfFile(eedfPath, &eedfErr)) << eedfErr.toStdString();
    EXPECT_TRUE(dlg.hasCommittedBase());
    EXPECT_EQ(dlg.committedSpec().profile.type, ProfileType::CSteel);

    // Reset via editorNew and commit Rectangle 60x40 R3 t2 L140 base
    dlg.editorNew();
    ASSERT_FALSE(dlg.hasCommittedBase());
    dlg.beginMainTube(ProfileType::Rectangular);
    dlg.findChild<QLineEdit *>("baseWidthEdit")->setText("60");
    dlg.findChild<QLineEdit *>("baseHeightEdit")->setText("40");
    dlg.findChild<QLineEdit *>("baseRadiusEdit")->setText("3");
    dlg.findChild<QLineEdit *>("baseWallEdit")->setText("2");
    dlg.findChild<QLineEdit *>("baseLengthEdit")->setText("140");
    applyBtn->click();
    QApplication::processEvents();
    ASSERT_TRUE(dlg.hasCommittedBase());
    EXPECT_DOUBLE_EQ(dlg.committedSpec().profile.length, 140.0);

    // Begin Branch -> Circle hole: shows green pending cutter before Apply
    dlg.beginBranchHole(BranchShapeKind::Circle);
    dlg.findChild<QLineEdit *>("branchXEdit")->setText("50");
    dlg.findChild<QCheckBox *>("branchThroughAllCheck")->setChecked(true);
    QApplication::processEvents();

    EXPECT_TRUE(dlg.committedSpec().smartFeatures.empty());
    EXPECT_TRUE(dlg.previewViewer()->smartDrawPreviewDiagnostics().value("hasBaseSolid").toBool());
    EXPECT_TRUE(dlg.previewViewer()->smartDrawPreviewDiagnostics().value("hasPendingCutter").toBool());

    // Apply Branch hole -> committed into tree, green pending cutter cleared
    applyBtn->click();
    QApplication::processEvents();
    ASSERT_EQ(dlg.committedSpec().smartFeatures.size(), 1u);
    EXPECT_EQ(tree->topLevelItem(0)->childCount(), 2);
    const auto diagAfterBranch = dlg.previewViewer()->smartDrawPreviewDiagnostics();
    EXPECT_TRUE(diagAfterBranch.value("hasBaseSolid").toBool());
    EXPECT_FALSE(diagAfterBranch.value("hasPendingCutter").toBool());
    EXPECT_EQ(diagAfterBranch.value("committedFeatureCount").toInt(), 1);

    // ADR-001 4-axis guard: Offset cut rejected inline without mutating committedSpec
    dlg.beginVGroove(VGrooveKind::Round);
    dlg.findChild<QCheckBox *>("vgrooveOffsetCutCheck")->setChecked(true);
    applyBtn->click();
    QApplication::processEvents();
    EXPECT_FALSE(errorLabel->text().isEmpty());
    EXPECT_EQ(dlg.committedSpec().smartFeatures.size(), 1u);

    // beginArcEnd() shows pending green cutter, then Confirm WITHOUT Apply commits ONLY committedSpec!
    dlg.beginArcEnd();
    QApplication::processEvents();
    EXPECT_TRUE(dlg.previewViewer()->smartDrawPreviewDiagnostics().value("hasPendingCutter").toBool());

    confirmBtn->click();
    QApplication::processEvents();
    EXPECT_EQ(dlg.result(), QDialog::Accepted);
    ASSERT_EQ(controller.doc().library.size(), 1u);
    const auto &created = controller.doc().library.front();
    ASSERT_TRUE(created.geometry.drawSpec.has_value());
    EXPECT_TRUE(created.geometry.drawSpec->authoredInSmartDraw);
    EXPECT_EQ(created.geometry.drawSpec->smartFeatures.size(), 1u);
    EXPECT_EQ(created.geometry.drawSpec->smartFeatures.front().kind(), SmartFeatureKind::BranchHole);
}

TEST(SmartDrawUi, DrawPartDialogReEntryTreeContextNestedHolesAndGeometryAudit) {
    // 1. Audit CreateNestedHolesDialog standalone layout & interaction
    {
        CreateNestedHolesDialog nestedDlg;
        nestedDlg.show();
        QApplication::processEvents();
        EXPECT_EQ(nestedDlg.size(), QSize(980, 640));
        auditDialogWidgetBounds(&nestedDlg);

        nestedDlg.addHole(NestedHoleShapeKind::Circular);
        nestedDlg.addHole(NestedHoleShapeKind::Square);
        QApplication::processEvents();
        auditDialogWidgetBounds(&nestedDlg);
        auto *list = nestedDlg.findChild<QListWidget *>("nestedHoleList");
        ASSERT_NE(list, nullptr);
        EXPECT_EQ(list->count(), 2);
        nestedDlg.findChild<QToolButton *>("nestedConfirmBtn")->click();
        EXPECT_EQ(nestedDlg.result(), QDialog::Accepted);
        EXPECT_EQ(nestedDlg.holes().size(), 2u);
    }

    DocumentController controller;
    PartDrawSpec initial;
    initial.authoredInSmartDraw = true;
    initial.profile.type = ProfileType::Rectangular;
    initial.profile.width = 60.0;
    initial.profile.height = 40.0;
    initial.profile.cornerRadius = 3.0;
    initial.profile.wallThickness = 2.0;
    initial.profile.length = 140.0;

    SmartBranchHole hole;
    hole.shape = BranchShapeKind::Circle;
    hole.diameterMm = 16.0;
    hole.throughAll = true;
    hole.xMm = 50.0;
    initial.smartFeatures.push_back({"feat-1", "Extrusion cut--Circle", false, hole});

    QString err;
    ASSERT_TRUE(controller.createSmartDrawnPart(initial, &err)) << err.toStdString();
    const std::string partId = controller.doc().library.front().id;

    DrawPartDialog reEdit(controller, partId, *controller.doc().library.front().geometry.drawSpec);
    reEdit.show();
    QApplication::processEvents();

    auto *tree = reEdit.findChild<QTreeWidget *>("drawResourceTree");
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->topLevelItemCount(), 1);
    ASSERT_EQ(tree->topLevelItem(0)->childCount(), 2);
    EXPECT_EQ(tree->topLevelItem(0)->child(0)->text(0), "Extrusion base--Rectangle");
    EXPECT_EQ(tree->topLevelItem(0)->child(1)->text(0), "Extrusion cut--Circle");

    auditDialogWidgetBounds(&reEdit);

    ASSERT_TRUE(reEdit.selectTreeFeature(0));
    QApplication::processEvents();
    auditDialogWidgetBounds(&reEdit);

    auto *copyAct = reEdit.findChild<QAction *>("treeCopyFeature");
    auto *hideAct = reEdit.findChild<QAction *>("treeToggleHideFeature");
    auto *delAct = reEdit.findChild<QAction *>("treeDeleteFeature");
    ASSERT_NE(copyAct, nullptr);
    ASSERT_NE(hideAct, nullptr);
    ASSERT_NE(delAct, nullptr);
    EXPECT_EQ(hideAct->text(), "Hidden feature");

    copyAct->trigger();
    QApplication::processEvents();
    ASSERT_EQ(reEdit.committedSpec().smartFeatures.size(), 2u);

    ASSERT_TRUE(reEdit.toggleHideFeatureAt(1));
    QApplication::processEvents();
    EXPECT_TRUE(reEdit.committedSpec().smartFeatures[1].hidden);
    EXPECT_TRUE(tree->topLevelItem(0)->child(2)->text(0).startsWith("[Hidden] "));

    ASSERT_TRUE(reEdit.deleteFeatureAt(1));
    QApplication::processEvents();
    ASSERT_EQ(reEdit.committedSpec().smartFeatures.size(), 1u);

    reEdit.editorUndo();
    QApplication::processEvents();
    ASSERT_EQ(reEdit.committedSpec().smartFeatures.size(), 2u);
    reEdit.editorRedo();
    QApplication::processEvents();
    ASSERT_EQ(reEdit.committedSpec().smartFeatures.size(), 1u);

    // Audit all 12 MainTube profiles + Square, all 5 Branch kinds, all 6 VGroove kinds, PlaneCut & ArcEnd
    for (ProfileType pType : {ProfileType::Round, ProfileType::Square, ProfileType::Rectangular,
                              ProfileType::Stadium, ProfileType::Ellipse, ProfileType::Angle,
                              ProfileType::Channel, ProfileType::HotRolledAngle, ProfileType::HotRolledChannel,
                              ProfileType::FlatSteel, ProfileType::HBeam, ProfileType::CSteel, ProfileType::TSteel}) {
        reEdit.beginMainTube(pType);
        QApplication::processEvents();
        auditDialogWidgetBounds(&reEdit);
    }

    for (BranchShapeKind shape : {BranchShapeKind::Circle, BranchShapeKind::Rectangle,
                                  BranchShapeKind::Waist, BranchShapeKind::Ellipse}) {
        reEdit.beginBranchHole(shape);
        reEdit.findChild<QCheckBox *>("branchArrayCheck")->setChecked(true);
        reEdit.findChild<QCheckBox *>("branchArrangeXYCheck")->setChecked(true);
        QApplication::processEvents();
        auditDialogWidgetBounds(&reEdit);
    }

    reEdit.beginNestedHolesWithItems({{NestedHoleShapeKind::Circular, 0.0, 0.0, 12.0, 12.0, 12.0, 0.0, 0.0, false}});
    QApplication::processEvents();
    auditDialogWidgetBounds(&reEdit);

    for (VGrooveKind vk : {VGrooveKind::Sharp, VGrooveKind::Round, VGrooveKind::Left90,
                           VGrooveKind::Right90, VGrooveKind::CutBottom, VGrooveKind::BottomReleaseHole}) {
        reEdit.beginVGroove(vk);
        reEdit.findChild<QCheckBox *>("vgrooveArrayCheck")->setChecked(true);
        QApplication::processEvents();
        auditDialogWidgetBounds(&reEdit);
    }

    reEdit.beginPlaneCut();
    QApplication::processEvents();
    auditDialogWidgetBounds(&reEdit);

    reEdit.beginArcEnd();
    QApplication::processEvents();
    auditDialogWidgetBounds(&reEdit);

    // Edit existing feature 0 position to X=65, Apply, and Confirm re-edit
    ASSERT_TRUE(reEdit.selectTreeFeature(0));
    reEdit.findChild<QLineEdit *>("branchXEdit")->setText("65");
    reEdit.findChild<QPushButton *>("drawApplyBtn")->click();
    reEdit.findChild<QToolButton *>("drawConfirmBtn")->click();
    QApplication::processEvents();
    EXPECT_EQ(reEdit.result(), QDialog::Accepted);
    const auto &updatedSpec = *controller.doc().library.front().geometry.drawSpec;
    ASSERT_EQ(updatedSpec.smartFeatures.size(), 1u);
    EXPECT_DOUBLE_EQ(std::get<SmartBranchHole>(updatedSpec.smartFeatures[0].data).xMm, 65.0);

    // Closing via drawCloseBtn leaves workspace untouched
    const auto revBeforeClose = controller.layerProject().contentRevision;
    DrawPartDialog closeDlg(controller, partId, updatedSpec);
    closeDlg.show();
    closeDlg.beginSharpVGroove();
    closeDlg.findChild<QPushButton *>("drawApplyBtn")->click();
    closeDlg.findChild<QPushButton *>("drawCloseBtn")->click();
    QApplication::processEvents();
    EXPECT_EQ(closeDlg.result(), QDialog::Rejected);
    EXPECT_EQ(controller.layerProject().contentRevision, revBeforeClose);
    EXPECT_EQ(controller.doc().library.front().geometry.drawSpec->smartFeatures.size(), 1u);
}

TEST(WrappingPartUi, UnifiedStandardAndWrappingWizardValidationAndCreation) {
    DocumentController controller;

    // 1. Audit unified 511x348 StandardPartDialog across all 5 profiles
    {
        StandardPartDialog stdDlg(controller);
        stdDlg.show();
        QApplication::processEvents();
        EXPECT_EQ(stdDlg.size(), QSize(511, 348));
        auditDialogWidgetBounds(&stdDlg);

        stdDlg.findChild<QPushButton *>("profileCircle")->click();
        QApplication::processEvents();
        EXPECT_EQ(stdDlg.size(), QSize(511, 348));
        auditDialogWidgetBounds(&stdDlg);
    }

    // 2. Audit unified 511x369 WrappingPartDialog across Pages 0, 1, 2
    WrappingPartDialog dlg(controller);
    dlg.show();
    QApplication::processEvents();

    EXPECT_EQ(dlg.size(), QSize(511, 369));
    EXPECT_EQ(dlg.currentPage(), 0);
    auditDialogWidgetBounds(&dlg);

    auto *nextBtn = dlg.findChild<QPushButton *>("wrapNext");
    auto *backBtn = dlg.findChild<QPushButton *>("wrapBack");
    auto *cancelBtn = dlg.findChild<QPushButton *>("wrapCancel");
    auto *errorLabel = dlg.findChild<QLabel *>("wrapError");
    ASSERT_NE(nextBtn, nullptr);
    ASSERT_NE(backBtn, nullptr);
    ASSERT_NE(cancelBtn, nullptr);
    ASSERT_NE(errorLabel, nullptr);

    // Clicking each of the 5 shape tiles on Page 0 auto-advances directly to Page 1
    for (const char *tileName : {"wrapProfileCircle", "wrapProfileSquare", "wrapProfileRectangle",
                                 "wrapProfileEllipse", "wrapProfileStadium"}) {
        if (dlg.currentPage() != 0) backBtn->click();
        auto *tileBtn = dlg.findChild<QPushButton *>(tileName);
        ASSERT_NE(tileBtn, nullptr);
        tileBtn->click();
        QApplication::processEvents();
        EXPECT_EQ(dlg.currentPage(), 1);
        auditDialogWidgetBounds(&dlg);
    }

    // Stadium W <= H validation on Page 1
    auto *widthEdit = dlg.findChild<QLineEdit *>("wrapWidth");
    auto *heightEdit = dlg.findChild<QLineEdit *>("wrapHeight");
    auto *radiusEdit = dlg.findChild<QLineEdit *>("wrapCornerRadius");
    ASSERT_NE(widthEdit, nullptr);
    ASSERT_NE(heightEdit, nullptr);
    ASSERT_NE(radiusEdit, nullptr);

    widthEdit->setText("60");
    heightEdit->setText("60");
    QApplication::processEvents();
    EXPECT_TRUE(radiusEdit->isReadOnly());
    EXPECT_DOUBLE_EQ(radiusEdit->text().toDouble(), 30.0);

    nextBtn->click();
    QApplication::processEvents();
    EXPECT_EQ(dlg.currentPage(), 1);
    EXPECT_EQ(errorLabel->text(), "Width must exceed height for Stadium section");

    // Back to Page 0, click Rectangle tile -> Page 1 -> Next -> Page 2
    backBtn->click();
    QApplication::processEvents();
    EXPECT_EQ(dlg.currentPage(), 0);

    dlg.findChild<QPushButton *>("wrapProfileRectangle")->click();
    QApplication::processEvents();
    EXPECT_EQ(dlg.currentPage(), 1);
    widthEdit->setText("90");
    heightEdit->setText("50");
    radiusEdit->setText("5");

    nextBtn->click();
    QApplication::processEvents();
    EXPECT_EQ(dlg.currentPage(), 2);
    EXPECT_EQ(nextBtn->text(), "Next");
    auditDialogWidgetBounds(&dlg);

    auto *dxfSizeLabel = dlg.findChild<QLabel *>("wrapDxfSizeLabel");
    auto *rotateEdit = dlg.findChild<QLineEdit *>("wrapRotateAngle");
    auto *nestedHoleCheck = dlg.findChild<QCheckBox *>("wrapNestedHoleCheck");
    ASSERT_NE(dxfSizeLabel, nullptr);
    ASSERT_NE(rotateEdit, nullptr);
    ASSERT_NE(nestedHoleCheck, nullptr);
    EXPECT_EQ(dxfSizeLabel->text(), "Dxf size: --");

    // Blank DXF Next -> rejected inline with "File does not exist."
    nextBtn->click();
    QApplication::processEvents();
    EXPECT_TRUE(dlg.isVisible());
    EXPECT_EQ(errorLabel->text(), "File does not exist.");
    EXPECT_TRUE(controller.doc().library.empty());

    // Load triangle-cut.dxf (10 x 8 mm) + toggle Nested hole recognition
    dlg.setDxfFilePath("tests/fixtures/ltcp/triangle-cut.dxf");
    nestedHoleCheck->setChecked(true);
    QApplication::processEvents();
    EXPECT_EQ(dxfSizeLabel->text(), QStringLiteral("Dxf size: 10 × 8 mm"));

    rotateEdit->setText("90");
    QApplication::processEvents();
    EXPECT_EQ(dxfSizeLabel->text(), QStringLiteral("Dxf size: 8 × 10 mm"));

    rotateEdit->setText("0");
    QApplication::processEvents();
    EXPECT_EQ(dxfSizeLabel->text(), QStringLiteral("Dxf size: 10 × 8 mm"));

    nextBtn->click();
    QApplication::processEvents();
    EXPECT_EQ(dlg.result(), QDialog::Accepted);
    ASSERT_EQ(controller.doc().library.size(), 1u);
    EXPECT_DOUBLE_EQ(controller.doc().library.front().profile.length, 30.0);
    EXPECT_EQ(controller.doc().library.front().features.features.size(), 3u);
    EXPECT_TRUE(controller.doc().library.front().geometry.nestedHoleRecognition);
}

TEST(SmartDrawUi, AddPartEmptySidebarAndAnchoredSevenItemPopup) {
    MainWindow window;
    window.resize(1366, 768);
    window.show();
    QApplication::processEvents();

    auto *partsList = window.findChild<PartsListWidget *>("camLibrary");
    ASSERT_NE(partsList, nullptr);
    auto *addBtn = partsList->findChild<QToolButton *>("addPart");
    ASSERT_NE(addBtn, nullptr);

    // 1. Verify empty-state sidebar renders all 7 enabled icon+text buttons matching EmpowerTubekit
    auto *emptyPanel = partsList->findChild<QWidget *>("emptyPartsPanel");
    ASSERT_NE(emptyPanel, nullptr);
    EXPECT_TRUE(emptyPanel->isVisibleTo(&window));
    const QStringList expectedEmptyLabels{
        "Add from file",
        "Add standard part",
        "Add wrapping part",
        "Draw part",
        "Add railing part",
        "Quick create part",
        "Dismantling of stair railings",
    };
    for (int i = 0; i < 7; ++i) {
        auto *btn = partsList->findChild<QPushButton *>(QString("emptyAddBtn%1").arg(i));
        ASSERT_NE(btn, nullptr);
        EXPECT_TRUE(btn->isVisibleTo(&window));
        EXPECT_TRUE(btn->isEnabled());
        EXPECT_EQ(btn->text(), expectedEmptyLabels[i]);
    }

    // 2. Verify anchored 7-item QMenu (#addPartMenu) opens directly below #addPart
    bool menuAudited = false;
    QStringList observedMenuLabels;
    QPoint observedMenuPos;
    QTimer::singleShot(0, [&]() {
        if (auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget())) {
            observedMenuPos = menu->pos();
            for (QAction *act : menu->actions()) {
                observedMenuLabels.push_back(act->text());
            }
            menuAudited = true;
            menu->close();
        }
    });
    addBtn->click();
    QApplication::processEvents();

    ASSERT_TRUE(menuAudited);
    const QStringList expectedMenuLabels{
        "Add from file(U)",
        "Add standard part(V)",
        "Add wrapping part(W)",
        "Draw part (X)",
        "Add railing part",
        "Quick create part",
        "Dismantling of stair railings",
    };
    EXPECT_EQ(observedMenuLabels, expectedMenuLabels);
    const QPoint expectedAnchor = addBtn->mapToGlobal(QPoint(0, addBtn->height() + 1));
    EXPECT_NEAR(observedMenuPos.x(), expectedAnchor.x(), 24);
    EXPECT_NEAR(observedMenuPos.y(), expectedAnchor.y(), 24);

    // 3. Verify clicking emptyAddBtn2 / emptyAddBtn3 / emptyAddBtn4 opens Wrap / Draw / ScopeNotice cleanly
    const auto clickEmptyBtnAndInspectModal = [&](int idx) -> QString {
        QString modalName;
        QTimer::singleShot(0, [&]() {
            if (auto *dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
                modalName = dlg->objectName();
                dlg->reject();
            }
        });
        partsList->findChild<QPushButton *>(QString("emptyAddBtn%1").arg(idx))->click();
        QApplication::processEvents();
        return modalName;
    };
    EXPECT_EQ(clickEmptyBtnAndInspectModal(2), "wrappingPartDialog");
    EXPECT_EQ(clickEmptyBtnAndInspectModal(3), "drawPartDialog");
    EXPECT_EQ(clickEmptyBtnAndInspectModal(4), "addRailingPartDialog");
    EXPECT_EQ(clickEmptyBtnAndInspectModal(5), "quickCreatePartDialog");
    EXPECT_EQ(clickEmptyBtnAndInspectModal(6), "stairRailingDialog");
}

TEST(SmartDrawUi, PartCardPenButtonVisibilityBoundsAndReEditFlow) {
    MainWindow window;
    window.resize(1366, 768);
    window.show();
    QApplication::processEvents();

    auto *controller = window.findChild<DocumentController *>();
    auto *partsList = window.findChild<PartsListWidget *>("camLibrary");
    auto *viewer = window.findChild<TubeViewerWidget *>("camViewer");
    ASSERT_NE(controller, nullptr);
    ASSERT_NE(partsList, nullptr);
    ASSERT_NE(viewer, nullptr);

    QString err;

    PartDrawSpec stdSpec;
    stdSpec.profile.type = ProfileType::Rectangular;
    stdSpec.profile.width = 60.0;
    stdSpec.profile.height = 40.0;
    stdSpec.profile.cornerRadius = 3.0;
    stdSpec.profile.wallThickness = 2.0;
    stdSpec.profile.length = 120.0;
    ASSERT_TRUE(controller->createStandardPart(stdSpec, &err)) << err.toStdString();
    const QString stdId = QString::fromStdString(controller->layerWorkspace().partId);

    WrappingPartSpec wrapSpec;
    wrapSpec.sectionProfile = stdSpec.profile;
    wrapSpec.dxfPath = "tests/fixtures/ltcp/triangle-cut.dxf";
    wrapSpec.leftDistanceMm = 10.0;
    wrapSpec.rightDistanceMm = 10.0;
    ASSERT_TRUE(controller->createWrappingPart(wrapSpec, &err)) << err.toStdString();
    const QString wrapId = QString::fromStdString(controller->layerWorkspace().partId);
    QApplication::processEvents();

    PartDrawSpec smartSpec;
    smartSpec.profile = stdSpec.profile;
    smartSpec.profile.length = 160.0;
    SmartArcEnd arcEnd;
    arcEnd.rightEnd = true;
    arcEnd.radiusMm = 25.0;
    arcEnd.penetrationMm = 0.0;
    smartSpec.smartFeatures.push_back({"sd-arc", "Extrusion cut--Arc tube top", false, arcEnd});
    ASSERT_TRUE(controller->createSmartDrawnPart(smartSpec, &err)) << err.toStdString();
    const std::string smartIdStd = controller->layerWorkspace().partId;
    const QString smartId = QString::fromStdString(smartIdStd);
    ASSERT_TRUE(controller->setPartDemand(smartIdStd, 3));

    ASSERT_TRUE(controller->autoNest(NestScope::All, {}, 6000.0, 2.0, 0.0, &err)) << err.toStdString();
    ASSERT_FALSE(controller->layerProject().results.empty());
    ASSERT_TRUE(controller->activatePart(smartIdStd));
    QApplication::processEvents();

    // Empty panel must be hidden once parts are in library
    EXPECT_FALSE(partsList->findChild<QWidget *>("emptyPartsPanel")->isVisibleTo(&window));

    EXPECT_EQ(partsList->findChild<QAbstractButton *>("editDrawnPart-" + stdId), nullptr);
    EXPECT_EQ(partsList->findChild<QAbstractButton *>("editDrawnPart-" + wrapId), nullptr);
    auto *penBtn = partsList->findChild<QAbstractButton *>("editDrawnPart-" + smartId);
    ASSERT_NE(penBtn, nullptr);
    EXPECT_TRUE(penBtn->isVisible());

    bool confirmedReEdit = false;
    QTimer::singleShot(0, [&]() {
        auto *dlg = qobject_cast<DrawPartDialog *>(QApplication::activeModalWidget());
        if (!dlg) {
            if (auto *anyModal = qobject_cast<QDialog *>(QApplication::activeModalWidget()))
                anyModal->reject();
            return;
        }
        dlg->beginSharpVGroove();
        if (auto *xEd = dlg->findChild<QLineEdit *>("vgrooveXEdit")) xEd->setText("70");
        if (auto *applyBtn = dlg->findChild<QPushButton *>("drawApplyBtn")) applyBtn->click();
        if (auto *confirmBtn = dlg->findChild<QToolButton *>("drawConfirmBtn")) {
            confirmedReEdit = true;
            confirmBtn->click();
        }
    });
    penBtn->click();
    QApplication::processEvents();
    ASSERT_TRUE(confirmedReEdit);
    EXPECT_EQ(controller->doc().library.back().geometry.drawSpec->smartFeatures.size(), 2u);
}

TEST(SmartDrawUi, EndToEndSmartDrawWrappingCraftCommonLineSortG3G4) {
    MainWindow window;
    window.resize(1366, 768);
    window.show();
    QApplication::processEvents();

    auto *controller = window.findChild<DocumentController *>();
    auto *partsList = window.findChild<PartsListWidget *>("camLibrary");
    ASSERT_NE(controller, nullptr);
    ASSERT_NE(partsList, nullptr);

    QString err;

    PartDrawSpec smartSpec;
    smartSpec.profile.type = ProfileType::Rectangular;
    smartSpec.profile.width = 60.0;
    smartSpec.profile.height = 40.0;
    smartSpec.profile.cornerRadius = 3.0;
    smartSpec.profile.wallThickness = 2.0;
    smartSpec.profile.length = 150.0;

    SmartBranchHole cutHole;
    cutHole.shape = BranchShapeKind::Circle;
    cutHole.diameterMm = 14.0;
    cutHole.throughAll = false;
    cutHole.extrusionLengthMm = 6.0;
    cutHole.xMm = 40.0;
    smartSpec.smartFeatures.push_back({"feat-cut", "Extrusion cut--Circle", false, cutHole});

    SmartBranchHole markHole;
    markHole.shape = BranchShapeKind::Circle;
    markHole.diameterMm = 10.0;
    markHole.throughAll = false;
    markHole.extrusionLengthMm = 6.0;
    markHole.isMark = true;
    markHole.xMm = 115.0;
    smartSpec.smartFeatures.push_back({"feat-mark", "Extrusion cut--Circle", false, markHole});

    SmartSharpVGroove vgroove;
    vgroove.grooveKind = VGrooveKind::Round;
    vgroove.bendRadiusMm = 1.0;
    vgroove.xMm = 75.0;
    vgroove.vAngleDeg = 90.0;
    vgroove.bottomClearanceMm = 1.0;
    smartSpec.smartFeatures.push_back({"feat-vg", "Extrusion cut--Round V-groove", false, vgroove});

    ASSERT_TRUE(controller->createSmartDrawnPart(smartSpec, &err)) << err.toStdString();
    const std::string smartIdStd = controller->layerWorkspace().partId;
    const QString smartId = QString::fromStdString(smartIdStd);

    WrappingPartSpec wrapSpec;
    wrapSpec.sectionProfile = smartSpec.profile;
    wrapSpec.dxfPath = "tests/fixtures/ltcp/triangle-cut.dxf";
    wrapSpec.leftDistanceMm = 10.0;
    wrapSpec.rightDistanceMm = 10.0;
    ASSERT_TRUE(controller->createWrappingPart(wrapSpec, &err)) << err.toStdString();
    const std::string wrapIdStd = controller->layerWorkspace().partId;

    ASSERT_TRUE(controller->setPartDemand(smartIdStd, 2));
    ASSERT_TRUE(controller->setPartDemand(wrapIdStd, 2));
    NestRequest nestReq;
    nestReq.scope = NestScope::All;
    nestReq.stockLengthMm = 6000.0;
    nestReq.gapMm = 2.0;
    nestReq.reservedTailMm = 0.0;
    nestReq.identicalCommonLine = true;
    nestReq.stockRows = {{controller->layerProject().parts.front().sectionKey, 6000.0, 999}};
    ASSERT_TRUE(controller->autoNest(std::move(nestReq), &err)) << err.toStdString();
    ASSERT_EQ(controller->layerProject().results.size(), 1u);
    const std::string resultId = controller->layerProject().results.front().id;

    ASSERT_TRUE(controller->sortResultByFace(resultId, 100.0, &err)) << err.toStdString();

    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    io::QtAtomicFileStore store;
    const auto originalCapture = controller->captureProject();

    for (int cycle = 0; cycle < 3; ++cycle) {
        const QString ltcpPath = tempDir.filePath(QString("e2e-wave3b-%1.ltcp").arg(cycle));
        ASSERT_TRUE(controller->saveProject(ltcpPath, store, &err)) << err.toStdString();
        ASSERT_TRUE(controller->openProject(ltcpPath, store, &err)) << err.toStdString();
        QApplication::processEvents();
        EXPECT_EQ(controller->captureProject().project, originalCapture.project);
        EXPECT_EQ(controller->captureProject().assets, originalCapture.assets);
    }

    auto job = controller->prepareJobExport(ResultScope::All, QString::fromStdString(resultId), {}, &err);
    ASSERT_NE(job, nullptr) << err.toStdString();
    const QString jobPath = tempDir.filePath("e2e-wave3b-g4-job.ltcp");
    ASSERT_TRUE(controller->writeJobExport(job, jobPath, store, &err)) << err.toStdString();
    const auto decodedJob = io::readCamJobFile(store, std::filesystem::path(jobPath.toStdWString()));
    const auto evaluated = evaluateCamJob(decodedJob.job, 1000000);
    ASSERT_TRUE(evaluated.isOk()) << evaluated.error().message;
    ASSERT_FALSE(evaluated.value().empty());
    for (const auto &pt : evaluated.value()) {
        EXPECT_LT(std::abs(pt.normal.x), 1e-9);
        EXPECT_NEAR(pt.normal.length(), 1.0, 1e-6);
    }
}

TEST(SmartDrawUi, R58TubeKitParityAxisMappingViewsNestedTreeAndCompositeCamCount) {
    // 1. Hierarchical parent-child CreateNestedHolesDialog (0.6x auto-sizing, copy, delete promotion)
    {
        CreateNestedHolesDialog nestedDlg;
        nestedDlg.show();
        QApplication::processEvents();
        auditDialogWidgetBounds(&nestedDlg);

        nestedDlg.addHole(NestedHoleShapeKind::Circular); // root D=100
        nestedDlg.addHole(NestedHoleShapeKind::Square);   // child of 0 -> 60x60
        nestedDlg.addHole(NestedHoleShapeKind::Circular); // grandchild of 1 -> D=36
        QApplication::processEvents();
        auditDialogWidgetBounds(&nestedDlg);

        ASSERT_EQ(nestedDlg.holes().size(), 3u);
        EXPECT_EQ(nestedDlg.holes()[0].parentIndex, -1);
        EXPECT_DOUBLE_EQ(nestedDlg.holes()[0].diameterMm, 100.0);
        EXPECT_EQ(nestedDlg.holes()[1].parentIndex, 0);
        EXPECT_DOUBLE_EQ(nestedDlg.holes()[1].widthMm, 60.0);
        EXPECT_EQ(nestedDlg.holes()[2].parentIndex, 1);
        EXPECT_DOUBLE_EQ(nestedDlg.holes()[2].diameterMm, 36.0);

        // Deleting middle item [1] promotes grandchild [2] cleanly to parent [0]
        nestedDlg.selectHoleAt(1);
        nestedDlg.deleteSelectedHole();
        ASSERT_EQ(nestedDlg.holes().size(), 2u);
        EXPECT_EQ(nestedDlg.holes()[0].parentIndex, -1);
        EXPECT_EQ(nestedDlg.holes()[1].parentIndex, 0);
    }

    // 2. MainTube 12-item combo, Hot-rolled U d1/d2, C steel b=45, T steel 400x200 d1=18 d2=28,
    //    and M4 4-feature composite producing exact 4 CAM contours + Length 137.321 mm!
    DocumentController controller;
    DrawPartDialog dlg(controller);
    dlg.show();
    QApplication::processEvents();

    auto *mainCombo = dlg.findChild<QComboBox *>("mainTypeCombo");
    ASSERT_NE(mainCombo, nullptr);
    EXPECT_EQ(mainCombo->count(), 12);
    EXPECT_EQ(mainCombo->itemText(2), "Oblate");

    dlg.beginMainTube(ProfileType::HotRolledChannel);
    QApplication::processEvents();
    EXPECT_GE(mainCombo->width(), 150);
    EXPECT_EQ(dlg.findChild<QLineEdit *>("baseWallEdit")->text(), "5");
    EXPECT_EQ(dlg.findChild<QLineEdit *>("baseWebEdit")->text(), "5");
    EXPECT_EQ(dlg.findChild<QLineEdit *>("baseRadiusEdit")->text(), "10");
    EXPECT_EQ(dlg.findChild<QLineEdit *>("baseTipRadiusEdit")->text(), "2");
    EXPECT_EQ(dlg.findChild<QLineEdit *>("baseFlangeSlopeEdit")->text(), "0.1");
    EXPECT_TRUE(dlg.findChild<QLineEdit *>("baseWebEdit")->isVisibleTo(&dlg));

    dlg.beginMainTube(ProfileType::CSteel);
    QApplication::processEvents();
    EXPECT_EQ(dlg.findChild<QLineEdit *>("baseFlangeLenEdit")->text(), "45");

    dlg.beginMainTube(ProfileType::TSteel);
    QApplication::processEvents();
    EXPECT_EQ(dlg.findChild<QLineEdit *>("baseWidthEdit")->text(), "400");
    EXPECT_EQ(dlg.findChild<QLineEdit *>("baseHeightEdit")->text(), "200");
    EXPECT_EQ(dlg.findChild<QLineEdit *>("baseWallEdit")->text(), "18"); // stem d1
    EXPECT_EQ(dlg.findChild<QLineEdit *>("baseWebEdit")->text(), "28");  // flange d2

    // Build exact M4 composite part through DrawPartDialog UI controls:
    // Base: Rectangle 60x40, r=3, d=2, L=150
    dlg.beginMainTube(ProfileType::Rectangular);
    dlg.findChild<QLineEdit *>("baseWidthEdit")->setText("60");
    dlg.findChild<QLineEdit *>("baseHeightEdit")->setText("40");
    dlg.findChild<QLineEdit *>("baseRadiusEdit")->setText("3");
    dlg.findChild<QLineEdit *>("baseWallEdit")->setText("2");
    dlg.findChild<QLineEdit *>("baseLengthEdit")->setText("150");
    auto *applyBtn = dlg.findChild<QPushButton *>("drawApplyBtn");
    applyBtn->click();
    QApplication::processEvents();
    EXPECT_FALSE(applyBtn->isVisible());

    auto *tree = dlg.findChild<QTreeWidget *>("drawResourceTree");
    EXPECT_EQ(tree->topLevelItem(0)->text(0), "Rectangular tube Width60 X Height40 X R3");

    // Feature 1: Cut -> Cut (Y=30, Z rotate=30, Left cut surface=ON)
    dlg.beginPlaneCut();
    dlg.findChild<QLineEdit *>("planeYEdit")->setText("30");
    dlg.findChild<QLineEdit *>("planeRzEdit")->setText("30");
    dlg.findChild<QCheckBox *>("planeCutLeftCheck")->setChecked(true);
    applyBtn->click();
    QApplication::processEvents();

    // Feature 2: Branch -> Circle Mark (Dia=10, Y=100, single-wall extrudeFromCenter)
    dlg.beginBranchHole(BranchShapeKind::Circle);
    dlg.findChild<QCheckBox *>("branchMarkCheck")->setChecked(true);
    dlg.findChild<QLineEdit *>("branchDiameterEdit")->setText("10");
    dlg.findChild<QLineEdit *>("branchXEdit")->setText("100");
    applyBtn->click();
    QApplication::processEvents();

    // Copy Feature 2 -> Extrusion cut--Circle-Copy, convert to non-mark cut at Y=65, re-Apply preserves -Copy!
    ASSERT_TRUE(dlg.copyFeatureAt(1));
    ASSERT_EQ(dlg.committedSpec().smartFeatures.size(), 3u);
    EXPECT_EQ(dlg.committedSpec().smartFeatures[2].name, "Extrusion cut--Circle-Copy");
    ASSERT_TRUE(dlg.selectTreeFeature(2));
    dlg.findChild<QCheckBox *>("branchMarkCheck")->setChecked(false);
    dlg.findChild<QLineEdit *>("branchXEdit")->setText("65");
    applyBtn->click();
    QApplication::processEvents();
    EXPECT_EQ(dlg.committedSpec().smartFeatures[2].name, "Extrusion cut--Circle-Copy");

    // Toggle Hide -> context action reads "Display feature", then Unhide? Wait: keep Feature 4 hidden test:
    dlg.beginBranchHole(BranchShapeKind::Circle);
    dlg.findChild<QLineEdit *>("branchXEdit")->setText("125");
    applyBtn->click();
    QApplication::processEvents();
    ASSERT_EQ(dlg.committedSpec().smartFeatures.size(), 4u);
    ASSERT_TRUE(dlg.toggleHideFeatureAt(3));
    ASSERT_TRUE(dlg.selectTreeFeature(3));
    EXPECT_EQ(dlg.findChild<QAction *>("treeToggleHideFeature")->text(), "Display feature");
    EXPECT_FALSE(dlg.previewViewer()->smartDrawPreviewDiagnostics().value("hasPendingCutter").toBool());

    // .modelpart save/load round-trip
    QTemporaryDir mpDir;
    ASSERT_TRUE(mpDir.isValid());
    const QString mpPath = mpDir.filePath("composite-r58.modelpart");
    QString mpErr;
    ASSERT_TRUE(dlg.saveEedfFile(mpPath, &mpErr)) << mpErr.toStdString();
    dlg.editorNew();
    ASSERT_TRUE(dlg.loadEedfFile(mpPath, &mpErr)) << mpErr.toStdString();

    // Confirm to CAM -> exact 4 contours (2 cutoff L1 + 1 hole L1 + 1 mark L8) and Length ≈ 137.321 mm!
    dlg.findChild<QToolButton *>("drawConfirmBtn")->click();
    QApplication::processEvents();
    EXPECT_EQ(dlg.result(), QDialog::Accepted);
    ASSERT_EQ(controller.doc().library.size(), 1u);
    const auto &part = controller.doc().library.front();
    EXPECT_NEAR(part.profile.length, 150.0 - (30.0 - 30.0 * std::tan(30.0 * M_PI / 180.0)), 1e-2);
    EXPECT_NEAR(part.profile.length, 137.321, 1e-2);
    ASSERT_EQ(controller.layerProject().parts.front().contours.size(), 4u);
    int l1Count = 0, l8Count = 0;
    for (const auto &c : controller.layerProject().parts.front().contours) {
        if (c.layerId == layerId(1)) ++l1Count;
        if (c.layerId == layerId(8)) ++l8Count;
    }
    EXPECT_EQ(l1Count, 3);
    EXPECT_EQ(l8Count, 1);
}

TEST(SmartDrawUi, R58RemediationHotRolledUD1D2NestedValidationVGrooveAndOpenSteelG4) {
    // 1. CreateNestedHolesDialog: Stadium 45x36 default inside 60x60, dynamic sibling promotion on TranslateX,
    //    and Chamfer(r) validation on Confirm
    {
        CreateNestedHolesDialog nestedDlg;
        nestedDlg.show();
        QApplication::processEvents();

        nestedDlg.addHole(NestedHoleShapeKind::Circular); // D=100
        nestedDlg.addHole(NestedHoleShapeKind::Square);   // 60x60
        nestedDlg.addHole(NestedHoleShapeKind::Stadium);  // child of 60x60 -> 45x36
        QApplication::processEvents();
        ASSERT_EQ(nestedDlg.holes().size(), 3u);
        EXPECT_DOUBLE_EQ(nestedDlg.holes()[2].widthMm, 45.0);
        EXPECT_DOUBLE_EQ(nestedDlg.holes()[2].heightMm, 36.0);
        EXPECT_EQ(nestedDlg.holes()[2].parentIndex, 1);

        // Invalid Square Chamfer(r) >= 0.5*min(w,h) must fail closed on Confirm
        nestedDlg.selectHoleAt(1);
        auto *radEdit = nestedDlg.findChild<QLineEdit *>("nestedRadiusEdit");
        auto *errLbl = nestedDlg.findChild<QLabel *>("nestedErrorLabel");
        auto *confirmBtn = nestedDlg.findChild<QToolButton *>("nestedConfirmBtn");
        ASSERT_NE(radEdit, nullptr);
        ASSERT_NE(errLbl, nullptr);
        ASSERT_NE(confirmBtn, nullptr);
        radEdit->setText("35");
        QApplication::processEvents();
        confirmBtn->click();
        EXPECT_NE(nestedDlg.result(), QDialog::Accepted);
        EXPECT_FALSE(errLbl->text().isEmpty());

        radEdit->setText("4");
        QApplication::processEvents();

        // Translating Stadium [2] outside Circular D=100 promotes its parentIndex to -1
        nestedDlg.selectHoleAt(2);
        nestedDlg.findChild<QLineEdit *>("nestedCenterXEdit")->setText("85");
        QApplication::processEvents();
        EXPECT_EQ(nestedDlg.holes()[2].parentIndex, -1);

        confirmBtn->click();
        EXPECT_EQ(nestedDlg.result(), QDialog::Accepted);
    }

    // 2. Hot-rolled U steel d1 (top web) vs d2 (side flange) mapping + Open-steel V-groove Apply guard & G4 CAM export
    MainWindow window;
    window.resize(1366, 768);
    window.show();
    QApplication::processEvents();
    auto *controller = window.findChild<DocumentController *>();
    ASSERT_NE(controller, nullptr);

    {
        DrawPartDialog angleDlg(*controller);
        angleDlg.show();
        angleDlg.beginMainTube(ProfileType::Angle);
        auto *applyBtn = angleDlg.findChild<QPushButton *>("drawApplyBtn");
        auto *errLbl = angleDlg.findChild<QLabel *>("drawErrorLabel");
        applyBtn->click();
        QApplication::processEvents();
        ASSERT_TRUE(angleDlg.hasCommittedBase());

        // Default Sharp V-groove on Angle steel breaks free flange tip -> MUST fail immediately on Apply!
        angleDlg.beginVGroove(VGrooveKind::Sharp);
        applyBtn->click();
        QApplication::processEvents();
        EXPECT_FALSE(errLbl->text().isEmpty());
        EXPECT_TRUE(angleDlg.committedSpec().smartFeatures.empty());
    }

    DrawPartDialog hrUDlg(*controller);
    hrUDlg.show();
    hrUDlg.beginMainTube(ProfileType::HotRolledChannel);
    hrUDlg.findChild<QLineEdit *>("baseWallEdit")->setText("6"); // Web thick(d1) = top horizontal bridge
    hrUDlg.findChild<QLineEdit *>("baseWebEdit")->setText("10"); // Flange thick(d2) = side tapered legs
    hrUDlg.findChild<QLineEdit *>("baseLengthEdit")->setText("140");
    auto *applyBtn = hrUDlg.findChild<QPushButton *>("drawApplyBtn");
    applyBtn->click();
    QApplication::processEvents();
    ASSERT_TRUE(hrUDlg.hasCommittedBase());
    EXPECT_DOUBLE_EQ(hrUDlg.committedSpec().profile.webThickness, 6.0);
    EXPECT_DOUBLE_EQ(hrUDlg.committedSpec().profile.wallThickness, 10.0);

    // Verify Branch Waist default 20x10 and Z rotate = 90 deg accepted
    hrUDlg.beginBranchHole(BranchShapeKind::Waist);
    EXPECT_EQ(hrUDlg.findChild<QLineEdit *>("branchWidthEdit")->text(), "20");
    EXPECT_EQ(hrUDlg.findChild<QLineEdit *>("branchHeightEdit")->text(), "10");
    hrUDlg.findChild<QLineEdit *>("branchXEdit")->setText("45");
    hrUDlg.findChild<QLineEdit *>("branchRyEdit")->setText("90");
    applyBtn->click();
    QApplication::processEvents();
    ASSERT_EQ(hrUDlg.committedSpec().smartFeatures.size(), 1u);

    // Verify Left90 hides Dist near-start, and rotated V-groove updates Dist near-start using rotated span
    hrUDlg.beginVGroove(VGrooveKind::Left90);
    QApplication::processEvents();
    EXPECT_FALSE(hrUDlg.findChild<QLineEdit *>("vgrooveNearStartEdit")->isVisibleTo(&hrUDlg));

    hrUDlg.beginVGroove(VGrooveKind::Sharp);
    QApplication::processEvents();
    EXPECT_TRUE(hrUDlg.findChild<QLineEdit *>("vgrooveNearStartEdit")->isVisibleTo(&hrUDlg));
    hrUDlg.findChild<QLineEdit *>("vgrooveXEdit")->setText("100");
    hrUDlg.findChild<QLineEdit *>("vgrooveClearanceEdit")->setText("10");
    // At Y rot = 0 deg on 80x40 section, depth = 40 - 10 = 30 -> nearStart = 100 - 30 = 70
    EXPECT_NEAR(hrUDlg.findChild<QLineEdit *>("vgrooveNearStartEdit")->text().toDouble(), 70.0, 1e-3);
    // At Y rot = 90 deg on 80x40 section, rotated depth = 80 - 10 = 70 -> nearStart = 100 - 70 = 30
    hrUDlg.findChild<QLineEdit *>("vgrooveRotEdit")->setText("90");
    QApplication::processEvents();
    EXPECT_NEAR(hrUDlg.findChild<QLineEdit *>("vgrooveNearStartEdit")->text().toDouble(), 30.0, 1e-3);

    // Valid V-groove on Hot-rolled U steel (Y rot = 0, Z = 8 -> keeps bottom leg tips intact) -> Apply -> Confirm -> G4!
    hrUDlg.findChild<QLineEdit *>("vgrooveRotEdit")->setText("0");
    hrUDlg.findChild<QLineEdit *>("vgrooveClearanceEdit")->setText("8");
    hrUDlg.findChild<QLineEdit *>("vgrooveXEdit")->setText("95");
    applyBtn->click();
    QApplication::processEvents();
    ASSERT_EQ(hrUDlg.committedSpec().smartFeatures.size(), 2u);

    hrUDlg.findChild<QToolButton *>("drawConfirmBtn")->click();
    QApplication::processEvents();
    EXPECT_EQ(hrUDlg.result(), QDialog::Accepted);
    ASSERT_EQ(controller->doc().library.size(), 1u);

    QString err;
    ASSERT_TRUE(controller->autoNest(NestScope::All, {}, 6000.0, 2.0, 0.0, &err)) << err.toStdString();
    ASSERT_EQ(controller->layerProject().results.size(), 1u);
    const QString resultId = QString::fromStdString(controller->layerProject().results.front().id);
    auto job = controller->prepareJobExport(ResultScope::All, resultId, {}, &err);
    ASSERT_NE(job, nullptr) << err.toStdString();
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    io::QtAtomicFileStore store;
    const QString jobPath = tempDir.filePath("hru-vgroove-g4.ltcp");
    ASSERT_TRUE(controller->writeJobExport(job, jobPath, store, &err)) << err.toStdString();
    const auto decoded = io::readCamJobFile(store, std::filesystem::path(jobPath.toStdWString()));
    const auto evaluated = evaluateCamJob(decoded.job, 1000000);
    ASSERT_TRUE(evaluated.isOk()) << evaluated.error().message;
    ASSERT_FALSE(evaluated.value().empty());
    for (const auto &pt : evaluated.value()) {
        EXPECT_LT(std::abs(pt.normal.x), 1e-9);
    }
}

TEST(SmartDrawUi, R58Round2MainTubeSectionRowOrderAndNestedHoleTreeContainment) {
    // 1. Verify Main tube -> Section parameter row order across all 12 TubeKit profiles
    {
        DocumentController controller;
        DrawPartDialog dlg(controller);
        dlg.show();
        QApplication::processEvents();

        const QStringList sectionEditNames{
            "baseDiameterEdit",
            "baseWidthEdit",
            "baseHeightEdit",
            "baseRadiusEdit",
            "baseTipRadiusEdit",
            "baseFlangeSlopeEdit",
            "baseFlangeLenEdit",
            "baseWallEdit",
            "baseWebEdit",
        };

        const auto visibleSectionOrder = [&](ProfileType pType) {
            dlg.beginMainTube(pType);
            QApplication::processEvents();
            auditDialogWidgetBounds(&dlg);
            std::vector<std::pair<int, QString>> rows;
            for (const QString &name : sectionEditNames) {
                auto *ed = dlg.findChild<QLineEdit *>(name);
                EXPECT_NE(ed, nullptr) << name.toStdString();
                if (!ed || !ed->parentWidget() || !ed->parentWidget()->isVisible()) continue;
                rows.emplace_back(ed->parentWidget()->y(), name);
            }
            std::sort(rows.begin(), rows.end(), [](const auto &a, const auto &b) {
                return a.first < b.first;
            });
            QStringList ordered;
            for (const auto &[yPos, name] : rows) {
                (void)yPos;
                ordered.push_back(name);
            }
            return ordered;
        };

        EXPECT_EQ(visibleSectionOrder(ProfileType::Round),
                  (QStringList{"baseDiameterEdit", "baseWallEdit"}));
        EXPECT_EQ(visibleSectionOrder(ProfileType::Rectangular),
                  (QStringList{"baseWidthEdit", "baseHeightEdit", "baseRadiusEdit", "baseWallEdit"}));
        EXPECT_EQ(visibleSectionOrder(ProfileType::Stadium),
                  (QStringList{"baseWidthEdit", "baseHeightEdit", "baseWallEdit"}));
        EXPECT_EQ(visibleSectionOrder(ProfileType::Ellipse),
                  (QStringList{"baseHeightEdit", "baseWidthEdit", "baseWallEdit"}));
        EXPECT_EQ(visibleSectionOrder(ProfileType::Angle),
                  (QStringList{"baseWidthEdit", "baseHeightEdit", "baseWallEdit"}));
        EXPECT_EQ(visibleSectionOrder(ProfileType::Channel),
                  (QStringList{"baseWidthEdit", "baseHeightEdit", "baseWallEdit"}));
        EXPECT_EQ(visibleSectionOrder(ProfileType::HotRolledAngle),
                  (QStringList{"baseWidthEdit", "baseHeightEdit", "baseWallEdit", "baseRadiusEdit", "baseTipRadiusEdit"}));
        EXPECT_EQ(visibleSectionOrder(ProfileType::HotRolledChannel),
                  (QStringList{"baseWidthEdit", "baseHeightEdit", "baseWallEdit", "baseRadiusEdit",
                               "baseTipRadiusEdit", "baseFlangeSlopeEdit", "baseWebEdit"}));
        EXPECT_EQ(visibleSectionOrder(ProfileType::FlatSteel),
                  (QStringList{"baseWidthEdit", "baseHeightEdit"}));
        EXPECT_EQ(visibleSectionOrder(ProfileType::HBeam),
                  (QStringList{"baseWidthEdit", "baseHeightEdit", "baseRadiusEdit", "baseWallEdit", "baseWebEdit"}));
        EXPECT_EQ(visibleSectionOrder(ProfileType::CSteel),
                  (QStringList{"baseWidthEdit", "baseHeightEdit", "baseRadiusEdit", "baseWallEdit", "baseFlangeLenEdit"}));
        EXPECT_EQ(visibleSectionOrder(ProfileType::TSteel),
                  (QStringList{"baseWidthEdit", "baseHeightEdit", "baseRadiusEdit", "baseWallEdit", "baseWebEdit"}));
    }

    // 2. Verify CreateNestedHolesDialog constructor, live resize, copySelectedHole, deleteSelectedHole,
    //    tree-ordered rebuildList(), and row <-> holes_ index mapping when children have smaller indices than parents
    {
        SmartNestedHoleItem innerSq;
        innerSq.kind = NestedHoleShapeKind::Square;
        innerSq.widthMm = 30.0;
        innerSq.heightMm = 30.0;

        SmartNestedHoleItem outerCirc;
        outerCirc.kind = NestedHoleShapeKind::Circular;
        outerCirc.diameterMm = 100.0;

        CreateNestedHolesDialog seeded({innerSq, outerCirc});
        seeded.show();
        QApplication::processEvents();
        ASSERT_EQ(seeded.holes().size(), 2u);
        EXPECT_EQ(seeded.holes()[0].parentIndex, 1);
        EXPECT_EQ(seeded.holes()[1].parentIndex, -1);
        auto *seededList = seeded.findChild<QListWidget *>("nestedHoleList");
        ASSERT_NE(seededList, nullptr);
        ASSERT_EQ(seededList->count(), 2);
        EXPECT_EQ(seededList->item(0)->text(), "Circular hole");
        EXPECT_EQ(seededList->item(0)->data(Qt::UserRole).toInt(), 1);
        EXPECT_EQ(seededList->item(1)->text(), QStringLiteral("└─ Square hole"));
        EXPECT_EQ(seededList->item(1)->data(Qt::UserRole).toInt(), 0);
    }

    {
        CreateNestedHolesDialog dlg;
        dlg.show();
        QApplication::processEvents();

        auto *list = dlg.findChild<QListWidget *>("nestedHoleList");
        auto *diaEdit = dlg.findChild<QLineEdit *>("nestedDiaEdit");
        auto *widthEdit = dlg.findChild<QLineEdit *>("nestedWidthEdit");
        auto *heightEdit = dlg.findChild<QLineEdit *>("nestedHeightEdit");
        auto *centerXEdit = dlg.findChild<QLineEdit *>("nestedCenterXEdit");
        ASSERT_NE(list, nullptr);
        ASSERT_NE(diaEdit, nullptr);
        ASSERT_NE(widthEdit, nullptr);
        ASSERT_NE(heightEdit, nullptr);
        ASSERT_NE(centerXEdit, nullptr);

        // Add inner Square first (holes_[0] = 30x30), then add Circular (holes_[1]) and resize to D=100
        dlg.addHole(NestedHoleShapeKind::Square);
        widthEdit->setText("30");
        heightEdit->setText("30");
        QApplication::processEvents();

        dlg.addHole(NestedHoleShapeKind::Circular);
        diaEdit->setText("100");
        QApplication::processEvents();

        ASSERT_EQ(dlg.holes().size(), 2u);
        EXPECT_EQ(dlg.holes()[0].parentIndex, 1);
        EXPECT_EQ(dlg.holes()[1].parentIndex, -1);
        ASSERT_EQ(list->count(), 2);
        EXPECT_EQ(list->item(0)->text(), "Circular hole");
        EXPECT_EQ(list->item(0)->data(Qt::UserRole).toInt(), 1);
        EXPECT_EQ(list->item(1)->text(), QStringLiteral("└─ Square hole"));
        EXPECT_EQ(list->item(1)->data(Qt::UserRole).toInt(), 0);
        EXPECT_EQ(list->currentRow(), 0); // holes_[1] is selected and displayed at row 0

        // Clicking row 1 in holeList_ selects holes_[0] (Square 30x30); clicking row 0 selects holes_[1] (Circular 100)
        list->setCurrentRow(1);
        QApplication::processEvents();
        EXPECT_EQ(widthEdit->text(), "30");
        EXPECT_TRUE(widthEdit->parentWidget()->isVisible());

        list->setCurrentRow(0);
        QApplication::processEvents();
        EXPECT_EQ(diaEdit->text(), "100");
        EXPECT_TRUE(diaEdit->parentWidget()->isVisible());

        // Programmatic selectHoleAt maps accurately to reordered list rows
        dlg.selectHoleAt(0);
        EXPECT_EQ(list->currentRow(), 1);
        dlg.selectHoleAt(1);
        EXPECT_EQ(list->currentRow(), 0);

        // Copy child holes_[0] -> holes_[2] (Square 30x30), recomputing 2D containment (parentIndex == 1)
        dlg.selectHoleAt(0);
        ASSERT_TRUE(dlg.copySelectedHole());
        ASSERT_EQ(dlg.holes().size(), 3u);
        EXPECT_EQ(dlg.holes()[2].parentIndex, 1);

        // Resize copied holes_[2] to 60x60 -> becomes middle parent between holes_[1] (D=100) and holes_[0] (30x30)!
        widthEdit->setText("60");
        heightEdit->setText("60");
        QApplication::processEvents();
        EXPECT_EQ(dlg.holes()[1].parentIndex, -1);
        EXPECT_EQ(dlg.holes()[2].parentIndex, 1);
        EXPECT_EQ(dlg.holes()[0].parentIndex, 2);
        ASSERT_EQ(list->count(), 3);
        EXPECT_EQ(list->item(0)->text(), "Circular hole");
        EXPECT_EQ(list->item(0)->data(Qt::UserRole).toInt(), 1);
        EXPECT_EQ(list->item(1)->text(), QStringLiteral("└─ Square hole"));
        EXPECT_EQ(list->item(1)->data(Qt::UserRole).toInt(), 2);
        EXPECT_EQ(list->item(2)->text(), QStringLiteral("   └─ Square hole"));
        EXPECT_EQ(list->item(2)->data(Qt::UserRole).toInt(), 0);

        // Select middle row 1 (holes_[2], 60x60) via holeList_ and delete -> holes_[0] (30x30) recomputes parentIndex = 1!
        list->setCurrentRow(1);
        QApplication::processEvents();
        EXPECT_EQ(widthEdit->text(), "60");
        ASSERT_TRUE(dlg.deleteSelectedHole());
        ASSERT_EQ(dlg.holes().size(), 2u);
        EXPECT_EQ(dlg.holes()[0].parentIndex, 1);
        EXPECT_EQ(dlg.holes()[1].parentIndex, -1);
        ASSERT_EQ(list->count(), 2);
        EXPECT_EQ(list->item(0)->text(), "Circular hole");
        EXPECT_EQ(list->item(1)->text(), QStringLiteral("└─ Square hole"));

        // Select outer row 0 (holes_[1], D=100) and delete -> remaining Square 30x30 recomputes parentIndex = -1!
        list->setCurrentRow(0);
        QApplication::processEvents();
        ASSERT_TRUE(dlg.deleteSelectedHole());
        ASSERT_EQ(dlg.holes().size(), 1u);
        EXPECT_EQ(dlg.holes()[0].parentIndex, -1);
        ASSERT_EQ(list->count(), 1);
        EXPECT_EQ(list->item(0)->text(), "Square hole");
        EXPECT_EQ(list->item(0)->data(Qt::UserRole).toInt(), 0);
    }
}

TEST(SmartDrawUi, R58Round2ReviewFixesEllipseOrderArrayVisibilityCanvasPickDuplicateGuardAndRibbonNested) {
    // 1. Branch -> Ellipse Section row order (Height(h) above Width(w)), Branch -> Array Enable row hiding,
    //    and paraScroll_ reset to 0 on selectTreeFeature(-1)
    {
        DocumentController controller;
        DrawPartDialog dlg(controller);
        dlg.show();
        QApplication::processEvents();

        dlg.beginMainTube(ProfileType::HotRolledChannel);
        dlg.findChild<QPushButton *>("drawApplyBtn")->click();
        QApplication::processEvents();
        ASSERT_TRUE(dlg.hasCommittedBase());

        dlg.beginBranchHole(BranchShapeKind::Ellipse);
        QApplication::processEvents();
        auto *brW = dlg.findChild<QLineEdit *>("branchWidthEdit");
        auto *brH = dlg.findChild<QLineEdit *>("branchHeightEdit");
        auto *arrCheck = dlg.findChild<QCheckBox *>("branchArrayCheck");
        auto *arrOffX = dlg.findChild<QLineEdit *>("branchArrayOffsetXEdit");
        auto *arrCntY = dlg.findChild<QSpinBox *>("branchArrayCountYSpin");
        auto *scroll = dlg.findChild<QScrollArea *>("drawParaScroll");
        ASSERT_NE(brW, nullptr);
        ASSERT_NE(brH, nullptr);
        ASSERT_NE(arrCheck, nullptr);
        ASSERT_NE(arrOffX, nullptr);
        ASSERT_NE(arrCntY, nullptr);
        ASSERT_NE(scroll, nullptr);

        // TubeKit Branch -> Ellipse places Height(h) above Width(w)
        EXPECT_LT(brH->parentWidget()->y(), brW->parentWidget()->y());
        // TubeKit Branch -> Array hides Offset/Count rows when Enable is unchecked, and shows them when checked
        EXPECT_FALSE(arrOffX->parentWidget()->isVisible());
        EXPECT_FALSE(arrCntY->parentWidget()->isVisible());
        arrCheck->setChecked(true);
        QApplication::processEvents();
        EXPECT_TRUE(arrOffX->parentWidget()->isVisible());
        EXPECT_TRUE(arrCntY->parentWidget()->isVisible());

        // Scroll Para to the bottom, then click Extrusion base in Resource tree -> scrollbar resets to 0
        scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum());
        EXPECT_GT(scroll->verticalScrollBar()->value(), 0);
        ASSERT_TRUE(dlg.selectTreeFeature(-1));
        QApplication::processEvents();
        EXPECT_EQ(scroll->verticalScrollBar()->value(), 0);
    }

    // 2. CreateNestedHolesDialog: 2D canvas click contour picking (concentric & reverse-order),
    //    Translate focus-preservation at (0,0), and duplicate coincident copy rejection
    {
        CreateNestedHolesDialog dlg;
        dlg.show();
        QApplication::processEvents();

        auto *canvas = dlg.findChild<QWidget *>("nestedHoleCanvas");
        auto *list = dlg.findChild<QListWidget *>("nestedHoleList");
        auto *diaEdit = dlg.findChild<QLineEdit *>("nestedDiaEdit");
        auto *widthEdit = dlg.findChild<QLineEdit *>("nestedWidthEdit");
        auto *heightEdit = dlg.findChild<QLineEdit *>("nestedHeightEdit");
        auto *centerXEdit = dlg.findChild<QLineEdit *>("nestedCenterXEdit");
        auto *errLbl = dlg.findChild<QLabel *>("nestedErrorLabel");
        auto *confirmBtn = dlg.findChild<QToolButton *>("nestedConfirmBtn");
        ASSERT_NE(canvas, nullptr);
        ASSERT_NE(list, nullptr);

        const auto clickCanvasMm = [&](double mx, double my, double halfSpanMm = 60.0) {
            const QRectF plot(30.0, 22.0, canvas->width() - 34.0, canvas->height() - 26.0);
            const QPointF origin = plot.center();
            const double pxPerMm = std::min(plot.width(), plot.height()) / (2.0 * halfSpanMm);
            const QPointF pt(origin.x() + mx * pxPerMm, origin.y() - my * pxPerMm);
            QMouseEvent press(QEvent::MouseButtonPress, pt, canvas->mapToGlobal(pt),
                              Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            QApplication::sendEvent(canvas, &press);
            QApplication::processEvents();
        };

        // Reverse-order creation: holes_[0] = Square 30x30, holes_[1] = Circular D=100
        dlg.addHole(NestedHoleShapeKind::Square);
        widthEdit->setText("30");
        heightEdit->setText("30");
        dlg.addHole(NestedHoleShapeKind::Circular);
        diaEdit->setText("100");
        QApplication::processEvents();

        // Clicking on inner Square contour at (15, 0) selects holes_[0] (row 1);
        // clicking on outer Circular contour at (50, 0) selects holes_[1] (row 0)!
        clickCanvasMm(15.0, 0.0);
        EXPECT_EQ(list->currentRow(), 1);
        EXPECT_EQ(widthEdit->text(), "30");

        clickCanvasMm(50.0, 0.0);
        EXPECT_EQ(list->currentRow(), 0);
        EXPECT_EQ(diaEdit->text(), "100");

        // Coincident duplicate from Copy selected hole MUST fail closed in both UI Confirm and engine validator
        ASSERT_TRUE(dlg.copySelectedHole()); // holes_[2] = exact duplicate Circular D=100 at (0,0)
        confirmBtn->click();
        QApplication::processEvents();
        EXPECT_NE(dlg.result(), QDialog::Accepted);
        EXPECT_FALSE(errLbl->text().isEmpty());
        EXPECT_TRUE(errLbl->wordWrap());

        TubeProfile baseRect;
        baseRect.type = ProfileType::Rectangular;
        baseRect.width = 120.0;
        baseRect.height = 80.0;
        baseRect.wallThickness = 2.0;
        baseRect.length = 200.0;
        SmartBranchHole dupBranch;
        dupBranch.shape = BranchShapeKind::NestedHole;
        dupBranch.extrudeFromCenter = true;
        dupBranch.nestedHoles = dlg.holes();
        SmartDrawFeature dupFeat{"dup", "Extrusion cut--Nested hole", false, dupBranch};
        std::string dupValErr;
        EXPECT_FALSE(validateSmartDrawFeature(dupFeat, baseRect, &dupValErr));
        EXPECT_FALSE(dupValErr.empty());

        // Focus-preservation when moving outer hole into (0,0): centerXRow stays visible while focused
        dlg.deleteSelectedHole(); // remove duplicate holes_[2]
        dlg.addHole(NestedHoleShapeKind::Circular); // holes_[2], move to X=80, D=110 (becomes outermost when moved to 0)
        diaEdit->setText("110");
        centerXEdit->setText("80");
        dlg.adaptToWindow();
        QApplication::processEvents();
        centerXEdit->setFocus();
        QApplication::processEvents();
        if (centerXEdit->hasFocus()) {
            centerXEdit->setText("0");
            QApplication::processEvents();
            EXPECT_TRUE(centerXEdit->parentWidget()->isVisible());
            centerXEdit->setText("0.5");
            QApplication::processEvents();
            EXPECT_DOUBLE_EQ(dlg.holes()[2].centerXMm, 0.5);
        }
        dlg.deleteSelectedHole(); // clean back to valid 2-hole island pair
        confirmBtn->click();
        QApplication::processEvents();
        EXPECT_EQ(dlg.result(), QDialog::Accepted);
    }

    // 3. Ribbon Branch -> Nested hole starts a NEW empty Nested hole even when feature 0 is selected in Resource tree,
    //    plus rotated V-groove on Hot-rolled U steel & 3-level reverse-order Nested hole + Reverse ArcEnd + Round V-groove -> .ltcp -> ✎ -> G4!
    MainWindow window;
    window.resize(1366, 768);
    window.show();
    QApplication::processEvents();
    auto *controller = window.findChild<DocumentController *>();
    auto *partsList = window.findChild<PartsListWidget *>("camLibrary");
    ASSERT_NE(controller, nullptr);
    ASSERT_NE(partsList, nullptr);

    // 3a. Rotated Cut bottom V-groove on asymmetric Hot-rolled U steel:
    //     35 deg slices the right free flange tip -> fails closed; 5 deg (Z=15) stays above both flange tips -> G4 |normal.x| < 1e-9
    {
        DrawPartDialog hrUDlg(*controller);
        hrUDlg.show();
        hrUDlg.beginMainTube(ProfileType::HotRolledChannel);
        hrUDlg.findChild<QLineEdit *>("baseLengthEdit")->setText("160");
        auto *applyBtn = hrUDlg.findChild<QPushButton *>("drawApplyBtn");
        applyBtn->click();
        QApplication::processEvents();
        ASSERT_TRUE(hrUDlg.hasCommittedBase());

        hrUDlg.beginVGroove(VGrooveKind::CutBottom);
        hrUDlg.findChild<QCheckBox *>("vgrooveBottomCutCheck")->setChecked(false);
        hrUDlg.findChild<QLineEdit *>("vgrooveRotEdit")->setText("35");
        hrUDlg.findChild<QLineEdit *>("vgrooveClearanceEdit")->setText("28");
        hrUDlg.findChild<QLineEdit *>("vgrooveXEdit")->setText("80");
        applyBtn->click();
        QApplication::processEvents();
        EXPECT_EQ(hrUDlg.committedSpec().smartFeatures.size(), 0u);
        EXPECT_FALSE(hrUDlg.findChild<QLabel *>("drawErrorLabel")->text().isEmpty());

        hrUDlg.findChild<QLineEdit *>("vgrooveRotEdit")->setText("5");
        hrUDlg.findChild<QLineEdit *>("vgrooveClearanceEdit")->setText("15");
        applyBtn->click();
        QApplication::processEvents();
        ASSERT_EQ(hrUDlg.committedSpec().smartFeatures.size(), 1u);

        hrUDlg.findChild<QToolButton *>("drawConfirmBtn")->click();
        QApplication::processEvents();
        EXPECT_EQ(hrUDlg.result(), QDialog::Accepted);
    }

    // 3b. Closed Rectangle with Ribbon Branch -> Nested hole isolation + 3-level reverse-order Nested hole + ArcEnd Reverse + Round V-groove
    {
        DrawPartDialog rectDlg(*controller);
        rectDlg.show();
        rectDlg.beginMainTube(ProfileType::Rectangular);
        rectDlg.findChild<QLineEdit *>("baseWidthEdit")->setText("60");
        rectDlg.findChild<QLineEdit *>("baseHeightEdit")->setText("40");
        rectDlg.findChild<QLineEdit *>("baseRadiusEdit")->setText("3");
        rectDlg.findChild<QLineEdit *>("baseWallEdit")->setText("2");
        rectDlg.findChild<QLineEdit *>("baseLengthEdit")->setText("260");
        auto *applyBtn = rectDlg.findChild<QPushButton *>("drawApplyBtn");
        applyBtn->click();
        QApplication::processEvents();

        // Commit Feature 0: 3-level reverse-order Nested hole (innermost Mark Square 8x8, middle Square 16x16, outer Circular D=26)
        rectDlg.beginNestedHolesWithItems({
            {NestedHoleShapeKind::Square, 0.0, 0.0, 8.0, 8.0, 8.0, 0.0, 0.0, true, 1},
            {NestedHoleShapeKind::Square, 0.0, 0.0, 16.0, 16.0, 16.0, 0.0, 0.0, false, 2},
            {NestedHoleShapeKind::Circular, 0.0, 0.0, 26.0, 26.0, 26.0, 0.0, 0.0, false, -1},
        });
        rectDlg.findChild<QLineEdit *>("branchXEdit")->setText("40");
        applyBtn->click();
        QApplication::processEvents();
        ASSERT_EQ(rectDlg.committedSpec().smartFeatures.size(), 1u);

        // Select Feature 0 in Resource tree, then trigger Ribbon Branch -> Nested hole:
        // MUST open an EMPTY CreateNestedHolesDialog and append Feature 1 without overwriting Feature 0!
        ASSERT_TRUE(rectDlg.selectTreeFeature(0));
        bool openedEmptyForNew = false;
        QTimer::singleShot(0, [&]() {
            if (auto *nd = qobject_cast<CreateNestedHolesDialog *>(QApplication::activeModalWidget())) {
                openedEmptyForNew = nd->holes().empty();
                nd->addHole(NestedHoleShapeKind::Circular);
                nd->findChild<QLineEdit *>("nestedDiaEdit")->setText("14");
                nd->findChild<QToolButton *>("nestedConfirmBtn")->click();
            }
        });
        auto *nestedRibbonAct = rectDlg.findChild<QAction *>("branchNestedHoleAction");
        ASSERT_NE(nestedRibbonAct, nullptr);
        nestedRibbonAct->trigger();
        QApplication::processEvents();
        EXPECT_TRUE(openedEmptyForNew);

        rectDlg.findChild<QLineEdit *>("branchXEdit")->setText("85");
        applyBtn->click();
        QApplication::processEvents();
        ASSERT_EQ(rectDlg.committedSpec().smartFeatures.size(), 2u);
        EXPECT_EQ(std::get<SmartBranchHole>(rectDlg.committedSpec().smartFeatures[0].data).nestedHoles.size(), 3u);
        EXPECT_EQ(std::get<SmartBranchHole>(rectDlg.committedSpec().smartFeatures[1].data).nestedHoles.size(), 1u);

        // Feature 2: Round V-groove at Y=155 (spans ~[117, 193]) + Feature 3: Rear Arc tube top (Reverse=ON, [235, 260])
        rectDlg.beginVGroove(VGrooveKind::Round);
        rectDlg.findChild<QLineEdit *>("vgrooveBendRadiusEdit")->setText("4");
        rectDlg.findChild<QLineEdit *>("vgrooveClearanceEdit")->setText("2");
        rectDlg.findChild<QLineEdit *>("vgrooveXEdit")->setText("155");
        applyBtn->click();
        QApplication::processEvents();
        ASSERT_EQ(rectDlg.committedSpec().smartFeatures.size(), 3u)
            << rectDlg.findChild<QLabel *>("drawErrorLabel")->text().toStdString();

        rectDlg.beginArcEnd();
        rectDlg.findChild<QCheckBox *>("arcReverseAxisCheck")->setChecked(true);
        rectDlg.findChild<QLineEdit *>("arcPenetrationEdit")->setText("25");
        applyBtn->click();
        QApplication::processEvents();
        ASSERT_EQ(rectDlg.committedSpec().smartFeatures.size(), 4u)
            << rectDlg.findChild<QLabel *>("drawErrorLabel")->text().toStdString();

        rectDlg.findChild<QToolButton *>("drawConfirmBtn")->click();
        QApplication::processEvents();
        EXPECT_EQ(rectDlg.result(), QDialog::Accepted);
    }

    ASSERT_EQ(controller->doc().library.size(), 2u);
    const std::string rectPartId = controller->doc().library.back().id;

    // Save & Open .ltcp round-trip, then reopen via ✎ button on part card and verify 3-level reverse tree survives!
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    io::QtAtomicFileStore store;
    QString err;
    const QString ltcpPath = tempDir.filePath("round2-review-composite.ltcp");
    ASSERT_TRUE(controller->saveProject(ltcpPath, store, &err)) << err.toStdString();
    ASSERT_TRUE(controller->openProject(ltcpPath, store, &err)) << err.toStdString();
    ASSERT_TRUE(controller->activatePart(rectPartId));
    QApplication::processEvents();

    auto *penBtn = partsList->findChild<QAbstractButton *>("editDrawnPart-" + QString::fromStdString(rectPartId));
    ASSERT_NE(penBtn, nullptr);
    bool verifiedReEditTree = false;
    QTimer::singleShot(0, [&]() {
        if (auto *dlg = qobject_cast<DrawPartDialog *>(QApplication::activeModalWidget())) {
            EXPECT_EQ(dlg->committedSpec().smartFeatures.size(), 4u);
            if (dlg->selectTreeFeature(0)) {
                QTimer::singleShot(0, [&]() {
                    if (auto *nd = qobject_cast<CreateNestedHolesDialog *>(QApplication::activeModalWidget())) {
                        auto *lst = nd->findChild<QListWidget *>("nestedHoleList");
                        if (lst && lst->count() == 3) {
                            EXPECT_EQ(lst->item(0)->text(), "Circular hole");
                            EXPECT_EQ(lst->item(1)->text(), QStringLiteral("└─ Square hole"));
                            EXPECT_EQ(lst->item(2)->text(), QStringLiteral("   └─ Square hole"));
                            verifiedReEditTree = true;
                        }
                        nd->reject();
                    }
                });
                dlg->editActiveNestedHoles();
            }
            dlg->findChild<QToolButton *>("drawConfirmBtn")->click();
        }
    });
    penBtn->click();
    QApplication::processEvents();
    EXPECT_TRUE(verifiedReEditTree);

    // Nest ALL (both Hot-rolled U steel + composite Rectangle) and evaluate G4 .ltcp 4-axis normals!
    ASSERT_TRUE(controller->autoNest(NestScope::All, {}, 6000.0, 2.0, 0.0, &err)) << err.toStdString();
    ASSERT_EQ(controller->layerProject().results.size(), 2u);
    auto job = controller->prepareJobExport(ResultScope::All, {}, {}, &err);
    ASSERT_NE(job, nullptr) << err.toStdString();
    const QString jobPath = tempDir.filePath("round2-review-g4.ltcp");
    ASSERT_TRUE(controller->writeJobExport(job, jobPath, store, &err)) << err.toStdString();
    const auto decoded = io::readCamJobFile(store, std::filesystem::path(jobPath.toStdWString()));
    const auto evaluated = evaluateCamJob(decoded.job, 1000000);
    ASSERT_TRUE(evaluated.isOk()) << evaluated.error().message;
    ASSERT_FALSE(evaluated.value().empty());
    for (const auto &pt : evaluated.value()) {
        EXPECT_LT(std::abs(pt.normal.x), 1e-9);
        EXPECT_NEAR(pt.normal.length(), 1.0, 1e-6);
    }
}
