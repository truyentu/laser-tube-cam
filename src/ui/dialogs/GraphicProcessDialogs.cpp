#include "GraphicProcessDialogs.h"
#include "../DocumentController.h"
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <cmath>
#include <limits>
#include <algorithm>

namespace ltc {
namespace {
QLineEdit *number(QWidget *parent,const char *name,double value) {
  auto *edit=new QLineEdit(QString::number(value,'g',12),parent);edit->setObjectName(name);return edit;
}
QPushButton *applyButton(QWidget *parent) {
  auto *button=new QPushButton("Confirm",parent);button->setObjectName("processApply");button->setDefault(true);return button;
}
void addCancel(QDialog *dialog,QHBoxLayout *footer) {
  auto *cancel=new QPushButton("Cancel",dialog);cancel->setObjectName("processCancel");
  footer->addWidget(cancel);QObject::connect(cancel,&QPushButton::clicked,dialog,&QDialog::reject);
}
QPushButton *addFooter(QDialog *dialog,QVBoxLayout *layout) {
  auto *footer=new QHBoxLayout;footer->addStretch();auto *apply=applyButton(dialog);
  footer->addWidget(apply);addCancel(dialog,footer);layout->addLayout(footer);return apply;
}
bool read(const QLineEdit *edit,double *value) {
  bool ok=false;const auto parsed=QLocale::c().toDouble(edit->text().trimmed(),&ok);
  if(!ok||!std::isfinite(parsed)){*value=std::numeric_limits<double>::quiet_NaN();return false;}
  *value=parsed;return true;
}

void addDialogBanner(QDialog *dialog, QVBoxLayout *root, const QString &title, const QString &subtitle) {
  auto *banner = new QWidget(dialog);
  auto *bl = new QVBoxLayout(banner);
  bl->setContentsMargins(0, 0, 0, 4);
  bl->setSpacing(2);
  auto *h = new QLabel(title, banner);
  h->setStyleSheet("font: bold 13px 'Segoe UI'; color: #111827;");
  auto *sub = new QLabel(subtitle, banner);
  sub->setWordWrap(true);
  sub->setStyleSheet("font: 11px 'Segoe UI'; color: #374151;");
  bl->addWidget(h);
  bl->addWidget(sub);
  root->addWidget(banner);
  auto *sep = new QFrame(dialog);
  sep->setFrameShape(QFrame::HLine);
  sep->setStyleSheet("color: #cbd5e1;");
  root->addWidget(sep);
}

// Session-remembered defaults matching TubeKit (Confirm stores, Cancel discards)
struct ProcessDialogSession {
  SplicingKind splicingKind = SplicingKind::Male;
  double splicingOffsetMm = 1.0;

  double weldAngleDeg = 0.0;
  double weldWidthMm = 4.0;
  double weldDepthMm = 1.5;

  bool gridOffset = true;
  double gridOffsetMm = 3.0;
  int gridCountX = 1;
  int gridCountY = 0;

  bool cornerOffset = true;
  double cornerOffsetMm = 3.0;
  bool cornerDouble = false;
  double cornerDistMm = 5.0;

  double arcAccuracyMm = 0.001;
  double arcMaxIntervalMm = 200.0;
  bool arcDirY = false;
  bool arcBySegment = false;
  double arcSegmentMm = 60.0;
  bool arcBySurface = true;

  double sqDeviationMm = 0.1;
  bool sqDirY = false;
  bool sqBySegment = false;
  double sqSegmentMm = 60.0;
  bool sqBySurface = true;

  double bridgeMaxDistMm = 10.0;
  double bridgeWidthMm = 1.0;
};
ProcessDialogSession &sessionMem() {
  static ProcessDialogSession s;
  return s;
}

class SplicingSchematicWidget final : public QWidget {
public:
  explicit SplicingSchematicWidget(QWidget *parent = nullptr) : QWidget(parent) {
    setFixedSize(296, 412);
  }
  void setKind(SplicingKind k) {
    kind_ = k;
    update();
  }
protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), QColor("#f8fafc"));
    p.setPen(QPen(QColor("#cbd5e1"), 1.0));
    p.drawRect(rect().adjusted(0, 0, -1, -1));

    const bool isMaleActive = (kind_ == SplicingKind::Male || kind_ == SplicingKind::HalfWeldHalfMale);
    const bool isHalf = (kind_ == SplicingKind::HalfWeldHalfMale || kind_ == SplicingKind::HalfWeldHalfFemale);

    // Upper horizontal mitered rectangular tube ("Male")
    p.setPen(QPen(QColor("#1e3a8a"), 1.5));
    p.setBrush(isMaleActive ? QColor("#93c5fd") : QColor("#dbeafe"));
    QPolygonF maleTop{{34, 86}, {182, 86}, {214, 62}, {66, 62}};
    QPolygonF maleFront{{34, 86}, {152, 86}, {198, 132}, {34, 132}};
    p.drawPolygon(maleTop);
    p.drawPolygon(maleFront);

    // Tenon tab protruding at miter joint
    p.setBrush(QColor("#3b82f6"));
    QPolygonF tenon{{152, 86}, {178, 86}, {178, 108}, {164, 108}};
    p.drawPolygon(tenon);

    // Vertical mating rectangular tube ("Female")
    p.setBrush(!isMaleActive ? QColor("#86efac") : QColor("#dcfce7"));
    p.setPen(QPen(QColor("#166534"), 1.5));
    QPolygonF femFront{{156, 152}, {204, 200}, {204, 376}, {156, 376}};
    QPolygonF femSide{{204, 200}, {236, 176}, {236, 352}, {204, 376}};
    p.drawPolygon(femFront);
    p.drawPolygon(femSide);

