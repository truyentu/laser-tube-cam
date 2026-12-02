#include "LayoutDiagnostics.h"
#include "CraftViewportDiagnostics.h"
#include "DocumentController.h"
#include "LayerPanelWidget.h"
#include "RibbonToolbar.h"
#include "TubeViewerWidget.h"
#include <QApplication>
#include <QCheckBox>
#include <QDateTime>
#include <QDir>
#include <QDialog>
#include <QFileInfo>
#include <QFontInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMainWindow>
#include <QPainter>
#include <QPushButton>
#include <QSaveFile>
#include <QScreen>
#include <QMenu>
#include <QScrollArea>
#include <QScrollBar>
#include <QTableWidget>
#include <QTimer>
#include <QToolButton>

namespace ltc {
namespace {
QJsonObject sizeData(const QSize &size) { return {{"width", size.width()}, {"height", size.height()}}; }

QJsonObject rectData(const QRect &rect) {
    return {{"x", rect.x()}, {"y", rect.y()}, {"width", rect.width()}, {"height", rect.height()}};
}

QJsonObject widgetData(const QWidget &widget) {
    return {{"geometry", rectData(widget.geometry())},
            {"minimum", sizeData(widget.minimumSize())},
            {"minimumHint", sizeData(widget.minimumSizeHint())},
            {"preferred", sizeData(widget.sizeHint())}};
}

QJsonObject fontData(const QWidget &widget) {
    const auto font = widget.font();
    const QFontInfo resolved(font);
    return {{"family", font.family()}, {"pixelSize", font.pixelSize()},
            {"weight", font.weight()}, {"styleName", font.styleName()},
            {"letterSpacing", font.letterSpacing()},
            {"spacingType", font.letterSpacingType()},
            {"styleStrategy", static_cast<int>(font.styleStrategy())},
            {"hintingPreference", font.hintingPreference()},
            {"resolvedFamily", resolved.family()}, {"resolvedWeight", resolved.weight()},
            {"resolvedStyle", resolved.styleName()}, {"exactMatch", resolved.exactMatch()}};
}

void writeReport(QMainWindow &window, const QString &path) {
    QJsonObject report{{"executable", QApplication::applicationFilePath()},
                       {"pid", static_cast<int>(QApplication::applicationPid())},
                       {"built", QStringLiteral(__DATE__ " " __TIME__)},
                       {"timestamp", QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
                       {"qtVersion", QStringLiteral(QT_VERSION_STR)},
                       {"window", widgetData(window)},
                       {"frame", rectData(window.frameGeometry())},
                       {"maximized", window.isMaximized()}};
    const auto captureDirectory = qEnvironmentVariable("LTC_UI_CAPTURE_DIR");
    if (!captureDirectory.isEmpty()) {
        const auto state = qEnvironmentVariable("LTC_UI_REVIEW_STATE", "empty");
        report.insert(
            "reviewContext",
            QJsonObject{
                {"requestedState", state},
                {"presentationOnly", state != "empty" && !state.startsWith("persistence-")},
                {"scene", qEnvironmentVariable("LTC_UI_REVIEW_SCENE")=="schematic"
                              ? "Capture-only R02 vector schematic, bound to core layer fixture; not OCCT or solver output"
                              : state.startsWith("scene-")
                              ? "Result-owned profile bodies and transformed source boundary3D; real controller-created Circle fixtures; bounded length-only Nest"
                              : state == "empty"
                              ? "Empty real OCCT viewer"
                              : "Real OCCT D100/t2/L100 tube; schematic contour fixture NOT reproduced"},
                  {"fixtureContext", state.startsWith("persistence-")&&qEnvironmentVariable("LTC_UI_PERSISTENCE_SCENARIO")=="g3"
                      ? "Six real reconstructed source worksets: Circle, DXF, STEP, Square, Rectangle, parametric holes; layers/Craft and actual manual/length-Nest commands; no toolpaths"
                      : state.startsWith("persistence-")
                    ? "Actual Circle D100/t2/L100, demand3, locked manual placement and bounded length-Nest; real disk Save/Open via Qt dialog driver"
                    : state.startsWith("layers-")?"Shared R02 profile/part/result/layer fixture; cN aliases map to integer feature IDs":"Presentation only"},
                {"fullState", "VISUAL_COMPARISON_REQUIRED"},
                {"capabilities", "Actual product guards retained; no toolpath/nest/sort/playback implementation simulated"},
                {"fileImported", state=="persistence-open"&&window.property("persistenceSuccess").toBool()},
                {"fileSaved", state=="persistence-save"&&window.property("persistenceSuccess").toBool()},
                {"solverRun", false}});
        if (state.startsWith("wave1a-")) {
            report.insert("reviewContext", QJsonObject{
                {"requestedState", state}, {"presentationOnly", false},
                {"scene", "Real five-profile/miter OCCT geometry; app-owned production-control driver"},
                {"fixtureContext", "Wave 1A closed tubes; actual wizard/Manual STEP/G3/G4 as recorded in wave1a.json"},
                {"fullState", "VISUAL_COMPARISON_REQUIRED"},
                {"desktopInput", "Recorded separately in guarded desktop receipts"}});
        }
        if (state.startsWith("wave1b-")) {
            report.insert("reviewContext", QJsonObject{
                {"requestedState", state}, {"presentationOnly", false},
                {"scene", "Real open steel OCCT geometry and production Qt controls"},
                {"fixtureContext", "Wave 1B L/U/H; wizard, Manual STEP, CF-02, Craft/Nest/G3/G4 recorded in wave1b.json"},
                {"fullState", "VISUAL_COMPARISON_REQUIRED"},
                {"desktopInput", "Recorded separately in guarded desktop receipts"}});
        }
        if (state.startsWith("wave3a-")) {
            report.insert("reviewContext", QJsonObject{
                {"requestedState", state}, {"presentationOnly", false},
                {"scene", "Real Smart Draw OCCT sequential solid/cutter preview and DXF surface wrapping; production Qt controls"},
                {"fixtureContext", "Wave 3A AP-01/AP-02 DrawPartDialog, AP-05 WrappingPartDialog, pen re-edit and 4-axis CAM paths recorded in wave3a.json"},
                {"fullState", "VISUAL_COMPARISON_REQUIRED"},
                {"desktopInput", "Recorded separately in guarded desktop receipts"}});
        }
        // Exercise actual Qt buttons and verify workspace-only selection. Restore L1
        // before the screenshot; the controller must remain untouched by swatches.
        QJsonArray interactions;
        auto *controller = window.findChild<DocumentController *>();
        auto *layers = window.findChild<LayerPanelWidget *>();
        if (controller && layers) {
            const bool dirty = controller->isDirty();
            const auto selection = controller->selectedFeatureIds();
            const auto features = controller->doc().features.features.size();
            bool exclusive = true;
            const bool preserveManualMergeState=state.startsWith("mm-");
            const bool enabled=layers->isEnabled();const int originalView=layers->activeLayer();
            for (int n = 1; !preserveManualMergeState && n <= 8; ++n) {
                auto *button = layers->findChild<QToolButton *>(QString("viewLayer%1").arg(n));
                if (!button) {
                    exclusive = false;
                    break;
                }
                button->click();
                int checked = 0;
                for (auto *other : layers->findChildren<QToolButton *>())
                    checked += other->isChecked();
                exclusive &= layers->activeLayer() == (enabled?n-1:originalView) && checked == 1;
            }
            if (!preserveManualMergeState)
                if (auto *first = layers->findChild<QToolButton *>("viewLayer1"))first->click();
            interactions.append(QJsonObject{
                {"label", preserveManualMergeState?"MM capture retains its natural staged/committed state; unrelated swatch clicks not exercised":enabled?"8 actual view swatch clicks remain exclusive; restored L1":"Busy swatches reject view changes and remain exclusive"}, {"pass", exclusive}});
            interactions.append(QJsonObject{
                {"label", "View clicks preserve document dirty/features/contour selection"},
                {"pass", dirty == controller->isDirty() && selection == controller->selectedFeatureIds() &&
                             features == controller->doc().features.features.size()}});
            report.insert("document",
                          QJsonObject{{"dirty", controller->isDirty()},
                                      {"hasGeometry", controller->doc().importedGeom.hasGeometry()},
                                      {"features", static_cast<int>(features)},
                                      {"generating", controller->isGenerating()}});
        }
        if (auto *table = window.findChild<QTableWidget *>("nestingTable")) {
            QJsonArray headers;
            for (int n = 0; n < table->columnCount(); ++n)
                headers.append(table->horizontalHeaderItem(n)->text());
            report.insert("resultsHeaders", headers);
            report.insert("presentationResultRows", table->rowCount());
        }
        if (auto *ribbon = window.findChild<RibbonToolbar *>()) {
            interactions.append(
                QJsonObject{{"label", "Nest action is distinct from legacy Generate"},
                            {"pass", ribbon->action("tool-nest") &&
                                         ribbon->action("tool-nest") != ribbon->generateAction()}});
            interactions.append(QJsonObject{{"label", "Assign availability follows actual source context"},
                                            {"pass", ribbon->action("assign-layer")->isEnabled()==controller->canAssignLayers()}});
        }
        report.insert("interactionChecks", interactions);
    }
    if (const auto *screen = window.screen()) {
        report.insert("screen", QJsonObject{{"name", screen->name()},
                                            {"geometry", rectData(screen->geometry())},
                                            {"available", rectData(screen->availableGeometry())},
                                            {"devicePixelRatio", screen->devicePixelRatio()}});
    }
    if (const auto *ribbon = window.findChild<RibbonToolbar *>()) {
        report.insert("ribbon", widgetData(*ribbon));
        QJsonArray buttons;
        for (const auto *button : ribbon->findChildren<QToolButton *>()) {
            if (!button->isVisibleTo(ribbon))
                continue;
            const QRect rect(button->mapTo(ribbon, QPoint()), button->size());
            buttons.append(QJsonObject{{"text", button->text()},
                                       {"geometry", rectData(rect)},
                                       {"insideRibbon", ribbon->rect().contains(rect)}});
        }
        report.insert("visibleRibbonButtons", buttons);
    }
    if (const auto *central = window.centralWidget()) {
        report.insert("central", widgetData(*central));
    }
    QJsonArray scrollAreas;
    for (const auto *scroll : window.findChildren<QScrollArea *>()) {
        QJsonObject entry = widgetData(*scroll);
        entry.insert("parentClass", QString::fromLatin1(scroll->parentWidget()->metaObject()->className()));
        entry.insert("viewport", sizeData(scroll->viewport()->size()));
        entry.insert("horizontalMaximum", scroll->horizontalScrollBar()->maximum());
        entry.insert("verticalMaximum", scroll->verticalScrollBar()->maximum());
        if (scroll->widget())
            entry.insert("content", widgetData(*scroll->widget()));
        scrollAreas.append(entry);
    }
    report.insert("scrollAreas", scrollAreas);
    QJsonArray namedWidgets;
    for (const auto *widget : window.findChildren<QWidget *>()) {
        if (widget->objectName().isEmpty())
            continue;
        const QRect rect(widget->mapTo(&window, QPoint()), widget->size());
        namedWidgets.append(QJsonObject{{"name", widget->objectName()},
                                        {"class", widget->metaObject()->className()},
                                        {"rect", rectData(rect)},
                                        {"visible", widget->isVisibleTo(&window)},
                                        {"enabled", widget->isEnabled()}});
    }
    report.insert("namedWidgets", namedWidgets);
    if (!window.property("craftViewportSeed").isNull())
        report.insert("craftViewport", craftViewportDiagnosticRecord(window));
    if (!captureDirectory.isEmpty()) {
        const QDir directory(captureDirectory);
        const auto screenshot = directory.filePath("client.png");
        const auto framebuffer = directory.filePath("occt-framebuffer.png");
        if (QFileInfo::exists(screenshot) || QFileInfo::exists(framebuffer)) {
            qCritical("Refusing to overwrite a UI capture");
            QApplication::exit(2);
            return;
        }
        // QWidget::grab cannot include this native OCCT child reliably. Composite
        // the actual OCCT framebuffer in its exact widget bounds, then its actual
        // Qt child labels. This is an app-owned render, not an OS/occlusion capture.
        auto image = window.grab();
        bool sceneCaptured = false;
        if (auto *viewer = window.findChild<TubeViewerWidget *>()) {
            sceneCaptured = viewer->saveRenderedView(framebuffer);
            if (sceneCaptured) {
                QPainter painter(&image);
                const QPoint position = viewer->mapTo(&window, QPoint());
                painter.drawImage(QRect(position, viewer->size()), QImage(framebuffer));
                for (auto *overlay : viewer->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly)) {
                    if (overlay->isVisibleTo(viewer))
                        painter.drawPixmap(position + overlay->pos(), overlay->grab());
                }
                // Restore the actual Qt modal shade only where the native OCCT
                // framebuffer replaced the QWidget grab. Other shell regions already contain it.
                for(auto* shade:window.findChildren<QWidget*>())if((shade->objectName()=="processModalShade" || shade->objectName()=="nestModalShade" || shade->objectName()=="workspaceMenuShade" || shade->objectName()=="craftModalShade") && shade->isVisible()) {
                    painter.save();painter.setClipRect(QRect(position,viewer->size()));
                    painter.drawPixmap(shade->mapTo(&window,QPoint()),shade->grab());painter.restore();
                }
            }
        }
        QJsonArray dialogs;
        for(auto* widget:QApplication::topLevelWidgets()) {
            auto* dialog=qobject_cast<QDialog*>(widget);
            if(!dialog || !dialog->isVisible() || dialog->parentWidget()!=&window)continue;
            const auto position=window.mapFromGlobal(dialog->pos());
            auto pixmap=dialog->grab();
            QJsonArray nestedFramebuffers;
            for(auto *viewer:dialog->findChildren<TubeViewerWidget*>()) {
                if(!viewer->isVisibleTo(dialog))continue;
                const auto path=directory.filePath(dialog->objectName()+"-"+viewer->objectName()+"-occt.png");
                const bool captured=viewer->saveRenderedView(path);
                if(captured) {
                    QPainter nested(&pixmap);
                    nested.drawImage(QRect(viewer->mapTo(dialog,QPoint()),viewer->size()),QImage(path));
                    for (auto *ov : viewer->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly)) {
                        if (ov->isVisibleTo(viewer))
                            nested.drawPixmap(viewer->mapTo(dialog, QPoint()) + ov->pos(), ov->grab());
                    }
                }
                nestedFramebuffers.append(QJsonObject{{"viewer",viewer->objectName()},{"path",path},{"captured",captured}});
            }
            for (auto *childMenu : dialog->findChildren<QMenu *>(QString(), Qt::FindDirectChildrenOnly)) {
                if (childMenu->objectName() == "drawTreeContextMenu" && childMenu->isVisible()) {
                    QPainter nestedMenuPainter(&pixmap);
                    nestedMenuPainter.drawPixmap(dialog->mapFromGlobal(childMenu->pos()), childMenu->grab());
                }
            }
            // A report notice is its own native dialog owned by the report.
            // Composite that exact child after its owner's shade, never omit it
            // merely because its immediate parent is not MainWindow.
            for(auto *nested:dialog->findChildren<QDialog*>(QString(),Qt::FindDirectChildrenOnly)) {
                if(nested->objectName()!="reportNotice"||!nested->isVisible())continue;
                const auto nestedImage=nested->grab();QPainter painter(&pixmap);
                painter.drawPixmap(dialog->mapFromGlobal(nested->pos()),nestedImage);painter.end();
                nestedImage.save(directory.filePath("reportNotice.png"));
            }
            QPainter painter(&image);painter.drawPixmap(position,pixmap);painter.end();
            const auto dialogPath=directory.filePath(dialog->objectName()+".png");pixmap.save(dialogPath);
            QJsonArray typography;
            for (const auto *child : dialog->findChildren<QWidget *>()) {
                QJsonObject entry{{"name", child->objectName()},
                                  {"class", child->metaObject()->className()},
                                  {"rect", rectData(QRect(child->mapTo(dialog, QPoint()), child->size()))},
                                  {"font", fontData(*child)}};
                if (const auto *label = qobject_cast<const QLabel *>(child))
                    entry.insert("text", label->text());
                typography.append(entry);
            }
            dialogs.append(QJsonObject{{"name",dialog->objectName()},{"rect",rectData(QRect(position,dialog->size()))},{"actualQtDialogGrab",dialogPath},{"nestedFramebuffers",nestedFramebuffers},{"typography", typography}});
        }
        report.insert("dialogs",dialogs);
        QJsonArray menus;
        for(auto *widget:QApplication::topLevelWidgets()) {
            auto *menu=qobject_cast<QMenu*>(widget);
            if(!menu || !menu->isVisible() ||
                 !QStringList{"mergeEntryMenu","manualMergeContextMenu","resultSortMenu","displayMenu","viewMenu","fileMenu","selectMenu","viewLayerMenu","viewThemeMenu","viewLanguageMenu","wave1bProcessMenu","graphic-lead-menu","graphic-clear-menu","drawTreeContextMenu"}.contains(menu->objectName()))continue;
            const auto position=window.mapFromGlobal(menu->pos());
            const auto pixmap=menu->grab();QPainter painter(&image);painter.drawPixmap(position,pixmap);painter.end();
            const auto output=directory.filePath(menu->objectName()+".png");pixmap.save(output);
            QJsonArray actions;for(auto *action:menu->actions())actions.append(QJsonObject{{"text",action->text()},{"enabled",action->isEnabled()},{"checked",action->isChecked()}});
            menus.append(QJsonObject{{"name",menu->objectName()},{"rect",rectData(QRect(position,menu->size()))},{"actions",actions},{"actualQtMenuGrab",output}});
        }
        report.insert("menus",menus);
        if(auto* controller=window.findChild<DocumentController*>()) {
            QJsonArray parts,results;
            for(const auto& p:controller->layerProject().parts) {
                QJsonArray bindings;
                for(const auto& b:p.contours)bindings.append(QJsonObject{{"id",QString::fromStdString(b.localId)},{"displayAlias","c"+QString::fromStdString(b.localId)},
                    {"kind",b.kind==ContourKind::Cutoff?"cutoff":b.kind==ContourKind::Hole?"hole":"mark"},{"layerId",QString::fromStdString(b.layerId)}});
                parts.append(QJsonObject{{"id",QString::fromStdString(p.id)},{"epoch",static_cast<qint64>(p.epoch)},{"craftRevision",static_cast<qint64>(p.craftRevision)},{"bindings",bindings}});
            }
            for(const auto& r:controller->layerProject().results) {
                QJsonArray order;for(const auto &id:r.order)order.append(QString::fromStdString(id));
                QJsonObject result{{"id",QString::fromStdString(r.id)},{"locked",r.locked},{"stale",!r.stale.empty()},{"placements",r.placements},{"order",order}};
                if(r.stock) {const auto &s=*r.stock;result.insert("stock",QJsonObject{{"name",QString::fromStdString(s.name)},
                    {"repeats",s.repeats},{"lengthMm",s.lengthMm},{"spacingMm",s.gapMm},{"reservedTailMm",s.reservedTailMm},
                    {"usedSpanMm",s.usedSpanMm},{"remnantMm",s.lengthMm-s.usedSpanMm}});}
                QJsonArray placements;
                for(const auto &p:r.placementItems)placements.append(QJsonObject{{"id",QString::fromStdString(p.id)},{"partId",QString::fromStdString(p.partId)},{"offsetMm",p.offsetMm},{"lengthMm",p.lengthMm},{"rotationDeg",p.rotationDeg}});
                result.insert("placementItems",placements);
                results.append(result);
            }
            report.insert("layerModel",QJsonObject{{"parts",parts},{"results",results},{"contentRevision",static_cast<qint64>(controller->layerProject().contentRevision)}});
            const auto& profile=controller->doc().profile;
            const auto w=controller->layerWorkspace();QJsonArray selected;
            for(const auto& r:w.selected)selected.append(QString::fromStdString(r.localId));
            report.insert("fixtureState",QJsonObject{{"diameterMm",profile.outerRadius*2},{"wallMm",profile.wallThickness},{"lengthMm",profile.length},
                {"partId",QString::fromStdString(w.partId)},{"resultId",QString::fromStdString(w.resultId)},{"resultContext",w.resultContext},{"selected",selected},
                {"activeLayerId",QString::fromStdString(w.activeLayerId)},{"dirty",controller->isDirty()},{"hasImportedGeometry",controller->doc().importedGeom.hasGeometry()},
                {"statusSemantics", "Diagnostic fixture clean/dirty; no file saved"}});
        }
        const bool saved = image.save(screenshot);
        report.insert("capture",
                      QJsonObject{{"method", "QWidget::grab + actual OCCT ToPixMap + Qt child overlays"},
                                  {"nativeFrameIncluded", false},
                                  {"desktopOcclusionTested", false},
                                  {"screenshot", screenshot},
                                  {"width", image.width()},
                                  {"height", image.height()},
                                  {"devicePixelRatio", image.devicePixelRatio()},
                                  {"occtFramebuffer", sceneCaptured},
                                  {"status", saved && sceneCaptured ? "CAPTURED_VISUAL_CHECK_REQUIRED"
                                                                    : "UNVERIFIED"}});
    }
    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(report).toJson());
        file.commit();
    }
}
} // namespace

