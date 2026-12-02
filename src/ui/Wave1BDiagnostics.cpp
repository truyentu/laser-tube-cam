#include "Wave1BDiagnostics.h"
#include "DocumentController.h"
#include "RibbonToolbar.h"
#include "TubeViewerWidget.h"
#include "dialogs/ProfileSteelDialog.h"
#include "dialogs/ManageProcessLabelsDialog.h"
#include "dialogs/ImportDialog.h"
#include "dialogs/ResultExportDialog.h"
#include <core/cam_job_consumer.h>
#include <io/QtAtomicFileStore.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/IPartBuilder.h>
#include <geometry/occt/OcctTubeAnalyzer.h>
#include <STEPControl_Writer.hxx>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QEventLoop>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QPushButton>
#include <QRadioButton>
#include <QSaveFile>
#include <QTimer>
#include <QToolButton>
#include <algorithm>
#include <cmath>

namespace ltc {
namespace {
void require(bool ok,const QString &message) {if(!ok)throw LayerError(message.toStdString());}
template<class T>T *control(QObject &d,const char *name) {
    auto *c=d.findChild<T*>(name);require(c!=nullptr,QString("Missing control ")+name);return c;
}
void click(QObject &d,const char *name) {control<QPushButton>(d,name)->click();}
void text(QObject &d,const char *name,const QString &value) {control<QLineEdit>(d,name)->setText(value);}
int kindFor(const QString &name) {return name=="angle"?0:name=="channel"?1:2;}
void section(ProfileSteelDialog &d,int kind) {
    control<QComboBox>(d,"steelProfile")->setCurrentIndex(kind);
    if(kind==0){text(d,"steelWidth","80");text(d,"steelHeight","60");text(d,"steelWall","4");text(d,"steelRadius","4");}
    if(kind==1)text(d,"steelRadius","4");
}
void ends(ProfileSteelDialog &d) {
    click(d,"steelNext");text(d,"steelLength","200");text(d,"steelLeftAngle","30");text(d,"steelRightAngle","15");
}
void create(DocumentController &c,int kind,QWidget *owner) {
    ProfileSteelDialog d(c,owner);section(d,kind);ends(d);click(d,"steelNext");
    require(d.result()==QDialog::Accepted,control<QLabel>(d,"steelError")->text());
}
void save(DocumentController &c,const QString &path) {
    require(!QFileInfo::exists(path),"Use a new diagnostic project path");
    QString error;io::QtAtomicFileStore store;require(c.saveProject(path,store,&error),error);
}
QString stepFixture(const QString &out,int kind) {
    const auto path=QDir(out).filePath("open-profile.step");require(!QFileInfo::exists(path),"Use a fresh STEP fixture path");
    PartDrawSpec s;s.profile.type=kind==0?ProfileType::Angle:kind==1?ProfileType::Channel:ProfileType::HBeam;
    s.profile.width=kind==0?80:kind==1?80:100;s.profile.height=kind==0?60:kind==1?40:100;
    s.profile.wallThickness=kind==0?4:kind==1?5:8;s.profile.webThickness=kind==2?6:0;
    s.profile.cornerRadius=kind==2?5:4;s.profile.length=200;s.beginMiterDeg=30;s.endMiterDeg=15;
    if(kind==2)s.holes={{HoleSpec::Round,100,90,10,0,0,true}};
    OcctTubeAnalyzer analyzer;auto builder=GeometryFactory::createPartBuilder();
    require(builder->buildInto(s,analyzer).isOk(),"STEP fixture build failed");
    STEPControl_Writer writer;require(writer.Transfer(analyzer.getNormalizedShape(),STEPControl_AsIs)==IFSelect_RetDone,"STEP transfer failed");
    require(writer.Write(path.toStdString().c_str())==IFSelect_RetDone,"STEP write failed");return path;
}
void importHandler(ImportDialog &d,DocumentController &c) {
    d.setCommitHandler([&d,&c]{
        QString error="Import did not complete";
        const auto connection=QObject::connect(&c,&DocumentController::importComplete,&d,[&](bool ok,const QString &message){error=ok?QString():message;});
        c.importStep(d.selectedFilePath(),d.options());QObject::disconnect(connection);return error;
    });
}
void select(ImportDialog &d,const QString &path) {
    control<QCheckBox>(d,"importProfileSteel")->setChecked(true);
    require(QMetaObject::invokeMethod(&d,"onFileSelected",Qt::DirectConnection,Q_ARG(QString,path)),"STEP selection failed");
    control<QRadioButton>(d,"importManualAxis")->click();click(d,"importManualNext");click(d,"importManualPrevious");
    require(control<QLabel>(d,"importSourceError")->isHidden(),"Manual steel preview failed");
}
}
bool prepareWave1BDiagnostic(QMainWindow &window) {
    const auto state=qEnvironmentVariable("LTC_UI_REVIEW_STATE");if(!state.startsWith("wave1b-"))return false;
    const auto out=qEnvironmentVariable("LTC_UI_CAPTURE_DIR");
    QJsonObject record{{"state",state},{"transport","Actual Qt production dialogs/actions and OCCT; desktop capture separate"}};
    try {
        const auto allowed=QFileInfo("debug_output/wave1b-r53").canonicalFilePath()+"/";
        require(!allowed.isEmpty()&&QFileInfo(out).canonicalFilePath().startsWith(allowed,Qt::CaseInsensitive),"Wave1B diagnostic output is outside its scope");
        auto *c=window.findChild<DocumentController*>();require(c!=nullptr,"Controller unavailable");QString error;
        const auto pieces=state.split('-');const auto name=pieces.value(1);const int kind=kindFor(name);
        if(name=="process") {
            create(*c,0,&window);save(*c,QDir(out).filePath("menu-source.ltcp"));
            auto *ribbon=window.findChild<RibbonToolbar*>();auto *menu=ribbon->action("tool-process")->menu();
            require(menu!=nullptr,"Process menu unavailable");menu->setObjectName("wave1bProcessMenu");
            auto *button=control<QToolButton>(*ribbon,"tool-process");menu->popup(button->mapToGlobal(QPoint(0,button->height())));
        } else if(name=="import") {
            const auto path=stepFixture(out,kindFor(pieces.value(2)));auto *d=new ImportDialog(&window);d->setAttribute(Qt::WA_DeleteOnClose);
            importHandler(*d,*c);d->show();select(*d,path);record.insert("manualAxisIndex",d->options().manualAxisIndex);
            record.insert("sectionSteel",d->options().isProfileSteel);
            QObject::connect(c,&DocumentController::importComplete,&window,[c,out](bool ok,const QString &message){
                QJsonObject receipt{{"imported",ok},{"message",message}};
                if(ok){try{save(*c,QDir(out).filePath("desktop-imported.ltcp"));receipt.insert("saved",true);}catch(const std::exception &e){receipt.insert("error",QString::fromUtf8(e.what()));}}
                QSaveFile f(QDir(out).filePath("desktop-import.json"));if(f.open(QIODevice::WriteOnly)){f.write(QJsonDocument(receipt).toJson());f.commit();}
            });
        } else if(name=="labels") {
            create(*c,2,&window);save(*c,QDir(out).filePath("labels-source.ltcp"));
            const auto before=c->captureProject().project;auto *d=new ManageProcessLabelsDialog(*c,&window);d->setAttribute(Qt::WA_DeleteOnClose);d->show();
            if(pieces.value(2)=="custom")control<QRadioButton>(*d,"labelsCustom")->click();
            require(c->captureProject().project==before,"Staged labels changed the project");record.insert("stagingUnchanged",true);
        } else if(name=="chain") {
            for(int k=0;k<3;++k) {
                create(*c,k,&window);
                auto config=c->doc().processLabels;config.hBeamCustom=k==2;require(c->setProcessLabels(config,&error),error);
                require(c->applyProcessDifferentiation(&error),error);
                auto craft=c->beginCraft(CraftOperation::Compensation);craft.request.all=true;
                craft.request.settings=CompensationIntent{.1,CompensationSide::Inward};c->commitCraft(craft);
            }
            require(c->autoNest(NestScope::All,{},1500,2,0,&error),error);
            const auto before=c->captureProject();io::QtAtomicFileStore store;
            for(int pass=0;pass<3;++pass) {
                const auto path=QDir(out).filePath(QString("wave1b-cycle-%1.ltcp").arg(pass));save(*c,path);
                require(c->openProject(path,store,&error),error);const auto after=c->captureProject();
                require(after.project==before.project&&after.assets==before.assets,"G3 disk semantic/asset equality failed");
            }
            const auto result=QString::fromStdString(c->layerProject().results.front().id);c->setLayerResultContext(result.toStdString());
            auto *ownedStore=new io::QtAtomicFileStore;
            auto *d=new ResultExportDialog(*c,result,{},&window,[out](QWidget*,const QString&){return QDir(out).filePath("wave1b-job.ltcp");},ownedStore);
            QObject::connect(d,&QObject::destroyed,[ownedStore]{delete ownedStore;});d->setAttribute(Qt::WA_DeleteOnClose);d->show();
            control<QComboBox>(*d,"exportScope")->setCurrentIndex(2);click(*d,"exportBuildPreview");click(*d,"exportWrite");
            QEventLoop completion;QTimer poll;
            QObject::connect(&poll,&QTimer::timeout,&completion,[&]{if(QFileInfo::exists(QDir(out).filePath("wave1b-job.ltcp"))||!control<QLabel>(*d,"exportWriteError")->isHidden())completion.quit();});
            poll.start(25);QTimer::singleShot(30000,&completion,&QEventLoop::quit);completion.exec();
            require(QFileInfo::exists(QDir(out).filePath("wave1b-job.ltcp")),"G4 write failed: "+control<QLabel>(*d,"exportWriteError")->text());
            const auto job=io::readCamJobFile(store,std::filesystem::path(QDir(out).filePath("wave1b-job.ltcp").toStdWString()));
            const auto points=evaluateCamJob(job.job,1000000);require(points.isOk(),"G4 consumer rejected the job");
            double nx=0;for(const auto &p:points.value())nx=std::max(nx,std::abs(p.normal.x));require(nx<1e-9,"4-axis transverse normal violated");
            record.insert("normalXMax",nx);record.insert("evaluatedPoints",static_cast<int>(points.value().size()));
            record.insert("results",static_cast<int>(job.job.results.size()));record.insert("parts",static_cast<int>(c->doc().library.size()));
            record.insert("diskCycles",3);record.insert("projectSemanticsEqual",true);
        } else if(pieces.value(2)=="created"||pieces.value(2)=="differentiated"||pieces.value(2)=="undo") {
            create(*c,kind,&window);const auto before=c->captureProject().project;
            if(pieces.value(2)!="created") {
                window.findChild<RibbonToolbar*>()->action("tool-process")->trigger();
                const auto &bindings=c->layerProject().parts.front().contours;
                const int yellow=static_cast<int>(std::count_if(bindings.begin(),bindings.end(),[](const auto &b){return b.layerId==layerId(2);}));
                require(yellow>0,"Differentiation did not create Layer 2 zones");record.insert("layer2Contours",yellow);
                if(pieces.value(2)=="undo") {require(c->undo(&error),error);require(c->captureProject().project==before,"Differentiation Undo changed source intent");record.insert("undoRestored",true);}
            }
            save(*c,QDir(out).filePath("created-part.ltcp"));record.insert("contours",static_cast<int>(c->doc().features.features.size()));
            if(auto *viewer=window.findChild<TubeViewerWidget*>())record.insert("viewer",viewer->viewToolDiagnostics());
        } else {
            auto *d=new ProfileSteelDialog(*c,&window);d->setAttribute(Qt::WA_DeleteOnClose);section(*d,kind);d->show();
            if(pieces.value(2)=="invalid") {text(*d,"steelWall","200");click(*d,"steelNext");require(c->doc().library.empty()&&!control<QLabel>(*d,"steelError")->text().isEmpty(),"Invalid steel dimensions were accepted");}
            else if(pieces.value(2)=="ends")ends(*d);
        }
        record.insert("success",true);
    } catch(const std::exception &e) {record.insert("success",false);record.insert("error",QString::fromUtf8(e.what()));}
    QSaveFile file(QDir(out).filePath("wave1b.json"));if(file.open(QIODevice::WriteOnly)){file.write(QJsonDocument(record).toJson());file.commit();}
    return true;
}
} // namespace ltc