    // Mortise slot in Female miter face
    p.setBrush(QColor("#15803d"));
    QPolygonF mortise{{168, 164}, {190, 164}, {190, 184}, {168, 184}};
    p.drawPolygon(mortise);

    // Offset cut gap callout lines
    p.setPen(QPen(QColor("#dc2626"), 1.4, Qt::DashLine));
    p.drawLine(QPointF(152, 136), QPointF(214, 136));
    p.drawLine(QPointF(156, 148), QPointF(214, 148));

    QFont f = font();
    f.setPixelSize(12);
    f.setBold(true);
    p.setFont(f);
    p.setPen(QColor("#1d4ed8"));
    p.drawText(QRectF(42, 96, 100, 24), Qt::AlignLeft | Qt::AlignVCenter,
               isHalf ? QStringLiteral("Half-weld / Male") : QStringLiteral("Male"));
    p.setPen(QColor("#15803d"));
    p.drawText(QRectF(160, 270, 90, 24), Qt::AlignLeft | Qt::AlignVCenter,
               isHalf ? QStringLiteral("Half-weld / Female") : QStringLiteral("Female"));
    p.setPen(QColor("#dc2626"));
    p.drawText(QRectF(44, 132, 104, 22), Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("Offset cut"));
  }
private:
  SplicingKind kind_ = SplicingKind::Male;
};

class GridSchematicWidget final : public QWidget {
public:
  explicit GridSchematicWidget(QWidget *parent = nullptr) : QWidget(parent) {
    setFixedSize(166, 276);
  }
protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), QColor("#f8fafc"));
    p.setPen(QPen(QColor("#cbd5e1"), 1.0));
    p.drawRect(rect().adjusted(0, 0, -1, -1));

    // Upper box: Coincide vs Offset hole start marker
    p.setPen(QPen(QColor("#16a34a"), 1.6));
    p.drawRect(QRectF(28, 22, 110, 86));
    p.setBrush(QColor("#facc15"));
    p.setPen(QPen(QColor("#ca8a04"), 1.2));
    p.drawEllipse(QPointF(28, 22), 4.5, 4.5);
    p.setBrush(QColor("#ef4444"));
    p.drawEllipse(QPointF(62, 22), 4.5, 4.5);
    p.setPen(QColor("#334155"));
    QFont f = font(); f.setPixelSize(11); p.setFont(f);
    p.drawText(QRectF(14, 112, 138, 18), Qt::AlignCenter, QStringLiteral("Start / Offset"));

    // Lower box: X & Y grid chop lines
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#16a34a"), 1.6));
    p.drawRect(QRectF(28, 148, 110, 92));
    p.setPen(QPen(QColor("#0284c7"), 1.4, Qt::DashLine));
    p.drawLine(QPointF(65, 148), QPointF(65, 240));
    p.drawLine(QPointF(101, 148), QPointF(101, 240));
    p.drawLine(QPointF(28, 194), QPointF(138, 194));
    p.setPen(QColor("#334155"));
    p.drawText(QRectF(14, 246, 138, 18), Qt::AlignCenter, QStringLiteral("X / Y grid lines"));
  }
};

class CornerSchematicWidget final : public QWidget {
public:
  explicit CornerSchematicWidget(QWidget *parent = nullptr) : QWidget(parent) {
    setFixedSize(172, 316);
  }
protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), QColor("#f8fafc"));
    p.setPen(QPen(QColor("#cbd5e1"), 1.0));
    p.drawRect(rect().adjusted(0, 0, -1, -1));

    // Rounded tube corner section + hole spanning corner
    QPainterPath wall;
    wall.moveTo(26, 56);
    wall.lineTo(106, 56);
    wall.quadTo(142, 56, 142, 92);
    wall.lineTo(142, 246);
    p.setPen(QPen(QColor("#64748b"), 2.2));
    p.drawPath(wall);

    // Hole wrapping across R-corner
    p.setPen(QPen(QColor("#16a34a"), 1.8));
    p.setBrush(QColor(34, 197, 94, 28));
    p.drawRoundedRect(QRectF(62, 102, 68, 104), 8, 8);

    // Single / Double chamfer chop lines along corner tangent
    p.setPen(QPen(QColor("#0284c7"), 1.6, Qt::DashLine));
    p.drawLine(QPointF(94, 102), QPointF(94, 206));
    p.drawLine(QPointF(112, 102), QPointF(112, 206));

    QFont f = font(); f.setPixelSize(11); p.setFont(f);
    p.setPen(QColor("#334155"));
    p.drawText(QRectF(12, 266, 148, 36), Qt::AlignCenter | Qt::TextWordWrap,
               QStringLiteral("Corner / chamfer chop lines"));
  }
};
} // namespace

