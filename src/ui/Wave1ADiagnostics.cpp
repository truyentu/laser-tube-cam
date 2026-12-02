#include "Wave1ADiagnostics.h"
#include "DocumentController.h"
#include "TubeViewerWidget.h"
#include "dialogs/StandardPartDialog.h"
#include "dialogs/ImportDialog.h"
#include "dialogs/ResultExportDialog.h"
#include <core/cam_job_consumer.h>
#include <io/QtAtomicFileStore.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/IPartBuilder.h>
#include <geometry/occt/OcctTubeAnalyzer.h>
#include <STEPControl_Writer.hxx>
#include <QDir>
#include <QEventLoop>
#include <QComboBox>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QRadioButton>
#include <QSaveFile>
#include <QTimer>
#include <cmath>
#include <algorithm>

namespace ltc {
namespace {
void require(bool ok,const QString &message) {if(!ok)throw LayerError(message.toStdString());}
void click(QObject &d,const char *name) {
  auto *b=d.findChild<QPushButton*>(name);require(b!=nullptr,QString("Missing button ")+name);b->click();
}
void text(QObject &d,const char *name,const QString &value) {
  auto *e=d.findChild<QLineEdit*>(name);require(e!=nullptr,QString("Missing field ")+name);e->setText(value);
}
void stage(StandardPartDialog &d,const QString &name) {
  click(d,("profile"+name).toUtf8().constData());click(d,"circleNext");
  text(d,"profileLength","200");text(d,"profileEnd0Angle1","45");text(d,"profileEnd1Angle1","30");
}
QString stepFixture(const QString &out) {
  const auto path=QDir(out).filePath("rounded-rect-hole.step");require(!QFileInfo::exists(path),"Use a fresh diagnostic directory");
  PartDrawSpec s;s.profile.type=ProfileType::Rectangular;s.profile.width=90;s.profile.height=50;
  s.profile.cornerRadius=5;s.profile.wallThickness=2;s.profile.length=200;
  s.holes={{HoleSpec::Round,100,0,12,0,0,true}};
  OcctTubeAnalyzer analyzer;auto builder=GeometryFactory::createPartBuilder();
  const auto built=builder->buildInto(s,analyzer);require(built.isOk(),"Cannot build STEP smoke fixture");
  STEPControl_Writer writer;require(writer.Transfer(analyzer.getNormalizedShape(),STEPControl_AsIs)==IFSelect_RetDone,"STEP transfer failed");
  require(writer.Write(path.toStdString().c_str())==IFSelect_RetDone,"STEP fixture write failed");return path;
}
void select(ImportDialog &d,const QString &path) {
  require(QMetaObject::invokeMethod(&d,"onFileSelected",Qt::DirectConnection,Q_ARG(QString,path)),"STEP selection failed");
  d.findChild<QRadioButton*>("importManualAxis")->click();
  click(d,"importManualNext");click(d,"importManualPrevious");
}
void importHandler(ImportDialog &d,DocumentController &c) {
  d.setCommitHandler([&d,&c]{
    QString error="Import did not complete";
    auto connection=QObject::connect(&c,&DocumentController::importComplete,&d,[&](bool ok,const QString &message){error=ok?QString():message;});
    c.importStep(d.selectedFilePath(),d.options());QObject::disconnect(connection);return error;
  });
}
}
bool prepareWave1ADiagnostic(QMainWindow &window) {
  const auto state=qEnvironmentVariable("LTC_UI_REVIEW_STATE");if(!state.startsWith("wave1a-"))return false;
  const auto out=qEnvironmentVariable("LTC_UI_CAPTURE_DIR");
  QJsonObject record{{"state",state},{"transport","app-owned real Qt controls and production adapters; desktop capture separate"}};
  try {
    const auto root=QFileInfo("debug_output").canonicalFilePath()+"/";
    require(!root.isEmpty()&&QFileInfo(out).canonicalFilePath().startsWith(root,Qt::CaseInsensitive),"Diagnostic output must be under debug_output");
    auto *c=window.findChild<DocumentController*>();require(c!=nullptr,"Controller unavailable");QString error;
    if(state=="wave1a-import-manual") {
      const auto path=stepFixture(out);auto *d=new ImportDialog(&window);d->setAttribute(Qt::WA_DeleteOnClose);
      importHandler(*d,*c);d->show();select(*d,path);record.insert("manualAxisIndex",d->options().manualAxisIndex);
      require(d->findChild<QLabel*>("importSourceError")->isHidden(),"Manual preview not ready");
      QObject::connect(c,&DocumentController::importComplete,&window,[c,out](bool ok,const QString &message){
        QJsonObject receipt{{"imported",ok},{"message",message}};
        if(ok) {
          QString error;io::QtAtomicFileStore store;const auto path=QDir(out).filePath("desktop-imported.ltcp");
          receipt.insert("saved",!QFileInfo::exists(path)&&c->saveProject(path,store,&error));receipt.insert("error",error);
          receipt.insert("parts",static_cast<int>(c->doc().library.size()));
        }
        QSaveFile file(QDir(out).filePath("desktop-import.json"));
        if(file.open(QIODevice::WriteOnly)){file.write(QJsonDocument(receipt).toJson());file.commit();}
      });
    }else if(state=="wave1a-chain") {
      for(const QString name:{"Square","Ellipse","Stadium"}) {
        StandardPartDialog d(*c,&window);stage(d,name);click(d,"circleNext");
        require(d.result()==QDialog::Accepted,d.findChild<QLabel*>("circleError")->text());
        auto craft=c->beginCraft(CraftOperation::Compensation);craft.request.all=true;
        craft.request.settings=CompensationIntent{.2,CompensationSide::Inward};c->commitCraft(craft);
        const auto id=c->layerWorkspace().partId;require(c->createManualStock(id,1000,2,0,&error),error);
        require(c->placeManualResult(c->layerProject().results.back().id,id,&error),error);
      }
      ImportDialog imported(&window);importHandler(imported,*c);select(imported,stepFixture(out));click(imported,"importOpen");
      require(imported.result()==QDialog::Accepted,"STEP Manual commit failed");
      require(c->autoNest(NestScope::All,{},1000,2,0,&error),error);
      const auto before=c->captureProject();const auto projectPath=QDir(out).filePath("wave1a-editable.ltcp");
      io::QtAtomicFileStore store;require(!QFileInfo::exists(projectPath),"Project destination already exists");
      require(c->saveProject(projectPath,store,&error)&&c->openProject(projectPath,store,&error),error);
      require(c->captureProject().project==before.project,"Disk authoring equality failed");
      const auto result=QString::fromStdString(c->layerProject().results.front().id);c->setLayerResultContext(result.toStdString());
      // Keep the atomic store alive for later desktop review interaction.
      auto *ownedStore=new io::QtAtomicFileStore;
      auto *d=new ResultExportDialog(*c,result,{},&window,[out](QWidget*,const QString&){return QDir(out).filePath("wave1a-job.ltcp");},ownedStore);
      QObject::connect(d,&QObject::destroyed,[ownedStore]{delete ownedStore;});
      d->setAttribute(Qt::WA_DeleteOnClose);d->show();
      d->findChild<QComboBox*>("exportScope")->setCurrentIndex(2);
      click(*d,"exportBuildPreview");click(*d,"exportWrite");
      // Export deliberately queues its atomic write so the busy state can paint.
      // Await that real completion instead of racing a synchronous read-back.
      QEventLoop writeCompletion;
      QTimer poll;
      QObject::connect(&poll,&QTimer::timeout,&writeCompletion,[&]{
        if(QFileInfo::exists(QDir(out).filePath("wave1a-job.ltcp")) ||
            !d->findChild<QLabel*>("exportWriteError")->isHidden())writeCompletion.quit();
      });
      poll.start(25);
      QTimer::singleShot(30000,&writeCompletion,&QEventLoop::quit);
      writeCompletion.exec();
      require(QFileInfo::exists(QDir(out).filePath("wave1a-job.ltcp")),
          "Queued G4 write did not complete: "+d->findChild<QLabel*>("exportWriteError")->text());
      const auto job=io::readCamJobFile(store,std::filesystem::path(QDir(out).filePath("wave1a-job.ltcp").toStdWString()));
      const auto points=evaluateCamJob(job.job,1000000);require(points.isOk(),"G4 consumer failed");
      double nx=0;for(const auto &p:points.value())nx=std::max(nx,std::abs(p.normal.x));require(nx<1e-9,"4-axis transverse normal violated");
      record.insert("projectSemanticsEqual",true);record.insert("parts",static_cast<int>(c->doc().library.size()));
      record.insert("results",static_cast<int>(job.job.results.size()));record.insert("normalXMax",nx);
      record.insert("evaluatedPoints",static_cast<int>(points.value().size()));record.insert("projectPath",projectPath);
    }else {
      const auto pieces=state.split('-');const auto name=pieces.value(1);
      auto *d=new StandardPartDialog(*c,&window);d->setAttribute(Qt::WA_DeleteOnClose);d->show();
      if(name=="stadium"&&pieces.value(2)=="error") {
        click(*d,"profileStadium");text(*d,"profileDimension1","80");click(*d,"circleNext");
        require(c->doc().library.empty()&&!d->findChild<QLabel*>("circleError")->text().isEmpty(),"Stadium equality was accepted");
      }else {
        stage(*d,name.left(1).toUpper()+name.mid(1));
        if(pieces.value(2)=="created") {
          click(*d,"circleNext");require(c->doc().library.size()==1,"Wizard did not commit");
          io::QtAtomicFileStore store;const auto path=QDir(out).filePath("created-part.ltcp");
          require(!QFileInfo::exists(path)&&c->saveProject(path,store,&error),error);
          if(auto *viewer=window.findChild<TubeViewerWidget*>())record.insert("viewer",viewer->viewToolDiagnostics());
        }
      }
    }
    record.insert("success",true);
  }catch(const std::exception &e) {record.insert("success",false);record.insert("error",QString::fromUtf8(e.what()));}
  QSaveFile file(QDir(out).filePath("wave1a.json"));
  if(file.open(QIODevice::WriteOnly)){file.write(QJsonDocument(record).toJson());file.commit();}
  return true;
}
}
