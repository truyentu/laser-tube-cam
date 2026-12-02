#include "ManageProcessLabelsDialog.h"
#include "../DocumentController.h"
#include <QCheckBox>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QPainter>
#include <cmath>
namespace ltc {
namespace {
class LabelDiagram : public QWidget {
public:bool custom=false;explicit LabelDiagram(QWidget *p):QWidget(p){}
protected:void paintEvent(QPaintEvent*)override {
  QPainter p(this);p.fillRect(rect(),QColor("#efefef"));p.setPen(QColor("#a9a9a9"));p.drawRect(rect().adjusted(0,0,-1,-1));
  p.setPen(QColor("#173d65"));p.drawText(QRect(0,5,width(),28),Qt::AlignCenter,custom?"Custom":"recommendation");
  for(int i=0;i<(custom?1:2);++i) {
    const int y=custom?160:55+i*176;
    p.setPen(QColor("#999"));p.setBrush(QColor("#ddd"));p.drawPolygon(QPolygonF{{20.,double(y+30)},{200.,double(y+30)},{200.,double(y+57)},{124.,double(y+57)},{124.,double(y+147)},{96.,double(y+147)},{96.,double(y+57)},{20.,double(y+57)}});
    p.setPen(QColor("#333"));p.drawText(QRect(10,y,width()-20,25),Qt::AlignCenter,custom?"d + N*r + 2x":i?"d + r":"d + d");
    p.setPen(QPen(QColor("#777"),1,Qt::DashLine));p.drawLine(88,y+19,88,y+158);p.drawLine(132,y+19,132,y+158);
    p.setPen(QColor("#333"));p.drawText(45,y+115,custom?"x      r      x":i?"r < 0.5d":"r ≥ 0.5d");
  }
}};
}
ManageProcessLabelsDialog::ManageProcessLabelsDialog(DocumentController &c,QWidget *owner):QDialog(owner,Qt::Dialog|Qt::FramelessWindowHint),controller_(c) {
  setObjectName("manageProcessLabelsDialog");setWindowTitle("Manage process labels");setFixedSize(704,640);
  generation_=c.layerProject().generation;revision_=c.layerProject().contentRevision;
  setStyleSheet("QDialog{background:#efefef;border:1px solid #9aadb9;} QLabel,QGroupBox,QRadioButton{color:#173d65;} QLineEdit{background:white;border:1px solid #aaa;padding:2px;} QLineEdit:disabled{background:#eee;color:#999;} QGroupBox{border:1px solid #bbb;margin-top:7px;} QGroupBox::title{subcontrol-origin:margin;left:8px;} QPushButton{background:#fafafa;border:1px solid #aaa;color:#173d65;}");
  auto *title=new QLabel("Manage process labels",this);title->setGeometry(8,1,650,28);
  auto *close=new QPushButton(QStringLiteral("×"),this);close->setGeometry(666,1,36,28);connect(close,&QPushButton::clicked,this,&QDialog::reject);
  auto *heading=new QLabel("Manage process labels",this);heading->setGeometry(3,33,650,19);heading->setStyleSheet("font-weight:bold;color:#222;");
  auto *subtitle=new QLabel("Open, close, and configure process labels",this);subtitle->setGeometry(3,52,650,19);
  auto *list=new QListWidget(this);list->setObjectName("processLabelCategories");list->setGeometry(3,103,155,498);list->addItem(QStringLiteral("✓ cross-sectional structure"));list->setCurrentRow(0);
  auto *panel=new QWidget(this);panel->setGeometry(161,103,540,498);panel->setStyleSheet("QWidget#labelsPanel{border:1px solid #bbb;}");panel->setObjectName("labelsPanel");
  auto *enabled=new QCheckBox("cross-sectional structure",panel);enabled->setGeometry(14,8,280,22);enabled->setChecked(true);enabled->setEnabled(false);
  auto *h=new QGroupBox("H-beam",panel);h->setGeometry(12,34,274,124);
  auto *method=new QLabel("Differentiation method:",h);method->setGeometry(13,19,240,20);
  auto *recommend=new QRadioButton("recommendation",h);recommend->setObjectName("labelsRecommendation");recommend->setGeometry(20,42,112,23);
  custom_=new QRadioButton("Custom",h);custom_->setObjectName("labelsCustom");custom_->setGeometry(132,42,95,23);
  const auto field=[&](QWidget *owner,const QString &label,const char *name,int y){auto *l=new QLabel(label,owner);l->setGeometry(13,y,151,22);auto *e=new QLineEdit(owner);e->setObjectName(name);e->setGeometry(165,y,85,22);return e;};
  fields_[0]=field(h,"N: coefficient","labelsN",68);fields_[1]=field(h,"x: Unilateral additional","labelsX",96);
  auto *hot=new QGroupBox("Hot-rolled U steel",panel);hot->setGeometry(12,168,274,77);fields_[2]=field(hot,"x: Boundary extension value","labelsHotBoundary",20);fields_[3]=field(hot,"x: Wing panel boundary ext","labelsHotWing",48);
  auto *cold=new QGroupBox("U steel",panel);cold->setGeometry(12,255,274,77);fields_[4]=field(cold,"x: Boundary extension value","labelsUBoundary",20);fields_[5]=field(cold,"x: Wing panel boundary ext","labelsUWing",48);
  auto *angle=new QGroupBox("Angle steel",panel);angle->setGeometry(12,342,274,75);fields_[6]=field(angle,"x: Boundary extension value","labelsAngleBoundary",21);
  diagram_=new LabelDiagram(panel);diagram_->setGeometry(298,37,222,378);
  auto config=c.doc().processLabels;const double values[]{config.hBeamCoeffN,config.hBeamExtraXMm,config.hotRolledUBoundaryMm,config.hotRolledUWingMm,config.uBoundaryMm,config.uWingMm,config.angleBoundaryMm};
  for(int i=0;i<7;++i)fields_[i]->setText(QString::number(values[i],'g',17));
  const auto update=[this](bool custom){fields_[0]->setEnabled(custom);fields_[1]->setEnabled(custom);static_cast<LabelDiagram*>(diagram_)->custom=custom;diagram_->update();};
  connect(custom_,&QRadioButton::toggled,this,update);custom_->setChecked(config.hBeamCustom);recommend->setChecked(!config.hBeamCustom);update(config.hBeamCustom);
  error_=new QLabel(this);error_->setObjectName("labelsError");error_->setGeometry(170,550,520,45);error_->setWordWrap(true);error_->setStyleSheet("color:#b42318;");
  auto *ok=new QPushButton("Confirm",this);ok->setObjectName("labelsConfirm");ok->setGeometry(527,606,85,31);connect(ok,&QPushButton::clicked,this,[this]{confirm();});
  auto *cancel=new QPushButton("Cancel",this);cancel->setObjectName("labelsCancel");cancel->setGeometry(615,606,85,31);connect(cancel,&QPushButton::clicked,this,&QDialog::reject);
}
void ManageProcessLabelsDialog::confirm() {
  if(controller_.layerProject().generation!=generation_||controller_.layerProject().contentRevision!=revision_){error_->setText("Context changed - reopen process labels");return;}
  ProcessLabelsConfig c;c.hBeamCustom=custom_->isChecked();double *values[]{&c.hBeamCoeffN,&c.hBeamExtraXMm,&c.hotRolledUBoundaryMm,&c.hotRolledUWingMm,&c.uBoundaryMm,&c.uWingMm,&c.angleBoundaryMm};
  for(int i=0;i<7;++i){bool ok=false;*values[i]=fields_[i]->text().trimmed().toDouble(&ok);if(!ok||!std::isfinite(*values[i])||*values[i]<0){error_->setText("Use finite, nonnegative values in mm (N is a coefficient)");return;}}
  QString error;if(!controller_.setProcessLabels(c,&error)){error_->setText(error);return;}accept();
}
} // namespace ltc