MoveGraphicDialog::MoveGraphicDialog(DocumentController &controller,QWidget *owner)
  :QDialog(owner),controller_(controller) {
  setObjectName("moveGraphicDialog");setWindowTitle("Move graphic");setFixedSize(380,230);
  auto *layout=new QVBoxLayout(this);layout->setContentsMargins(18,18,18,12);
  layout->addWidget(new QLabel("Axial X shift (mm)",this));x_=number(this,"moveXEdit",0);layout->addWidget(x_);
  layout->addWidget(new QLabel("Transverse Y shift (mm)",this));y_=number(this,"moveYEdit",0);layout->addWidget(y_);
  bool axialAllowed=!controller_.layerWorkspace().selected.empty();
  const auto &workspace=controller_.layerWorkspace();
  const auto part=std::find_if(controller_.layerProject().parts.begin(),controller_.layerProject().parts.end(),[&](const auto &p){return p.id==workspace.partId;});
  if(part!=controller_.layerProject().parts.end()) for(const auto &ref:workspace.selected) {
    const auto binding=std::find_if(part->contours.begin(),part->contours.end(),[&](const auto &c){return ContourRef{part->id,part->epoch,c.localId}==ref;});
    if(binding!=part->contours.end()&&binding->kind==ContourKind::Cutoff)axialAllowed=false;
  }
  if(!axialAllowed)x_->setEnabled(false);
  error_=new QLabel(this);error_->setObjectName("processError");error_->setStyleSheet("color:#9b3215;");error_->setWordWrap(true);layout->addWidget(error_);
  auto *apply=addFooter(this,layout);
  connect(apply,&QPushButton::clicked,this,[this]{double x,y;if(!read(x_,&x)||!read(y_,&y)){error_->setText("Enter finite numeric shifts.");return;}try {controller_.moveCraft({x,y});accept();}catch(const LayerError &e){error_->setText(QString::fromUtf8(e.what()));}});
}

OvercutGapDialog::OvercutGapDialog(DocumentController &controller,QWidget *owner)
  :QDialog(owner),controller_(controller) {
  setObjectName("overcutGapDialog");setWindowTitle("Closure");setFixedSize(360,210);
  auto *layout=new QVBoxLayout(this);layout->setContentsMargins(18,18,18,12);
  layout->addWidget(new QLabel("Closure mode",this));mode_=new QComboBox(this);mode_->setObjectName("closureMode");mode_->addItems({"Overcut","Gap"});layout->addWidget(mode_);
  layout->addWidget(new QLabel("Length (mm)",this));length_=number(this,"closureLength",3);layout->addWidget(length_);
  error_=new QLabel(this);error_->setObjectName("processError");error_->setStyleSheet("color:#9b3215;");layout->addWidget(error_);
  auto *apply=addFooter(this,layout);connect(apply,&QPushButton::clicked,this,[this]{double length;if(!read(length_,&length)||length<=0){error_->setText("Length must be a positive finite number.");return;}try {controller_.setCraftClosure(mode_->currentIndex()==0?ClosureMode::Overcut:ClosureMode::Gap,length);accept();}catch(const LayerError &e){error_->setText(QString::fromUtf8(e.what()));}});
}

LeadOutsidePlateDialog::LeadOutsidePlateDialog(DocumentController &controller,QWidget *owner)
  :QDialog(owner),controller_(controller) {
  setObjectName("leadOutsidePlateDialog");setWindowTitle("Lead outside plate");setFixedSize(380,240);
  auto *layout=new QVBoxLayout(this);layout->setContentsMargins(18,18,18,12);
  layout->addWidget(new QLabel("Lead-in outside plate (mm)",this));in_=number(this,"outsidePlateIn",0);layout->addWidget(in_);
  layout->addWidget(new QLabel("Lead-out outside plate (mm)",this));out_=number(this,"outsidePlateOut",0);layout->addWidget(out_);
  error_=new QLabel(this);error_->setObjectName("processError");error_->setStyleSheet("color:#9b3215;");layout->addWidget(error_);
  auto *apply=addFooter(this,layout);connect(apply,&QPushButton::clicked,this,[this]{double a,b;if(!read(in_,&a)||!read(out_,&b)||a<0||b<0){error_->setText("Lengths must be finite and non-negative.");return;}try {controller_.applyLeadOutsidePlate(a,b);accept();}catch(const LayerError &e){error_->setText(QString::fromUtf8(e.what()));}});
}

CheckLeadDialog::CheckLeadDialog(DocumentController &controller,QWidget *owner)
  :QDialog(owner),controller_(controller) {
  setObjectName("checkLeadDialog");setWindowTitle("Check lead");setFixedSize(380,180);
  auto *layout=new QVBoxLayout(this);layout->setContentsMargins(18,18,18,12);status_=new QLabel(this);status_->setObjectName("checkLeadStatus");status_->setWordWrap(true);layout->addWidget(status_);
  auto *check=new QPushButton("Check",this);check->setObjectName("checkLeadApply");layout->addWidget(check);
  autoAdjust_=new QPushButton("Auto-adjust length",this);autoAdjust_->setObjectName("checkLeadAutoAdjust");layout->addWidget(autoAdjust_);
  auto *footer=new QHBoxLayout;footer->addStretch();addCancel(this,footer);layout->addLayout(footer);
  connect(check,&QPushButton::clicked,this,[this]{QString error;controller_.checkLead(&error);status_->setText(error);});
  connect(autoAdjust_,&QPushButton::clicked,this,[this]{QString error;if(controller_.autoAdjustLeads(&error))status_->setText(error.isEmpty()?"Lead lengths adjusted":error);else status_->setText(error);});
}

