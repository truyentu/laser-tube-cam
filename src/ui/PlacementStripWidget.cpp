#include "PlacementStripWidget.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QMouseEvent>
#include <core/result_workflow.h>
#include <algorithm>
#include <cmath>

namespace ltc {
namespace {
class OccurrenceButton final:public QPushButton {
public: using QPushButton::QPushButton;
protected:
  void mouseReleaseEvent(QMouseEvent* e) override {
    setProperty("pickModifiers",static_cast<int>(e->modifiers()));QPushButton::mouseReleaseEvent(e);
  }
};
}
PlacementStripWidget::PlacementStripWidget(QWidget *parent):QWidget(parent) {
  setObjectName("placementStrip");
  auto *row=new QHBoxLayout(this);row->setContentsMargins(1,1,1,1);row->setSpacing(2);
  setStyleSheet("QWidget#placementStrip {background:#333;border:1px solid #555;} QPushButton {background:#72549e;color:white;border:1px solid #8b6db4;font:9px 'Segoe UI';padding:0;} QPushButton:disabled {background:#555;color:#aaa;} QLabel {background:#333;color:#aaa;font:9px 'Segoe UI';border:0;}");
  hide();
}
void PlacementStripWidget::setContext(const LayerProject &project,const LayerWorkspace &workspace) {
  while(auto *item=layout()->takeAt(0)){delete item->widget();delete item;}
  const auto result=std::find_if(project.results.begin(),project.results.end(),[&](const auto &r){return r.id==workspace.resultId;});
  if(!workspace.resultContext||result==project.results.end()||!result->stock||
     (result->placements>0 && result->placementItems.empty())){hide();return;}
  const auto &stock=*result->stock;
  const bool editable=!workspace.busy && checkResultAction(project,result->id,ResultAction::ManualEdit).allowed;
  auto *row=static_cast<QHBoxLayout*>(layout());
  int ordinal=0;
  for(const auto &placement:result->placementItems) {
    auto *button=new OccurrenceButton(QString("P%1").arg(++ordinal),this);
    button->setObjectName(QString("placement-%1").arg(ordinal));button->setMinimumWidth(12);button->setFixedHeight(24);
    button->setToolTip(QString("Placement %1: %2 · offset %3 mm").arg(ordinal).arg(QString::fromStdString(placement.partId)).arg(placement.offsetMm));
    button->setEnabled(editable);button->setProperty("placementId",QString::fromStdString(placement.id));
    connect(button,&QPushButton::clicked,this,[this,button,resultId=QString::fromStdString(result->id),id=QString::fromStdString(placement.id)]{
      if(mergeActive_)emit mergePlacementRequested(resultId,id,button->property("pickModifiers").toInt());
      else emit placementRequested(resultId,id);
      button->setProperty("pickModifiers",0);
    });
    row->addWidget(button,std::max(1,static_cast<int>(std::round(10000*placement.lengthMm/stock.lengthMm))));
    button->show();
  }
  auto *remnant=new QLabel("Remnant",this);remnant->setAlignment(Qt::AlignCenter);remnant->setMinimumWidth(15);
  row->addWidget(remnant,std::max(1,static_cast<int>(std::round(10000*std::max(0.,stock.lengthMm-stock.usedSpanMm-stock.reservedTailMm)/stock.lengthMm))));
  remnant->show();
  if(stock.reservedTailMm>0){auto *tail=new QLabel("Tail",this);tail->setAlignment(Qt::AlignCenter);tail->setStyleSheet("background:#775027;");row->addWidget(tail,std::max(1,static_cast<int>(std::round(10000*stock.reservedTailMm/stock.lengthMm))));tail->show();}
  show();layout()->activate();raise();
}
void PlacementStripWidget::setMergeRange(bool active,const std::vector<std::string>& ids) {
  mergeActive_=active;
  const auto buttons=findChildren<QPushButton*>();
  for(auto* b:findChildren<QPushButton*>()) {
    const bool selected=std::find(ids.begin(),ids.end(),b->property("placementId").toString().toStdString())!=ids.end();
    const auto ordinal=b->objectName().mid(10);
    const int minimum=active?qMin(150,qMax(12,(width()-100)/qMax(1,static_cast<int>(buttons.size())))):12;
    b->setMinimumWidth(minimum);
    b->setText(active&&minimum>=95?QString("P%1 · occurrence %1").arg(ordinal):QString("P%1").arg(ordinal));
    b->setStyleSheet(active?(selected?"background:#132fb8;color:white;border:1px solid #65e0ff;":"background:#edf3f8;color:#123b64;border:1px solid #8998a8;"):QString());
  }
}
}
