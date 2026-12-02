#include "StandardPartDialog.h"
#include "../DocumentController.h"
#include <core/tolerances.h>
#include <QComboBox>
#include <QFrame>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QRadioButton>
#include <QShowEvent>
#include <cmath>
#include <array>

namespace ltc {
namespace {
class ProfileTile final : public QPushButton {
public:
  ProfileTile(int kind, const QString &text, QWidget *parent)
      : QPushButton(text, parent), kind_(kind) {
    setCursor(Qt::PointingHandCursor);
  }
protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (underMouse()) {
      p.setBrush(QColor("#e6f0fa"));
      p.setPen(QPen(QColor("#b8cee8"), 1.0));
      p.drawRoundedRect(QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0), 3.0, 3.0);
    }
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(kind_==0?"#ff6535":kind_==1?"#009a24":kind_==2?"#4356ff":kind_==3?"#ab13c1":"#ff2929"), 2.0));
    if(kind_==0) p.drawEllipse(QRectF(21,16,50,50));
    else if(kind_==1) p.drawRoundedRect(QRectF(21,16,50,50),3,3);
    else if(kind_==2) p.drawRoundedRect(QRectF(16,23,60,38),3,3);
    else if(kind_==3) p.drawEllipse(QRectF(16,22,60,40));
    else p.drawRoundedRect(QRectF(16,23,60,38),19,19);
    p.setPen(isEnabled()?QColor("#1e293b"):QColor("#888"));
    p.drawText(QRect(0,76,width(),30),Qt::AlignCenter|Qt::TextWordWrap,
               kind_==4 ? QStringLiteral("Stadium shape") : text());
  }
private: int kind_;
};

QLabel *label(QWidget *p,const QString &text,const QRect &r) {
  auto *l=new QLabel(text,p); l->setGeometry(r); return l;
}

class ProfileDiagram final : public QWidget {
public:
  ProfileDiagram(bool ends,QWidget *owner):QWidget(owner),ends_(ends) {
    setToolTip("Schematic illustration only; no source geometry is created");
  }
  int kind=1;
protected:
  void paintEvent(QPaintEvent*) override {
    QPainter p(this);p.fillRect(rect(),ends_?QColor("#e5e5e5"):Qt::white);
    p.setPen(QPen(QColor("#cbd5e1"), 1.0));
    p.drawRect(rect().adjusted(0, 0, -1, -1));
    p.setRenderHint(QPainter::Antialiasing);
    if(ends_) {
      if(kind==0 || kind>=3) {
        p.setPen(QPen(Qt::blue,1.2));
        const QRectF r1 = (kind==0) ? QRectF(24,58,82,82) : QRectF(22,62,78,116);
        const QRectF r2 = (kind==0) ? QRectF(76,22,82,82) : QRectF(78,12,78,116);
        p.drawEllipse(r1);p.drawEllipse(r2);
        p.setPen(QPen(Qt::red,1.2));
        p.drawLine(r1.center().x(),r1.top(),r2.center().x(),r2.top());
        p.drawLine(r1.center().x(),r1.bottom(),r2.center().x(),r2.bottom());
        return;
      }
      p.setPen(QPen(Qt::blue,1.2));
      const QPolygonF front{{24,72},{103,23},{162,58},{84,109}};
      p.drawPolyline(front);p.drawLine(front[3],front[0]);
      p.setPen(QPen(Qt::red,1.2));
      p.drawLine(24,72,24,139);p.drawLine(24,139,84,181);p.drawLine(84,181,162,135);
      p.drawLine(162,135,162,58);p.drawLine(84,109,84,181);p.drawLine(103,23,103,111);
    } else {
      p.setPen(QPen(QColor(kind==0?"#ff6535":kind==1?"#009a24":kind==2?"#4356ff":kind==3?"#ab13c1":"#ff2929"),2.1));
      if(kind==0)p.drawEllipse(QRectF(12,16,92,92));
      else if(kind==1)p.drawRoundedRect(QRectF(12,16,92,92),11,11);
      else if(kind==2)p.drawRoundedRect(QRectF(8,29,100,66),9,9);
      else if(kind==3)p.drawEllipse(QRectF(8,29,100,66));
      else p.drawRoundedRect(QRectF(8,29,100,66),33,33);
    }
  }
private:bool ends_;
};
}