MaleFemaleSplicingDialog::MaleFemaleSplicingDialog(DocumentController &controller, QWidget *owner)
  : QDialog(owner), controller_(controller) {
  setObjectName("maleFemaleSplicingDialog");
  setWindowTitle("Weldseam compensation");
  setFixedSize(629, 579);

  auto &mem = sessionMem();
  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(18, 14, 18, 14);
  root->setSpacing(10);

  addDialogBanner(
      this, root, "Rectangular male and female splicing",
      "Set compensation para for male and female splicing of rectangular tube");

  auto *body = new QHBoxLayout;
  body->setSpacing(16);
  auto *schematic = new SplicingSchematicWidget(this);
  schematic->setKind(mem.splicingKind);
  body->addWidget(schematic);

  auto *rightCol = new QVBoxLayout;
  rightCol->setSpacing(14);
  auto *compGroup = new QGroupBox("Compensation type", this);
  auto *gl = new QVBoxLayout(compGroup);
  gl->setSpacing(10);
  male_ = new QRadioButton("Male", compGroup);
  male_->setObjectName("splicingMaleRadio");
  female_ = new QRadioButton("Female", compGroup);
  female_->setObjectName("splicingFemaleRadio");
  halfMale_ = new QRadioButton("Half weld half male", compGroup);
  halfMale_->setObjectName("splicingHalfMaleRadio");
  halfFemale_ = new QRadioButton("Half weld half female", compGroup);
  halfFemale_->setObjectName("splicingHalfFemaleRadio");
  gl->addWidget(male_);
  gl->addWidget(female_);
  gl->addWidget(halfMale_);
  gl->addWidget(halfFemale_);
  rightCol->addWidget(compGroup);

  switch (mem.splicingKind) {
  case SplicingKind::Male: male_->setChecked(true); break;
  case SplicingKind::Female: female_->setChecked(true); break;
  case SplicingKind::HalfWeldHalfMale: halfMale_->setChecked(true); break;
  case SplicingKind::HalfWeldHalfFemale: halfFemale_->setChecked(true); break;
  }

  auto currentKind = [this]() {
    if (female_->isChecked()) return SplicingKind::Female;
    if (halfMale_->isChecked()) return SplicingKind::HalfWeldHalfMale;
    if (halfFemale_->isChecked()) return SplicingKind::HalfWeldHalfFemale;
    return SplicingKind::Male;
  };
  for (auto *rb : {male_, female_, halfMale_, halfFemale_}) {
    connect(rb, &QRadioButton::toggled, this, [schematic, currentKind](bool on) {
      if (on) schematic->setKind(currentKind());
    });
  }

  auto *offRow = new QHBoxLayout;
  offRow->addWidget(new QLabel("Offset cut", this));
  offsetCombo_ = new QComboBox(this);
  offsetCombo_->setObjectName("splicingOffsetCombo");
  offsetCombo_->setEditable(true);
  offsetCombo_->addItems({"0", "0.5", "1", "1.5", "2", "3"});
  offsetCombo_->setCurrentText(QString::number(mem.splicingOffsetMm, 'g', 12));
  offRow->addWidget(offsetCombo_, 1);
  offRow->addWidget(new QLabel("mm", this));
  rightCol->addLayout(offRow);
  rightCol->addStretch();
  body->addLayout(rightCol, 1);
  root->addLayout(body, 1);

  error_ = new QLabel(this);
  error_->setObjectName("processError");
  error_->setStyleSheet("color:#9b3215;");
  error_->setWordWrap(true);
  root->addWidget(error_);

  auto *apply = addFooter(this, root);
  connect(apply, &QPushButton::clicked, this, [this, currentKind] {
    bool ok = false;
    const double off = QLocale::c().toDouble(offsetCombo_->currentText().trimmed(), &ok);
    if (!ok || !std::isfinite(off) || off < 0.0) {
      error_->setText("Offset cut must be a finite non-negative number.");
      return;
    }
    try {
      const SplicingKind k = currentKind();
      controller_.applyMaleFemaleSplicing(k, off);
      sessionMem().splicingKind = k;
      sessionMem().splicingOffsetMm = off;
      accept();
    } catch (const LayerError &e) {
      error_->setText(QString::fromUtf8(e.what()));
    }
  });
}

WeldseamAvoidanceDialog::WeldseamAvoidanceDialog(DocumentController &controller, QWidget *owner)
  : QDialog(owner), controller_(controller) {
  setObjectName("weldseamAvoidanceDialog");
  setWindowTitle("Weldseam avoidance");
  setFixedSize(420, 316);

  auto &mem = sessionMem();
  auto *layout = new QVBoxLayout(this);
  layout->setContentsMargins(18, 16, 18, 14);
  layout->setSpacing(10);

  auto addLabeledRow = [&](const QString &lbl, const char *objName, double val, const QString &unit) {
    auto *row = new QHBoxLayout;
    row->addWidget(new QLabel(lbl, this), 1);
    auto *ed = number(this, objName, val);
    ed->setFixedWidth(100);
    row->addWidget(ed);
    auto *u = new QLabel(unit, this);
    u->setFixedWidth(28);
    row->addWidget(u);
    layout->addLayout(row);
    return ed;
  };

  angle_ = addLabeledRow("Weldseam position angle", "weldSeamAngleEdit", mem.weldAngleDeg, QStringLiteral("\u00b0"));
  width_ = addLabeledRow("Weldseam width", "weldSeamWidthEdit", mem.weldWidthMm, "mm");
  depth_ = addLabeledRow("Avoidance offset depth", "weldOffsetDepthEdit", mem.weldDepthMm, "mm");

  applyAll_ = new QCheckBox("Apply to all cut contours on current part", this);
  applyAll_->setObjectName("weldApplyAllCheck");
  applyAll_->setChecked(controller_.layerWorkspace().selected.empty());
  layout->addWidget(applyAll_);
  layout->addStretch();

  error_ = new QLabel(this);
  error_->setObjectName("processError");
  error_->setStyleSheet("color:#9b3215;");
  error_->setWordWrap(true);
  layout->addWidget(error_);

  auto *apply = addFooter(this, layout);
  connect(apply, &QPushButton::clicked, this, [this] {
    double ang = 0.0, w = 0.0, d = 0.0;
    if (!read(angle_, &ang) || !read(width_, &w) || !read(depth_, &d) || w <= 0.0 || d < 0.0) {
      error_->setText("Enter finite seam angle, width > 0, and depth >= 0.");
      return;
    }
    try {
      controller_.applyWeldseamAvoidance(ang, w, d, applyAll_->isChecked());
      sessionMem().weldAngleDeg = ang;
      sessionMem().weldWidthMm = w;
      sessionMem().weldDepthMm = d;
      accept();
    } catch (const LayerError &e) {
      error_->setText(QString::fromUtf8(e.what()));
    }
  });
}

