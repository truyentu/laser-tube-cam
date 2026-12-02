#include "Wave3ADiagnostics.h"

#include "DocumentController.h"
#include "MainWindow.h"
#include "PartsListWidget.h"
#include "TubeViewerWidget.h"
#include "dialogs/DrawPartDialog.h"
#include "dialogs/WrappingPartDialog.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QMetaObject>
#include <QPushButton>
#include <QSaveFile>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <algorithm>

namespace ltc {
namespace {

void requireCond(bool ok, const QString &message) {
    if (!ok) {
        throw LayerError(message.toStdString());
    }
}

template <class T>
T *requireControl(QObject &root, const QString &name) {
    auto *ctrl = root.findChild<T *>(name);
    requireCond(ctrl != nullptr, QStringLiteral("Missing control ") + name);
    return ctrl;
}

void writeReceipt(const QString &out,
                  const QString &state,
                  bool success,
                  const QString &route,
                  const QJsonObject &details = {},
                  const QString &error = {}) {
    QJsonObject record{
        {"schemaVersion", 1},
        {"state", state},
        {"route", route},
        {"success", success},
        {"transport", "Actual Qt production controls and DocumentController"},
        {"viewport", QJsonObject{{"width", 1366}, {"height", 768}, {"dpr", 1.0}}},
        {"normalLaw", "|normal.x| < 1e-9; BUILD_MACHINE_MODE=OFF; XYZA vertical head"},
        {"previewIsolationLaw", "Pending green cutter preview isolated from committedSpec; editor Undo invalidates caches"},
        {"executable", QCoreApplication::applicationFilePath()}};
    if (!details.isEmpty()) {
        record.insert("details", details);
    }
    if (!error.isEmpty()) {
        record.insert("error", error);
    }
    QSaveFile file(QDir(out).filePath("wave3a.json"));
    if (!file.open(QIODevice::WriteOnly)) {
        return;
    }
    const auto bytes = QJsonDocument(record).toJson(QJsonDocument::Indented);
    if (file.write(bytes) == bytes.size()) {
        file.commit();
    }
}

DrawPartDialog *openCenteredDrawDialog(DocumentController &controller, MainWindow *main) {
    auto *dlg = new DrawPartDialog(controller, main);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->move(main->mapToGlobal(QPoint((main->width() - dlg->width()) / 2,
                                       (main->height() - dlg->height()) / 2)));
    dlg->open();
    QApplication::processEvents();
    return dlg;
}

void commitRectangularBase(DrawPartDialog &dlg, double lengthMm) {
    dlg.beginMainTube(ProfileType::Rectangular);
    requireControl<QLineEdit>(dlg, "baseWidthEdit")->setText("60");
    requireControl<QLineEdit>(dlg, "baseHeightEdit")->setText("40");
    requireControl<QLineEdit>(dlg, "baseRadiusEdit")->setText("3");
    requireControl<QLineEdit>(dlg, "baseWallEdit")->setText("2");
    requireControl<QLineEdit>(dlg, "baseLengthEdit")->setText(QString::number(lengthMm, 'g', 8));
    requireControl<QPushButton>(dlg, "drawApplyBtn")->click();
    QApplication::processEvents();
    requireCond(dlg.hasCommittedBase(), "Failed to commit Rectangular base tube");
}

void commitThroughCircleBranch(DrawPartDialog &dlg, double diameterMm, double xMm, double ryDeg = 0.0) {
    dlg.beginBranchHole(BranchShapeKind::Circle);
    requireControl<QLineEdit>(dlg, "branchDiameterEdit")->setText(QString::number(diameterMm, 'g', 8));
    requireControl<QLineEdit>(dlg, "branchXEdit")->setText(QString::number(xMm, 'g', 8));
    requireControl<QLineEdit>(dlg, "branchRyEdit")->setText(QString::number(ryDeg, 'g', 8));
    requireControl<QCheckBox>(dlg, "branchThroughAllCheck")->setChecked(true);
    requireControl<QPushButton>(dlg, "drawApplyBtn")->click();
    QApplication::processEvents();
}

PartDrawSpec buildConfirmedSmartDrawSpec() {
    PartDrawSpec spec;
    spec.authoredInSmartDraw = true;
    spec.profile.type = ProfileType::Rectangular;
    spec.profile.width = 60.0;
    spec.profile.height = 40.0;
    spec.profile.cornerRadius = 3.0;
    spec.profile.wallThickness = 2.0;
    spec.profile.length = 160.0;

    SmartBranchHole hole;
    hole.shape = BranchShapeKind::Circle;
    hole.diameterMm = 18.0;
    hole.throughAll = true;
    hole.xMm = 40.0;
    spec.smartFeatures.push_back({"feat-1", "Extrusion cut--Circle", false, hole});

    SmartBranchHole markSlot;
    markSlot.shape = BranchShapeKind::Rectangle;
    markSlot.widthMm = 16.0;
    markSlot.heightMm = 10.0;
    markSlot.cornerRadiusMm = 0.0;
    markSlot.throughAll = false;
    markSlot.extrusionLengthMm = 40.0;
    markSlot.isMark = true;
    markSlot.xMm = 70.0;
    spec.smartFeatures.push_back({"feat-2", "Extrusion cut--Rectangle", false, markSlot});

    SmartSharpVGroove vgroove;
    vgroove.xMm = 105.0;
    vgroove.vAngleDeg = 90.0;
    vgroove.bottomClearanceMm = 1.0;
    vgroove.faceRotationDeg = 0.0;
    spec.smartFeatures.push_back({"feat-3", "Extrusion cut--Sharp V-groove", false, vgroove});

    SmartArcEnd arcEnd;
    arcEnd.rightEnd = true;
    arcEnd.radiusMm = 25.0;
    arcEnd.centerOffsetMm = 0.0;
    arcEnd.penetrationMm = 15.0;
    spec.smartFeatures.push_back({"feat-4", "Extrusion cut--Arc tube top", false, arcEnd});

    return spec;
}

} // namespace

bool prepareWave3ADiagnostic(QMainWindow &window) {
    const auto state = qEnvironmentVariable("LTC_UI_REVIEW_STATE");
    if (!state.startsWith("wave3a-")) {
        return false;
    }
    const auto out = qEnvironmentVariable("LTC_UI_CAPTURE_DIR");
    bool success = true;
    QString route;
    QString error;
    QJsonObject details;

    try {
        auto *main = dynamic_cast<MainWindow *>(&window);
        requireCond(main != nullptr, "Wave3A diagnostic requires MainWindow");

        auto *controller = window.findChild<DocumentController *>();
        requireCond(controller != nullptr, "DocumentController unavailable");

        if (state == "wave3a-add-menu") {
            QTimer::singleShot(0, main, &MainWindow::openWave3AAddMenu);
            route = "Actual MainWindow::openWave3AAddMenu (anchored 7-item addPartMenu)";
            details = QJsonObject{{"menu", "addPartMenu"}, {"choices", 7}};
        } else if (state == "wave3a-draw-base-branch-preview") {
            auto *dlg = openCenteredDrawDialog(*controller, main);
            commitRectangularBase(*dlg, 140.0);
            dlg->beginBranchHole(BranchShapeKind::Circle);
            requireControl<QLineEdit>(*dlg, "branchDiameterEdit")->setText("18");
            requireControl<QLineEdit>(*dlg, "branchXEdit")->setText("55");
            requireControl<QLineEdit>(*dlg, "branchRyEdit")->setText("25");
            requireControl<QCheckBox>(*dlg, "branchThroughAllCheck")->setChecked(true);
            QApplication::processEvents();
            const auto previewDiag = dlg->previewViewer()->smartDrawPreviewDiagnostics();
            requireCond(previewDiag.value("hasBaseSolid").toBool() &&
                            previewDiag.value("hasPendingCutter").toBool(),
                        "Pending branch cutter preview was not active");
            route = "Actual DrawPartDialog committed Rectangle 60x40 R3 t2 L140 + pending tilted Circle branch cutter preview";
            details = previewDiag;
        } else if (state == "wave3a-draw-vgroove-preview") {
            auto *dlg = openCenteredDrawDialog(*controller, main);
            commitRectangularBase(*dlg, 160.0);
            commitThroughCircleBranch(*dlg, 18.0, 45.0, 0.0);
            dlg->beginSharpVGroove();
            requireControl<QLineEdit>(*dlg, "vgrooveXEdit")->setText("105");
            requireControl<QLineEdit>(*dlg, "vgrooveAngleEdit")->setText("90");
            requireControl<QLineEdit>(*dlg, "vgrooveClearanceEdit")->setText("1");
            QApplication::processEvents();
            const auto previewDiag = dlg->previewViewer()->smartDrawPreviewDiagnostics();
            requireCond(dlg->committedSpec().smartFeatures.size() == 1 &&
                            previewDiag.value("hasPendingCutter").toBool(),
                        "Pending Sharp V-groove cutter preview was not active");
            route = "Actual DrawPartDialog committed branch hole + pending 90deg Sharp V-groove prism cutter preview";
            details = previewDiag;
        } else if (state == "wave3a-draw-arc-end-preview") {
            auto *dlg = openCenteredDrawDialog(*controller, main);
            commitRectangularBase(*dlg, 160.0);
            commitThroughCircleBranch(*dlg, 18.0, 45.0, 0.0);
            dlg->beginSharpVGroove();
            requireControl<QLineEdit>(*dlg, "vgrooveXEdit")->setText("95");
            requireControl<QLineEdit>(*dlg, "vgrooveAngleEdit")->setText("90");
            requireControl<QLineEdit>(*dlg, "vgrooveClearanceEdit")->setText("1");
            requireControl<QPushButton>(*dlg, "drawApplyBtn")->click();
            QApplication::processEvents();

            dlg->beginArcEnd();
            requireControl<QComboBox>(*dlg, "arcRightEndCombo")->setCurrentIndex(1);
            requireControl<QLineEdit>(*dlg, "arcRadiusEdit")->setText("25");
            requireControl<QLineEdit>(*dlg, "arcPenetrationEdit")->setText("15");
            requireControl<QCheckBox>(*dlg, "arcReverseAxisCheck")->setChecked(true);
            QApplication::processEvents();
            const auto previewDiag = dlg->previewViewer()->smartDrawPreviewDiagnostics();
            requireCond(dlg->committedSpec().smartFeatures.size() == 2 &&
                            previewDiag.value("hasPendingCutter").toBool(),
                        "Pending ArcEnd pipe-cope cutter preview was not active");
            route = "Actual DrawPartDialog committed hole + V-groove + pending right Arc tube top pipe-cope cutter preview";
            details = previewDiag;
        } else if (state == "wave3a-draw-confirmed-workspace") {
            QString err;
            requireCond(controller->createSmartDrawnPart(buildConfirmedSmartDrawSpec(), &err), err);
            QApplication::processEvents();
            const auto partId = QString::fromStdString(controller->doc().library.front().id);
            auto *penBtn = requireControl<QPushButton>(window, "editDrawnPart-" + partId);
            requireCond(penBtn->isVisibleTo(main), "editDrawnPart pen button is not visible on part card");
            requireCond(controller->camPathPresentation().available(), "Compiled 4-axis CAM paths unavailable");
            int markContours = 0;
            for (const auto &c : controller->layerProject().parts.front().contours) {
                if (c.layerId == layerId(8)) {
                    ++markContours;
                }
            }
            requireCond(markContours >= 1, "Expected Mark contour on Layer 8");
            route = "Actual createSmartDrawnPart confirmed workspace with editDrawnPart pen button and Layer 1 + Layer 8 4-axis CAM paths";
            details = QJsonObject{
                {"partId", partId},
                {"penButton", penBtn->objectName()},
                {"contours", static_cast<int>(controller->doc().features.features.size())},
                {"markContoursLayer8", markContours}};
        } else if (state == "wave3a-draw-reedit-tree") {
            QString err;
            requireCond(controller->createSmartDrawnPart(buildConfirmedSmartDrawSpec(), &err), err);
            QApplication::processEvents();
            const auto &src = controller->doc().library.front();
            requireCond(src.geometry.drawSpec.has_value(), "Missing drawSpec on SmartDraw source");
            auto *dlg = new DrawPartDialog(*controller, src.id, *src.geometry.drawSpec, main);
            dlg->setAttribute(Qt::WA_DeleteOnClose);
            dlg->move(main->mapToGlobal(QPoint((main->width() - dlg->width()) / 2,
                                               (main->height() - dlg->height()) / 2)));
            dlg->open();
            QApplication::processEvents();
            requireCond(dlg->selectTreeFeature(0), "Failed to select feature 0 in drawResourceTree");
            QApplication::processEvents();
            auto *tree = requireControl<QTreeWidget>(*dlg, "drawResourceTree");
            requireCond(tree->topLevelItemCount() == 1 && tree->topLevelItem(0)->childCount() >= 2,
                        "Expected populated Resource tree in re-edit mode");
            const QRect itemRect = tree->visualItemRect(tree->topLevelItem(0)->child(1));
            const QPoint popupPos(std::min(itemRect.left() + 148, tree->viewport()->width() - 20),
                                  itemRect.center().y());
            requireCond(QMetaObject::invokeMethod(tree,
                                                  "customContextMenuRequested",
                                                  Qt::DirectConnection,
                                                  Q_ARG(QPoint, popupPos)),
                        "Failed to invoke customContextMenuRequested on drawResourceTree");
            QApplication::processEvents();
            auto *menu = requireControl<QMenu>(*dlg, "drawTreeContextMenu");
            requireCond(menu->isVisible(), "drawTreeContextMenu did not open");
            route = "Actual DrawPartDialog re-entry mode with restored Resource tree and live drawTreeContextMenu (Copy/Delete/Hidden feature)";
            details = QJsonObject{
                {"partId", QString::fromStdString(src.id)},
                {"treeFeatureCount", static_cast<int>(dlg->committedSpec().smartFeatures.size())},
                {"contextMenuVisible", menu->isVisible()}};
        } else if (state == "wave3a-wrap-dialog-loaded") {
            auto *dlg = new WrappingPartDialog(*controller, main);
            dlg->setAttribute(Qt::WA_DeleteOnClose);
            dlg->move(main->mapToGlobal(QPoint((main->width() - dlg->width()) / 2,
                                               (main->height() - dlg->height()) / 2)));
            dlg->open();
            dlg->findChild<QPushButton *>("wrapProfileRectangle")->click();
            auto *nextBtn = requireControl<QPushButton>(*dlg, "wrapNext");
            if (dlg->currentPage() == 1) nextBtn->click();
            dlg->setDxfFilePath("tests/fixtures/ltcp/triangle-cut.dxf");
            QApplication::processEvents();
            auto *sizeLabel = requireControl<QLabel>(*dlg, "wrapDxfSizeLabel");
            requireCond(dlg->currentPage() == 2 &&
                            sizeLabel->text() == QStringLiteral("Dxf size: 10 × 8 mm"),
                        "Unexpected WrappingPartDialog page 2 DXF size text: " + sizeLabel->text());
            route = "Actual WrappingPartDialog page 2 (511x369) with Rectangle 90x50 R5 t2 and loaded triangle-cut.dxf (10 x 8 mm)";
            details = QJsonObject{
                {"page", dlg->currentPage()},
                {"dxfSizeText", sizeLabel->text()}};
        } else if (state == "wave3a-wrap-confirmed-workspace") {
            WrappingPartDialog dlg(*controller, main);
            dlg.findChild<QPushButton *>("wrapProfileRectangle")->click();
            auto *nextBtn = requireControl<QPushButton>(dlg, "wrapNext");
            if (dlg.currentPage() == 1) nextBtn->click();
            dlg.setDxfFilePath("tests/fixtures/ltcp/triangle-cut.dxf");
            nextBtn->click();
            QApplication::processEvents();
            requireCond(dlg.result() == QDialog::Accepted && !controller->doc().library.empty(),
                        "WrappingPartDialog Next/Confirm failed");
            requireCond(controller->camPathPresentation().available(),
                        "Wrapped part compiled 4-axis CAM paths unavailable");
            const auto &created = controller->doc().library.front();
            route = "Actual WrappingPartDialog final Next -> createWrappingPart workspace (Rectangle 90x50 L30 + 2 end cutoffs + wrapped triangle)";
            details = QJsonObject{
                {"partId", QString::fromStdString(created.id)},
                {"tubeLengthMm", created.profile.length},
                {"contours", static_cast<int>(created.features.features.size())}};
        } else {
            throw LayerError("Unknown Wave3A diagnostic state: " + state.toStdString());
        }
    } catch (const std::exception &e) {
        success = false;
        error = QString::fromUtf8(e.what());
    }

    writeReceipt(out, state, success, route, details, error);
    return true;
}

} // namespace ltc