StandardPartDialog::StandardPartDialog(DocumentController &controller,QWidget *owner)
    : QDialog(owner,Qt::Dialog|Qt::FramelessWindowHint),controller_(controller) {
  setObjectName("standardPartDialog");
  setFixedSize(511, 348);
  setWindowTitle("Standard part");
  setStyleSheet("QDialog {background:#efefef;border:1px solid #9aadb9;} QLabel {color:#173d65;font:11px 'Segoe UI';} "
    "QLineEdit,QComboBox {background:white;border:1px solid #9aa5b1;padding:2px 4px;font:11px 'Segoe UI';} "
    "QLineEdit:disabled {background:#eee;color:#999;} "
    "QRadioButton {color:#173d65;font:11px 'Segoe UI';} "
    "QPushButton {background:#fafafa;color:#163b65;border:1px solid #9aa5b1;padding:3px 6px;font:11px 'Segoe UI';} "
    "QPushButton:hover {background:#e6f0fa;border-color:#1d5bbf;} "
    "QPushButton:disabled {color:#999;} QGroupBox {border:1px solid #b8c4ce;margin-top:7px;font:11px 'Segoe UI';} "
    "QGroupBox::title {subcontrol-origin:margin;left:8px;padding:0 3px;}");

  auto *titleBar = new QWidget(this);
  titleBar->setGeometry(1, 1, 509, 28);
  titleBar->setStyleSheet("background:#ffffff;border-bottom:1px solid #d5dde5;");
  title_=label(titleBar,"Standard part",{10,0,440,28});
  title_->setStyleSheet("color:#1e293b;font:12px 'Segoe UI';border:0;");
  auto *close=new QPushButton(QStringLiteral("×"),titleBar); close->setGeometry(474,0,34,27);
  close->setObjectName("standardPartClose");close->setAutoDefault(false);
  close->setStyleSheet("QPushButton {border:0;background:transparent;color:#475569;font-size:16px;} "
                       "QPushButton:hover {background:#e11d48;color:white;}");
  connect(close,&QPushButton::clicked,this,&QDialog::reject);

  auto *headerBand = new QWidget(this);
  headerBand->setGeometry(1, 29, 509, 54);
  headerBand->setStyleSheet("background:#ffffff;border-bottom:1px solid #cbd5e1;");
  heading_=label(headerBand,"Standard part",{14,6,480,20});
  heading_->setStyleSheet("font:bold 12px 'Segoe UI';color:#0f172a;border:0;");
  note_=label(headerBand,"Add standard parts, standard cutting",{24,27,470,20});
  note_->setStyleSheet("font:11px 'Segoe UI';color:#334155;border:0;");

  auto *rule=new QFrame(this); rule->setGeometry(1,83,509,1); rule->setStyleSheet("background:#cbd5e1;");
  rule->setObjectName("standardPartRule");

  pages_=new QWidget(this);
  pages_->setGeometry(1, 84, 509, 217);

  chooser_=new QWidget(pages_);
  chooser_->setGeometry(pages_->rect());
  const QStringList names{"Circle","Square","Rectangle","Ellipse","Stadium"};
  for(int i=0;i<names.size();++i) {
    auto *tile=new ProfileTile(i,names[i],chooser_);
    tile->setGeometry(12+i*98, 46, 92, 112);
    tile->setObjectName(i==0?"profileCircle":"profile"+names[i]);
    tile->setToolTip("Stage section dimensions and 4-axis end cut planes");
    connect(tile,&QPushButton::clicked,this,[this,i]{chooseProfile(i);});
  }

  // Circle Page 1 (unified TubeKit 511x348 layout with left 2D circle sketch + right Circle diameter/radius)
  const auto &sysCfg = controller_.systemConfig();
  const QString unitStr = QString::fromLatin1(systemUnitSuffix(sysCfg.systemUnit));
  const bool useRadius = (sysCfg.circleExpression == CircleExpressionMode::Radius);
  diameterPage_=new QWidget(pages_);
  diameterPage_->setGeometry(pages_->rect());
  circleSketch_ = new ProfileDiagram(false, diameterPage_);
  static_cast<ProfileDiagram*>(circleSketch_)->kind = 0;
  circleSketch_->setGeometry(29, 34, 116, 126);
  circleSizeLabel_ = label(diameterPage_, useRadius ? "Circle radius:" : "Circle diameter:", {196, 80, 145, 23});
  circleSizeLabel_->setObjectName("circleSizeLabel");
  diameter_=new QLineEdit("100",diameterPage_);
  diameter_->setObjectName("circleDiameter");
  diameter_->setGeometry(341, 80, 100, 23);
  circleSizeUnit_ = label(diameterPage_, unitStr, {446, 80, 38, 23});
  circleSizeUnit_->setObjectName("circleSizeUnit");

  // Circle Page 2 (unified TubeKit 511x348 layout with left 3D tube sketch + Left/Right X/Z end surfaces)
  parameterPage_=new QWidget(pages_);
  parameterPage_->setGeometry(pages_->rect());
  circleEndSketch_ = new ProfileDiagram(true, parameterPage_);
  static_cast<ProfileDiagram*>(circleEndSketch_)->kind = 0;
  circleEndSketch_->setGeometry(5, 10, 178, 194);
  label(parameterPage_,"Tube length:",{239, 12, 83, 23});
  label(parameterPage_,"Tube thickness:",{239, 46, 90, 23});
  length_=new QLineEdit("100",parameterPage_); length_->setObjectName("circleLength"); length_->setGeometry(330, 12, 100, 23);
  wall_=new QLineEdit("2",parameterPage_); wall_->setObjectName("circleWall"); wall_->setGeometry(330, 46, 100, 23);
  circleLenUnit_ = label(parameterPage_, unitStr, {435, 12, 38, 23});
  circleWallUnit_ = label(parameterPage_, unitStr, {435, 46, 38, 23});

  for(int end=0;end<2;++end) {
    auto *group=new QGroupBox(end?"Right end surface":"Left end surface",parameterPage_);
    group->setGeometry(192+end*153, 84, 142, 88);
    // Keep hidden combo alias synced for any callers inspecting circleLeftAxis/circleRightAxis
    axes_[end]=new QComboBox(group);
    axes_[end]->setObjectName(end?"circleRightAxis":"circleLeftAxis");
    axes_[end]->addItems({"Z","X"});
    axes_[end]->hide();

    auto *rx = new QRadioButton("X", group);
    rx->setObjectName(QString("circleEnd%1Axis0").arg(end));
    rx->setGeometry(7, 20, 46, 23);
    auto *angX = new QLineEdit("0", group);
    angX->setObjectName(end?"circleRightAngleX":"circleLeftAngleX");
    angX->setGeometry(56, 21, 68, 23);
    label(group, QStringLiteral("°"), {127, 21, 12, 23});

    auto *rz = new QRadioButton("Z", group);
    rz->setObjectName(QString("circleEnd%1Axis1").arg(end));
    rz->setGeometry(7, 49, 46, 23);
    angles_[end] = new QLineEdit("0", group);
    angles_[end]->setObjectName(end?"circleRightAngle":"circleLeftAngle");
    angles_[end]->setGeometry(56, 50, 68, 23);
    label(group, QStringLiteral("°"), {127, 50, 12, 23});

    circleAxes_[end][0] = rx;
    circleAxes_[end][1] = rz;
    circleAnglesX_[end] = angX;
    connect(rx, &QRadioButton::toggled, this, [this, end, angX](bool checked) {
      angX->setEnabled(checked);
      axes_[end]->setCurrentIndex(checked ? 1 : 0);
    });
    connect(rz, &QRadioButton::toggled, this, [this, end](bool checked) {
      angles_[end]->setEnabled(checked);
      axes_[end]->setCurrentIndex(checked ? 0 : 1);
    });
    rz->setChecked(true);
    angX->setEnabled(false);
    angles_[end]->setEnabled(true);
  }

  error_=label(this,"",{14,278,483,22}); error_->setObjectName("circleError");
  error_->setStyleSheet("color:#b42318;font:11px 'Segoe UI';"); error_->setWordWrap(true);

  footer_=new QWidget(this);
  footer_->setGeometry(1, 302, 509, 45);
  footer_->setStyleSheet("border-top:1px solid #cbd5e1;");
  back_=new QPushButton("Back",this); back_->setObjectName("circleBack"); back_->setGeometry(14, 311, 72, 26);
  connect(back_,&QPushButton::clicked,this,[this]{showPage(page_-1);});
  next_=new QPushButton("Next",footer_); next_->setObjectName("circleNext"); next_->setGeometry(342, 9, 72, 26);
  connect(next_,&QPushButton::clicked,this,[this]{advance();});
  auto *cancel=new QPushButton("Cancel",footer_); cancel->setObjectName("circleCancel"); cancel->setGeometry(424, 9, 72, 26);
  connect(cancel,&QPushButton::clicked,this,&QDialog::reject);

  setupProfilePages();
  showPage(0);
}