GridCutoffDialog::GridCutoffDialog(DocumentController &controller, QWidget *owner)
  : QDialog(owner), controller_(controller) {
  setObjectName("gridCutoffDialog");
  setWindowTitle("Grid");
  setFixedSize(564, 428);

  auto &mem = sessionMem();
  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(18, 14, 18, 14);
  root->setSpacing(10);

  addDialogBanner(
      this, root, "Grid",
      "The \"grid cutoff\" function is used to auto cut with the cross curve before cutting holes, to help waste falling.");

  auto *body = new QHBoxLayout;
  body->setSpacing(16);
  auto *left = new QVBoxLayout;
  left->setSpacing(12);

  auto *startGroup = new QGroupBox("Start of cutoff line", this);
  auto *sgl = new QVBoxLayout(startGroup);
  coincide_ = new QRadioButton("Coincide hole", startGroup);
  coincide_->setObjectName("gridCoincideRadio");
  auto *offRow = new QHBoxLayout;
  offset_ = new QRadioButton("Offset hole", startGroup);
  offset_->setObjectName("gridOffsetRadio");
  offsetEdit_ = number(startGroup, "gridOffsetEdit", mem.gridOffsetMm);
  offsetEdit_->setFixedWidth(84);
  offRow->addWidget(offset_);
  offRow->addStretch();
  offRow->addWidget(offsetEdit_);
  offRow->addWidget(new QLabel("mm", startGroup));
  sgl->addWidget(coincide_);
  sgl->addLayout(offRow);
  left->addWidget(startGroup);

  coincide_->setChecked(!mem.gridOffset);
  offset_->setChecked(mem.gridOffset);
  offsetEdit_->setEnabled(mem.gridOffset);
  connect(offset_, &QRadioButton::toggled, offsetEdit_, &QWidget::setEnabled);

  auto *cntGroup = new QGroupBox("Non-cross surface hole cutting", this);
  auto *cgl = new QVBoxLayout(cntGroup);
  auto *rx = new QHBoxLayout;
  rx->addWidget(new QLabel("X cutoff line count", cntGroup), 1);
  countX_ = new QSpinBox(cntGroup);
  countX_->setObjectName("gridCountXSpin");
  countX_->setRange(0, 100);
  countX_->setValue(mem.gridCountX);
  countX_->setFixedWidth(84);
  rx->addWidget(countX_);
  cgl->addLayout(rx);

  auto *ry = new QHBoxLayout;
  ry->addWidget(new QLabel("Y cutoff line count", cntGroup), 1);
  countY_ = new QSpinBox(cntGroup);
  countY_->setObjectName("gridCountYSpin");
  countY_->setRange(0, 100);
  countY_->setValue(mem.gridCountY);
  countY_->setFixedWidth(84);
  ry->addWidget(countY_);
  cgl->addLayout(ry);
  left->addWidget(cntGroup);
  left->addStretch();

  body->addLayout(left, 1);
  body->addWidget(new GridSchematicWidget(this));
  root->addLayout(body, 1);

  error_ = new QLabel(this);
  error_->setObjectName("processError");
  error_->setStyleSheet("color:#9b3215;");
  error_->setWordWrap(true);
  root->addWidget(error_);

  auto *apply = addFooter(this, root);
  connect(apply, &QPushButton::clicked, this, [this] {
    double off = 0.0;
    if (offset_->isChecked() && (!read(offsetEdit_, &off) || off < 0.0)) {
      error_->setText("Offset hole distance must be finite and non-negative.");
      return;
    }
    const int cx = countX_->value();
    const int cy = countY_->value();
    if (cx == 0 && cy == 0) {
      error_->setText("At least one of X or Y cutoff line count must be positive.");
      return;
    }
    try {
      controller_.applyGridCutoff(offset_->isChecked(), off, cx, cy);
      sessionMem().gridOffset = offset_->isChecked();
      sessionMem().gridOffsetMm = off;
      sessionMem().gridCountX = cx;
      sessionMem().gridCountY = cy;
      accept();
    } catch (const LayerError &e) {
      error_->setText(QString::fromUtf8(e.what()));
    }
  });
}

