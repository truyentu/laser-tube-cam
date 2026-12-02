#include "JobDiagnostics.h"
#include "DocumentController.h"
#include "TubeViewerWidget.h"
#include "dialogs/ResultExportDialog.h"
#include <core/cam_job_consumer.h>
#include <io/QtAtomicFileStore.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <wrapping/DxfWrapStage.h>
#include <QApplication>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFileDialog>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QSaveFile>
#include <QTimer>
#include <algorithm>
#include <cmath>

namespace ltc {
namespace {
void require(bool ok,const QString &error) {if(!ok)throw LayerError(error.toStdString());}
QString sha(const std::string &bytes) {
    return QString::fromLatin1(QCryptographicHash::hash(QByteArray::fromStdString(bytes),QCryptographicHash::Sha256).toHex());
}
void saveRecord(const QString &out,const QJsonObject &record) {
    QSaveFile file(QDir(out).filePath("job-diagnostic.json"));file.setDirectWriteFallback(false);
    require(file.open(QIODevice::WriteOnly),"Cannot open diagnostic receipt");
    const auto bytes=QJsonDocument(record).toJson();
    require(file.write(bytes)==bytes.size()&&file.commit(),"Cannot commit diagnostic receipt");
}
QStringList seed(DocumentController &c) {
    QString e;require(c.createCircle(100,100,2,&e),e);const auto part=c.layerWorkspace().partId;
    require(c.setPartDemand(part,3),"Cannot set demand");
    require(c.createManualStock(part,6000,2,0,&e),e);const auto first=c.layerProject().results.back().id;
    require(c.placeManualResult(first,part,&e)&&c.setResultLocked(first,true,&e),e);
    require(c.autoNest(NestScope::All,{},6000,2,0,&e),e);const auto second=c.layerProject().results.back().id;
    c.setLayerResultContext(second);return {QString::fromStdString(first),QString::fromStdString(second)};
}
void click(ResultExportDialog &dialog,const char *name) {
    auto *button=dialog.findChild<QPushButton*>(name);require(button!=nullptr,QString("Missing control: ")+name);button->click();
}
void finishDesktop(DocumentController &c,const QString &out,const std::string &before,
    const QString &path,bool dirty,const QString &target,int result) {
    QJsonObject record{{"state","desktop-finished"},{"dialogResult",result},{"projectPath",path}};
    try {
        record.insert("authoringUnchanged",before==io::encodeProject(c.captureProject()));
        record.insert("dirtyUnchanged",dirty==c.isDirty());
        record.insert("projectPathUnchanged",path==c.projectFilename());record.insert("dirty",c.isDirty());
        record.insert("outputExists",QFileInfo::exists(target));
        if(QFileInfo::exists(target)) {
            io::QtAtomicFileStore store;
            const auto job=io::readCamJobFile(store,std::filesystem::path(target.toStdWString()));
            const auto points=evaluateCamJob(job.job,1000000);require(points.isOk(),"Desktop read-back consumer failed");
            record.insert("strictReadBack",true);record.insert("jobPath",target);
            record.insert("jobSha256",sha(io::encodeCamJob(job)));
            record.insert("results",static_cast<int>(job.job.results.size()));
            record.insert("evaluatedPoints",static_cast<int>(points.value().size()));
        }
        record.insert("success",true);
    }catch(const std::exception &e){record.insert("success",false);record.insert("error",QString::fromUtf8(e.what()));}
    saveRecord(out,record);
}
void checkEngine(DocumentController &c,const QString &out,QJsonObject &record) {
    io::QtAtomicFileStore store;QString error;
    const auto fixture=QDir::current().filePath("debug_output/g3-r43-binary-a01/mixed.ltcp");
    require(c.openProject(fixture,store,&error),error);
    const auto previous=c.layerProject().results;
    for(const auto &result:previous) {
        require(c.setResultLocked(result.id,false,&error),error);
        for(const auto &placement:result.placementItems)
            require(c.removeManualPlacement(result.id,placement.id,&error),error);
    }
    // Reconstruct accepted CAD/recipes from the portable fixture on this binary;
    // add an actual transformed analytic DXF through the production importer.
    c.docMutable().profile=TubeProfile{};auto &profile=c.docMutable().profile;
    profile.outerRadius=25;profile.length=200;profile.wallThickness=2;
    auto imported=c.prepareDxf("tests/fixtures/ltcp/g4-line-arc-circle.dxf");require(imported.success,imported.message);
    imported.source.geometry.wrapAlignment={100,10,90,2};
    auto mapper=GeometryFactory::createSurfaceMapper();mapper->setTubeProfile(profile);
    const auto wrapped=DxfWrapStage{}.execute(imported.source.geometry,profile,*mapper);
    require(wrapped.success,"Transformed DXF wrap failed");imported.source.features=wrapped.features;
    require(c.commitImport(imported,{},&error),error);
    const auto transformed=c.layerWorkspace().partId;
    require(c.activatePart("part-1"),"Cannot activate Craft source");
    auto assign=c.beginLayerAssign();assign.all=true;assign.target=layerId(2);c.commitAssign(assign);
    auto craft=c.beginCraft(CraftOperation::Start);craft.request.all=true;
    StartIntent start;start.angle=90;craft.request.settings=start;
    require(c.commitCraft(craft).changed,"Craft Apply did not commit");
    const auto rev=c.layerProject().contentRevision;
    require(!c.commitCraft(craft=c.beginCraft(CraftOperation::Start)).changed,"Identical Apply changed revision");
    require(c.layerProject().contentRevision==rev,"No-op changed revision");
    std::vector<std::string> oldResults;for(const auto &r:c.layerProject().results)oldResults.push_back(r.id);
    for(const auto &id:oldResults)require(c.setResultLocked(id,false,&error),error);
    require(c.createManualStock("part-1",201,2,0,&error),error);
    const auto manual=c.layerProject().results.back().id;
    require(c.placeManualResult(manual,"part-1",&error)&&c.setResultLocked(manual,true,&error),error);
    require(c.autoNest(NestScope::All,{},201,2,0,&error),error);
    for(const auto &r:c.layerProject().results) {
        if(r.locked)continue;
        auto order=r.order;std::reverse(order.begin(),order.end());require(c.sortResult(r.id,order,&error),error);
    }
    const auto editable=QDir(out).filePath("fixture.ltcp");require(!QFileInfo::exists(editable),"Fixture already exists");
    require(c.saveProject(editable,store,&error),error);c.markDirty();
    const auto before=io::encodeProject(c.captureProject());const auto path=c.projectFilename();
    const auto current=QString::fromStdString(c.layerProject().results.back().id);
    const QStringList checked{QString::fromStdString(c.layerProject().results.front().id)};
    QJsonArray exports;
    for(const auto scope:{ResultScope::Current,ResultScope::Selected,ResultScope::All}) {
        const auto candidate=c.prepareJobExport(scope,current,checked,&error);require(bool(candidate),error);
        const auto filename=QDir(out).filePath(QString("job-%1.ltcp").arg(static_cast<int>(scope)));
        require(!QFileInfo::exists(filename),"Job already exists");
        const auto receipt=c.writeJobExport(candidate,filename,store,&error);require(bool(receipt),error);
        const auto read=io::readCamJobFile(store,std::filesystem::path(filename.toStdWString()));
        const auto points=evaluateCamJob(read.job,1000000);require(points.isOk(),"Reference consumer failed");
        require(!points.value().empty(),"Consumer produced no points");
        for(const auto &point:points.value()) {
            require(std::isfinite(point.position.x)&&std::abs(point.normal.length()-1)<1e-7,
                    "Independent finite/unit-normal check failed");
            if(point.contour.partId=="part-5")require(std::abs(std::max(std::abs(point.position.y)/20,
                std::abs(point.position.z)/30)-1)<1e-6,"Rectangle 60x40 transverse oracle failed");
        }
        if(scope==ResultScope::All) {
            require(read.job.sources.size()==7,"Not all seven real sources exported");
            bool step=false,rectangle=false,arc=false,repeats=false;
            for(const auto &source:read.job.sources) {
                step|=source.kind==CamSourceKind::Step;
                rectangle|=source.captured.profile.kind==CamProfileKind::Rectangle;
            }
            for(const auto &paths:read.job.paths)for(const auto &p:paths.paths)for(const auto &segment:p.segments)
                arc|=std::holds_alternative<ChartArc>(segment.curve);
            for(const auto &paths:read.job.paths)if(paths.partId==transformed)
                for(const auto &p:paths.paths)for(const auto &segment:p.segments)
                    if(const auto *a=std::get_if<ChartArc>(&segment.curve))
                        require(std::abs(a->center.xMm-40)<1e-7&&
                            (std::abs(a->radiusMm-10)<1e-7||std::abs(a->radiusMm-8)<1e-7),
                            "Transformed DXF analytic center/radius oracle failed");
            for(const auto &r:read.job.results)repeats|=r.stock&&r.stock->repeats>=2;
            require(step&&rectangle&&arc&&repeats,"Required fixture coverage missing");
        }
        require(io::encodeProject(c.captureProject())==before&&c.isDirty()&&c.projectFilename()==path,
                "Export changed editable state");
        exports.append(QJsonObject{{"path",filename},{"bytes",static_cast<qint64>(receipt->bytes)},
            {"sha256",sha(io::encodeCamJob(read))},{"results",static_cast<int>(read.job.results.size())},
            {"sources",static_cast<int>(read.job.sources.size())},{"evaluatedPoints",static_cast<int>(points.value().size())}});
    }
    record.insert("exports",exports);record.insert("dirtyPreserved",true);record.insert("projectPathPreserved",true);
    record.insert("sourceFixture",fixture);record.insert("fixtureSha256",sha(before));
    record.insert("actualApplyAssignNestSort",true);record.insert("sourceReconstructedOnThisBinary",true);
    c.setLayerResultContext(current.toStdString());
}
}
bool prepareJobDiagnostic(QMainWindow &window) {
    const auto state=qEnvironmentVariable("LTC_UI_REVIEW_STATE");if(!state.startsWith("g4-export-"))return false;
    const auto desktop=qEnvironmentVariable("LTC_UI_JOB_DESKTOP_DIR");
    const auto out=desktop.isEmpty()?qEnvironmentVariable("LTC_UI_CAPTURE_DIR"):desktop;
    QJsonObject record{{"state",state},{"transport",desktop.isEmpty()?"app-owned final-binary Qt driver":"Pillow/GDI desktop seed only"}};
    record.insert("clientWidth",window.width());record.insert("clientHeight",window.height());
    record.insert("devicePixelRatio",window.devicePixelRatioF());
    try {
        const auto root=QFileInfo(QDir::current().filePath("debug_output")).canonicalFilePath()+"/";
        const auto actual=QFileInfo(out).canonicalFilePath()+"/";
        require(root!="/"&&actual.startsWith(root,Qt::CaseInsensitive)&&QDir(out).exists(),"Invalid diagnostic directory");
        auto *c=window.findChild<DocumentController*>();require(c!=nullptr,"Missing controller");
        if(state=="g4-export-engine") {checkEngine(*c,out,record);record.insert("success",true);saveRecord(out,record);return true;}
        const auto ids=seed(*c);
        if(!desktop.isEmpty()) {
            // Persist this agent-owned fixture before desktop input, so normal
            // Close never needs to discard unsaved test data or user data.
            io::QtAtomicFileStore store;QString error;
            const auto editable=QDir(out).filePath("editable-fixture.ltcp");
            require(!QFileInfo::exists(editable),"Desktop fixture already exists");
            require(c->saveProject(editable,store,&error),error);
            record.insert("editableProject",editable);
        }
        const auto before=io::encodeProject(c->captureProject());
        QTimer::singleShot(50,&window,[&window]{if(auto *viewer=window.findChild<TubeViewerWidget*>()) {
            viewer->setViewPreset("full");viewer->fitAll();
        }});
        record.insert("fixtureSha256",sha(before));
        const auto target=QDir(out).filePath("tube-job.ltcp");
        ResultExportDialog::DestinationChooser chooser;
        if(!desktop.isEmpty())chooser=[target](QWidget *owner,const QString &){return QFileDialog::getSaveFileName(owner,"Choose export destination",target,"CAM job (*.ltcp)");};
        else chooser=[target,state](QWidget*,const QString &){return state=="g4-export-write-error"?target+"/missing.ltcp":target;};
        auto *dialog=new ResultExportDialog(*c,ids[1],state=="g4-export-unchecked"?QStringList{}:QStringList{ids[0]},&window,chooser);
        dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();
        if(!desktop.isEmpty()) {
            const auto path=c->projectFilename();const bool dirty=c->isDirty();
            record.insert("initialDirty",dirty);record.insert("projectPath",path);
            QObject::connect(dialog,&QDialog::finished,&window,[c,out,before,path,dirty,target](int result) {
                finishDesktop(*c,out,before,path,dirty,target,result);
            });
        }
        if(state=="g4-export-all")dialog->findChild<QComboBox*>("exportScope")->setCurrentIndex(2);
        if(state=="g4-export-checked"||state=="g4-export-unchecked")dialog->findChild<QComboBox*>("exportScope")->setCurrentIndex(1);
        if(state=="g4-export-unsupported") {
            // Real qualified rejection: break a source's accepted analytic provenance.
            c->docMutable().features.features[0].sourceCurves.curves.clear();
        }
        if(state!="g4-export-form"&&state!="g4-export-desktop")click(*dialog,"exportBuildPreview");
        if(state=="g4-export-context-changed")c->markDirty();
        if(state=="g4-export-success"||state=="g4-export-write-error"||state=="g4-export-busy") {
            click(*dialog,"exportWrite");
            if(state=="g4-export-busy") {
                for(const auto *name:{"exportWrite","exportDone","exportCancel","exportClose"})
                    require(!dialog->findChild<QPushButton*>(name)->isEnabled(),"Busy exit control remained enabled");
                dialog->grab().save(QDir(out).filePath("busy-before-write.png"));
                record.insert("busyDirectGrab",true);
            }
            QApplication::processEvents();
            record.insert("receipt",dialog->findChild<QLabel*>("exportReceipt")->text());
            record.insert("error",dialog->findChild<QLabel*>("exportWriteError")->text());
            if(QFileInfo::exists(target)) {
                io::QtAtomicFileStore store;const auto read=io::readCamJobFile(store,std::filesystem::path(target.toStdWString()));
                record.insert("readBackResults",static_cast<int>(read.job.results.size()));
                record.insert("jobPath",target);
            }
        }
        if(state=="g4-export-unchecked"||state=="g4-export-unsupported")
            require(!dialog->findChild<QLabel*>("exportError")->text().isEmpty()&&
                    dialog->findChild<QPushButton*>("exportDone")==nullptr,"Expected explicit form rejection");
        if(state=="g4-export-context-changed")
            require(!dialog->findChild<QPushButton*>("exportWrite")->isEnabled(),"Changed context allowed Export");
        if(state=="g4-export-success")require(QFileInfo::exists(target)&&
            !dialog->findChild<QLabel*>("exportReceipt")->text().isEmpty(),"Expected committed output/receipt");
        if(state=="g4-export-write-error")require(!QFileInfo::exists(target)&&
            !dialog->findChild<QLabel*>("exportWriteError")->text().isEmpty(),"Expected visible write failure");
        record.insert("authoringUnchanged",state=="g4-export-context-changed"||before==io::encodeProject(c->captureProject()));
        record.insert("success",true);saveRecord(out,record);
    }catch(const std::exception &e) {
        record.insert("success",false);record.insert("error",QString::fromUtf8(e.what()));
        saveRecord(out,record);window.setProperty("jobDiagnosticFailed",true);
    }
    return true;
}
}