void StandardPartDialog::setupProfilePages() {
  profileSection_=new QWidget(pages_);profileEnds_=new QWidget(pages_);
  profileSection_->setGeometry(pages_->rect());
  profileEnds_->setGeometry(pages_->rect());
  profileSketch_=new ProfileDiagram(false,profileSection_);profileSketch_->setGeometry(29,34,116,126);
  for(int i=0;i<3;++i) {
    profileDimensionLabels_[i]=label(profileSection_,"",{182,54+i*32,162,23});
    profileDimensions_[i]=new QLineEdit(profileSection_);
    profileDimensions_[i]->setObjectName(QString("profileDimension%1").arg(i));
    profileDimensions_[i]->setGeometry(348,54+i*32,100,23);
    profileUnits_[i]=label(profileSection_,QString::fromLatin1(systemUnitSuffix(controller_.systemConfig().systemUnit)),{454,54+i*32,38,23});
    profileUnits_[i]->setAttribute(Qt::WA_TransparentForMouseEvents);
  }
  connect(profileDimensions_[1],&QLineEdit::textChanged,this,[this](const QString &text) {
    if(profileKind_==4) {
      bool ok=false;const double height=text.toDouble(&ok);
      profileDimensions_[2]->setText(ok?QString::number(height/2):QString());
    }
  });
  profileEndSketch_=new ProfileDiagram(true,profileEnds_);profileEndSketch_->setGeometry(5,10,178,194);
  label(profileEnds_,"Tube length:",{239,12,83,23});
  label(profileEnds_,"Tube thickness:",{239,46,90,23});
  profileLength_=new QLineEdit("100",profileEnds_);profileLength_->setObjectName("profileLength");profileLength_->setGeometry(330,12,100,23);
  profileWall_=new QLineEdit("2",profileEnds_);profileWall_->setObjectName("profileWall");profileLength_->raise();profileWall_->setGeometry(330,46,100,23);
  profileLenUnit_ = label(profileEnds_,QString::fromLatin1(systemUnitSuffix(controller_.systemConfig().systemUnit)),{435,12,38,23});
  profileLenUnit_->setAttribute(Qt::WA_TransparentForMouseEvents);
  profileWallUnit_ = label(profileEnds_,QString::fromLatin1(systemUnitSuffix(controller_.systemConfig().systemUnit)),{435,46,38,23});
  profileWallUnit_->setAttribute(Qt::WA_TransparentForMouseEvents);
  for(int end=0;end<2;++end) {
    auto *group=new QGroupBox(end?"Right end surface":"Left end surface",profileEnds_);
    group->setGeometry(192+end*153,84,142,88);
    for(int axis=0;axis<2;++axis) {
      auto *radio=new QRadioButton(axis?"Z":"X",group);radio->setGeometry(7,20+axis*29,46,23);
      radio->setObjectName(QString("profileEnd%1Axis%2").arg(end).arg(axis));profileAxes_[end][axis]=radio;
      auto *angle=new QLineEdit("0",group);angle->setGeometry(56,21+axis*29,68,23);
      angle->setObjectName(QString("profileEnd%1Angle%2").arg(end).arg(axis));profileAngles_[end][axis]=angle;
      label(group,QStringLiteral("°"),{127,21+axis*29,12,23})->setAttribute(Qt::WA_TransparentForMouseEvents);
      connect(radio,&QRadioButton::toggled,angle,&QWidget::setEnabled);
      radio->setChecked(axis==1);angle->setEnabled(axis==1);
    }
  }
}