CornerCutoffDialog::CornerCutoffDialog(DocumentController &controller, QWidget *owner)
  : QDialog(owner), controller_(controller) {
  setObjectName("cornerCutoffDialog");
  setWindowTitle("Conner cutoff");
  setFixedSize(580, 462);

  auto &mem = sessionMem();
  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(18, 14, 18, 14);
  root->setSpacing(10);

  addDialogBanner(
      this, root, "Conner cutoff",
      "The \"corner cutoff\" function is used to auto cut with lines before cutting holes, to help waste falling.");

  auto *body = new QHBoxLayout;
  body->setSpacing(16);
  auto *left = new QVBoxLayout;
  left->setSpacing(12);

  auto *startGroup = new QGroupBox("Start of cutoff line", this);
  auto *sgl = new QVBoxLayout(startGroup);
  coincide_ = new QRadioButton("Coincide hole", startGroup);
  coincide_->setObjectName("cornerCoincideRadio");
  auto *offRow = new QHBoxLayout;
  offset_ = new QRadioButton("Offset hole", startGroup);
  offset_->setObjectName("cornerOffsetRadio");
  offsetEdit_ = number(startGroup, "cornerOffsetEdit", mem.cornerOffsetMm);
  offsetEdit_->setFixedWidth(84);
  offRow->addWidget(offset_);
  offRow->addStretch();
  offRow->addWidget(offsetEdit_);
  offRow->addWidget(new QLabel("mm", startGroup));
  sgl->addWidget(coincide_);
  sgl->addLayout(offRow);
  left->addWidget(startGroup);

  coincide_->setChecked(!mem.cornerOffset);
  offset_->setChecked(mem.cornerOffset);
  offsetEdit_->setEnabled(mem.cornerOffset);
  connect(offset_, &QRadioButton::toggled, offsetEdit_, &QWidget::setEnabled);

  auto *lineGroup = new QGroupBox("Cross-surface hole cutting", this);
  auto *lgl = new QVBoxLayout(lineGroup);
  auto *cntRow = new QHBoxLayout;
  auto *cntLbl = new QLabel("Chamfer cutoff lines count", lineGroup);
  cntLbl->setWordWrap(true);
  single_ = new QRadioButton("Single", lineGroup);
  single_->setObjectName("cornerSingleRadio");
  double_ = new QRadioButton("Double", lineGroup);
  double_->setObjectName("cornerDoubleRadio");
  cntRow->addWidget(cntLbl, 1);
  cntRow->addWidget(single_);
  cntRow->addWidget(double_);
  lgl->addLayout(cntRow);

  single_->setChecked(!mem.cornerDouble);
  double_->setChecked(mem.cornerDouble);

  auto *distRow = new QHBoxLayout;
  auto *distLbl = new QLabel("Distance between cutoff line and chamfer", lineGroup);
  distLbl->setWordWrap(true);
  distRow->addWidget(distLbl, 1);
  distanceEdit_ = number(lineGroup, "cornerDistanceEdit", mem.cornerDistMm);
  distanceEdit_->setFixedWidth(80);
  distRow->addWidget(distanceEdit_);
  distRow->addWidget(new QLabel("mm", lineGroup));
  lgl->addLayout(distRow);
  left->addWidget(lineGroup);
  left->addStretch();

  body->addLayout(left, 1);
  body->addWidget(new CornerSchematicWidget(this));
  root->addLayout(body, 1);

  error_ = new QLabel(this);
  error_->setObjectName("processError");
  error_->setStyleSheet("color:#9b3215;");
  error_->setWordWrap(true);
  root->addWidget(error_);

  auto *apply = addFooter(this, root);
  connect(apply, &QPushButton::clicked, this, [this] {
    double off = 0.0, dist = 0.0;
    if (offset_->isChecked() && (!read(offsetEdit_, &off) || off < 0.0)) {
      error_->setText("Offset hole distance must be finite and non-negative.");
      return;
    }
    if (!read(distanceEdit_, &dist) || dist < 0.0) {
      error_->setText("Distance between cutoff line and chamfer must be >= 0.");
      return;
    }
    try {
      controller_.applyCornerCutoff(offset_->isChecked(), off, double_->isChecked(), dist);
      sessionMem().cornerOffset = offset_->isChecked();
      sessionMem().cornerOffsetMm = off;
      sessionMem().cornerDouble = double_->isChecked();
      sessionMem().cornerDistMm = dist;
      accept();
    } catch (const LayerError &e) {
      error_->setText(QString::fromUtf8(e.what()));
    }
  });
}

