#include "CraftViewportDiagnostics.h"
#include "DocumentController.h"
#include "TubeViewerWidget.h"
#include "RibbonToolbar.h"
#include "dialogs/BasicCraftDialogs.h"
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <wrapping/DxfWrapStage.h>
#include <io/QtAtomicFileStore.h>
#include <io/ProjectFile.h>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QPushButton>
#include <QSaveFile>
#include <QTimer>
#include <cmath>

namespace ltc {
namespace {
void require(bool ok, const QString& message) { if(!ok) throw LayerError(message.toStdString()); }
QString hash(const std::string& bytes) {
    return QString::fromLatin1(QCryptographicHash::hash(QByteArray::fromStdString(bytes),QCryptographicHash::Sha256).toHex());
}
void saveRecord(QMainWindow& window, const QString& out) {
    QSaveFile file(QDir(out).filePath("craft-viewport.json"));file.setDirectWriteFallback(false);
    require(file.open(QIODevice::WriteOnly),"Cannot open Craft diagnostic receipt");
    const auto bytes=QJsonDocument(craftViewportDiagnosticRecord(window)).toJson();
    require(file.write(bytes)==bytes.size()&&file.commit(),"Cannot commit Craft diagnostic receipt");
}
void apply(DocumentController& c, CraftOperation operation, CraftSettings settings) {
    auto draft=c.beginCraft(operation);draft.request.all=true;draft.request.settings=std::move(settings);
    c.commitCraft(draft);
}
void importDxf(DocumentController& c, const QString& path, bool transformed) {
    auto& profile=c.docMutable().profile;profile=TubeProfile{};
    profile.outerRadius=25;profile.length=200;profile.wallThickness=2;
    auto prepared=c.prepareDxf(path);require(prepared.success,prepared.message);
    if(transformed) {
        // Actual accepted chart wrap: one axial translation and one seam rotation.
        prepared.source.geometry.wrapAlignment={5,25*20*std::acos(-1.)/180,0,1};
        auto mapper=GeometryFactory::createSurfaceMapper();mapper->setTubeProfile(profile);
        auto wrapped=DxfWrapStage{}.execute(prepared.source.geometry,profile,*mapper);
        require(wrapped.success,QString::fromStdString(wrapped.errorMessage));
        prepared.source.features=std::move(wrapped.features);
    }
    LayerImportOptions mapping;mapping.recognize=true;
    mapping.targets={{"CUT",layerId(2)}};
    if(!transformed)mapping.targets.emplace("MARK",layerId(8));
    QString error;require(c.commitImport(prepared,mapping,&error),error);
}
}

QJsonObject craftViewportDiagnosticRecord(QMainWindow& window) {
    QJsonObject out=window.property("craftViewportSeed").toJsonObject();
    if(out.contains("error"))return out;
    auto* c=window.findChild<DocumentController*>();auto* viewer=window.findChild<TubeViewerWidget*>();
    if(!c||!viewer)return out;
    try {
        const auto w=c->layerWorkspace();const auto presentation=c->camPathPresentation();
        out.insert("contentRevision",static_cast<qint64>(c->layerProject().contentRevision));
        out.insert("generation",static_cast<qint64>(c->layerProject().generation));
        out.insert("dirty",c->isDirty());out.insert("projectPath",c->projectFilename());
        out.insert("serializedProjectSha256",hash(io::encodeProject(c->captureProject())));
        out.insert("sceneAvailable",presentation.available());out.insert("reason",presentation.unavailableReason);
        out.insert("resultContext",w.resultContext);out.insert("currentPart",QString::fromStdString(w.partId));
        QJsonArray selected;for(const auto& ref:w.selected)selected.append(QString::fromStdString(ref.localId));
        out.insert("selected",selected);out.insert("viewer",viewer->camSceneDiagnostics());
        QJsonArray parts;
        for(const auto& p:c->layerProject().parts) {
            QJsonArray contours;for(const auto& b:p.contours) contours.append(QJsonObject{
                {"id",QString::fromStdString(b.localId)},{"layer",QString::fromStdString(b.layerId)},
                {"kind",b.kind==ContourKind::Cutoff?"cutoff":b.kind==ContourKind::Hole?"hole":"mark"}});
            parts.append(QJsonObject{{"id",QString::fromStdString(p.id)},
                {"craftRevision",static_cast<qint64>(p.craftRevision)},{"contours",contours}});
        }
        out.insert("parts",parts);out.insert("success",true);
    } catch(const std::exception& e) {out.insert("success",false);out.insert("error",QString::fromUtf8(e.what()));}
    return out;
}

bool prepareCraftViewportDiagnostic(QMainWindow& window) {
    const auto state=qEnvironmentVariable("LTC_UI_REVIEW_STATE");
    if(!state.startsWith("cv-"))return false;
    const auto desktop=qEnvironmentVariable("LTC_UI_CV_DESKTOP_DIR");
    const auto out=desktop.isEmpty()?qEnvironmentVariable("LTC_UI_CAPTURE_DIR"):desktop;
    QJsonObject seed{{"state",state},{"transport",desktop.isEmpty()?"app-owned real producer diagnostic":"Pillow/GDI; real producer seed only"},
        {"nativeParity","UNVERIFIED"},{"fullState","VISUAL_COMPARISON_REQUIRED"}};
    try {
        const auto root=QFileInfo(QDir::current().filePath("debug_output")).canonicalFilePath()+"/";
        const auto actual=QFileInfo(out).canonicalFilePath()+"/";
        require(root!="/"&&actual.startsWith(root,Qt::CaseInsensitive)&&QDir(out).exists(),"Invalid Craft diagnostic directory");
        auto* c=window.findChild<DocumentController*>();require(c!=nullptr,"Missing controller");QString error;
        const bool mixed=QStringList{"cv-lead-line","cv-lead-arc","cv-comp","cv-layers","cv-stale","cv-error","cv-error-dismissed","cv-display-menu"}.contains(state);
        const bool workspace=state=="cv-workspace"||state=="cv-result";
        if(mixed) {
            importDxf(*c,"tests/fixtures/ltcp/cv-hole-mark.dxf",false);
            seed.insert("fixture","F02-B actual DXF hole + open mark");
            seed.insert("contextStatus","CV-R02-P1/F02-B source recipe; visual comparison required");
            seed.insert("fixtureLimit","Two actual DXF contours only: hole/L2 and open mark/L8. F01 covers cutoff/L1 independently; no fabricated cutoff IDs/geometry.");
        } else if(state=="cv-transformed") {
            importDxf(*c,"tests/fixtures/ltcp/g4-line-arc-circle.dxf",true);
            seed.insert("fixture","F04 actual accepted DXF, x+5 and seam+20deg once");
            seed.insert("contextStatus","CV-R02-P1/F04 actual analytic loops and one wrap transform; visual comparison required");
        } else if(state=="cv-step") {
            c->importStep("tests/fixtures/ltcp/g4-D50-t2-L200-hole.step");
            require(c->doc().library.size()==1,"STEP producer did not append");seed.insert("fixture","F04 actual accepted STEP");
            seed.insert("contextStatus","Supplementary actual source; no exact target PNG");
        } else {
            require(c->createCircle(workspace?100:50,workspace?100:200,2,&error),error);
            seed.insert("fixture",workspace?"F05":"F01");seed.insert("contextStatus","Same source recipe; OCCT projection separately pinned");
            if(state=="cv-rectangle") {
                auto file=c->captureProject();auto& p=file.project.parts.front();
                p.profile.kind=CamProfileKind::Rectangle;p.profile.widthMm=60;p.profile.heightMm=40;
                TubeProfile runtime;runtime.type=ProfileType::Rectangular;runtime.width=60;runtime.height=40;runtime.length=200;runtime.wallThickness=2;
                p.sectionKey=stockSectionKey(runtime);
                io::QtAtomicFileStore store;const auto fixture=QDir(out).filePath("rectangle.ltcp");
                require(!QFileInfo::exists(fixture),"Rectangle fixture already exists");
                DocumentState initial(file.project);
                io::saveProjectFile(store,std::filesystem::path(fixture.toStdWString()),initial,file);
                require(c->openProject(fixture,store,&error),error);seed.insert("fixture","F03 actual portable Rectangle60x40/t2/L200");
            }
        }
        const auto part=c->layerWorkspace().partId;
        if(workspace) {
            require(c->setPartDemand(part,3),"Cannot set demand3");
            require(c->createManualStock(part,6000,2,0,&error),error);const auto manual=c->layerProject().results.back().id;
            require(c->placeManualResult(manual,part,&error)&&c->setResultLocked(manual,true,&error),error);
            require(c->autoNest(NestScope::All,{},6000,2,0,&error),error);
            c->setLayerPartContext();
            if(auto* library=window.findChild<QWidget*>("camLibrary"))
                for(auto* check:library->findChildren<QCheckBox*>())check->setChecked(true);
        }
        if(auto* library=window.findChild<QWidget*>("camLibrary"))
            for(auto* check:library->findChildren<QCheckBox*>())check->setChecked(workspace);
        if(state=="cv-start"||state=="cv-starts-off") {StartIntent start;start.angle=90;apply(*c,CraftOperation::Start,start);}
        else if(state=="cv-lead-line"||state=="cv-lead-arc") {
            LeadIntent lead;if(state=="cv-lead-arc")lead.in.type=LeadType::Arc;apply(*c,CraftOperation::Lead,lead);
        } else if(state=="cv-comp")apply(*c,CraftOperation::Compensation,CompensationIntent{1,CompensationSide::Inward});
        else if(state=="cv-micro-count"||state=="cv-micro-interval") {
            MicrojointIntent joint;if(state=="cv-micro-interval")joint.method=JointMethod::Interval;
            apply(*c,CraftOperation::Microjoint,joint);
        } else if(state!="cv-raw"&&state!="cv-desktop"&&state!="cv-empty")require(c->compileCamPaths(part,&error),error);
        if(state=="cv-layers")c->selectFeature(c->doc().features.features.front().id);
        if(state=="cv-stale") {auto assign=c->beginLayerAssign();assign.all=true;assign.target=layerId(1);c->commitAssign(assign);}
        if(state=="cv-result")c->setLayerResultContext(c->layerProject().results.front().id);
        if(state=="cv-empty")require(c->newProject(true),"Cannot create empty diagnostic project");
        if(state=="cv-starts-off")window.findChild<RibbonToolbar*>()->action("display-starts")->trigger();
        if(!desktop.isEmpty()) {
            io::QtAtomicFileStore store;const auto fixture=QDir(out).filePath("editable-fixture.ltcp");
            require(!QFileInfo::exists(fixture)&&c->saveProject(fixture,store,&error),error);
            seed.insert("editableFixture",fixture);
            for(auto signal:{&DocumentController::layersChanged,&DocumentController::selectionChanged,&DocumentController::camPresentationChanged,
                    &DocumentController::documentChanged,&DocumentController::currentPartChanged})
                QObject::connect(c,signal,&window,[&window,out]{QTimer::singleShot(0,&window,[&window,out]{saveRecord(window,out);});});
        }
        if(state=="cv-error"||state=="cv-error-dismissed") {
            // Opt-in QA only: use the real form and its actual Apply/Cancel
            // buttons over a previously compiled valid source, not a direct
            // controller rejection or a simulated viewport notice.
            const auto committed=[c] {
                return QJsonObject{{"projectSha256",hash(io::encodeProject(c->captureProject()))},
                    {"contentRevision",static_cast<qint64>(c->layerProject().contentRevision)},
                    {"generation",static_cast<qint64>(c->layerProject().generation)},
                    {"craftRevision",static_cast<qint64>(c->layerProject().parts.front().craftRevision)},
                    {"dirty",c->isDirty()},{"projectPath",c->projectFilename()},
                    {"sceneAvailable",c->camPathPresentation().available()}};
            };
            const auto before=committed();const auto scene=c->camPathPresentation().scene;
            require(scene!=nullptr,"Rejected-Apply diagnostic requires prior valid scene");
            auto* dialog=new BasicCraftDialog(*c,CraftOperation::Microjoint,&window);
            dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();
            dialog->findChild<QComboBox*>("craftScope")->setCurrentIndex(1);
            dialog->findChild<QLineEdit*>("craftCount")->setText("1.5");
            dialog->findChild<QPushButton*>("craftApply")->click();
            const auto after=committed();const auto inlineError=dialog->findChild<QLabel*>("craftError")->text();
            const bool retained=scene==c->camPathPresentation().scene;
            require(dialog->isVisible()&&inlineError=="Joint count must be a positive integer"&&
                    before==after&&retained,"Real rejected Apply did not retain prior scene/state");
            QJsonObject check{{"before",before},{"afterRejected",after},{"retainedScene",retained},
                {"inlineError",inlineError},{"count",dialog->findChild<QLineEdit*>("craftCount")->text()},
                {"scope",dialog->findChild<QComboBox*>("craftScope")->currentText()},
                {"cancelled",state=="cv-error-dismissed"}};
            if(state=="cv-error-dismissed") {
                dialog->findChild<QPushButton*>("craftCancel")->click();
                check.insert("afterCancel",committed());
                require(!dialog->isVisible()&&before==committed()&&scene==c->camPathPresentation().scene,
                        "Cancel after rejection changed prior scene/state");
            }
            check.insert("dialogVisible",dialog->isVisible());
            seed.insert("rejectedApply",check);seed.insert("failedApplyRetainedScene",true);
        }
        seed.insert("success",true);window.setProperty("craftViewportSeed",seed);
        QTimer::singleShot(100,&window,[&window,out,state] {
            if(auto* viewer=window.findChild<TubeViewerWidget*>()){viewer->setViewPreset("full");viewer->fitAll();}
            if(state=="cv-display-menu")if(auto* menu=window.findChild<QMenu*>("displayMenu"))
                menu->popup(window.mapToGlobal(QPoint(40,135)));
            saveRecord(window,out);
        });
    } catch(const std::exception& e) {
        seed.insert("success",false);seed.insert("error",QString::fromUtf8(e.what()));window.setProperty("craftViewportSeed",seed);
        saveRecord(window,out);
    }
    return true;
}
}