void StandardPartDialog::chooseProfile(int kind) {
  profileKind_=kind;
  const auto &sysCfg = controller_.systemConfig();
  const SystemUnitMode unitMode = sysCfg.systemUnit;
  const bool useRadius = (sysCfg.circleExpression == CircleExpressionMode::Radius);
  const QString unitStr = QString::fromLatin1(systemUnitSuffix(unitMode));
  const auto fmtDef = [unitMode](double mmVal) {
    if (unitMode == SystemUnitMode::Metric) return QString::number(mmVal, 'g', 10);
    return QString::number(mmToSystemUnit(mmVal, unitMode), 'g', 8);
  };
  if (circleSizeLabel_) circleSizeLabel_->setText(useRadius ? "Circle radius:" : "Circle diameter:");
  for (QLabel *uLbl : {circleSizeUnit_, circleLenUnit_, circleWallUnit_, profileLenUnit_, profileWallUnit_}) {
    if (uLbl) uLbl->setText(unitStr);
  }
  for (int i = 0; i < 3; ++i) {
    if (profileUnits_[i]) profileUnits_[i]->setText(unitStr);
  }
  if(kind==0) {
    diameter_->setText(fmtDef(useRadius ? 50.0 : 100.0));
    length_->setText(fmtDef(100.0));
    wall_->setText(fmtDef(2.0));
    for(int end=0;end<2;++end) {
      circleAxes_[end][1]->setChecked(true);
      angles_[end]->setText("0");
      circleAnglesX_[end]->setText("0");
    }
  } else {
    const std::array<QStringList,4> labels={QStringList{"Side (including chamfer):","Chamfer r:"},
      QStringList{"Long side (including chamfer):","Short side (including chamfer):","Chamfer r:"},
      QStringList{"Elliptical tube long axis:","Elliptical tube short axis:"},
      QStringList{"Width (including chamfer):","Dia./height:","R:"}};
    const std::array<std::vector<double>,4> defaultsMm={
      std::vector<double>{80.0, 5.0},
      std::vector<double>{90.0, 50.0, 5.0},
      std::vector<double>{40.0, 20.0},
      std::vector<double>{80.0, 40.0, 20.0}};
    static_cast<ProfileDiagram*>(profileSketch_)->kind=kind;profileSketch_->update();
    static_cast<ProfileDiagram*>(profileEndSketch_)->kind=kind;profileEndSketch_->update();
    const auto &names=labels[kind-1];
    for(int i=0;i<3;++i) {
      const bool visible=i<names.size();
      profileDimensionLabels_[i]->setVisible(visible);profileDimensions_[i]->setVisible(visible);profileUnits_[i]->setVisible(visible);
      profileDimensions_[i]->setReadOnly(kind==4&&i==2);profileDimensions_[i]->setEnabled(!(kind==4&&i==2));
      if(visible) {
        profileDimensionLabels_[i]->setText(names[i]);
        if (!(kind == 4 && i == 2)) {
          profileDimensions_[i]->setText(fmtDef(defaultsMm[kind-1][static_cast<std::size_t>(i)]));
        }
      }
    }
    profileLength_->setText(fmtDef(100.0));profileWall_->setText(fmtDef(2.0));
    for(int end=0;end<2;++end) {
      profileAxes_[end][1]->setChecked(true);
      for(auto *angle:profileAngles_[end])angle->setText("0");
    }
  }
  showPage(1);
}