ArcFlycutDialog::ArcFlycutDialog(DocumentController &controller, QWidget *owner)
  : QDialog(owner), controller_(controller) {
  setObjectName("arcFlycutDialog");
  setWindowTitle("Arc flycut");
  setFixedSize(424, 356);

  auto &mem = sessionMem();
  auto *layout = new QVBoxLayout(this);
  layout->setContentsMargins(18, 14, 18, 14);
  layout->setSpacing(10);

  addDialogBanner(this, layout, "Arc flycut", "This function is used to flycut circles in sequence");

  auto *r1 = new QHBoxLayout;
  r1->addWidget(new QLabel("Fitting circle accuracy", this), 1);
  accuracy_ = number(this, "arcAccuracyEdit", mem.arcAccuracyMm);
  accuracy_->setFixedWidth(92);
  r1->addWidget(accuracy_);
  r1->addWidget(new QLabel("mm", this));
  layout->addLayout(r1);

  auto *r2 = new QHBoxLayout;
  r2->addWidget(new QLabel("Max interval between two circles", this), 1);
  maxInterval_ = number(this, "arcMaxIntervalEdit", mem.arcMaxIntervalMm);
  maxInterval_->setFixedWidth(92);
  r2->addWidget(maxInterval_);
  r2->addWidget(new QLabel("mm", this));
  layout->addLayout(r2);

  auto *dirRow = new QHBoxLayout;
  dirRow->addWidget(new QLabel("Sort direction", this));
  dirRow->addSpacing(12);
  auto *dirGroup = new QButtonGroup(this);
  dirX_ = new QRadioButton("X direction", this);
  dirX_->setObjectName("arcDirXRadio");
  dirY_ = new QRadioButton("Y direction", this);
  dirY_->setObjectName("arcDirYRadio");
  dirGroup->addButton(dirX_);
  dirGroup->addButton(dirY_);
  dirX_->setChecked(!mem.arcDirY);
  dirY_->setChecked(mem.arcDirY);
  dirRow->addWidget(dirX_);
  dirRow->addSpacing(18);
  dirRow->addWidget(dirY_);
  dirRow->addStretch();
  layout->addLayout(dirRow);

  auto *segRow = new QHBoxLayout;
  bySegment_ = new QCheckBox("Flycut by segment", this);
  bySegment_->setObjectName("arcBySegmentCheck");
  bySegment_->setChecked(mem.arcBySegment);
  segmentLen_ = number(this, "arcSegmentEdit", mem.arcSegmentMm);
  segmentLen_->setFixedWidth(92);
  segmentLen_->setEnabled(mem.arcBySegment);
  connect(bySegment_, &QCheckBox::toggled, segmentLen_, &QWidget::setEnabled);
  segRow->addWidget(bySegment_, 1);
  segRow->addWidget(segmentLen_);
  segRow->addWidget(new QLabel("mm", this));
  layout->addLayout(segRow);

  bySurface_ = new QCheckBox("Flycut by group", this);
  bySurface_->setObjectName("arcBySurfaceCheck");
  bySurface_->setChecked(mem.arcBySurface);
  layout->addWidget(bySurface_);
  layout->addStretch();

  error_ = new QLabel(this);
  error_->setObjectName("processError");
  error_->setStyleSheet("color:#9b3215;");
  error_->setWordWrap(true);
  layout->addWidget(error_);

  auto *apply = addFooter(this, layout);
  connect(apply, &QPushButton::clicked, this, [this] {
    double acc = 0.0, maxI = 0.0, seg = 200.0;
    if (!read(accuracy_, &acc) || !read(maxInterval_, &maxI) ||
        (bySegment_->isChecked() && !read(segmentLen_, &seg))) {
      error_->setText("Enter finite numeric Arc flycut parameters.");
      return;
    }
    if (acc <= 0.0) acc = 0.001;
    try {
      controller_.applyArcFlycut(acc, maxI, dirY_->isChecked(), bySegment_->isChecked(), seg,
                                 bySurface_->isChecked());
      sessionMem().arcAccuracyMm = acc;
      sessionMem().arcMaxIntervalMm = maxI;
      sessionMem().arcDirY = dirY_->isChecked();
      sessionMem().arcBySegment = bySegment_->isChecked();
      sessionMem().arcSegmentMm = seg;
      sessionMem().arcBySurface = bySurface_->isChecked();
      accept();
    } catch (const LayerError &e) {
      error_->setText(QString::fromUtf8(e.what()));
    }
  });
}

SquareFlycutDialog::SquareFlycutDialog(DocumentController &controller, QWidget *owner)
  : QDialog(owner), controller_(controller) {
  setObjectName("squareFlycutDialog");
  setWindowTitle("Square hole flycut");
  setFixedSize(416, 338);

  auto &mem = sessionMem();
  auto *layout = new QVBoxLayout(this);
  layout->setContentsMargins(18, 14, 18, 14);
  layout->setSpacing(10);

  addDialogBanner(this, layout, "Square hole flycut",
                  "This function is used to flycut regular array graphic");

  auto *r1 = new QHBoxLayout;
  r1->addWidget(new QLabel("Allowable distance deviation:", this), 1);
  deviation_ = number(this, "squareDeviationEdit", mem.sqDeviationMm);
  deviation_->setFixedWidth(92);
  r1->addWidget(deviation_);
  r1->addWidget(new QLabel("mm", this));
  layout->addLayout(r1);

  auto *dirRow = new QHBoxLayout;
  dirRow->addWidget(new QLabel("Sort direction", this));
  dirRow->addSpacing(12);
  auto *dirGroup = new QButtonGroup(this);
  dirX_ = new QRadioButton("X direction", this);
  dirX_->setObjectName("squareDirXRadio");
  dirY_ = new QRadioButton("Y direction", this);
  dirY_->setObjectName("squareDirYRadio");
  dirGroup->addButton(dirX_);
  dirGroup->addButton(dirY_);
  dirX_->setChecked(!mem.sqDirY);
  dirY_->setChecked(mem.sqDirY);
  dirRow->addWidget(dirX_);
  dirRow->addSpacing(18);
  dirRow->addWidget(dirY_);
  dirRow->addStretch();
  layout->addLayout(dirRow);

  auto *segRow = new QHBoxLayout;
  bySegment_ = new QCheckBox("Flycut by segment", this);
  bySegment_->setObjectName("squareBySegmentCheck");
  bySegment_->setChecked(mem.sqBySegment);
  segmentLen_ = number(this, "squareSegmentEdit", mem.sqSegmentMm);
  segmentLen_->setFixedWidth(92);
  segmentLen_->setEnabled(mem.sqBySegment);
  connect(bySegment_, &QCheckBox::toggled, segmentLen_, &QWidget::setEnabled);
  segRow->addWidget(bySegment_, 1);
  segRow->addWidget(segmentLen_);
  segRow->addWidget(new QLabel("mm", this));
  layout->addLayout(segRow);

  bySurface_ = new QCheckBox("Flycut by surface", this);
  bySurface_->setObjectName("squareBySurfaceCheck");
  bySurface_->setChecked(mem.sqBySurface);
  layout->addWidget(bySurface_);
  layout->addStretch();

  error_ = new QLabel(this);
  error_->setObjectName("processError");
  error_->setStyleSheet("color:#9b3215;");
  error_->setWordWrap(true);
  layout->addWidget(error_);

  auto *apply = addFooter(this, layout);
  connect(apply, &QPushButton::clicked, this, [this] {
    double dev = 0.0, seg = 200.0;
    if (!read(deviation_, &dev) || (bySegment_->isChecked() && !read(segmentLen_, &seg))) {
      error_->setText("Enter finite numeric Square hole flycut parameters.");
      return;
    }
    if (dev <= 0.0) dev = 0.01;
    try {
      controller_.applySquareFlycut(dev, dirY_->isChecked(), bySegment_->isChecked(), seg,
                                    bySurface_->isChecked());
      sessionMem().sqDeviationMm = dev;
      sessionMem().sqDirY = dirY_->isChecked();
      sessionMem().sqBySegment = bySegment_->isChecked();
      sessionMem().sqSegmentMm = seg;
      sessionMem().sqBySurface = bySurface_->isChecked();
      accept();
    } catch (const LayerError &e) {
      error_->setText(QString::fromUtf8(e.what()));
    }
  });
}

