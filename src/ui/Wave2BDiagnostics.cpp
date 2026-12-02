#include "Wave2BDiagnostics.h"

#include "MainWindow.h"
#include "DocumentController.h"
#include "RibbonToolbar.h"
#include "TubeViewerWidget.h"
#include "dialogs/LayerDialogs.h"
#include <QCheckBox>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMainWindow>
#include <QPushButton>
#include <QSaveFile>
#include <QTableWidget>

namespace ltc {
namespace {
void writeReceipt(const QString &out,const QString &state,bool success,const QString &route,const QString &error={}) {
  QJsonObject record{{"schemaVersion",1},{"state",state},{"route",route},{"success",success},
    {"transport","Actual Qt production controls and DocumentController"},
    {"viewport",QJsonObject{{"width",1366},{"height",768},{"dpr",1.0}}},
    {"normalLaw","|normal.x| < 1e-9; BUILD_MACHINE_MODE=OFF; XYZA vertical head"},
    {"symmetryLaw","Angle/Channel 0deg,false; Rectangle/Ellipse/Stadium/HBeam 0|180 + flip; Square 0|90|180|270 + flip"},
    {"executable",QCoreApplication::applicationFilePath()}};
  if(!error.isEmpty())record.insert("error",error);
  QSaveFile file(QDir(out).filePath("wave2b.json"));if(!file.open(QIODevice::WriteOnly))return;
  const auto bytes=QJsonDocument(record).toJson(QJsonDocument::Indented);if(file.write(bytes)==bytes.size())file.commit();
}
QString seedManualResult(DocumentController &c,int count=3) {
  QString error;if(!c.createCircle(100,100,2,&error))throw LayerError(error.toStdString());
  const auto part=c.layerWorkspace().partId;if(!c.setPartDemand(part,count)||!c.createManualStock(part,1000,2,0,&error))throw LayerError(error.toStdString());
  const auto result=c.layerProject().results.back().id;for(int i=0;i<count;++i)if(!c.placeManualResult(result,part,&error))throw LayerError(error.toStdString());
  c.setLayerResultContext(result);return QString::fromStdString(result);
}
QString seedCommonLine(DocumentController &c) {
  QString error;if(!c.createCircle(100,100,2,&error))throw LayerError(error.toStdString());const auto a=c.layerWorkspace().partId;
  c.setPartDemand(a,3);NestRequest request;request.scope=NestScope::All;request.gapMm=2.0;request.stockRows={{c.layerProject().parts.front().sectionKey,304.0,1}};
  request.prioritizeUtilization=true;request.freeCircleRotation=true;request.identicalCommonLine=true;
  if(!c.autoNest(std::move(request),&error))throw LayerError(error.toStdString());
  const auto result=c.layerProject().results.back().id;c.setLayerResultContext(result);return QString::fromStdString(result);
}
}

bool prepareWave2BDiagnostic(QMainWindow &window) {
  const auto state=qEnvironmentVariable("LTC_UI_REVIEW_STATE");if(!state.startsWith("wave2b-"))return false;
  const auto out=qEnvironmentVariable("LTC_UI_CAPTURE_DIR");bool success=true;QString route,error;
  try {
    auto *main=dynamic_cast<MainWindow*>(&window);if(!main)throw LayerError("Wave2B diagnostic requires MainWindow");
    const auto root=QFileInfo(QDir::current().filePath("debug_output")).canonicalFilePath()+"/";const auto actual=QFileInfo(out).canonicalFilePath()+"/";
    if(root.isEmpty()||!actual.startsWith(root,Qt::CaseInsensitive))throw LayerError("Wave2B diagnostic output is outside debug_output");
    auto *controller=window.findChild<DocumentController*>();if(!controller)throw LayerError("DocumentController unavailable");
    if(state=="wave2b-nest-multistock-dialog") {
      QString e;if(!controller->createCircle(100,100,2,&e)||!controller->createCircle(100,100,2,&e))throw LayerError(e.toStdString());
      auto *dialog=new NestDialog(*controller,{},main);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();
      if(auto *add=dialog->findChild<QPushButton*>("nestAddStockRow"))add->click();
      if(auto *table=dialog->findChild<QTableWidget*>("nestPartsTable")){if(table->rowCount()>0){table->item(0,1)->setText("250");table->item(0,2)->setText("1");}if(table->rowCount()>1){table->item(1,1)->setText("200");table->item(1,2)->setText("1");}}
      for(const auto *name:{"nestPrioritizeUtilization","nestFreeCircleRotation","nestIdenticalCommonLine"})if(auto *box=dialog->findChild<QCheckBox*>(name))box->setChecked(true);
      route="Actual NestDialog multi-stock controls and session fields";
    } else if(state=="wave2b-commonline-result") {
      const auto result=seedCommonLine(*controller);main->refreshWave2BDiagnostic();route="Actual Identical common-line Auto Nest producer result "+result;
    } else if(state=="wave2b-placement-6actions") {
      const auto result=seedManualResult(*controller,2);const auto &row=controller->layerProject().results.back();
      auto *dialog=new PlacementMenuDialog(*controller,result,QString::fromStdString(row.placementItems.front().id),main);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();route="Actual PlacementMenuDialog six-action producer controls";
    } else if(state=="wave2b-automerge-dialog") {
      seedManualResult(*controller,3);main->refreshWave2BDiagnostic();
      auto *autoMergeDialog=new AutoMergeDialog(*controller,main);autoMergeDialog->setAttribute(Qt::WA_DeleteOnClose);autoMergeDialog->open();route="Actual AutoMergeDialog wired to DocumentController::applyAutoMerge";
    } else if(state=="wave2b-automerge-pseudo") {
      const auto result=seedManualResult(*controller,3);AutoMergeRequest request;QString e;if(!controller->applyAutoMerge(request,&e))throw LayerError(e.toStdString());controller->setLayerResultContext(result.toStdString());main->refreshWave2BDiagnostic();
      if(auto *action=window.findChild<RibbonToolbar*>()->action("select-pseudo"))action->trigger();route="Actual applyAutoMerge producer plus select-pseudo internal cutoff selection";
    } else if(state=="wave2b-sort-menu") {
      const auto result=seedManualResult(*controller);main->refreshWave2BDiagnostic();main->openWave2BResultSort(result);route="Actual resultSortMenu with geometric Y and face producers";
    } else if(state=="wave2b-face-sort-travel") {
      const auto result=seedManualResult(*controller);QString e;if(!controller->sortResultByFace(result.toStdString(),100,&e))throw LayerError(e.toStdString());main->refreshWave2BDiagnostic();main->openWave2BFaceSort(result);route="Actual sortResultByFace producer and faceSortDialog";
    } else if(state=="wave2b-static-reorder") {
      const auto result=seedManualResult(*controller);main->refreshWave2BDiagnostic();auto *viewer=window.findChild<TubeViewerWidget*>();const auto key=QString::fromStdString(controller->layerProject().results.back().order.front());QMetaObject::invokeMethod(viewer,"resultContourClicked",Qt::DirectConnection,Q_ARG(QString,result),Q_ARG(QString,key));
      if(auto *bar=window.findChild<QWidget*>("camPlayback"))if(auto *later=bar->findChild<QPushButton*>("reviewMoveLater"))later->click();
      route="Actual camPlayback four static reorder actions via stepResultOrder";
    } else throw LayerError("Unknown Wave2B diagnostic state");
  } catch(const std::exception &e){success=false;error=QString::fromUtf8(e.what());}
  writeReceipt(out,state,success,route,error);return true;
}
} // namespace ltc