void StandardPartDialog::showPage(int page) {
  page_=page; error_->clear();
  setFixedSize(511, 348);
  setWindowTitle("Standard part");
  title_->setText("Standard part");
  heading_->setText("Standard part");
  note_->setText("Add standard parts, standard cutting");
  note_->show();

  for(auto *widget:{chooser_,diameterPage_,parameterPage_,profileSection_,profileEnds_})
    widget->setVisible(false);

  if(page == 0) {
    chooser_->show();
  } else if(profileKind_ == 0) {
    (page == 1 ? diameterPage_ : parameterPage_)->show();
  } else {
    (page == 1 ? profileSection_ : profileEnds_)->show();
  }

  back_->setVisible(page != 0);
  back_->raise();
  next_->setVisible(page != 0);
  next_->setText("Next");
  error_->raise();

  if(parentWidget()) {
    move(parentWidget()->mapToGlobal(
        QPoint((parentWidget()->width()-width())/2,(parentWidget()->height()-height())/2)));
  }
}

void StandardPartDialog::showCircleError(const QString &message) {
  error_->setText(message);
  error_->raise();
}

void StandardPartDialog::advance() {
  if(profileKind_) {advanceProfile();return;}
  error_->clear();
  const auto &sysCfg = controller_.systemConfig();
  const bool useRadius = (sysCfg.circleExpression == CircleExpressionMode::Radius);
  const SystemUnitMode unitMode = sysCfg.systemUnit;
  bool ok=false;
  const double rawCircleSize=diameter_->text().trimmed().toDouble(&ok);
  if(!ok||!std::isfinite(rawCircleSize)||rawCircleSize<=0) {
    showCircleError(useRadius
                        ? "Outside radius must be finite and greater than zero"
                        : "Outside diameter must be finite and greater than zero");
    diameter_->setFocus();
    return;
  }
  const double diameter = systemUnitToMm(useRadius ? (rawCircleSize * 2.0) : rawCircleSize, unitMode);
  if(page_==1) {showPage(2);return;}
  const double rawLength=length_->text().trimmed().toDouble(&ok);
  if(!ok||!std::isfinite(rawLength)||rawLength<=0) {showCircleError("Tube length must be finite and greater than zero");length_->setFocus();return;}
  const double length = systemUnitToMm(rawLength, unitMode);
  const double rawWall=wall_->text().trimmed().toDouble(&ok);
  const double wall = systemUnitToMm(rawWall, unitMode);
  if(!ok||!std::isfinite(rawWall)||wall<=0||wall>=diameter/2) {showCircleError("Use 0 < tube wall < outside diameter / 2");wall_->setFocus();return;}
  PartDrawSpec spec;spec.profile.outerRadius=diameter/2;spec.profile.length=length;spec.profile.wallThickness=wall;
  for(int end=0;end<2;++end) {
    const bool useX = circleAxes_[end][0]->isChecked();
    QLineEdit *activeAngle = useX ? circleAnglesX_[end] : angles_[end];
    const double value = activeAngle->text().trimmed().toDouble(&ok);
    if(!ok||!std::isfinite(value)||value<=-90||value>=90) {
      showCircleError("End angles must be finite and strictly between -90 and 90 degrees");
      activeAngle->setFocus();
      return;
    }
    if(end) {if(!useX)spec.endMiterDeg=value;else spec.endBevelDeg=value;}
    else {if(!useX)spec.beginMiterDeg=value;else spec.beginBevelDeg=value;}
  }
  QString error;
  if(!controller_.createStandardPart(spec,&error)) {showCircleError(error);return;}
  accept();
}

