#include "Wave2ADiagnostics.h"

#include "DocumentController.h"
#include "RibbonToolbar.h"
#include "TubeViewerWidget.h"
#include "dialogs/BasicCraftDialogs.h"
#include "dialogs/GraphicProcessDialogs.h"
#include "dialogs/ProfileSteelDialog.h"
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QLabel>
#include <QMainWindow>
#include <QMenu>
#include <QPushButton>
#include <QSaveFile>
#include <QTimer>
#include <QToolButton>
#include <algorithm>

namespace ltc {
namespace {
void require(bool ok, const QString &message) {
    if (!ok) throw LayerError(message.toStdString());
}

template <class T>
T *control(QObject &owner, const char *name) {
    auto *value = owner.findChild<T *>(name);
    require(value != nullptr, QStringLiteral("Missing control ") + name);
    return value;
}

void writeRecord(const QString &out, const QJsonObject &record) {
    QSaveFile file(QDir(out).filePath("wave2a.json"));
    require(file.open(QIODevice::WriteOnly), QStringLiteral("Cannot open Wave2A receipt"));
    const auto bytes = QJsonDocument(record).toJson(QJsonDocument::Indented);
    require(file.write(bytes) == bytes.size() && file.commit(), QStringLiteral("Cannot commit Wave2A receipt"));
}

void refresh(QMainWindow &window) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
    if (auto *viewer = window.findChild<TubeViewerWidget *>()) viewer->fitAll();
}

void createCircle(DocumentController &controller) {
    QString error;
    require(controller.createCircle(60, 220, 2, &error), error);
    controller.selectFeature(controller.doc().features.features.front().id);
}

void showCompensationDialog(QMainWindow &window) {
    auto *controller = window.findChild<DocumentController *>();
    require(controller != nullptr, QStringLiteral("Controller unavailable"));
    auto *dialog = new BasicCraftDialog(*controller, CraftOperation::Compensation, &window);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->open();
    control<QComboBox>(*dialog, "craftCorner")->setCurrentIndex(1);
    control<QCheckBox>(*dialog, "craftExtended")->setChecked(true);
    control<QComboBox>(*dialog, "craftExtendedMode")->setCurrentIndex(0);
    control<QComboBox>(*dialog, "craftScope")->setCurrentIndex(1);
    refresh(window);
}

void showPickStrip(QMainWindow &window, CraftPickMode mode) {
    auto *controller = window.findChild<DocumentController *>();
    auto *viewer = window.findChild<TubeViewerWidget *>();
    require(controller && viewer, QStringLiteral("Craft picking controls unavailable"));
    QString error;
    require(controller->compileCamPaths(controller->layerWorkspace().partId, &error), error);
    const auto refs = controller->layerWorkspace().selected;
    require(!refs.empty(), QStringLiteral("No contour selected for picking"));
    if (mode == CraftPickMode::StartPick) {
        controller->placeContourStart(refs.front(), 0.25);
        controller->setCraftClosure(ClosureMode::Overcut, 3.0);
    } else {
        controller->placeContourMicrojoint(refs.front(), ManualMicrojoint{0.62, 2.5, false});
    }
    const auto workspace = controller->layerWorkspace();
    const auto token = QString("%1/%2/%3/%4")
        .arg(controller->layerProject().generation)
        .arg(QString::fromStdString(workspace.partId))
        .arg(workspace.resultContext)
        .arg(QString::fromStdString(workspace.resultId));
    viewer->setCraftPickContext(token, true);
    viewer->setCraftPickMode(mode);
    refresh(window);
}

void showSteelWithOutsideLead(QMainWindow &window) {
    auto *controller = window.findChild<DocumentController *>();
    require(controller != nullptr, QStringLiteral("Controller unavailable"));
    auto *dialog = new ProfileSteelDialog(*controller, &window);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->open();
    control<QComboBox>(*dialog, "steelProfile")->setCurrentIndex(0);
    control<QLineEdit>(*dialog, "steelWidth")->setText("80");
    control<QLineEdit>(*dialog, "steelHeight")->setText("60");
    control<QLineEdit>(*dialog, "steelWall")->setText("4");
    control<QLineEdit>(*dialog, "steelRadius")->setText("4");
    control<QPushButton>(*dialog, "steelNext")->click();
    control<QLineEdit>(*dialog, "steelLength")->setText("220");
    control<QLineEdit>(*dialog, "steelLeftAngle")->setText("30");
    control<QLineEdit>(*dialog, "steelRightAngle")->setText("15");
    control<QPushButton>(*dialog, "steelNext")->click();
    require(dialog->result() == QDialog::Accepted, control<QLabel>(*dialog, "steelError")->text());
    refresh(window);
    require(!controller->doc().features.features.empty(), QStringLiteral("Steel feature producer returned no contours"));
    controller->selectAllFeatures();
    auto leadDraft = controller->beginCraft(CraftOperation::Lead);
    leadDraft.request.all = true;
    auto &lead = std::get<LeadIntent>(leadDraft.request.settings);
    lead.in.type = LeadType::Straight; lead.in.length = 5.0;
    lead.out.type = LeadType::Straight; lead.out.length = 5.0;
    controller->commitCraft(leadDraft);
    controller->selectFeature(controller->doc().features.features.front().id);
    controller->applyLeadOutsidePlate(8.0, 6.0);
    refresh(window);
}
}

