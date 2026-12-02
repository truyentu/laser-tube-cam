#include "ProfileSteelDialog.h"
#include "../DocumentController.h"
#include <QComboBox>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QPainter>
#include <cmath>
namespace ltc {
namespace {
class SteelDiagram : public QWidget {
public:int kind=0;explicit SteelDiagram(QWidget *p):QWidget(p){}
protected:void paintEvent(QPaintEvent*)override {
  QPainter p(this);p.fillRect(rect(),Qt::white);p.setPen(QPen(QColor("#173d65"),2));p.setBrush(QColor("#d2d7dd"));
  QPolygonF polygon;
  if(kind==0)polygon={{20,20},{32,20},{32,132},{140,132},{140,144},{20,144}};
  else if(kind==1)polygon={{20,20},{140,20},{140,144},{128,144},{128,32},{32,32},{32,144},{20,144}};
  else polygon={{15,20},{145,20},{145,33},{87,33},{87,131},{145,131},{145,144},{15,144},{15,131},{73,131},{73,33},{15,33}};
  p.drawPolygon(polygon);p.drawText(QRect(0,159,width(),30),Qt::AlignCenter,kind==0?"Angle L":kind==1?"Channel U":"H-beam");
}};
}
ProfileSteelDialog::ProfileSteelDialog(DocumentController &c,QWidget *owner):QDialog(owner,Qt::Dialog|Qt::FramelessWindowHint),controller_(c) {
  setObjectName("profileSteelDialog");setWindowTitle("Profile steel");setFixedSize(620,408);
  setStyleSheet("QDialog{background:#efefef;border:1px solid #9aadb9;} QLabel,QGroupBox{color:#173d65;} QLineEdit,QComboBox{background:white;border:1px solid #aaa;padding:3px;} QPushButton{background:#fafafa;border:1px solid #aaa;padding:4px;color:#173d65;} QGroupBox{border:1px solid #bbb;margin-top:7px;} QGroupBox::title{subcontrol-origin:margin;left:10px;}");
  auto *title=new QLabel("Profile steel",this);title->setGeometry(10,4,520,27);
  auto *close=new QPushButton(QStringLiteral("×"),this);close->setGeometry(580,1,38,29);connect(close,&QPushButton::clicked,this,&QDialog::reject);
  subtitle_=new QLabel(this);subtitle_->setGeometry(14,42,590,28);
  section_=new QWidget(this);section_->setGeometry(1,85,618,230);ends_=new QWidget(this);ends_->setGeometry(section_->geometry());
  diagram_=new SteelDiagram(section_);diagram_->setGeometry(15,8,160,200);
  const SystemUnitMode unitMode = controller_.systemConfig().systemUnit;
  const QString unitStr = QString::fromLatin1(systemUnitSuffix(unitMode));
  const auto fmtDef = [unitMode](double mmVal) {
    return (unitMode == SystemUnitMode::Metric)
        ? QString::number(mmVal, 'g', 10)
        : QString::number(mmToSystemUnit(mmVal, unitMode), 'g', 8);
  };
  kind_=new QComboBox(section_);kind_->setObjectName("steelProfile");kind_->addItems({"Angle steel","U / Channel steel","H steel"});kind_->setGeometry(350,0,210,26);
  const auto field=[&](const char *name,const QString &label,int y){auto *l=new QLabel(label,section_);l->setGeometry(205,y,145,25);auto *e=new QLineEdit(section_);e->setObjectName(name);e->setGeometry(350,y,150,25);auto *unit=new QLabel(unitStr,section_);unit->setGeometry(509,y,42,25);return e;};
  width_=field("steelWidth","Width",35);height_=field("steelHeight","Height",67);radius_=field("steelRadius","Root radius",99);
  wall_=field("steelWall","Thickness / d1",131);web_=field("steelWeb","Web thickness / d2",163);
  auto *lengthLabel=new QLabel("Part length",ends_);lengthLabel->setGeometry(20,8,220,26);length_=new QLineEdit(fmtDef(100.0),ends_);length_->setObjectName("steelLength");length_->setGeometry(410,8,150,26);
  auto *unit=new QLabel(unitStr,ends_);unit->setGeometry(570,8,42,26);
  for(int end=0;end<2;++end) {
    auto *group=new QGroupBox(end?"Right end surface":"Left end surface",ends_);group->setGeometry(15+end*300,58,287,126);
    auto *a=new QLabel("Active axis",group);a->setGeometry(12,25,125,26);auto *b=new QLabel("Angle",group);b->setGeometry(12,65,125,26);
    axes_[end]=new QComboBox(group);axes_[end]->setObjectName(end?"steelRightAxis":"steelLeftAxis");axes_[end]->addItems({"Z","X"});axes_[end]->setGeometry(140,25,125,26);
    angles_[end]=new QLineEdit("0",group);angles_[end]->setObjectName(end?"steelRightAngle":"steelLeftAngle");angles_[end]->setGeometry(140,65,125,26);
  }
  error_=new QLabel(this);error_->setObjectName("steelError");error_->setGeometry(14,310,590,44);error_->setWordWrap(true);error_->setStyleSheet("color:#b42318;");
  back_=new QPushButton("Back",this);back_->setObjectName("steelBack");back_->setGeometry(14,366,70,29);connect(back_,&QPushButton::clicked,this,[this]{showPage(0);});
  next_=new QPushButton("Next",this);next_->setObjectName("steelNext");next_->setGeometry(437,366,77,29);connect(next_,&QPushButton::clicked,this,[this]{advance();});
  auto *cancel=new QPushButton("Cancel",this);cancel->setObjectName("steelCancel");cancel->setGeometry(528,366,77,29);connect(cancel,&QPushButton::clicked,this,&QDialog::reject);
  connect(kind_,&QComboBox::currentIndexChanged,this,[this](int index){choose(index);});choose(0);showPage(0);
}
void ProfileSteelDialog::choose(int i) {
  const SystemUnitMode unitMode = controller_.systemConfig().systemUnit;
  const auto fmtDef = [unitMode](double mmVal) {
    return (unitMode == SystemUnitMode::Metric)
        ? QString::number(mmVal, 'g', 10)
        : QString::number(mmToSystemUnit(mmVal, unitMode), 'g', 8);
  };
  width_->setText(fmtDef(i==0?50.0:i==1?80.0:100.0));
  height_->setText(fmtDef(i==0?50.0:i==1?40.0:100.0));
  radius_->setText(fmtDef(i==2?5.0:0.0));
  wall_->setText(fmtDef(i==2?8.0:5.0));
  web_->setText(fmtDef(i==2?6.0:0.0));
  web_->setEnabled(i==2);
  static_cast<SteelDiagram*>(diagram_)->kind=i;diagram_->update();error_->clear();
}
PartDrawSpec ProfileSteelDialog::recipe() const {
  const SystemUnitMode unitMode = controller_.systemConfig().systemUnit;
  const auto number=[](QLineEdit *e){bool ok=false;double v=e->text().trimmed().toDouble(&ok);if(!ok||!std::isfinite(v))throw LayerError("Use finite numeric values");return v;};
  const auto linearMm=[&](QLineEdit *e){return systemUnitToMm(number(e), unitMode);};
  PartDrawSpec s;s.profile.type=kind_->currentIndex()==0?ProfileType::Angle:kind_->currentIndex()==1?ProfileType::Channel:ProfileType::HBeam;
  s.profile.width=linearMm(width_);s.profile.height=linearMm(height_);s.profile.cornerRadius=linearMm(radius_);s.profile.wallThickness=linearMm(wall_);s.profile.webThickness=kind_->currentIndex()==2?linearMm(web_):0;s.profile.length=linearMm(length_);
  (axes_[0]->currentIndex()==0?s.beginMiterDeg:s.beginBevelDeg)=number(angles_[0]);(axes_[1]->currentIndex()==0?s.endMiterDeg:s.endBevelDeg)=number(angles_[1]);
  return s;
}
void ProfileSteelDialog::showPage(int p){page_=p;section_->setVisible(!p);ends_->setVisible(p);back_->setVisible(p);next_->setText(p?"Confirm":"Next");subtitle_->setText(p?"Tube and end surfaces":"Cross-sectional structure");error_->clear();}
void ProfileSteelDialog::advance(){try{auto s=recipe();if(!s.isValid())throw LayerError("Invalid thickness, root radius, dimensions or crossing end planes");if(!page_){showPage(1);return;}QString error;if(!controller_.createStandardPart(s,&error))throw LayerError(error.toStdString());accept();}catch(const std::exception &e){error_->setText(QString::fromUtf8(e.what()));}}
}
