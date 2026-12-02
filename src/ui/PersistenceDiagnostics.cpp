#include "PersistenceDiagnostics.h"
#include "DocumentController.h"
#include "ProjectSessionFlow.h"
#include <io/LtcpFormat.h>
#include <QCryptographicHash>
#include <QDialog>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPushButton>
#include <QSaveFile>
#include <io/QtAtomicFileStore.h>

namespace ltc {
bool preparePersistenceDiagnostic(QMainWindow &window) {
  const auto state=qEnvironmentVariable("LTC_UI_REVIEW_STATE");
  if(state!="persistence-save"&&state!="persistence-open")return false;
  const auto out=qEnvironmentVariable("LTC_UI_CAPTURE_DIR");
  const auto path=QFileInfo(qEnvironmentVariable("LTC_UI_PERSISTENCE_FIXTURE")).absoluteFilePath();
  const auto rootPath=QDir::fromNativeSeparators(QFileInfo(QDir::current().filePath("debug_output")).canonicalFilePath());
  const auto root=rootPath+"/";
  const auto parent=QDir::fromNativeSeparators(QFileInfo(path).dir().canonicalPath())+"/";
  const bool g3=qEnvironmentVariable("LTC_UI_PERSISTENCE_SCENARIO")=="g3";
  const auto seed=qEnvironmentVariable("LTC_UI_PERSISTENCE_SEED");
  QJsonObject record{{"mode",state},{"path",path},{"transport","app-owned Qt dialog driver; no desktop input"}};
  record.insert("scenario",g3?"g3-mixed-sources":"r42-circle");
  bool success=false;QString error;
  try {
    if(out.isEmpty()||rootPath.isEmpty()||!parent.startsWith(root,Qt::CaseInsensitive)||
       !path.endsWith(".ltcp",Qt::CaseInsensitive)||
       (state=="persistence-save"&&QFileInfo::exists(path)))throw LayerError("Diagnostic project path is not a new scoped debug fixture");
    auto *c=window.findChild<DocumentController*>();
    if(!c)throw LayerError("Diagnostic controller unavailable");
    ProjectSessionFlow flow(*c,&window);std::string before;
    if(state=="persistence-save") {
      if(g3) {
        const auto seedParent=QDir::fromNativeSeparators(QFileInfo(seed).dir().canonicalPath())+"/";
        if(!seedParent.startsWith(root,Qt::CaseInsensitive)||!seed.endsWith(".ltcp",Qt::CaseInsensitive))
          throw LayerError("G3 seed must be an existing debug-output editable fixture");
        io::QtAtomicFileStore store;
        if(!c->openProject(seed,store,&error))throw LayerError(error.toStdString());
        if(qEnvironmentVariableIntValue("LTC_UI_PERSISTENCE_STALE")==1) {
          const auto &first=c->doc().library.front();
          if(!c->setPartDemand(first.id,first.demand+1))throw LayerError("Cannot prepare stale-source test");
          record.insert("liveDemandChangedBeforeSave",true);
        }
        record.insert("seed",QFileInfo(seed).absoluteFilePath());
      }else {
      if(!c->createCircle(100,100,2,&error))throw LayerError(error.toStdString());
      const auto part=c->layerWorkspace().partId;
      if(!c->setPartDemand(part,3)||!c->createManualStock(part,6000,2,0,&error))throw LayerError(error.toStdString());
      const auto first=c->layerProject().results.back().id;
      if(!c->placeManualResult(first,part,&error)||!c->setResultLocked(first,true,&error)||
         !c->autoNest(NestScope::All,{},6000,2,0,&error))throw LayerError(error.toStdString());
      }
      before=io::encodeProject(c->captureProject());flow.requestSave(&window);
    }else flow.requestOpen(&window);
    auto *dialog=flow.activeDialog();
    if(!dialog)throw LayerError("Diagnostic file dialog unavailable");
    dialog->findChild<QLineEdit*>("snapshotFilename")->setText(path);
    dialog->findChild<QPushButton*>("snapshotConfirm")->click();
    if(flow.activeDialog())throw LayerError(flow.activeDialog()->findChild<QLabel*>("snapshotMessage")->text().toStdString());
    const auto encoded=io::encodeProject(c->captureProject());
    success=!c->isDirty()&&!c->hasToolpaths()&&(g3?(c->doc().library.size()==6&&!c->layerProject().results.empty()):
      (c->doc().library.size()==1&&c->layerProject().results.size()==2))&&
      (before.empty()||before==encoded);
    record.insert("projectSha256",QString::fromLatin1(QCryptographicHash::hash(QByteArray::fromStdString(encoded),QCryptographicHash::Sha256).toHex()));
    record.insert("dirty",c->isDirty());record.insert("hasToolpaths",c->hasToolpaths());
    record.insert("parts",static_cast<int>(c->doc().library.size()));record.insert("results",static_cast<int>(c->layerProject().results.size()));
    record.insert("generation",QString::number(c->layerProject().generation));
    record.insert("bytesWritten",state=="persistence-save");record.insert("projectRead",state=="persistence-open");
    const auto selectedPart=qEnvironmentVariable("LTC_UI_PERSISTENCE_PART");
    if(!selectedPart.isEmpty()) {
      if(!c->activatePart(selectedPart.toStdString()))throw LayerError("Requested diagnostic part is unavailable");
      record.insert("selectedSource",selectedPart);
    }else if(!c->layerProject().results.empty())c->setLayerResultContext(c->layerProject().results.back().id);
  }catch(const std::exception &e){success=false;error=QString::fromUtf8(e.what());}
  record.insert("success",success);record.insert("error",error);
  window.setProperty("persistenceSuccess",success);
  QSaveFile file(QDir(out).filePath("persistence.json"));file.setDirectWriteFallback(false);
  if(file.open(QIODevice::WriteOnly)) {
    const auto bytes=QJsonDocument(record).toJson();
    if(file.write(bytes)!=bytes.size()||!file.commit())window.setProperty("persistenceSuccess",false);
  }else window.setProperty("persistenceSuccess",false);
  return true;
}
}
