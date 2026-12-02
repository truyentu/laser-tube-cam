#include "PlacementStripWidget.h"
#include "IndustrialHmiTheme.h"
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
  applyBaseStyle();
  hide();
}
void PlacementStripWidget::setLightMode(bool light) {
  if (lightMode_ == light) return;
  lightMode_ = light;
  applyBaseStyle();
}
void PlacementStripWidget::applyBaseStyle() {
  if (lightMode_) {
    setStyleSheet("QWidget#placementStrip {background:#F8FAFC;border:1px solid #94A3B8;border-radius:3px;} "
                  "QPushButton {background:#2563EB;color:white;border:1px solid #60A5FA;border-radius:2px;font:600 10px 'Segoe UI';padding:0;} "
                  "QPushButton:hover {border:1px solid #0F172A;} "
                  "QPushButton:disabled {background:#CBD5E1;color:#64748B;} "
                  "QLabel {background:#E2E8F0;color:#334155;font:600 10px 'Segoe UI';border:0;}");
  } else {
    setStyleSheet("QWidget#placementStrip {background:#0F172A;border:1px solid #334155;border-radius:3px;} "
                  "QPushButton {background:#2563EB;color:white;border:1px solid #60A5FA;border-radius:2px;font:600 10px 'Segoe UI';padding:0;} "
                  "QPushButton:hover {border:1px solid #F8FAFC;} "
                  "QPushButton:disabled {background:#475569;color:#CBD5E1;} "
                  "QLabel {background:#1E293B;color:#94A3B8;font:10px 'Segoe UI';border:0;}");
  }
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
    int partIdx = 0;
    for (std::size_t pi = 0; pi < project.parts.size(); ++pi) {
      if (project.parts[pi].id == placement.partId) { partIdx = static_cast<int>(pi); break; }
    }
    const QColor badgeCol = distinctPartBadgeColor(partIdx);
    auto *button=new OccurrenceButton(QString("P%1").arg(++ordinal),this);
    button->setObjectName(QString("placement-%1").arg(ordinal));button->setMinimumWidth(12);button->setFixedHeight(24);
    button->setToolTip(QString("Placement %1: %2 · L=%3 mm · offset %4 mm")
        .arg(ordinal).arg(QString::fromStdString(placement.partId)).arg(placement.lengthMm).arg(placement.offsetMm));
    button->setEnabled(editable);button->setProperty("placementId",QString::fromStdString(placement.id));
    button->setProperty("partBadgeHex", badgeCol.name());
    button->setStyleSheet(QString("QPushButton {background:%1;color:white;border:1px solid %2;border-radius:2px;font:600 10px 'Segoe UI';padding:0;} "
                                  "QPushButton:hover {border:1px solid #FFFFFF;}")
                              .arg(badgeCol.name(), badgeCol.lighter(135).name()));
    connect(button,&QPushButton::clicked,this,[this,button,resultId=QString::fromStdString(result->id),id=QString::fromStdString(placement.id)]{
      if(mergeActive_)emit mergePlacementRequested(resultId,id,button->property("pickModifiers").toInt());
      else emit placementRequested(resultId,id);
      button->setProperty("pickModifiers",0);
    });
    row->addWidget(button,std::max(1,static_cast<int>(std::round(10000*placement.lengthMm/stock.lengthMm))));
    button->show();
  }
  const double freeRemnantMm = std::max(0., stock.lengthMm - stock.usedSpanMm - stock.reservedTailMm);
  if (freeRemnantMm > 0.05 || stock.reservedTailMm <= 0.0) {
    const double frac = freeRemnantMm / std::max(1.0, stock.lengthMm);
    auto *remnant=new QLabel(frac >= 0.06 ? QStringLiteral("Remnant") : QString(), this);
    remnant->setAlignment(Qt::AlignCenter);remnant->setMinimumWidth(frac >= 0.06 ? 15 : 4);
    remnant->setToolTip(QStringLiteral("Unallocated remnant: %1 mm").arg(freeRemnantMm, 0, 'f', 1));
    row->addWidget(remnant,std::max(1,static_cast<int>(std::round(10000*freeRemnantMm/std::max(1.0,stock.lengthMm)))));
    remnant->show();
  }
  if(stock.reservedTailMm>0){
    const double tailFrac = stock.reservedTailMm / std::max(1.0, stock.lengthMm);
    auto *tail=new QLabel(tailFrac >= 0.025 ? QStringLiteral("Tail") : QStringLiteral("T"),this);
    tail->setAlignment(Qt::AlignCenter);
    tail->setToolTip(QStringLiteral("Chuck / Tail Dead-Zone: %1 mm").arg(stock.reservedTailMm, 0, 'f', 1));
    tail->setStyleSheet("background:#B45309;color:#FEF3C7;border:1px solid #F59E0B;border-radius:2px;font:600 9px 'Segoe UI';");
    row->addWidget(tail,std::max(1,static_cast<int>(std::round(10000*stock.reservedTailMm/stock.lengthMm))));
    tail->show();
  }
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
    const QColor baseCol(b->property("partBadgeHex").toString().isEmpty() ? QStringLiteral("#2563EB") : b->property("partBadgeHex").toString());
    const QString normalCss = QString("background:%1;color:white;border:1px solid %2;border-radius:2px;font:600 10px 'Segoe UI';padding:0;")
                                  .arg(baseCol.name(), baseCol.lighter(135).name());
    b->setStyleSheet(active?(selected?"background:#132fb8;color:white;border:1px solid #65e0ff;":"background:#edf3f8;color:#123b64;border:1px solid #8998a8;"):normalCss);
  }
}
}