void scheduleLayoutReport(QMainWindow &window) {
    auto path = qEnvironmentVariable("LTC_LAYOUT_REPORT");
    const auto captureDirectory = qEnvironmentVariable("LTC_UI_CAPTURE_DIR");
    if (!captureDirectory.isEmpty()) {
        const QDir directory(captureDirectory);
        const auto allowed =
            QDir::cleanPath(QDir::current().absoluteFilePath("debug_output/qt-workspace-r02")) + '/';
        const auto actual = QDir::cleanPath(directory.absolutePath());
        const auto wave1aAllowed =
            QDir::cleanPath(QDir::current().absoluteFilePath("debug_output/wave1a-r52")) + '/';
        const bool wave1a = qEnvironmentVariable("LTC_UI_REVIEW_STATE").startsWith("wave1a-");
        const auto wave1bAllowed = QDir::cleanPath(QDir::current().absoluteFilePath("debug_output/wave1b-r53")) + '/';
        const bool wave1b = qEnvironmentVariable("LTC_UI_REVIEW_STATE").startsWith("wave1b-");
        const auto wave2aAllowed = QDir::cleanPath(QDir::current().absoluteFilePath("debug_output/wave2a-r54")) + '/';
        const bool wave2a = qEnvironmentVariable("LTC_UI_REVIEW_STATE").startsWith("wave2a-");
        const auto wave2bAllowed = QDir::cleanPath(QDir::current().absoluteFilePath("debug_output/wave2b-r55")) + '/';
        const bool wave2b = qEnvironmentVariable("LTC_UI_REVIEW_STATE").startsWith("wave2b-");
        const auto wave3aAllowed = QDir::cleanPath(QDir::current().absoluteFilePath("debug_output/wave3a-r56")) + '/';
        const bool wave3a = qEnvironmentVariable("LTC_UI_REVIEW_STATE").startsWith("wave3a-");
        if ((!actual.startsWith(allowed) && !(wave1a && actual.startsWith(wave1aAllowed)) && !(wave1b && actual.startsWith(wave1bAllowed)) && !(wave2a && actual.startsWith(wave2aAllowed)) && !(wave2b && actual.startsWith(wave2bAllowed)) && !(wave3a && actual.startsWith(wave3aAllowed))) || !directory.exists() ||
            QFileInfo::exists(directory.filePath("layout.json"))) {
            qCritical("Capture requires a new scoped output directory");
            QTimer::singleShot(0, &window, [] { QApplication::exit(2); });
            return;
        }
        path = directory.filePath("layout.json");
    }
    if (path.isEmpty())
        return;
    QTimer::singleShot(1500, &window, [&window, path]() {
        const auto stage = [&path](const char *message) {
            QFile file(path + ".lifecycle.log");
            if (file.open(QIODevice::WriteOnly | QIODevice::Append)) {
                file.write(message); file.write("\n"); file.flush();
            }
        };
        stage("writeReport: begin");
        writeReport(window, path);
        stage("writeReport: returned");
        const bool desktopReview = (qEnvironmentVariable("LTC_UI_REVIEW_STATE").startsWith("wave1a-") &&
            qEnvironmentVariableIntValue("LTC_UI_WAVE1A_KEEP_OPEN") == 1) ||
            (qEnvironmentVariable("LTC_UI_REVIEW_STATE").startsWith("wave1b-") &&
            qEnvironmentVariableIntValue("LTC_UI_WAVE1B_KEEP_OPEN") == 1) ||
            (qEnvironmentVariable("LTC_UI_REVIEW_STATE").startsWith("wave3a-") &&
            qEnvironmentVariableIntValue("LTC_UI_WAVE3A_KEEP_OPEN") == 1);
        if ((!qEnvironmentVariable("LTC_UI_CAPTURE_DIR").isEmpty() && !desktopReview) ||
            qEnvironmentVariableIntValue("LTC_LAYOUT_EXIT_AFTER_REPORT") == 1) {
            stage("quit: begin");
            QApplication::quit();
            stage("quit: returned");
            QTimer::singleShot(300, &window, [path] {
                QFile file(path + ".lifecycle.log");
                if (file.open(QIODevice::WriteOnly | QIODevice::Append))
                    file.write("event loop: still running\n");
            });
        }
    });
}
} // namespace ltc