BridgeDialog::BridgeDialog(DocumentController &controller, QWidget *owner)
  : QDialog(owner), controller_(controller) {
  setObjectName("bridgeDialog");
  setWindowTitle("Bridge para");
  setFixedSize(432, 332);

  auto &mem = sessionMem();
  confirmedMaxDist_ = mem.bridgeMaxDistMm;
  confirmedWidth_ = mem.bridgeWidthMm;

  auto *layout = new QVBoxLayout(this);
  layout->setContentsMargins(18, 14, 18, 14);
  layout->setSpacing(12);

  addDialogBanner(this, layout, "Bridge para set",
                  "Set max bridge distance and width to connect selected graphics");

  auto *r1 = new QHBoxLayout;
  r1->addWidget(new QLabel("Max bridge distance between 2 curves", this), 1);
  maxDist_ = number(this, "bridgeMaxDistEdit", mem.bridgeMaxDistMm);
  maxDist_->setFixedWidth(88);
  r1->addWidget(maxDist_);
  r1->addWidget(new QLabel("mm", this));
  layout->addLayout(r1);

  auto *r2 = new QHBoxLayout;
  r2->addWidget(new QLabel("Bridge width", this), 1);
  width_ = number(this, "bridgeWidthEdit", mem.bridgeWidthMm);
  width_->setFixedWidth(88);
  r2->addWidget(width_);
  r2->addWidget(new QLabel("mm", this));
  layout->addLayout(r2);

  auto *hint = new QLabel(
      "Confirm enters 2-point bridge pick mode in the viewport (Right-click -> Cancel bridge to exit).",
      this);
  hint->setStyleSheet("color:#475569; font-size:11px;");
  hint->setWordWrap(true);
  layout->addWidget(hint);
  layout->addStretch();

  error_ = new QLabel(this);
  error_->setObjectName("processError");
  error_->setStyleSheet("color:#9b3215;");
  error_->setWordWrap(true);
  layout->addWidget(error_);

  auto *footer = new QHBoxLayout;
  if (controller_.layerWorkspace().selected.size() == 2) {
    auto *directBtn = new QPushButton("Bridge selected", this);
    directBtn->setObjectName("bridgeSelectedBtn");
    footer->addWidget(directBtn);
    connect(directBtn, &QPushButton::clicked, this, [this] {
      double md = 0.0, bw = 0.0;
      if (!read(maxDist_, &md) || !read(width_, &bw) || md <= 0.0 || bw < 0.0) {
        error_->setText("Max bridge distance must be > 0 and Bridge width >= 0.");
        return;
      }
      try {
        controller_.bridgeSelectedContours(md, bw);
        confirmedMaxDist_ = md;
        confirmedWidth_ = bw;
        appliedDirectly_ = true;
        sessionMem().bridgeMaxDistMm = md;
        sessionMem().bridgeWidthMm = bw;
        accept();
      } catch (const LayerError &e) {
        error_->setText(QString::fromUtf8(e.what()));
      }
    });
  }
  footer->addStretch();
  auto *apply = applyButton(this);
  footer->addWidget(apply);
  addCancel(this, footer);
  layout->addLayout(footer);

  connect(apply, &QPushButton::clicked, this, [this] {
    double md = 0.0, bw = 0.0;
    if (!read(maxDist_, &md) || !read(width_, &bw) || md <= 0.0 || bw < 0.0) {
      error_->setText("Max bridge distance must be > 0 and Bridge width >= 0.");
      return;
    }
    confirmedMaxDist_ = md;
    confirmedWidth_ = bw;
    appliedDirectly_ = false;
    sessionMem().bridgeMaxDistMm = md;
    sessionMem().bridgeWidthMm = bw;
    accept();
  });
}
} // namespace ltc