bool prepareWave2ADiagnostic(QMainWindow &window) {
    const auto state = qEnvironmentVariable("LTC_UI_REVIEW_STATE");
    if (!state.startsWith("wave2a-")) return false;
    const auto out = qEnvironmentVariable("LTC_UI_CAPTURE_DIR");
    QJsonObject record{{"state", state},
                       {"transport", "Actual Qt production controls and DocumentController; app-owned capture"},
                       {"fullState", "VISUAL_COMPARISON_REQUIRED"},
                       {"normalLaw", "|normalLocal.x| < 1e-9; 4-axis vertical head"}};
    try {
        const auto root = QFileInfo(QDir::current().filePath("debug_output")).canonicalFilePath() + "/";
        const auto actual = QFileInfo(out).canonicalFilePath() + "/";
        require(!root.isEmpty() && actual.startsWith(root, Qt::CaseInsensitive),
                QStringLiteral("Wave2A diagnostic output is outside debug_output"));
        auto *controller = window.findChild<DocumentController *>();
        auto *ribbon = window.findChild<RibbonToolbar *>();
        require(controller && ribbon, QStringLiteral("Wave2A shell unavailable"));

        if (state == "wave2a-comp-extended-dialog") {
            createCircle(*controller); refresh(window); showCompensationDialog(window);
            record.insert("dialog", "620x444");
        } else if (state == "wave2a-oblique-max" || state == "wave2a-oblique-min") {
            const auto step = QDir::current().filePath("debug_output/wave2a-oblique-t6.step");
            require(QFileInfo::exists(step), QStringLiteral("Oblique STEP fixture missing"));
            controller->importStep(step); refresh(window);
            require(!controller->doc().features.features.empty(), QStringLiteral("STEP contour unavailable"));
            controller->selectFeature(controller->doc().features.features.front().id);
            auto draft = controller->beginCraft(CraftOperation::Compensation);
            draft.request.all = true;
            auto &settings = std::get<CompensationIntent>(draft.request.settings);
            settings.distance = 0.0; settings.corner = CompensationCorner::Round;
            settings.allowExtended = true;
            settings.extendedMode = state.endsWith("max") ? ExtendedCompensationMode::MaxCutting
                                                            : ExtendedCompensationMode::MinCutting;
            controller->commitCraft(draft); refresh(window);
            record.insert("fixture", "debug_output/wave2a-oblique-t6.step");
            record.insert("extendedMode", state.endsWith("max") ? "MaxCutting" : "MinCutting");
            record.insert("wallThicknessMm", 6.0); record.insert("angleDeg", 45.0);
        } else if (state == "wave2a-picked-start-overcut" || state == "wave2a-picked-microjoint") {
            createCircle(*controller); refresh(window);
            showPickStrip(window, state.endsWith("microjoint") ? CraftPickMode::MicrojointPick : CraftPickMode::StartPick);
            record.insert("pickStrip", true);
            record.insert("closure", state.endsWith("overcut") ? "Overcut 3 mm" : "manual microjoint 2.5 mm");
        } else if (state == "wave2a-lead-menu" || state == "wave2a-clear-menu") {
            createCircle(*controller); refresh(window);
            const auto id = state.endsWith("lead-menu") ? QStringLiteral("tool-lead") : QStringLiteral("tool-clear");
            auto *action = ribbon->action(id); require(action && action->menu(), QStringLiteral("Graphic process menu unavailable"));
            auto *button = ribbon->findChild<QToolButton *>(id); require(button != nullptr, QStringLiteral("Graphic process button unavailable"));
            action->menu()->popup(button->mapToGlobal(QPoint(0, button->height())));
            record.insert("menu", id == "tool-lead" ? "Lead" : "Clear");
        } else if (state == "wave2a-move-dialog") {
            PartDrawSpec spec;
            spec.profile.type = ProfileType::Rectangular;
            spec.profile.width = spec.profile.height = 80;
            spec.profile.wallThickness = 2;
            spec.profile.length = 220;
            spec.holes = {{HoleSpec::Rect, 100, 0, 0, 20, 30, true}};
            QString error;
            require(controller->createStandardPart(spec, &error), error);
            const auto &features = controller->doc().features.features;
            const auto hole = std::find_if(features.begin(), features.end(), [](const auto &f) { return !f.isEndCut(); });
            require(hole != features.end(), QStringLiteral("Move fixture has no hole"));
            controller->selectFeature(hole->id);
            require(controller->compileCamPaths(controller->layerWorkspace().partId, &error), error);
            require(controller->moveCraft({12.0, -3.0}).changed == 1,
                    QStringLiteral("Move fixture did not commit the hole shift"));
            refresh(window);
            auto *dialog = new MoveGraphicDialog(*controller, &window); dialog->setAttribute(Qt::WA_DeleteOnClose); dialog->open();
            require(control<QLineEdit>(*dialog, "moveXEdit")->isEnabled(), QStringLiteral("Hole axial Move is disabled"));
            record.insert("dialog", "Move graphic"); record.insert("committedShift", QJsonObject{{"dxMm", 12.0}, {"dyMm", -3.0}});
            record.insert("reopenedInputs", QJsonObject{{"dxMm", 0.0}, {"dyMm", 0.0}});
        } else if (state == "wave2a-angle-outside-lead") {
            showSteelWithOutsideLead(window); record.insert("profile", "Angle");
            record.insert("outsidePlate", QJsonObject{{"inMm", 8.0}, {"outMm", 6.0}});
        } else {
            throw LayerError(QStringLiteral("Unknown Wave2A diagnostic state").toStdString());
        }
        if (state == "wave2a-oblique-max" || state == "wave2a-oblique-min" ||
            state == "wave2a-picked-start-overcut" || state == "wave2a-picked-microjoint" ||
            state == "wave2a-move-dialog" || state == "wave2a-angle-outside-lead") {
            auto *viewer = window.findChild<TubeViewerWidget *>();
            require(viewer != nullptr, QStringLiteral("Path viewer unavailable"));
            // Production display toggle, diagnostic context only: expose the
            // green cut / white original / orange gap without the solid hiding it.
            viewer->setShowTube(false);
            refresh(window);
            record.insert("displayContext", "Path-only: stock solid hidden with production display toggle");
            record.insert("camScene", viewer->camSceneDiagnostics());
        }
        record.insert("success", true);
    } catch (const std::exception &error) { record.insert("success", false); record.insert("error", QString::fromUtf8(error.what())); }
    try { writeRecord(out, record); } catch (...) { }
    return true;
}
} // namespace ltc