void StandardPartDialog::advanceProfile() {
  const auto fail=[this](const QString &message,QLineEdit *field=nullptr) {
    error_->setText(message);error_->raise();if(field)field->setFocus();
  };
  error_->clear();
  const SystemUnitMode unitMode = controller_.systemConfig().systemUnit;
  bool ok=false;double dimensions[3]{};
  const int count=profileKind_==1||profileKind_==3?2:3;
  for(int i=0;i<count;++i) {
    const double rawDim=profileDimensions_[i]->text().trimmed().toDouble(&ok);
    const bool radius=(profileKind_==1&&i==1)||(profileKind_!=3&&i==2);
    if(!ok||!std::isfinite(rawDim)||(radius?rawDim<0:rawDim<=0)) {
      fail("Use finite positive dimensions and a non-negative radius",profileDimensions_[i]);return;
    }
    dimensions[i] = systemUnitToMm(rawDim, unitMode);
  }
  const double shortest=profileKind_==1?dimensions[0]:dimensions[1];
  if(profileKind_==4&&dimensions[0]<=dimensions[1]) {fail("Stadium width must be greater than height",profileDimensions_[0]);return;}
  if(profileKind_!=1&&dimensions[0]<dimensions[1]) {fail("Long dimension must be at least the short dimension",profileDimensions_[0]);return;}
  double radius=profileKind_==1?dimensions[1]:dimensions[2];
  if(profileKind_!=3&&radius>shortest/2+tol::coincident) {fail("Corner radius must not exceed half the short dimension");return;}
  if(profileKind_!=3) radius = std::min(radius, shortest / 2.0);
  if(page_==1) {showPage(2);return;}
  const auto rawLength=profileLength_->text().trimmed().toDouble(&ok);
  if(!ok||!std::isfinite(rawLength)||rawLength<=0) {fail("Tube length must be finite and greater than zero",profileLength_);return;}
  const double length = systemUnitToMm(rawLength, unitMode);
  const auto rawWall=profileWall_->text().trimmed().toDouble(&ok);
  const double wall = systemUnitToMm(rawWall, unitMode);
  if(!ok||!std::isfinite(rawWall)||wall<=0||wall>=shortest/2) {fail("Use 0 < tube thickness < short dimension / 2",profileWall_);return;}
  PartDrawSpec spec;auto &p=spec.profile;
  p.type=profileKind_==1?ProfileType::Square:profileKind_==2?ProfileType::Rectangular:
      profileKind_==3?ProfileType::Ellipse:ProfileType::Stadium;
  p.outerRadius=0;p.width=dimensions[0];p.height=shortest;p.cornerRadius=profileKind_==3?0:radius;
  p.length=length;p.wallThickness=wall;
  for(int end=0;end<2;++end)for(int axis=0;axis<2;++axis)if(profileAxes_[end][axis]->isChecked()) {
    const auto value=profileAngles_[end][axis]->text().trimmed().toDouble(&ok);
    if(!ok||!std::isfinite(value)||value<=-90||value>=90) {fail("End angles must be finite and strictly between -90 and 90 degrees",profileAngles_[end][axis]);return;}
    if(end) {if(axis==1)spec.endMiterDeg=value;else spec.endBevelDeg=value;}
    else {if(axis==1)spec.beginMiterDeg=value;else spec.beginBevelDeg=value;}
  }
  QString error;if(!controller_.createStandardPart(spec,&error)) {fail(error);return;}
  accept();
}
} // namespace ltc
