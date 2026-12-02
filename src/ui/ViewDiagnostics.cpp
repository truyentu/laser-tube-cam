#include "ViewDiagnostics.h"
#include "ViewTools.h"
#include "DocumentController.h"
#include "TubeViewerWidget.h"
#include "RibbonToolbar.h"
#include <io/ProjectFile.h>
#include <io/QtAtomicFileStore.h>
#include <QMainWindow>
#include <QApplication>
#include <QCheckBox>
#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QSaveFile>
#include <QTimer>
#include <QToolButton>
#include <QDateTime>

namespace ltc {
namespace {
QString projectHash(DocumentController& c) {
    return QString::fromLatin1(QCryptographicHash::hash(QByteArray::fromStdString(io::encodeProject(c.captureProject())),QCryptographicHash::Sha256).toHex());
}
void saveRecord(QMainWindow& window,const QString& directory) {
    auto out=window.property("viewDiagnosticSeed").toJsonObject();
    auto* c=window.findChild<DocumentController*>();auto* viewer=window.findChild<TubeViewerWidget*>();
    if(c&&viewer) {
        out["recordedAt"]=QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
        out["projectSha256"]=projectHash(*c);out["contentRevision"]=static_cast<qint64>(c->layerProject().contentRevision);
        out["view"]=viewer->viewToolDiagnostics();out["cam"]=viewer->camSceneDiagnostics();
        const auto inventory=inspectView(*c);out["contours"]=static_cast<int>(inventory.contours.size());
        QJsonArray pseudo;for(const auto& contour:inventory.contours)if(contour.pseudo)pseudo.append(QString::fromStdString(contour.key));
        out["pseudoRefs"]=pseudo;
        if(auto* scope=window.findChild<QLabel*>("playbackScope"))out["selectionScope"]=scope->text();
        QJsonArray selected;for(const auto& id:c->selectedFeatureIds())selected.append(id);out["selected"]=selected;
        QJsonArray actions;for(auto* a:window.findChildren<QAction*>())if(a->objectName().startsWith("display-")||a->objectName().startsWith("tool-measure"))
            actions.append(QJsonObject{{"id",a->objectName()},{"enabled",a->isEnabled()},{"checked",a->isChecked()}});
        out["actions"]=actions;out["dirty"]=c->isDirty();
    }
    QSaveFile file(QDir(directory).filePath("view.json"));file.setDirectWriteFallback(false);
    if(file.open(QIODevice::WriteOnly)){file.write(QJsonDocument(out).toJson());file.commit();}
}
}
bool prepareViewDiagnostic(QMainWindow& window) {
    const auto state=qEnvironmentVariable("LTC_UI_REVIEW_STATE");if(!state.startsWith("vw-"))return false;
    const auto desktop=qEnvironmentVariable("LTC_UI_VIEW_DESKTOP_DIR");
    const auto out=desktop.isEmpty()?qEnvironmentVariable("LTC_UI_CAPTURE_DIR"):desktop;
    QJsonObject seed{{"state",state},{"fixture","F01 actual Circle D50/t2/L200; Start90"},
        {"transport",desktop.isEmpty()?"app-owned actual Qt/controller diagnostic":"exact-app desktop; real producer fixture"},
        {"nativeParity","UNVERIFIED"},{"physicalResultCam","REQUIRES_CURRENT_SOURCE_CACHES"}};
    try {
        const auto root=QFileInfo(QDir::current().filePath("debug_output")).canonicalFilePath()+"/";
        const auto actual=QFileInfo(out).canonicalFilePath()+"/";
        if(root=="/"||!actual.startsWith(root,Qt::CaseInsensitive)||!QDir(out).exists())throw LayerError("Invalid View diagnostic directory");
        auto* c=window.findChild<DocumentController*>();auto* viewer=window.findChild<TubeViewerWidget*>();auto* ribbon=window.findChild<RibbonToolbar*>();
        if(!c||!viewer||!ribbon)throw LayerError("Missing View dependencies");
        const bool pseudoState=state.startsWith("vw-pseudo-");
        QString error;if(state!="vw-empty") {
            if(state=="vw-mixed"||state=="vw-raw-mixed"||state=="vw-rect-result") {
                auto& profile=c->docMutable().profile;profile=TubeProfile{};
                profile.outerRadius=25;profile.length=200;profile.wallThickness=2;
                if(state=="vw-rect-result") {profile.type=ProfileType::Rectangular;profile.width=60;profile.height=40;}
                auto prepared=c->prepareDxf(state=="vw-rect-result"?"tests/fixtures/ltcp/view-rect-faces.dxf":"tests/fixtures/ltcp/cv-hole-mark.dxf");
                if(!prepared.success)throw LayerError(prepared.message.toStdString());
                LayerImportOptions mapping;mapping.recognize=true;mapping.targets={{"CUT",layerId(2)},{"MARK",layerId(8)}};
                if(state=="vw-rect-result")mapping.targets={{"BOTTOM",layerId(1)},{"RIGHT",layerId(2)},{"UP",layerId(3)},{"LEFT",layerId(4)}};
                if(!c->commitImport(prepared,mapping,&error))throw LayerError(error.toStdString());
                if(state=="vw-mixed") {auto lead=c->beginCraft(CraftOperation::Lead);lead.request.all=true;lead.request.settings=LeadIntent{};c->commitCraft(lead);}
                seed["fixture"]="Actual accepted DXF closed hole/L2 + open mark/L8 and committed lead";
                if(state=="vw-raw-mixed")seed["fixture"]="Actual raw DXF closed hole/L2 + two-point open mark/L8; no CAM";
                if(state=="vw-rect-result")seed["fixture"]="Actual accepted DXF on Rectangle60x40; four planar holes, placed once and rotated90";
            }else if(!c->createCircle(50,200,2,&error))throw LayerError(error.toStdString());
            if(state=="vw-result"||state=="vw-stale"||state=="vw-result-paths"||pseudoState)
                if(!c->setPartDemand(c->layerWorkspace().partId,pseudoState?3:2))throw LayerError("Cannot set diagnostic demand");
            if(state!="vw-raw"&&state!="vw-raw-mixed") {
                auto draft=c->beginCraft(CraftOperation::Start);draft.request.all=true;StartIntent start;start.angle=90;draft.request.settings=start;c->commitCraft(draft);
            }
            if(auto* library=window.findChild<QWidget*>("camLibrary"))
                for(auto* check:library->findChildren<QCheckBox*>())check->setChecked(false);
        }
        if(state=="vw-result"||state=="vw-stale"||state=="vw-result-paths"||state=="vw-rect-result"||pseudoState) {
            const auto part=c->layerWorkspace().partId;
            if(!c->createManualStock(part,6000,2,0,&error))throw LayerError(error.toStdString());const auto result=c->layerProject().results.back().id;
            if(!c->placeManualResult(result,part,&error))throw LayerError(error.toStdString());
            if(state!="vw-rect-result"&&!c->placeManualResult(result,part,&error))throw LayerError(error.toStdString());
            if(state=="vw-result-paths"||state=="vw-rect-result") {
                const auto placed=c->layerProject().results.back().placementItems.back().id;
                if(!c->rotateManualPlacement(result,placed,90,&error))throw LayerError(error.toStdString());
            }
            c->setLayerResultContext(result);if(state=="vw-stale")c->setPartDemand(part,3);
            if(state!="vw-rect-result")seed["fixture"]="Actual Circle, manual stock/two placements; transform once";
            if(pseudoState) {
                if(!c->placeManualResult(result,part,&error))throw LayerError(error.toStdString());
                const auto members=c->layerProject().results.back().placementItems;
                auto draft=c->prepareManualMerge(result,{members[0].id,members[1].id},&error);
                if(!draft||!c->commitManualMerge(*draft,&error))throw LayerError(error.toStdString());
                seed["fixture"]="Actual Circle D50/t2/L200, demand3, three manual placements; real Merge of first two, third occurrence unmerged";
                seed["authoringRoute"]="Diagnostic invokes the real approved producer command; new Manual Merge UI remains unapproved";
            }
        }
        if(!desktop.isEmpty()) {
            io::QtAtomicFileStore store;const auto file=QDir(out).filePath("editable-fixture.ltcp");
            if(QFileInfo::exists(file)||!c->saveProject(file,store,&error))throw LayerError("Cannot save owned View QA fixture");
            seed["editableFixture"]=file;
        }
        seed["beforeViewProjectSha256"]=projectHash(*c);seed["success"]=true;window.setProperty("viewDiagnosticSeed",seed);
        QTimer::singleShot(120,&window,[&window,c,viewer,ribbon,state,out] {
            viewer->setViewPreset(state=="vw-front"?"front":"full");
            const auto popup=[&](const QString& id){auto* a=ribbon->action(id);if(a&&a->menu()){auto* b=ribbon->findChild<QToolButton*>(id);a->menu()->popup(b?b->mapToGlobal(QPoint(0,b->height()+7)):window.mapToGlobal(QPoint(50,108)));}};
            if(state=="vw-select"||state=="vw-layer")popup("tool-select");
            if(state=="vw-display"||state=="vw-theme"||state=="vw-language"||state=="vw-empty")popup("tool-display");
            if(state=="vw-view")popup("tool-view");
            if(state=="vw-layer"||state=="vw-theme"||state=="vw-language") {
                const QString id=state=="vw-layer"?"select-layer":state=="vw-theme"?"display-theme":"display-language";
                auto* a=ribbon->action(id);auto* parent=state=="vw-layer"?ribbon->action("tool-select")->menu():ribbon->displayAction()->menu();
                a->menu()->setObjectName(state=="vw-layer"?"viewLayerMenu":state=="vw-theme"?"viewThemeMenu":"viewLanguageMenu");
                a->menu()->popup(parent->mapToGlobal(QPoint(parent->width(),parent->actionGeometry(a).top()-4)));
            }
            if(state=="vw-advanced"||state=="vw-invalid") {
                ribbon->action("select-advanced")->trigger();
                if(state=="vw-invalid")if(auto* dialog=window.findChild<QDialog*>("viewAdvancedDialog")) {
                    dialog->findChild<QLineEdit*>("filter-min")->setText("150");dialog->findChild<QLineEdit*>("filter-max")->setText("100");
                    dialog->findChild<QPushButton*>("advanced-confirm")->click();
                }
            }
            if(state.startsWith("vw-measure-")) {
                ribbon->action("tool-measure")->trigger();
                if(state!="vw-measure-ready")viewer->acceptMeasurePoint({0,25,0});
                if(state=="vw-measure-result")viewer->acceptMeasurePoint({200,25,0});
            }
            if(state=="vw-overlays") {ribbon->action("display-normals")->trigger();ribbon->action("display-processing")->trigger();}
            if(state=="vw-similar") {c->selectFeature(c->doc().features.features.front().id);ribbon->action("select-similar")->trigger();}
            if(state=="vw-section"||state=="vw-result-paths"||state=="vw-rect-result")ribbon->action("display-section")->trigger();
            if(state=="vw-travel"||state=="vw-result-paths")ribbon->action("display-travel")->trigger();
            if(state=="vw-result-paths") {ribbon->action("display-normals")->trigger();ribbon->action("display-processing")->trigger();ribbon->action("display-layout")->trigger();}
            if(state=="vw-mixed"||state=="vw-raw-mixed")ribbon->action("display-unclosed")->trigger();
            if(state=="vw-mixed")ribbon->action("display-lead")->trigger();
            if(state=="vw-rect-result")ribbon->action("select-up")->trigger();
            if(state=="vw-dark")ribbon->action("theme-dark")->trigger();
            if(state.startsWith("vw-pseudo-")) {
                ribbon->action("select-pseudo")->trigger();
                if(state=="vw-pseudo-select")popup("tool-select");
                if(state=="vw-pseudo-advanced") {
                    ribbon->action("select-advanced")->trigger();
                    if(auto* dialog=window.findChild<QDialog*>("viewAdvancedDialog")) {
                        dialog->findChild<QCheckBox*>("type-1")->setChecked(true);
                        dialog->findChild<QAbstractButton*>("range-3")->setChecked(true);
                    }
                }
            }
            saveRecord(window,out);
        });
        if(!desktop.isEmpty()) {
            auto* timer=new QTimer(&window);timer->setInterval(500);QObject::connect(timer,&QTimer::timeout,&window,[&window,out]{saveRecord(window,out);});timer->start();
        }
    }catch(const std::exception& e){seed["success"]=false;seed["error"]=QString::fromUtf8(e.what());window.setProperty("viewDiagnosticSeed",seed);saveRecord(window,out);}
    return true;
}
}
