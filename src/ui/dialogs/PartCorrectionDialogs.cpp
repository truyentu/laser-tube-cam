#include "PartCorrectionDialogs.h"
#include "DocumentController.h"
#include <pipeline/PartCorrectionProducer.h>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFontDatabase>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QScreen>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <numbers>

namespace ltc {
namespace {

// Session-remembered dialog settings matching EmpowerTubekit session persistence
double gLastMergeMaxDistMm = 0.1;
bool gLastMergeApplyAll = false;
bool gLastMergeOnlyPath = true;
double gLastReplaceMaxWidthMm = 0.1;
double gLastAutoFollowMm = 1.0;
double gLastAutoAllowanceMm = 1.0;
double gLastAutoDeviationMm = 20.0;
bool gLastAutoAllGroups = false;
double gLastManualFollowMm = 1.0;
double gLastManualAllowanceMm = 1.0;

QString titleFor(PartCorrectionOperation operation) {
  switch (operation) {
  case PartCorrectionOperation::DrawText: return QStringLiteral("Insert wrapping text");
  case PartCorrectionOperation::SplitLongHole: return QStringLiteral("Long hole segmentation");
  case PartCorrectionOperation::ManualContourVector: return QStringLiteral("Edit contour vector");
  case PartCorrectionOperation::AutoAntiCollision: return QStringLiteral("Auto anti-collision");
  default: return QStringLiteral("Part correction");
  }
}

QLabel *makeLabel(const QString &text, QWidget *parent, const QString &objectName = {}) {
  auto *out = new QLabel(text, parent);
  if (!objectName.isEmpty()) out->setObjectName(objectName);
  return out;
}

QDoubleSpinBox *millimetres(QWidget *parent, double value, double minVal = -1000.0, double maxVal = 6000.0) {
  auto *spin = new QDoubleSpinBox(parent);
  spin->setRange(minVal, maxVal);
  spin->setDecimals(3);
  spin->setValue(value);
  spin->setSuffix(QStringLiteral(" mm"));
  return spin;
}

double parseComboNumber(const QString &raw, double fallback = 0.0) {
  QString s = raw.trimmed();
  static const QRegularExpression re(QStringLiteral("([+-]?\\d+(?:\\.\\d*)?|\\.\\d+)"));
  const auto match = re.match(s);
  if (!match.hasMatch()) return fallback;
  bool ok = false;
  const double v = match.captured(1).toDouble(&ok);
  return (ok && std::isfinite(v)) ? v : fallback;
}

QString formatMmText(double v) {
  QString num = QString::number(v, 'f', 3);
  while (num.contains('.') && (num.endsWith('0') || num.endsWith('.'))) {
    const bool dot = num.endsWith('.');
    num.chop(1);
    if (dot) break;
  }
  return num + QStringLiteral(" mm");
}

void addTubeKitBanner(QVBoxLayout *root, QWidget *parent, const QString &heading, const QString &subtitle) {
  auto *banner = new QFrame(parent);
  banner->setStyleSheet(QStringLiteral("QFrame { background:#f5f5f5; border-bottom:1px solid #d0d0d0; }"));
  auto *bl = new QVBoxLayout(banner);
  bl->setContentsMargins(10, 7, 10, 8);
  bl->setSpacing(3);
  auto *hLbl = new QLabel(heading, banner);
  hLbl->setStyleSheet(QStringLiteral("font: bold 13px 'Segoe UI'; color:#111; border:0; background:transparent;"));
  auto *sLbl = new QLabel(subtitle, banner);
  sLbl->setWordWrap(true);
  sLbl->setStyleSheet(QStringLiteral("font: 11px 'Segoe UI'; color:#222; border:0; background:transparent;"));
  bl->addWidget(hLbl);
  bl->addWidget(sLbl);
  root->addWidget(banner);
}

void centerInScreenSafe(QDialog *dlg, QWidget *parent) {
  QScreen *scr = parent && parent->screen() ? parent->screen() : QApplication::primaryScreen();
  if (!scr) return;
  const QRect avail = scr->availableGeometry();
  constexpr int kTitleFrameOverhead = 32;
  QPoint pos = avail.center() - QPoint(dlg->width() / 2, (dlg->height() + kTitleFrameOverhead) / 2);
  if (parent && parent->isVisible()) {
    const QRect pw = parent->window()->frameGeometry();
    pos = pw.center() - QPoint(dlg->width() / 2, (dlg->height() + kTitleFrameOverhead) / 2);
  }
  pos.setX(std::clamp(pos.x(), avail.left() + 6, std::max(avail.left() + 6, avail.right() - dlg->width() - 6)));
  pos.setY(std::clamp(pos.y(), avail.top() + 4, std::max(avail.top() + 4, avail.bottom() - dlg->height() - kTitleFrameOverhead - 4)));
  dlg->move(pos);
}

class DrawTextPreviewWidget final : public QWidget {
public:
  explicit DrawTextPreviewWidget(QWidget *parent = nullptr) : QWidget(parent) {
    setMinimumHeight(88);
  }
  void setPreview(const QString &fontFam, const QString &txt, bool rot90) {
    fontFamily_ = fontFam;
    text_ = txt;
    rotate90_ = rot90;
    update();
  }

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), Qt::black);
    const QString displayTxt = text_.trimmed().isEmpty() ? QStringLiteral("文字") : text_.trimmed();
    QFont f(fontFamily_.isEmpty() ? QStringLiteral("Arial") : fontFamily_);
    f.setPixelSize(46);
    QPainterPath path;
    path.addText(0, 0, f, displayTxt);
    const QRectF br = path.boundingRect();
    if (br.width() <= 1e-3 || br.height() <= 1e-3) return;
    p.save();
    p.translate(width() * 0.5, height() * 0.5);
    if (rotate90_) p.rotate(-90.0);
    const double availW = (rotate90_ ? height() : width()) - 24.0;
    const double availH = (rotate90_ ? width() : height()) - 18.0;
    const double sc = std::min({1.2, availW / br.width(), availH / br.height()});
    p.scale(sc, sc);
    p.translate(-br.center().x(), -br.center().y());
    p.setPen(QPen(text_.trimmed().isEmpty() ? QColor(120, 120, 120) : Qt::white, 1.5 / std::max(0.25, sc)));
    p.setBrush(Qt::NoBrush);
    p.drawPath(path);
    p.restore();
  }

private:
  QString fontFamily_ = QStringLiteral("Arial");
  QString text_;
  bool rotate90_ = false;
};

class SectionThumbnailCanvas final : public QWidget {
public:
  SectionThumbnailCanvas(const TubeProfile &profile, std::function<void(int)> onEdgeClick, QWidget *parent = nullptr)
      : QWidget(parent), profile_(profile), onEdgeClick_(std::move(onEdgeClick)) {
    setMinimumSize(300, 390);
    setCursor(Qt::PointingHandCursor);
  }
  void setRotationDeg(double deg) {
    rotDeg_ = deg;
    update();
  }

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), Qt::white);
    p.setPen(QPen(QColor("#d0d0d0"), 1));
    p.drawRect(rect().adjusted(0, 0, -1, -1));

    const QPointF center(width() * 0.5, height() * 0.45);
    const double maxDim = profile_.isRound()
        ? std::max(10.0, 2.0 * profile_.outerRadius)
        : std::max({10.0, profile_.width, profile_.height});
    const double scale = std::min(width(), height()) * 0.54 / maxDim;

    p.save();
    p.translate(center);
    p.rotate(rotDeg_);
    p.setPen(QPen(QColor("#333333"), 1.3));
    if (profile_.isRound()) {
      const double r = std::max(5.0, profile_.outerRadius) * scale;
      p.drawEllipse(QPointF(0, 0), r, r);
      p.fillRect(QRectF(-4.0, -r - 4.0, 8.0, 8.0), QColor("#ef0000"));
    } else if (profile_.type == ProfileType::HBeam) {
      const double hw = 0.5 * profile_.width * scale;
      const double hh = 0.5 * profile_.height * scale;
      const double tf = std::max(2.0, profile_.wallThickness * scale);
      const double tw = std::max(2.0, (profile_.webThickness > 0 ? profile_.webThickness : profile_.wallThickness) * scale);
      QPolygonF poly;
      poly << QPointF(-hw, -hh) << QPointF(hw, -hh) << QPointF(hw, -hh + tf)
           << QPointF(tw * 0.5, -hh + tf) << QPointF(tw * 0.5, hh - tf)
           << QPointF(hw, hh - tf) << QPointF(hw, hh) << QPointF(-hw, hh)
           << QPointF(-hw, hh - tf) << QPointF(-tw * 0.5, hh - tf)
           << QPointF(-tw * 0.5, -hh + tf) << QPointF(-hw, -hh + tf);
      p.drawPolygon(poly);
      p.fillRect(QRectF(-4.0, -hh - 4.0, 8.0, 8.0), QColor("#ef0000"));
    } else if (profile_.type == ProfileType::Ellipse) {
      const double rx = 0.5 * profile_.width * scale;
      const double ry = 0.5 * profile_.height * scale;
      p.drawEllipse(QPointF(0, 0), rx, ry);
      p.fillRect(QRectF(-4.0, -ry - 4.0, 8.0, 8.0), QColor("#ef0000"));
    } else {
      const double rx = 0.5 * std::max(20.0, profile_.width) * scale;
      const double ry = 0.5 * std::max(16.0, profile_.height) * scale;
      const double rr = std::min({rx, ry, std::max(0.0, profile_.cornerRadius) * scale});
      p.drawRoundedRect(QRectF(-rx, -ry, 2.0 * rx, 2.0 * ry), rr, rr);
      p.fillRect(QRectF(-4.0, -ry - 4.0, 8.0, 8.0), QColor("#ef0000"));
    }
    p.restore();

    // Bottom-left 2D coordinate L-axis matching 17-rotate-dialog.png
    const QPoint axOrigin(52, height() - 32);
    p.setPen(QPen(QColor("#333333"), 1.4));
    p.drawLine(axOrigin, QPoint(axOrigin.x(), axOrigin.y() - 48));
    p.drawLine(axOrigin, QPoint(axOrigin.x() + 48, axOrigin.y()));
    p.fillRect(QRect(axOrigin.x() - 4, axOrigin.y() - 4, 9, 9), Qt::white);
    p.drawRect(QRect(axOrigin.x() - 4, axOrigin.y() - 4, 9, 9));
  }

  void mousePressEvent(QMouseEvent *event) override {
    if (event->button() != Qt::LeftButton || !onEdgeClick_) return;
    const QPointF c(width() * 0.5, height() * 0.45);
    const double dx = event->position().x() - c.x();
    const double dy = event->position().y() - c.y();
    if (std::hypot(dx, dy) < 8.0) return;
    // Quadrant edge selection: 0=Top(0 deg), 1=Right(270 deg), 2=Bottom(180 deg), 3=Left(90 deg)
    int edgeIdx = 2;
    if (std::abs(dy) >= std::abs(dx)) {
      edgeIdx = (dy < 0.0) ? 0 : 2;
    } else {
      edgeIdx = (dx > 0.0) ? 1 : 3;
    }
    onEdgeClick_(edgeIdx);
  }

private:
  TubeProfile profile_;
  double rotDeg_ = 0.0;
  std::function<void(int)> onEdgeClick_;
};

} // namespace

// ============================================================================
// PC-01: RCornerAdjustDialog
// ============================================================================
RCornerAdjustDialog::RCornerAdjustDialog(double currentRadiusMm, QWidget *parent)
    : QDialog(parent) {
  setObjectName(QStringLiteral("rCornerAdjustDialog"));
  setWindowTitle(QStringLiteral("R corner adjust."));
  setModal(true);
  setFixedSize(392, 258);
  setStyleSheet(QStringLiteral("QDialog { background:#f0f0f0; }"));

  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(0, 0, 0, 10);
  root->setSpacing(10);
  addTubeKitBanner(
      root, this,
      QStringLiteral("R corner adjust."),
      QStringLiteral("This function is suitable for fine-tuning the radius of the R-angle of rectangular section parts"));

  auto *body = new QHBoxLayout;
  body->setContentsMargins(36, 18, 36, 18);
  auto *lbl = new QLabel(QStringLiteral("R-angle radius"), this);
  lbl->setStyleSheet(QStringLiteral("font: 12px 'Segoe UI'; color:#111;"));
  radiusCombo_ = new QComboBox(this);
  radiusCombo_->setObjectName(QStringLiteral("pcRCornerRadius"));
  radiusCombo_->setEditable(true);
  radiusCombo_->setFixedWidth(132);
  for (double preset : {0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 8.0, 10.0}) {
    radiusCombo_->addItem(formatMmText(preset));
  }
  radiusCombo_->setEditText(formatMmText(currentRadiusMm));
  body->addWidget(lbl);
  body->addStretch(1);
  body->addWidget(radiusCombo_);
  root->addLayout(body);
  root->addStretch(1);

  auto *sep = new QFrame(this);
  sep->setFrameShape(QFrame::HLine);
  sep->setStyleSheet(QStringLiteral("color:#d0d0d0;"));
  root->addWidget(sep);

  auto *footer = new QHBoxLayout;
  footer->setContentsMargins(14, 2, 14, 0);
  footer->addStretch(1);
  auto *confirm = new QPushButton(QStringLiteral("Confirm"), this);
  confirm->setObjectName(QStringLiteral("pcRCornerConfirm"));
  confirm->setFixedSize(96, 30);
  auto *cancel = new QPushButton(QStringLiteral("Cancel"), this);
  cancel->setObjectName(QStringLiteral("pcRCornerCancel"));
  cancel->setFixedSize(96, 30);
  footer->addWidget(confirm);
  footer->addWidget(cancel);
  root->addLayout(footer);

  connect(confirm, &QPushButton::clicked, this, &QDialog::accept);
  connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
  centerInScreenSafe(this, parent);
}

double RCornerAdjustDialog::selectedRadiusMm() const {
  return std::max(0.0, parseComboNumber(radiusCombo_->currentText(), 0.0));
}

// ============================================================================
// PC-02: MirrorConfirmDialog
// ============================================================================
MirrorConfirmDialog::MirrorConfirmDialog(QWidget *parent) : QDialog(parent) {
  setObjectName(QStringLiteral("mirrorConfirmDialog"));
  setWindowTitle(QStringLiteral("Confirm"));
  setModal(true);
  setFixedSize(412, 174);
  setStyleSheet(QStringLiteral("QDialog { background:#f0f0f0; }"));

  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(18, 18, 18, 12);
  root->setSpacing(12);
  auto *msg = new QLabel(QStringLiteral("Mirror operation across YOZ plane may alter geometry, confirm?"), this);
  msg->setObjectName(QStringLiteral("pcMirrorMessage"));
  msg->setWordWrap(true);
  msg->setStyleSheet(QStringLiteral("font: 12px 'Segoe UI'; color:#111;"));
  root->addWidget(msg);
  root->addStretch(1);

  auto *sep = new QFrame(this);
  sep->setFrameShape(QFrame::HLine);
  sep->setStyleSheet(QStringLiteral("color:#d0d0d0;"));
  root->addWidget(sep);

  auto *footer = new QHBoxLayout;
  footer->addStretch(1);
  auto *yesBtn = new QPushButton(QStringLiteral("Yes"), this);
  yesBtn->setObjectName(QStringLiteral("pcMirrorYes"));
  yesBtn->setFixedSize(84, 28);
  auto *noBtn = new QPushButton(QStringLiteral("No"), this);
  noBtn->setObjectName(QStringLiteral("pcMirrorNo"));
  noBtn->setFixedSize(84, 28);
  noBtn->setDefault(true);
  footer->addWidget(yesBtn);
  footer->addWidget(noBtn);
  root->addLayout(footer);

  connect(yesBtn, &QPushButton::clicked, this, &QDialog::accept);
  connect(noBtn, &QPushButton::clicked, this, &QDialog::reject);
  noBtn->setFocus();
  centerInScreenSafe(this, parent);
}

// ============================================================================
// PC-03 / PC-12: RotatePromptDialog ("prompt")
// ============================================================================
RotatePromptDialog::RotatePromptDialog(const QString &message, const QString &title, QWidget *parent)
    : QDialog(parent) {
  setObjectName(QStringLiteral("rotatePromptDialog"));
  setWindowTitle(title);
  setModal(true);
  setFixedSize(436, 174);
  setStyleSheet(QStringLiteral("QDialog { background:#f0f0f0; }"));

  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(16, 16, 16, 12);
  root->setSpacing(10);
  auto *lbl = new QLabel(message, this);
  lbl->setObjectName(QStringLiteral("pcPromptMessage"));
  lbl->setWordWrap(true);
  lbl->setStyleSheet(QStringLiteral("font: 12px 'Segoe UI'; color:#111;"));
  root->addWidget(lbl);
  root->addStretch(1);

  auto *sep = new QFrame(this);
  sep->setFrameShape(QFrame::HLine);
  sep->setStyleSheet(QStringLiteral("color:#d0d0d0;"));
  root->addWidget(sep);

  auto *footer = new QHBoxLayout;
  footer->addStretch(1);
  auto *confirm = new QPushButton(QStringLiteral("Confirm"), this);
  confirm->setObjectName(QStringLiteral("pcPromptConfirm"));
  confirm->setFixedSize(84, 28);
  confirm->setDefault(true);
  footer->addWidget(confirm);
  root->addLayout(footer);

  connect(confirm, &QPushButton::clicked, this, &QDialog::accept);
  centerInScreenSafe(this, parent);
}

// ============================================================================
// PC-03: SectionRotationDialog (588 x 498, 1:1 with 17-rotate-dialog.png)
// ============================================================================
SectionRotationDialog::SectionRotationDialog(const TubeProfile &profile,
                                             const QString &sectionLabel,
                                             QWidget *parent)
    : QDialog(parent), profile_(profile) {
  setObjectName(QStringLiteral("sectionRotationDialog"));
  setWindowTitle(QStringLiteral("Section rotation"));
  setModal(true);
  setFixedSize(592, 498);
  setStyleSheet(QStringLiteral("QDialog { background:#f0f0f0; } QGroupBox { font: 11px 'Segoe UI'; color:#111; }"));

  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(10, 10, 10, 10);
  root->setSpacing(8);

  auto *cols = new QHBoxLayout;
  cols->setSpacing(10);

  auto *thumbGroup = new QGroupBox(QStringLiteral("Thumbnail"), this);
  auto *thumbLayout = new QVBoxLayout(thumbGroup);
  thumbLayout->setContentsMargins(6, 8, 6, 6);
  auto *canvas = new SectionThumbnailCanvas(
      profile_, [this](int edgeIdx) { selectThumbnailEdge(edgeIdx); }, thumbGroup);
  canvas->setObjectName(QStringLiteral("pcSectionThumbnail"));
  thumbnailCanvas_ = canvas;
  thumbLayout->addWidget(canvas, 1);
  cols->addWidget(thumbGroup, 3);

  auto *rightCol = new QVBoxLayout;
  rightCol->setSpacing(8);

  auto *selGroup = new QGroupBox(QStringLiteral("Section selection"), this);
  auto *selLayout = new QVBoxLayout(selGroup);
  selLayout->setContentsMargins(8, 8, 8, 8);
  auto *secCombo = new QComboBox(selGroup);
  secCombo->setObjectName(QStringLiteral("pcSectionSelectCombo"));
  secCombo->addItem(sectionLabel.isEmpty() ? QStringLiteral("Current section") : sectionLabel);
  selLayout->addWidget(secCombo);
  rightCol->addWidget(selGroup);

  auto *reRotGroup = new QGroupBox(QStringLiteral("Re-rotate"), this);
  auto *reLayout = new QVBoxLayout(reRotGroup);
  reLayout->setContentsMargins(8, 8, 8, 8);
  reLayout->setSpacing(8);
  auto *angRow = new QHBoxLayout;
  angRow->addWidget(new QLabel(QStringLiteral("Angle"), reRotGroup));
  stepCombo_ = new QComboBox(reRotGroup);
  stepCombo_->setObjectName(QStringLiteral("pcRotateStepAngle"));
  stepCombo_->setEditable(true);
  for (int a : {0, 15, 30, 45, 60, 90, 180}) stepCombo_->addItem(QStringLiteral("%1°").arg(a));
  stepCombo_->setEditText(QStringLiteral("0°"));
  angRow->addWidget(stepCombo_, 1);
  reLayout->addLayout(angRow);

  auto *btnRow = new QHBoxLayout;
  auto *ccwBtn = new QPushButton(QStringLiteral("Anticlockwise"), reRotGroup);
  ccwBtn->setObjectName(QStringLiteral("pcAnticlockwiseBtn"));
  ccwBtn->setFixedHeight(30);
  auto *cwBtn = new QPushButton(QStringLiteral("Clockwise"), reRotGroup);
  cwBtn->setObjectName(QStringLiteral("pcClockwiseBtn"));
  cwBtn->setFixedHeight(30);
  btnRow->addWidget(ccwBtn);
  btnRow->addWidget(cwBtn);
  reLayout->addLayout(btnRow);
  rightCol->addWidget(reRotGroup);

  auto *totRow = new QHBoxLayout;
  totRow->addWidget(new QLabel(QStringLiteral("Total rotation angle"), this));
  totalCombo_ = new QComboBox(this);
  totalCombo_->setObjectName(QStringLiteral("pcTotalRotationAngle"));
  totalCombo_->setEditable(true);
  for (int a : {0, 30, 45, 90, 135, 180, 225, 270}) totalCombo_->addItem(QStringLiteral("%1°").arg(a));
  totalCombo_->setEditText(QStringLiteral("0°"));
  totRow->addWidget(totalCombo_, 1);
  rightCol->addLayout(totRow);

  auto *promptGroup = new QGroupBox(QStringLiteral("prompt"), this);
  auto *pLayout = new QVBoxLayout(promptGroup);
  pLayout->setContentsMargins(8, 8, 8, 8);
  auto *tips = new QLabel(
      QStringLiteral("1: Click on the edge in the thumbnail to make it face upwards\n\n"
                     "2: Ctrl+Z undo Ctrl+Y restore\n\n"
                     "3: Only applicable to special-shaped pipes and round pipes\n\n"
                     "4: When no part is selected, the current part is used by default"),
      promptGroup);
  tips->setWordWrap(true);
  tips->setStyleSheet(QStringLiteral("font: 11px 'Segoe UI'; color:#111;"));
  pLayout->addWidget(tips);
  rightCol->addWidget(promptGroup, 1);

  auto *footer = new QHBoxLayout;
  auto *confirm = new QPushButton(QStringLiteral("Confirm"), this);
  confirm->setObjectName(QStringLiteral("pcRotateConfirm"));
  confirm->setFixedSize(96, 30);
  auto *cancel = new QPushButton(QStringLiteral("Cancel"), this);
  cancel->setObjectName(QStringLiteral("pcRotateCancel"));
  cancel->setFixedSize(96, 30);
  footer->addWidget(confirm);
  footer->addStretch(1);
  footer->addWidget(cancel);
  rightCol->addLayout(footer);

  cols->addLayout(rightCol, 2);
  root->addLayout(cols, 1);

  connect(cwBtn, &QPushButton::clicked, this, &SectionRotationDialog::applyClockwise);
  connect(ccwBtn, &QPushButton::clicked, this, &SectionRotationDialog::applyAnticlockwise);
  connect(totalCombo_, &QComboBox::editTextChanged, this, [this](const QString &txt) {
    totalDeg_ = parseComboNumber(txt, totalDeg_);
    if (auto *tc = static_cast<SectionThumbnailCanvas *>(thumbnailCanvas_)) {
      tc->setRotationDeg(totalDeg_);
    }
  });
  connect(confirm, &QPushButton::clicked, this, &QDialog::accept);
  connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
  centerInScreenSafe(this, parent);
}

double SectionRotationDialog::totalRotationDeg() const {
  return parseComboNumber(totalCombo_->currentText(), totalDeg_);
}

void SectionRotationDialog::setStepAngleDeg(double deg) {
  stepCombo_->setEditText(QStringLiteral("%1°").arg(deg, 0, 'g', 8));
}

void SectionRotationDialog::applyClockwise() {
  const double step = parseComboNumber(stepCombo_->currentText(), 0.0);
  totalDeg_ = std::fmod(totalRotationDeg() + step, 360.0);
  if (totalDeg_ < 0.0) totalDeg_ += 360.0;
  syncTotalDisplay();
}

void SectionRotationDialog::applyAnticlockwise() {
  const double step = parseComboNumber(stepCombo_->currentText(), 0.0);
  totalDeg_ = std::fmod(totalRotationDeg() - step, 360.0);
  if (totalDeg_ < 0.0) totalDeg_ += 360.0;
  syncTotalDisplay();
}

void SectionRotationDialog::selectThumbnailEdge(int edgeIndex) {
  if (profile_.isRound()) {
    static const double kAngles[4] = {0.0, 270.0, 180.0, 90.0};
    totalDeg_ = kAngles[std::clamp(edgeIndex, 0, 3)];
  } else {
    totalDeg_ = (edgeIndex == 0) ? 0.0 : 180.0;
  }
  syncTotalDisplay();
}

void SectionRotationDialog::syncTotalDisplay() {
  totalCombo_->setEditText(QStringLiteral("%1°").arg(totalDeg_, 0, 'g', 8));
  if (auto *tc = static_cast<SectionThumbnailCanvas *>(thumbnailCanvas_)) {
    tc->setRotationDeg(totalDeg_);
  }
}

// ============================================================================
// PC-07: MergeConnectingLineDialog (444 x 304, unclipped labels)
// ============================================================================
MergeConnectingLineDialog::MergeConnectingLineDialog(QWidget *parent) : QDialog(parent) {
  setObjectName(QStringLiteral("mergeConnectingLineDialog"));
  setWindowTitle(QStringLiteral("Merge connecting line"));
  setModal(true);
  setFixedSize(452, 306);
  setStyleSheet(QStringLiteral("QDialog { background:#f0f0f0; }"));

  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(0, 0, 0, 10);
  root->setSpacing(10);
  addTubeKitBanner(
      root, this,
      QStringLiteral("Merge connecting line"),
      QStringLiteral("This function combines multiple curves into one curve based on the merging accuracy."));

  auto *body = new QVBoxLayout;
  body->setContentsMargins(20, 10, 20, 8);
  body->setSpacing(12);

  auto *distRow = new QHBoxLayout;
  auto *distLbl = new QLabel(QStringLiteral("Merge accuracy (max distance)"), this);
  distLbl->setStyleSheet(QStringLiteral("font: 12px 'Segoe UI'; color:#111;"));
  distCombo_ = new QComboBox(this);
  distCombo_->setObjectName(QStringLiteral("pcMergeMaxDistance"));
  distCombo_->setEditable(true);
  distCombo_->setFixedWidth(128);
  for (double d : {0.01, 0.05, 0.1, 0.2, 0.5, 1.0, 5.0}) distCombo_->addItem(formatMmText(d));
  distCombo_->setEditText(formatMmText(gLastMergeMaxDistMm));
  distRow->addWidget(distLbl);
  distRow->addStretch(1);
  distRow->addWidget(distCombo_);
  body->addLayout(distRow);

  scopeCombo_ = new QComboBox(this);
  scopeCombo_->setObjectName(QStringLiteral("pcMergeScope"));
  scopeCombo_->addItems({QStringLiteral("Apply to selected graphic"), QStringLiteral("Apply to all graphic")});
  scopeCombo_->setCurrentIndex(gLastMergeApplyAll ? 1 : 0);
  body->addWidget(scopeCombo_);

  onlyMergeCheck_ = new QCheckBox(
      QStringLiteral("Only merge the cutting path (able to preserve the layer\nand intersecting hole process of each curve segment)"),
      this);
  onlyMergeCheck_->setObjectName(QStringLiteral("pcOnlyMergeCuttingPath"));
  onlyMergeCheck_->setChecked(gLastMergeOnlyPath);
  onlyMergeCheck_->setStyleSheet(QStringLiteral("font: 11px 'Segoe UI'; color:#111;"));
  body->addWidget(onlyMergeCheck_);

  root->addLayout(body);
  root->addStretch(1);

  auto *sep = new QFrame(this);
  sep->setFrameShape(QFrame::HLine);
  sep->setStyleSheet(QStringLiteral("color:#d0d0d0;"));
  root->addWidget(sep);

  auto *footer = new QHBoxLayout;
  footer->setContentsMargins(14, 2, 14, 0);
  footer->addStretch(1);
  auto *confirm = new QPushButton(QStringLiteral("Confirm"), this);
  confirm->setObjectName(QStringLiteral("pcMergeConfirm"));
  confirm->setFixedSize(96, 30);
  auto *cancel = new QPushButton(QStringLiteral("Cancel"), this);
  cancel->setObjectName(QStringLiteral("pcMergeCancel"));
  cancel->setFixedSize(96, 30);
  footer->addWidget(confirm);
  footer->addWidget(cancel);
  root->addLayout(footer);

  connect(confirm, &QPushButton::clicked, this, [this] {
    gLastMergeMaxDistMm = maxDistanceMm();
    gLastMergeApplyAll = applyToAll();
    gLastMergeOnlyPath = onlyMergeCuttingPath();
    accept();
  });
  connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
  centerInScreenSafe(this, parent);
}

double MergeConnectingLineDialog::maxDistanceMm() const {
  return std::max(0.0, parseComboNumber(distCombo_->currentText(), 0.1));
}
bool MergeConnectingLineDialog::applyToAll() const { return scopeCombo_->currentIndex() == 1; }
bool MergeConnectingLineDialog::onlyMergeCuttingPath() const { return onlyMergeCheck_->isChecked(); }
void MergeConnectingLineDialog::setMaxDistanceMm(double v) { distCombo_->setEditText(formatMmText(v)); }
void MergeConnectingLineDialog::setApplyToAll(bool all) { scopeCombo_->setCurrentIndex(all ? 1 : 0); }
void MergeConnectingLineDialog::setOnlyMergeCuttingPath(bool on) { onlyMergeCheck_->setChecked(on); }

// ============================================================================
// PC-10: ReplaceAsLineDialog ("Form_ReplaceWithLine", 386 x 258)
// ============================================================================
ReplaceAsLineDialog::ReplaceAsLineDialog(QWidget *parent) : QDialog(parent) {
  setObjectName(QStringLiteral("replaceAsLineDialog"));
  setWindowTitle(QStringLiteral("Form_ReplaceWithLine"));
  setModal(true);
  setFixedSize(392, 258);
  setStyleSheet(QStringLiteral("QDialog { background:#f0f0f0; }"));

  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(0, 0, 0, 10);
  root->setSpacing(10);
  addTubeKitBanner(
      root, this,
      QStringLiteral("Replace with line"),
      QStringLiteral("This function is used to replace rectangular shapes with lines"));

  auto *body = new QHBoxLayout;
  body->setContentsMargins(32, 18, 32, 18);
  auto *lbl = new QLabel(QStringLiteral("Maximum width"), this);
  lbl->setStyleSheet(QStringLiteral("font: 12px 'Segoe UI'; color:#111;"));
  widthCombo_ = new QComboBox(this);
  widthCombo_->setObjectName(QStringLiteral("pcReplaceMaxWidth"));
  widthCombo_->setEditable(true);
  widthCombo_->setFixedWidth(132);
  for (double w : {0.05, 0.1, 0.2, 0.5, 1.0, 2.0}) widthCombo_->addItem(formatMmText(w));
  widthCombo_->setEditText(formatMmText(gLastReplaceMaxWidthMm));
  body->addWidget(lbl);
  body->addStretch(1);
  body->addWidget(widthCombo_);
  root->addLayout(body);
  root->addStretch(1);

  auto *sep = new QFrame(this);
  sep->setFrameShape(QFrame::HLine);
  sep->setStyleSheet(QStringLiteral("color:#d0d0d0;"));
  root->addWidget(sep);

  auto *footer = new QHBoxLayout;
  footer->setContentsMargins(14, 2, 14, 0);
  footer->addStretch(1);
  auto *confirm = new QPushButton(QStringLiteral("Confirm"), this);
  confirm->setObjectName(QStringLiteral("pcReplaceConfirm"));
  confirm->setFixedSize(96, 30);
  auto *cancel = new QPushButton(QStringLiteral("Cancel"), this);
  cancel->setObjectName(QStringLiteral("pcReplaceCancel"));
  cancel->setFixedSize(96, 30);
  footer->addWidget(confirm);
  footer->addWidget(cancel);
  root->addLayout(footer);

  connect(confirm, &QPushButton::clicked, this, [this] {
    gLastReplaceMaxWidthMm = maxWidthMm();
    accept();
  });
  connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
  centerInScreenSafe(this, parent);
}

double ReplaceAsLineDialog::maxWidthMm() const {
  return std::max(0.01, parseComboNumber(widthCombo_->currentText(), 0.1));
}
void ReplaceAsLineDialog::setMaxWidthMm(double v) { widthCombo_->setEditText(formatMmText(v)); }

// ============================================================================
// PC-12: AutoAntiCollisionDialog (444 x 372, unclipped "Cutting head allowance")
// ============================================================================
AutoAntiCollisionDialog::AutoAntiCollisionDialog(QWidget *parent) : QDialog(parent) {
  setObjectName(QStringLiteral("autoAntiCollisionDialog"));
  setWindowTitle(QStringLiteral("Auto anti-collision"));
  setModal(true);
  setFixedSize(446, 372);
  setStyleSheet(QStringLiteral("QDialog { background:#f0f0f0; } QGroupBox { font: 11px 'Segoe UI'; color:#111; }"));

  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(14, 12, 14, 12);
  root->setSpacing(10);

  auto *headGroup = new QGroupBox(QStringLiteral("Cutting head para"), this);
  auto *grid = new QGridLayout(headGroup);
  grid->setContentsMargins(14, 14, 14, 14);
  grid->setHorizontalSpacing(18);
  grid->setVerticalSpacing(10);

  grid->addWidget(new QLabel(QStringLiteral("Cutting head"), headGroup), 0, 0);
  headNameLabel_ = new QLabel(activeHeadName_, headGroup);
  headNameLabel_->setObjectName(QStringLiteral("pcAutoHeadName"));
  grid->addWidget(headNameLabel_, 0, 1);

  auto makeMmCombo = [&](const QString &objName, double initVal, const std::vector<double> &items, bool allowZero) {
    auto *cb = new QComboBox(headGroup);
    cb->setObjectName(objName);
    cb->setEditable(true);
    cb->setFixedWidth(138);
    for (double it : items) cb->addItem(formatMmText(it));
    cb->setEditText(formatMmText(initVal));
    connect(cb->lineEdit(), &QLineEdit::editingFinished, this, [cb, allowZero] {
      double v = parseComboNumber(cb->currentText(), allowZero ? 0.0 : 1.0);
      if (allowZero) {
        if (v < 0.0) v = 0.0;
      } else {
        if (v <= 0.0) v = 0.01;
      }
      cb->setEditText(formatMmText(v));
    });
    return cb;
  };

  grid->addWidget(new QLabel(QStringLiteral("Follow height"), headGroup), 1, 0);
  followCombo_ = makeMmCombo(QStringLiteral("pcAutoFollowHeight"), gLastAutoFollowMm, {0.5, 1.0, 1.5, 2.0, 5.0}, false);
  grid->addWidget(followCombo_, 1, 1);

  grid->addWidget(new QLabel(QStringLiteral("Cutting head allowance"), headGroup), 2, 0);
  allowanceCombo_ = makeMmCombo(QStringLiteral("pcAutoHeadAllowance"), gLastAutoAllowanceMm, {0.5, 1.0, 2.0, 5.0, 10.0}, false);
  grid->addWidget(allowanceCombo_, 2, 1);

  grid->addWidget(new QLabel(QStringLiteral("Deviation distance"), headGroup), 3, 0);
  deviationCombo_ = makeMmCombo(QStringLiteral("pcAutoDeviationDistance"), gLastAutoDeviationMm, {0.0, 5.0, 10.0, 20.0, 30.0}, true);
  grid->addWidget(deviationCombo_, 3, 1);

  root->addWidget(headGroup);

  auto *scopeGroup = new QGroupBox(QStringLiteral("Applied to"), this);
  auto *scopeLayout = new QHBoxLayout(scopeGroup);
  scopeLayout->setContentsMargins(18, 16, 18, 16);
  currentGroupRadio_ = new QRadioButton(QStringLiteral("Current section group"), scopeGroup);
  currentGroupRadio_->setObjectName(QStringLiteral("pcAutoCurrentGroup"));
  allGroupRadio_ = new QRadioButton(QStringLiteral("All section group"), scopeGroup);
  allGroupRadio_->setObjectName(QStringLiteral("pcAutoAllGroup"));
  currentGroupRadio_->setChecked(!gLastAutoAllGroups);
  allGroupRadio_->setChecked(gLastAutoAllGroups);
  scopeLayout->addWidget(currentGroupRadio_);
  scopeLayout->addStretch(1);
  scopeLayout->addWidget(allGroupRadio_);
  root->addWidget(scopeGroup);

  root->addStretch(1);
  auto *footer = new QHBoxLayout;
  footer->addStretch(1);
  auto *autoBtn = new QPushButton(QStringLiteral("Auto correct"), this);
  autoBtn->setObjectName(QStringLiteral("pcAutoCorrectBtn"));
  autoBtn->setFixedSize(118, 32);
  footer->addWidget(autoBtn);
  root->addLayout(footer);

  connect(autoBtn, &QPushButton::clicked, this, [this] {
    const auto p = parameters();
    gLastAutoFollowMm = p.followHeightMm;
    gLastAutoAllowanceMm = p.allowanceMm;
    gLastAutoDeviationMm = p.deviationDistanceMm;
    gLastAutoAllGroups = allSectionGroups();
    accept();
  });
  centerInScreenSafe(this, parent);
}

ContourVectorProfile AutoAntiCollisionDialog::parameters() const {
  ContourVectorProfile out;
  out.headName = activeHeadName_.isEmpty() ? std::string("BC.BM03E.1002") : activeHeadName_.toStdString();
  const double f = parseComboNumber(followCombo_->currentText(), 1.0);
  const double a = parseComboNumber(allowanceCombo_->currentText(), 1.0);
  const double d = parseComboNumber(deviationCombo_->currentText(), 20.0);
  out.followHeightMm = f <= 0.0 ? 0.01 : f;
  out.allowanceMm = a <= 0.0 ? 0.01 : a;
  out.deviationDistanceMm = std::max(0.0, d);
  return out;
}

bool AutoAntiCollisionDialog::allSectionGroups() const { return allGroupRadio_->isChecked(); }
void AutoAntiCollisionDialog::setAllowanceMm(double v) { allowanceCombo_->setEditText(formatMmText(v)); }
void AutoAntiCollisionDialog::setFollowHeightMm(double v) { followCombo_->setEditText(formatMmText(v)); }
void AutoAntiCollisionDialog::setDeviationDistanceMm(double v) { deviationCombo_->setEditText(formatMmText(v)); }
void AutoAntiCollisionDialog::setAllSectionGroups(bool all) {
  currentGroupRadio_->setChecked(!all);
  allGroupRadio_->setChecked(all);
}

void AutoAntiCollisionDialog::setActiveHeadName(const QString &headName) {
  activeHeadName_ = headName.trimmed().isEmpty() ? QStringLiteral("BC.BM03E.1002") : headName.trimmed();
  if (headNameLabel_) headNameLabel_->setText(activeHeadName_);
}

// ============================================================================
// PC-13: ContourVectorCanvas (Interactive 2D Vector Comb + Head Schematic)
// ============================================================================
ContourVectorCanvas::ContourVectorCanvas(const TubeProfile &profile,
                                         const ContourVectorProfile &initialProfile,
                                         QWidget *parent)
    : QWidget(parent), profile_(profile), vp_(initialProfile) {
  setObjectName(QStringLiteral("pcVectorCanvas"));
  setMinimumSize(400, 344);
  if (vp_.nodes.empty()) {
    vp_ = buildDefaultContourVectorProfile(
        profile_, vp_.headName, vp_.followHeightMm, vp_.allowanceMm, vp_.deviationDistanceMm);
  }
}

void ContourVectorCanvas::setActiveCuttingHeadPreset(const CuttingHeadPreset &preset) {
  headPreset_ = preset;
  if (!preset.name.empty()) vp_.headName = preset.name;
  detectionFresh_ = false;
  update();
}

void ContourVectorCanvas::setFollowAndAllowance(double followMm, double allowanceMm) {
  vp_.followHeightMm = std::max(0.01, followMm);
  vp_.allowanceMm = std::max(0.01, allowanceMm);
  update();
}

void ContourVectorCanvas::setAxialTiltDeg(double axialDeg) {
  for (auto &nd : vp_.nodes) nd.axialTiltDeg = axialDeg;
  detectionFresh_ = false;
  update();
}

bool ContourVectorCanvas::runInterferenceDetection(QString *outError) {
  std::string axialErr;
  const bool interferes = evaluateContourVectorInterference(profile_, vp_, &axialErr, &headPreset_);
  statusInterference_ = interferes;
  if (!axialErr.empty()) {
    statusText_ = QString::fromStdString(axialErr);
    detectionFresh_ = false;
    if (outError) *outError = statusText_;
  } else {
    statusText_ = interferes
        ? QStringLiteral("Interference: check contour vector")
        : QStringLiteral("No interference");
    detectionFresh_ = true;
    if (outError) outError->clear();
  }
  update();
  emit detectionCompleted(interferes, QString::fromStdString(axialErr));
  return !interferes && axialErr.empty();
}

void ContourVectorCanvas::restoreDefault(const TubeProfile &profile) {
  profile_ = profile;
  vp_ = buildDefaultContourVectorProfile(
      profile_, vp_.headName, vp_.followHeightMm, vp_.allowanceMm, vp_.deviationDistanceMm);
  statusText_.clear();
  statusInterference_ = false;
  detectionFresh_ = false;
  update();
  emit modified();
}

void ContourVectorCanvas::dragNodeAngle(int nodeIndex, double newAngleDeg) {
  if (nodeIndex < 0 || nodeIndex >= static_cast<int>(vp_.nodes.size())) return;
  vp_.nodes[static_cast<std::size_t>(nodeIndex)].angleDeg = newAngleDeg;
  detectionFresh_ = false;
  update();
  emit modified();
}

void ContourVectorCanvas::addNodeAtRatio(double sRatio, double angleDeg) {
  const double clamped = std::clamp(sRatio, 0.0, 0.9999);
  for (const auto &nd : vp_.nodes) {
    if (std::abs(nd.sRatio - clamped) < 0.008) return;
  }
  vp_.nodes.push_back({clamped, angleDeg, vp_.nodes.empty() ? 0.0 : vp_.nodes.front().axialTiltDeg});
  std::sort(vp_.nodes.begin(), vp_.nodes.end(), [](const auto &a, const auto &b) { return a.sRatio < b.sRatio; });
  detectionFresh_ = false;
  update();
  emit modified();
}

void ContourVectorCanvas::removeNodeAt(int nodeIndex) {
  if (vp_.nodes.size() <= 3) return;
  if (nodeIndex < 0 || nodeIndex >= static_cast<int>(vp_.nodes.size())) return;
  vp_.nodes.erase(vp_.nodes.begin() + nodeIndex);
  detectionFresh_ = false;
  update();
  emit modified();
}

void ContourVectorCanvas::sectionPointAtRatio(double ratio, double &yMm, double &zMm, double &nx, double &ny) const {
  const double rNorm = std::fmod(std::max(0.0, ratio), 1.0);
  if (profile_.isRectangular() && profile_.width > 0.0 && profile_.height > 0.0) {
    const double hw = 0.5 * profile_.width;
    const double hh = 0.5 * profile_.height;
    const double r = std::clamp(profile_.cornerRadius, 0.0, 0.48 * std::min(profile_.width, profile_.height));
    const double fw = std::max(1e-3, profile_.width - 2.0 * r);
    const double fh = std::max(1e-3, profile_.height - 2.0 * r);
    const double q = 0.5 * std::numbers::pi * r;
    const double perim = 2.0 * fw + 2.0 * fh + 4.0 * q;
    const double s = rNorm * perim;
    if (s < fw) {
      zMm = -hw + r + s; yMm = -hh; nx = 0.0; ny = 1.0;
    } else if (s < fw + q) {
      const double a = (s - fw) / std::max(1e-6, r);
      zMm = hw - r + r * std::sin(a); yMm = -hh + r - r * std::cos(a);
      nx = std::sin(a); ny = std::cos(a);
    } else if (s < fw + q + fh) {
      zMm = hw; yMm = -hh + r + (s - fw - q); nx = 1.0; ny = 0.0;
    } else if (s < fw + 2.0 * q + fh) {
      const double a = (s - fw - q - fh) / std::max(1e-6, r);
      zMm = hw - r + r * std::cos(a); yMm = hh - r + r * std::sin(a);
      nx = std::cos(a); ny = -std::sin(a);
    } else if (s < 2.0 * fw + 2.0 * q + fh) {
      zMm = hw - r - (s - fw - 2.0 * q - fh); yMm = hh; nx = 0.0; ny = -1.0;
    } else if (s < 2.0 * fw + 3.0 * q + fh) {
      const double a = (s - 2.0 * fw - 2.0 * q - fh) / std::max(1e-6, r);
      zMm = -hw + r - r * std::sin(a); yMm = hh - r + r * std::cos(a);
      nx = -std::sin(a); ny = -std::cos(a);
    } else if (s < 2.0 * fw + 3.0 * q + 2.0 * fh) {
      zMm = -hw; yMm = hh - r - (s - 2.0 * fw - 3.0 * q - fh); nx = -1.0; ny = 0.0;
    } else {
      const double a = (s - 2.0 * fw - 3.0 * q - 2.0 * fh) / std::max(1e-6, r);
      zMm = -hw + r - r * std::cos(a); yMm = -hh + r - r * std::sin(a);
      nx = -std::cos(a); ny = std::sin(a);
    }
  } else {
    const double rad = std::max(15.0, profile_.outerRadius > 0.0 ? profile_.outerRadius : 40.0);
    const double th = rNorm * 2.0 * std::numbers::pi - 0.5 * std::numbers::pi;
    zMm = rad * std::cos(th);
    yMm = -rad * std::sin(th);
    nx = std::cos(th);
    ny = -std::sin(th);
  }
}

QPointF ContourVectorCanvas::sectionPointToPixel(double yMm, double zMm) const {
  const double maxSpan = profile_.isRound()
      ? std::max(30.0, 2.0 * profile_.outerRadius)
      : std::max({30.0, profile_.width, profile_.height});
  const double scale = std::min(width(), height() - 28) * 0.62 / maxSpan;
  return QPointF(width() * 0.5 + zMm * scale, (height() - 20) * 0.5 - yMm * scale);
}

void ContourVectorCanvas::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  p.fillRect(rect(), Qt::white);
  p.setPen(QPen(QColor("#d4d4d4"), 1.0));
  p.drawRect(rect().adjusted(0, 0, -1, -1));

  std::vector<ContourVectorNode> sorted = vp_.nodes;
  std::sort(sorted.begin(), sorted.end(), [](const auto &a, const auto &b) { return a.sRatio < b.sRatio; });

  const auto interpDeg = [&](double ratio) {
    if (sorted.empty()) return 0.0;
    if (sorted.size() == 1) return sorted.front().angleDeg;
    for (std::size_t k = 1; k < sorted.size(); ++k) {
      if (ratio >= sorted[k - 1].sRatio && ratio <= sorted[k].sRatio) {
        const double span = sorted[k].sRatio - sorted[k - 1].sRatio;
        const double t = span > 1e-9 ? (ratio - sorted[k - 1].sRatio) / span : 0.0;
        const double dAng = std::remainder(sorted[k].angleDeg - sorted[k - 1].angleDeg, 360.0);
        return sorted[k - 1].angleDeg + dAng * t;
      }
    }
    const auto &lastN = sorted.back();
    const auto &firstN = sorted.front();
    const double span = (1.0 - lastN.sRatio) + firstN.sRatio;
    const double dist = ratio >= lastN.sRatio ? (ratio - lastN.sRatio) : (1.0 - lastN.sRatio + ratio);
    const double t = span > 1e-9 ? dist / span : 0.0;
    const double dAng = std::remainder(firstN.angleDeg - lastN.angleDeg, 360.0);
    return lastN.angleDeg + dAng * t;
  };

  constexpr int kCombCount = 160;
  const double combLenPx = 38.0;
  QPolygonF innerPoly, outerPoly;
  for (int i = 0; i <= kCombCount; ++i) {
    const double ratio = static_cast<double>(i % kCombCount) / static_cast<double>(kCombCount);
    double yMm = 0, zMm = 0, nx = 0, ny = 0;
    sectionPointAtRatio(ratio, yMm, zMm, nx, ny);
    const QPointF basePx = sectionPointToPixel(yMm, zMm);
    const double deg = interpDeg(ratio);
    const double rad = deg * std::numbers::pi / 180.0;
    // Map CAM (ny_cam=cos(rad), nz_cam=sin(rad)) to canvas (dx = nz, dy = -ny)
    const QPointF dirPx(std::sin(rad), -std::cos(rad));
    const QPointF tipPx = basePx + dirPx * combLenPx;
    innerPoly << basePx;
    outerPoly << tipPx;
    if (i < kCombCount) {
      p.setPen(QPen(QColor("#525252"), 1.0));
      p.drawLine(basePx, tipPx);
    }
  }

  // Outer blue vector envelope
  p.setPen(QPen(QColor("#1d4ed8"), 1.5));
  p.drawPolyline(outerPoly);

  // Inner contour: green normally, red when interference detected (matching 06-detection-settled.png)
  p.setPen(QPen(statusInterference_ ? QColor("#dc2626") : QColor("#15803d"), statusInterference_ ? 2.4 : 1.6));
  p.drawPolyline(innerPoly);

  // Cutting head nozzle schematic (top default, or colliding side when statusInterference_ is true)
  p.setPen(QPen(QColor("#444444"), 1.1));
  if (!statusInterference_) {
    const double cx = width() * 0.5;
    double minOuterY = 30.0;
    if (!outerPoly.isEmpty()) {
      minOuterY = outerPoly.front().y();
      for (const auto &pt : outerPoly) minOuterY = std::min(minOuterY, pt.y());
    }
    const double tipY = std::max(18.0, minOuterY - 12.0);
    const double coneTopY = tipY - 22.0;
    const double neckTopY = coneTopY - 28.0;
    QPolygonF nozzle;
    if (neckTopY > 4.0) {
      nozzle << QPointF(cx - 46, 2)
             << QPointF(cx - 46, neckTopY)
             << QPointF(cx - 26, neckTopY)
             << QPointF(cx - 22, coneTopY)
             << QPointF(cx - 11, tipY)
             << QPointF(cx + 11, tipY)
             << QPointF(cx + 22, coneTopY)
             << QPointF(cx + 26, neckTopY)
             << QPointF(cx + 46, neckTopY)
             << QPointF(cx + 46, 2);
    } else if (coneTopY > 2.0) {
      nozzle << QPointF(cx - 26, 2)
             << QPointF(cx - 22, coneTopY)
             << QPointF(cx - 11, tipY)
             << QPointF(cx + 11, tipY)
             << QPointF(cx + 22, coneTopY)
             << QPointF(cx + 26, 2);
    } else {
      nozzle << QPointF(cx - 24, 2) << QPointF(cx - 11, tipY) << QPointF(cx + 11, tipY) << QPointF(cx + 24, 2);
    }
    p.drawPolyline(nozzle);
  } else {
    // Draw colliding head body envelope on right side matching 06-detection-settled.png
    const QPointF rightTip = outerPoly.size() > 40 ? outerPoly[40] : QPointF(width() * 0.78, height() * 0.5);
    QPolygonF headBody;
    headBody << QPointF(rightTip.x() - 48, 8)
             << QPointF(rightTip.x() - 32, 34)
             << QPointF(rightTip.x() - 18, rightTip.y() - 56)
             << QPointF(rightTip.x() - 34, rightTip.y() - 56)
             << QPointF(rightTip.x() - 34, rightTip.y() - 24)
             << QPointF(rightTip.x() - 14, rightTip.y() - 24)
             << QPointF(rightTip.x() - 4, rightTip.y())
             << QPointF(rightTip.x() + 10, rightTip.y())
             << QPointF(rightTip.x() + 20, rightTip.y() - 24)
             << QPointF(rightTip.x() + 36, rightTip.y() - 24)
             << QPointF(rightTip.x() + 36, rightTip.y() - 56)
             << QPointF(rightTip.x() + 22, rightTip.y() - 56)
             << QPointF(rightTip.x() + 44, 8);
    p.drawPolyline(headBody);
  }

  // Green control nodes on outer envelope
  p.setBrush(QColor("#15803d"));
  p.setPen(QPen(Qt::white, 1.0));
  for (const auto &nd : vp_.nodes) {
    double yMm = 0, zMm = 0, nx = 0, ny = 0;
    sectionPointAtRatio(nd.sRatio, yMm, zMm, nx, ny);
    const QPointF basePx = sectionPointToPixel(yMm, zMm);
    const double rad = nd.angleDeg * std::numbers::pi / 180.0;
    const QPointF tipPx = basePx + QPointF(std::sin(rad), -std::cos(rad)) * combLenPx;
    p.drawEllipse(tipPx, 3.8, 3.8);
  }

  // Status readout at bottom of canvas
  if (!statusText_.isEmpty()) {
    p.setPen(statusInterference_ ? QColor("#dc2626") : QColor("#15803d"));
    QFont sf(QStringLiteral("Segoe UI"), 11);
    p.setFont(sf);
    p.drawText(QRect(6, height() - 26, width() - 12, 22), Qt::AlignCenter, statusText_);
  }
}

void ContourVectorCanvas::mousePressEvent(QMouseEvent *event) {
  const double combLenPx = 38.0;
  const QPointF clickPos = event->position();

  int nearestIdx = -1;
  double nearestDist = 14.0;
  for (std::size_t i = 0; i < vp_.nodes.size(); ++i) {
    double yMm = 0, zMm = 0, nx = 0, ny = 0;
    sectionPointAtRatio(vp_.nodes[i].sRatio, yMm, zMm, nx, ny);
    const QPointF basePx = sectionPointToPixel(yMm, zMm);
    const double rad = vp_.nodes[i].angleDeg * std::numbers::pi / 180.0;
    const QPointF tipPx = basePx + QPointF(std::sin(rad), -std::cos(rad)) * combLenPx;
    const double d = std::hypot(clickPos.x() - tipPx.x(), clickPos.y() - tipPx.y());
    if (d < nearestDist) {
      nearestDist = d;
      nearestIdx = static_cast<int>(i);
    }
  }

  if (event->modifiers() & Qt::ShiftModifier) {
    if (event->button() == Qt::RightButton && nearestIdx >= 0) {
      removeNodeAt(nearestIdx);
      return;
    }
    if (event->button() == Qt::LeftButton) {
      // Find closest perimeter ratio to clicked position and insert a new control node
      double bestRatio = 0.0;
      double bestD = std::numeric_limits<double>::infinity();
      for (int s = 0; s < 240; ++s) {
        const double r = static_cast<double>(s) / 240.0;
        double yMm = 0, zMm = 0, nx = 0, ny = 0;
        sectionPointAtRatio(r, yMm, zMm, nx, ny);
        const QPointF bPx = sectionPointToPixel(yMm, zMm);
        const double d = std::hypot(clickPos.x() - bPx.x(), clickPos.y() - bPx.y());
        if (d < bestD) { bestD = d; bestRatio = r; }
      }
      double yMm = 0, zMm = 0, nx = 0, ny = 0;
      sectionPointAtRatio(bestRatio, yMm, zMm, nx, ny);
      const QPointF bPx = sectionPointToPixel(yMm, zMm);
      const double dx = clickPos.x() - bPx.x();
      const double dy = clickPos.y() - bPx.y();
      const double angDeg = std::atan2(dx, -dy) * 180.0 / std::numbers::pi;
      addNodeAtRatio(bestRatio, angDeg);
      return;
    }
  }

  if (event->button() == Qt::LeftButton && nearestIdx >= 0) {
    draggingNode_ = nearestIdx;
  }
}

void ContourVectorCanvas::mouseMoveEvent(QMouseEvent *event) {
  if (draggingNode_ < 0 || draggingNode_ >= static_cast<int>(vp_.nodes.size())) return;
  const auto &nd = vp_.nodes[static_cast<std::size_t>(draggingNode_)];
  double yMm = 0, zMm = 0, nx = 0, ny = 0;
  sectionPointAtRatio(nd.sRatio, yMm, zMm, nx, ny);
  const QPointF basePx = sectionPointToPixel(yMm, zMm);
  const double dx = event->position().x() - basePx.x();
  const double dy = event->position().y() - basePx.y();
  if (std::hypot(dx, dy) > 2.0) {
    const double angDeg = std::atan2(dx, -dy) * 180.0 / std::numbers::pi;
    dragNodeAngle(draggingNode_, angDeg);
  }
}

void ContourVectorCanvas::mouseReleaseEvent(QMouseEvent *) {
  draggingNode_ = -1;
}

// ============================================================================
// PartCorrectionDialog (DrawText, SplitLongHole, ManualContourVector)
// ============================================================================
PartCorrectionDialog::PartCorrectionDialog(PartCorrectionFlow &flow,
                                           PartCorrectionOperation operation,
                                           QWidget *parent)
    : QDialog(parent), flow_(flow), operation_(operation) {
  setObjectName(QStringLiteral("partCorrectionDialog"));
  setWindowTitle(titleFor(operation));
  setModal(false);
  setStyleSheet(QStringLiteral("QDialog { background:#f0f0f0; } QGroupBox { font: 11px 'Segoe UI'; color:#111; }"));

  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(0, 0, 0, 10);
  root->setSpacing(8);

  if (operation == PartCorrectionOperation::DrawText) {
    setFixedSize(436, 468);
    buildDrawText(root);
  } else if (operation == PartCorrectionOperation::SplitLongHole) {
    setFixedSize(536, 424);
    buildSplitLongHole(root);
  } else if (operation == PartCorrectionOperation::ManualContourVector) {
    setFixedSize(736, 518);
    buildManualVector(root);
  } else {
    setMinimumSize(430, 300);
    buildGeneric(root);
  }

  addCapabilityReason(root);
  root->addStretch(1);
  addFooter(root);
  connect(this, &QDialog::rejected, this, [this] { flow_.cancel(); });
  centerInScreenSafe(this, parent);
}

void PartCorrectionDialog::setSplitLongHoleExternalLists(
    const std::vector<std::string> &checkedParts,
    const std::vector<std::string> &checkedResults,
    const std::set<std::string> &selectedResultContours) {
  extCheckedParts_ = checkedParts;
  extCheckedResults_ = checkedResults;
  extSelectedResultContours_ = selectedResultContours;
}

void PartCorrectionDialog::buildDrawText(QVBoxLayout *layout) {
  addTubeKitBanner(
      layout, this,
      QStringLiteral("Wrap text set"),
      QStringLiteral("This function is used to set font and size of wrapping text"));

  auto *body = new QVBoxLayout;
  body->setContentsMargins(18, 6, 18, 4);
  body->setSpacing(8);

  auto *form = new QFormLayout;
  form->setHorizontalSpacing(14);
  form->setVerticalSpacing(8);

  drawFont_ = new QComboBox(this);
  drawFont_->setObjectName(QStringLiteral("pcFont"));
  drawFont_->addItems({QStringLiteral("Arial Black"), QStringLiteral("Arial"),
                       QStringLiteral("Segoe UI"), QStringLiteral("宋体")});

  drawText_ = new QLineEdit(this);
  drawText_->setObjectName(QStringLiteral("pcText"));
  drawText_->setPlaceholderText(QStringLiteral("文字"));

  drawHeight_ = millimetres(this, 20.0, 1.0, 1000.0);
  drawHeight_->setObjectName(QStringLiteral("pcHeight"));

  drawLayer_ = new QComboBox(this);
  drawLayer_->setObjectName(QStringLiteral("pcLayer"));
  for (int i = 1; i <= 8; ++i) {
    drawLayer_->addItem(QString::number(i), QString::fromStdString(layerId(i)));
  }

  drawRotate90_ = new QCheckBox(QStringLiteral("Rotate 90°"), this);
  drawRotate90_->setObjectName(QStringLiteral("pcRotate90"));

  drawDisrupt_ = new QCheckBox(QStringLiteral("Disrupt text (when bridging)"), this);
  drawDisrupt_->setObjectName(QStringLiteral("pcDisrupt"));

  form->addRow(QStringLiteral("Font:"), drawFont_);
  form->addRow(QStringLiteral("Text:"), drawText_);
  form->addRow(QStringLiteral("Height:"), drawHeight_);
  form->addRow(QStringLiteral("Layer:"), drawLayer_);
  form->addRow(QString(), drawRotate90_);
  form->addRow(QString(), drawDisrupt_);
  body->addLayout(form);

  auto *preview = new DrawTextPreviewWidget(this);
  preview->setObjectName(QStringLiteral("pcPreview"));
  drawPreviewCanvas_ = preview;
  body->addWidget(preview);
  layout->addLayout(body);

  auto syncTextState = [this, preview] {
    preview->setPreview(drawFont_->currentText(), drawText_->text(), drawRotate90_->isChecked());
    const bool hasText = !drawText_->text().trimmed().isEmpty();
    if (confirm_) confirm_->setEnabled(hasText);
    if (auto *msg = findChild<QLabel *>(QStringLiteral("pcCapabilityReason"))) {
      msg->setText(hasText
                       ? QStringLiteral("Click Confirm, then click tube surface to place wrapping text.")
                       : QStringLiteral("Enter text to enable 3D surface placement."));
    }
  };
  connect(drawFont_, &QComboBox::currentTextChanged, this, [syncTextState](const QString &) { syncTextState(); });
  connect(drawText_, &QLineEdit::textChanged, this, [syncTextState](const QString &) { syncTextState(); });
  connect(drawRotate90_, &QCheckBox::toggled, this, [syncTextState](bool) { syncTextState(); });
}

void PartCorrectionDialog::buildSplitLongHole(QVBoxLayout *layout) {
  addTubeKitBanner(
      layout, this,
      QStringLiteral("Long hole segmentation"),
      QStringLiteral("Divide the longer hole in the Y direction into multiple segments for cutting"));

  auto *body = new QVBoxLayout;
  body->setContentsMargins(12, 6, 12, 4);
  body->setSpacing(8);

  auto *cols = new QHBoxLayout;
  cols->setSpacing(10);

  // Left: "Applied to" matching 20-long-dialog.png (with pcScope compatibility combo synced)
  auto *appliedGroup = new QGroupBox(QStringLiteral("Applied to"), this);
  auto *appGrid = new QGridLayout(appliedGroup);
  appGrid->setContentsMargins(10, 12, 10, 10);
  appGrid->setHorizontalSpacing(8);
  appGrid->setVerticalSpacing(12);

  longApplyCurrent_ = new QCheckBox(QStringLiteral("Currently displayed"), appliedGroup);
  longApplyCurrent_->setObjectName(QStringLiteral("pcApplyCurrent"));
  longApplyCurrent_->setChecked(true);
  longCurrentSel_ = new QComboBox(appliedGroup);
  longCurrentSel_->setObjectName(QStringLiteral("pcSelection"));
  longCurrentSel_->addItems({QStringLiteral("Selected"), QStringLiteral("All")});
  longCurrentSel_->setFixedWidth(94);

  longApplyPart_ = new QCheckBox(QStringLiteral("part list"), appliedGroup);
  longApplyPart_->setObjectName(QStringLiteral("pcApplyPart"));
  longPartSel_ = new QComboBox(appliedGroup);
  longPartSel_->setObjectName(QStringLiteral("pcPartSelection"));
  longPartSel_->addItems({QStringLiteral("Selected"), QStringLiteral("All")});
  longPartSel_->setFixedWidth(94);

  longApplyNest_ = new QCheckBox(QStringLiteral("Nest list:"), appliedGroup);
  longApplyNest_->setObjectName(QStringLiteral("pcApplyNest"));
  longNestSel_ = new QComboBox(appliedGroup);
  longNestSel_->setObjectName(QStringLiteral("pcNestSelection"));
  longNestSel_->addItems({QStringLiteral("Selected"), QStringLiteral("All")});
  longNestSel_->setFixedWidth(94);

  appGrid->addWidget(longApplyCurrent_, 0, 0);
  appGrid->addWidget(longCurrentSel_, 0, 1);
  appGrid->addWidget(longApplyPart_, 1, 0);
  appGrid->addWidget(longPartSel_, 1, 1);
  appGrid->addWidget(longApplyNest_, 2, 0);
  appGrid->addWidget(longNestSel_, 2, 1);

  // Hidden synced pcScope combo so existing PartCorrectionUi test finds "pcScope" cleanly
  longScopeCompat_ = new QComboBox(appliedGroup);
  longScopeCompat_->setObjectName(QStringLiteral("pcScope"));
  longScopeCompat_->addItems({QStringLiteral("Currently displayed"),
                              QStringLiteral("Part list"),
                              QStringLiteral("Nest list")});
  longScopeCompat_->hide();
  connect(longScopeCompat_, &QComboBox::currentIndexChanged, this, [this](int idx) {
    longApplyCurrent_->setChecked(idx == 0);
    longApplyPart_->setChecked(idx == 1);
    longApplyNest_->setChecked(idx == 2);
  });

  cols->addWidget(appliedGroup, 1);

  // Right: "General" matching 20-long-dialog.png
  auto *genGroup = new QGroupBox(QStringLiteral("General"), this);
  auto *genLayout = new QVBoxLayout(genGroup);
  genLayout->setContentsMargins(12, 10, 12, 10);
  genLayout->setSpacing(10);

  genLayout->addWidget(new QLabel(QStringLiteral("Segmentation type:"), genGroup));
  auto *radioRow = new QHBoxLayout;
  longEqual_ = new QRadioButton(QStringLiteral("equal parts"), genGroup);
  longEqual_->setObjectName(QStringLiteral("pcEqualParts"));
  longEqual_->setChecked(true);
  longMax_ = new QRadioButton(QStringLiteral("max length"), genGroup);
  longMax_->setObjectName(QStringLiteral("pcMaxLength"));
  radioRow->addWidget(longEqual_);
  radioRow->addWidget(longMax_);
  radioRow->addStretch(1);
  genLayout->addLayout(radioRow);

  auto *paramGrid = new QGridLayout;
  paramGrid->setHorizontalSpacing(10);
  paramGrid->setVerticalSpacing(10);
  longSegLen_ = millimetres(genGroup, 20.0, -1000.0, 6000.0);
  longSegLen_->setObjectName(QStringLiteral("pcSegmentLength"));
  longTol_ = millimetres(genGroup, 0.1, -1000.0, 6000.0);
  longTol_->setObjectName(QStringLiteral("pcTolerance"));

  // PC-09 G01: <= 0 normalizes to 0.01 mm on editingFinished (Tab / focus-out)
  connect(longSegLen_, &QDoubleSpinBox::editingFinished, this, [this] {
    if (longSegLen_->value() <= 0.0) longSegLen_->setValue(0.01);
  });
  connect(longTol_, &QDoubleSpinBox::editingFinished, this, [this] {
    if (longTol_->value() <= 0.0) longTol_->setValue(0.01);
  });

  paramGrid->addWidget(new QLabel(QStringLiteral("Segment length:"), genGroup), 0, 0);
  paramGrid->addWidget(longSegLen_, 0, 1);
  paramGrid->addWidget(new QLabel(QStringLiteral("Tolerance:"), genGroup), 1, 0);
  paramGrid->addWidget(longTol_, 1, 1);
  genLayout->addLayout(paramGrid);
  cols->addWidget(genGroup, 1);

  body->addLayout(cols);

  // Bottom "prompt" warning box matching 20-long-dialog.png
  auto *promptGroup = new QGroupBox(QStringLiteral("prompt"), this);
  auto *pLayout = new QVBoxLayout(promptGroup);
  pLayout->setContentsMargins(10, 8, 10, 8);
  auto *warning = makeLabel(
      QStringLiteral("This feature may lose the previously set process, please use it with caution!"),
      promptGroup, QStringLiteral("pcProcessLossWarning"));
  warning->setWordWrap(true);
  warning->setStyleSheet(QStringLiteral("color:#111; font: 11px 'Segoe UI';"));
  pLayout->addWidget(warning);
  body->addWidget(promptGroup);

  layout->addLayout(body);
}

void PartCorrectionDialog::buildManualVector(QVBoxLayout *layout) {
  addTubeKitBanner(
      layout, this,
      QStringLiteral("Edit contour vector"),
      QStringLiteral("Edit the normal vector to ensure that the cutting head does not collide"));

  const auto &doc = flow_.controller().doc();
  const CuttingHeadPreset activePreset = resolveActiveCuttingHeadPreset(doc.systemConfig);
  const std::string activeHeadStr = activePreset.name.empty() ? std::string("BC.BM03E.1002") : activePreset.name;
  TubeProfile activeProf = doc.profile;
  ContourVectorProfile initVp;
  const auto srcIt = std::find_if(doc.library.begin(), doc.library.end(),
      [&](const auto &p) { return p.id == flow_.context().partId; });
  if (srcIt != doc.library.end()) {
    activeProf = srcIt->profile;
    if (srcIt->geometry.contourVectors) {
      initVp = *srcIt->geometry.contourVectors;
      initVp.headName = activeHeadStr;
    } else {
      initVp = buildDefaultContourVectorProfile(
          activeProf, activeHeadStr, gLastManualFollowMm, gLastManualAllowanceMm, 20.0);
    }
  } else {
    initVp = buildDefaultContourVectorProfile(
        activeProf, activeHeadStr, gLastManualFollowMm, gLastManualAllowanceMm, 20.0);
  }

  auto *cols = new QHBoxLayout;
  cols->setContentsMargins(10, 4, 10, 0);
  cols->setSpacing(10);

  auto *leftGroup = new QGroupBox(QStringLiteral("Edit contour vector"), this);
  auto *leftLayout = new QVBoxLayout(leftGroup);
  leftLayout->setContentsMargins(6, 8, 6, 6);
  vectorCanvas_ = new ContourVectorCanvas(activeProf, initVp, leftGroup);
  vectorCanvas_->setActiveCuttingHeadPreset(activePreset);
  leftLayout->addWidget(vectorCanvas_, 1);
  cols->addWidget(leftGroup, 3);

  auto *rightCol = new QVBoxLayout;
  rightCol->setSpacing(10);

  auto *headGroup = new QGroupBox(QStringLiteral("Cutting head config"), this);
  auto *headForm = new QGridLayout(headGroup);
  headForm->setContentsMargins(10, 8, 10, 8);
  headForm->setHorizontalSpacing(10);
  headForm->setVerticalSpacing(7);

  headForm->addWidget(new QLabel(QStringLiteral("Cutting head"), headGroup), 0, 0);
  auto *manualHeadLbl = new QLabel(QString::fromStdString(activeHeadStr), headGroup);
  manualHeadLbl->setObjectName(QStringLiteral("pcManualHeadName"));
  headForm->addWidget(manualHeadLbl, 0, 1);

  vecFollowSpin_ = millimetres(headGroup, initVp.followHeightMm, 0.01, 200.0);
  vecFollowSpin_->setObjectName(QStringLiteral("pcFollowHeight"));
  vecAllowanceSpin_ = millimetres(headGroup, initVp.allowanceMm, 0.01, 200.0);
  vecAllowanceSpin_->setObjectName(QStringLiteral("pcHeadAllowance"));

  vecAxialTiltSpin_ = new QDoubleSpinBox(headGroup);
  vecAxialTiltSpin_->setObjectName(QStringLiteral("pcAxialTiltDeg"));
  vecAxialTiltSpin_->setRange(-89.0, 89.0);
  vecAxialTiltSpin_->setDecimals(2);
  vecAxialTiltSpin_->setValue(0.0);
  vecAxialTiltSpin_->setSuffix(QStringLiteral("° (4-axis=0°)"));

  headForm->addWidget(new QLabel(QStringLiteral("Follow height"), headGroup), 1, 0);
  headForm->addWidget(vecFollowSpin_, 1, 1);
  headForm->addWidget(new QLabel(QStringLiteral("Cutting head allowance"), headGroup), 2, 0);
  headForm->addWidget(vecAllowanceSpin_, 2, 1);
  headForm->addWidget(new QLabel(QStringLiteral("Axial tilt X (4-axis lock)"), headGroup), 3, 0);
  headForm->addWidget(vecAxialTiltSpin_, 3, 1);
  rightCol->addWidget(headGroup);

  auto *manualGroup = new QGroupBox(QStringLiteral("Manual adjust"), this);
  auto *manLayout = new QVBoxLayout(manualGroup);
  manLayout->setContentsMargins(10, 8, 10, 8);
  manLayout->setSpacing(7);
  manLayout->addWidget(new QLabel(QStringLiteral("Adjust contour vector: left click to drag node"), manualGroup));
  manLayout->addWidget(new QLabel(QStringLiteral("Add a node: shift+left click"), manualGroup));
  manLayout->addWidget(new QLabel(QStringLiteral("Delete a node: shift+right-click"), manualGroup));
  manLayout->addSpacing(4);

  auto *btnRow = new QHBoxLayout;
  auto *detect = new QPushButton(QStringLiteral("Interference detection"), manualGroup);
  detect->setObjectName(QStringLiteral("pcDetection"));
  detect->setFixedHeight(32);
  auto *restore = new QPushButton(QStringLiteral("Restore default"), manualGroup);
  restore->setObjectName(QStringLiteral("pcRestoreDefault"));
  restore->setFixedHeight(32);
  btnRow->addWidget(detect);
  btnRow->addWidget(restore);
  manLayout->addLayout(btnRow);
  manLayout->addStretch(1);
  rightCol->addWidget(manualGroup, 1);

  cols->addLayout(rightCol, 2);
  layout->addLayout(cols, 1);

  auto syncNumeric = [this] {
    gLastManualFollowMm = vecFollowSpin_->value();
    gLastManualAllowanceMm = vecAllowanceSpin_->value();
    vectorCanvas_->setFollowAndAllowance(vecFollowSpin_->value(), vecAllowanceSpin_->value());
  };
  connect(vecFollowSpin_, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [syncNumeric](double) { syncNumeric(); });
  connect(vecAllowanceSpin_, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [syncNumeric](double) { syncNumeric(); });
  connect(vecAxialTiltSpin_, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this](double deg) {
    vectorCanvas_->setAxialTiltDeg(deg);
    flow_.clearStagedStep();
    if (confirm_) confirm_->setEnabled(false);
    if (auto *msg = findChild<QLabel *>(QStringLiteral("pcCapabilityReason"))) {
      msg->setText(std::abs(deg) >= 1e-9
                       ? QStringLiteral("5-axis axial X-tilt is locked fail-closed on 4-axis XYZA hardware (ADR-001).")
                       : QStringLiteral("Run Interference detection before confirming contour vector."));
    }
  });

  connect(vectorCanvas_, &ContourVectorCanvas::modified, this, [this] {
    if (vectorCanvas_->hasRunFreshDetection()) {
      PartCorrectionStep st;
      st.kind = PartCorrectionOpKind::ManualContourVector;
      st.vectorProfile = vectorCanvas_->vectorProfile();
      flow_.stageStep(st);
    }
  });

  connect(detect, &QPushButton::clicked, this, [this] {
    QString err;
    vectorCanvas_->setFollowAndAllowance(vecFollowSpin_->value(), vecAllowanceSpin_->value());
    vectorCanvas_->setAxialTiltDeg(vecAxialTiltSpin_->value());
    vectorCanvas_->runInterferenceDetection(&err);
    if (!err.isEmpty()) {
      flow_.clearStagedStep();
      if (confirm_) confirm_->setEnabled(false);
      if (auto *msg = findChild<QLabel *>(QStringLiteral("pcCapabilityReason"))) msg->setText(err);
      return;
    }
    PartCorrectionStep st;
    st.kind = PartCorrectionOpKind::ManualContourVector;
    st.vectorProfile = vectorCanvas_->vectorProfile();
    flow_.stageStep(st);
    if (confirm_) confirm_->setEnabled(true);
    if (auto *msg = findChild<QLabel *>(QStringLiteral("pcCapabilityReason"))) msg->clear();
  });

  connect(restore, &QPushButton::clicked, this, [this, activeProf] {
    vecAxialTiltSpin_->setValue(0.0);
    vectorCanvas_->restoreDefault(activeProf);
    PartCorrectionStep st;
    st.kind = PartCorrectionOpKind::ManualContourVector;
    st.vectorProfile = vectorCanvas_->vectorProfile();
    flow_.stageStep(st);
    if (confirm_) confirm_->setEnabled(true);
    if (auto *msg = findChild<QLabel *>(QStringLiteral("pcCapabilityReason"))) msg->clear();
  });
}

void PartCorrectionDialog::buildGeneric(QVBoxLayout *layout) {
  auto *box = new QVBoxLayout;
  box->setContentsMargins(14, 12, 14, 6);
  box->addWidget(makeLabel(QStringLiteral("Part correction"), this));
  layout->addLayout(box);
}

void PartCorrectionDialog::addCapabilityReason(QVBoxLayout *layout) {
  const auto reason = flow_.availability().reason;
  auto *wrap = new QHBoxLayout;
  wrap->setContentsMargins(14, 0, 14, 0);
  auto *message = makeLabel(reason, this, QStringLiteral("pcCapabilityReason"));
  message->setWordWrap(true);
  message->setStyleSheet(QStringLiteral("color:#7d3f00; font: 11px 'Segoe UI';"));
  if (operation_ == PartCorrectionOperation::SplitLongHole) message->hide();
  wrap->addWidget(message);
  layout->addLayout(wrap);
}

void PartCorrectionDialog::addFooter(QVBoxLayout *layout) {
  auto *sep = new QFrame(this);
  sep->setFrameShape(QFrame::HLine);
  sep->setStyleSheet(QStringLiteral("color:#d0d0d0;"));
  layout->addWidget(sep);

  auto *footer = new QHBoxLayout;
  footer->setContentsMargins(14, 2, 14, 0);
  footer->addStretch(1);
  confirm_ = new QPushButton(QStringLiteral("Confirm"), this);
  confirm_->setObjectName(QStringLiteral("pcConfirm"));
  confirm_->setFixedSize(96, 30);
  confirm_->setEnabled(flow_.availability().enabled);
  auto *cancel = new QPushButton(QStringLiteral("Cancel"), this);
  cancel->setObjectName(QStringLiteral("pcCancel"));
  cancel->setFixedSize(96, 30);
  footer->addWidget(confirm_);
  footer->addWidget(cancel);
  layout->addLayout(footer);

  connect(confirm_, &QPushButton::clicked, this, [this] {
    if (operation_ == PartCorrectionOperation::DrawText) {
      if (!drawText_ || drawText_->text().trimmed().isEmpty()) return;
      DrawTextPlacementDraft draft;
      draft.fontFamily = drawFont_ ? drawFont_->currentText() : QStringLiteral("Arial");
      draft.text = drawText_->text().trimmed();
      draft.heightMm = drawHeight_ ? std::max(1.0, drawHeight_->value()) : 20.0;
      draft.layerId = (drawLayer_ ? drawLayer_->currentData().toString() : QString::fromStdString(layerId(1))).toStdString();
      draft.rotate90 = drawRotate90_ && drawRotate90_->isChecked();
      draft.disruptText = drawDisrupt_ && drawDisrupt_->isChecked();
      emit drawTextPlacementRequested(draft);
      accept();
      return;
    }
    if (operation_ == PartCorrectionOperation::SplitLongHole) {
      DocumentController::SplitLongHoleScopeRequest req;
      req.applyCurrentDisplayed = longApplyCurrent_ && longApplyCurrent_->isChecked();
      req.currentAll = longCurrentSel_ && longCurrentSel_->currentIndex() == 1;
      req.applyPartList = longApplyPart_ && longApplyPart_->isChecked();
      req.partListAll = longPartSel_ && longPartSel_->currentIndex() == 1;
      req.checkedPartIds = extCheckedParts_;
      req.applyNestList = longApplyNest_ && longApplyNest_->isChecked();
      req.nestListAll = longNestSel_ && longNestSel_->currentIndex() == 1;
      req.checkedResultIds = extCheckedResults_;
      req.selectedResultContourKeys = extSelectedResultContours_;
      req.equalParts = !longMax_ || !longMax_->isChecked();
      req.segmentLengthMm = longSegLen_ ? std::max(0.01, longSegLen_->value()) : 20.0;
      req.toleranceMm = longTol_ ? std::max(0.01, longTol_->value()) : 0.1;
      QString error;
      bool noOp = false;
      if (flow_.controller().applySplitLongHoleScopes(req, &error, &noOp)) {
        emit splitLongHoleCommitted(noOp);
        flow_.cancel();
        accept();
      } else if (!error.isEmpty()) {
        if (auto *msg = findChild<QLabel *>(QStringLiteral("pcCapabilityReason"))) {
          msg->setText(error);
          msg->show();
        }
      }
      return;
    }
    if (operation_ == PartCorrectionOperation::ManualContourVector && vectorCanvas_) {
      gLastManualFollowMm = vecFollowSpin_ ? vecFollowSpin_->value() : 1.0;
      gLastManualAllowanceMm = vecAllowanceSpin_ ? vecAllowanceSpin_->value() : 1.0;
      PartCorrectionStep st;
      st.kind = PartCorrectionOpKind::ManualContourVector;
      st.vectorProfile = vectorCanvas_->vectorProfile();
      flow_.stageStep(st);
    }
    QString error;
    if (flow_.commit(&error)) {
      accept();
    } else if (!error.isEmpty()) {
      if (auto *message = findChild<QLabel *>(QStringLiteral("pcCapabilityReason"))) {
        message->setText(error);
        message->show();
      }
    }
  });
  connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
}

// ============================================================================
// Preserved SelectionStrip & Palette classes (100% compatible with R01 tests)
// ============================================================================
PartCorrectionSelectionStrip::PartCorrectionSelectionStrip(QWidget *parent) : QWidget(parent) {
  setObjectName(QStringLiteral("partCorrectionSelectionStrip"));
  setStyleSheet(QStringLiteral("QWidget#partCorrectionSelectionStrip { background:rgba(24,32,44,218); border:1px solid #64748b; border-radius:4px; } QLabel { color:#f8fafc; font:11px 'Segoe UI'; }"));
  auto *layout = new QHBoxLayout(this);
  layout->setContentsMargins(8, 3, 8, 3);
  hint_ = new QLabel(QStringLiteral("Select points or curves, then Finish"), this);
  hint_->setObjectName(QStringLiteral("pcSelectionHint"));
  layout->addWidget(hint_);
  layout->addStretch(1);
  auto *finish = new QPushButton(QStringLiteral("Finish"), this);
  finish->setObjectName(QStringLiteral("pcFinish"));
  auto *cancel = new QPushButton(QStringLiteral("Cancel"), this);
  cancel->setObjectName(QStringLiteral("pcCancelSelection"));
  layout->addWidget(finish);
  layout->addWidget(cancel);
  connect(finish, &QPushButton::clicked, this, &PartCorrectionSelectionStrip::finished);
  connect(cancel, &QPushButton::clicked, this, &PartCorrectionSelectionStrip::cancelled);
}

void PartCorrectionSelectionStrip::setPromptText(const QString &text) {
  if (hint_) hint_->setText(text);
}

PartCorrectionPalette::PartCorrectionPalette(QWidget *parent) : QWidget(parent) {
  setObjectName(QStringLiteral("partCorrectionPalette"));
  setWindowTitle(QStringLiteral("Form_ManualOperateNestPart"));
  setWindowFlags(Qt::Tool | Qt::WindowStaysOnTopHint);
  setFixedSize(270, 132);
  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(8, 7, 8, 7);
  auto *reason = makeLabel(QStringLiteral("Preview only — geometry producer unavailable"), this, QStringLiteral("pcPaletteReason"));
  reason->setWordWrap(true);
  reason->setStyleSheet(QStringLiteral("color:#7d3f00;"));
  root->addWidget(reason);
  auto *row = new QHBoxLayout;
  auto addRow = [this, row](const QString &text, const QString &name) {
    auto *button = new QPushButton(text, this);
    button->setObjectName(name);
    button->setEnabled(false);
    row->addWidget(button);
    return button;
  };
  addRow(QStringLiteral("←"), QStringLiteral("pcRotateLeft"));
  addRow(QStringLiteral("→"), QStringLiteral("pcRotateRight"));
  addRow(QStringLiteral("✕"), QStringLiteral("pcDeleteSection"));
  root->addLayout(row);
  auto *rotate = new QHBoxLayout;
  auto addRotate = [this, rotate](const QString &text, const QString &name) {
    auto *button = new QPushButton(text, this);
    button->setObjectName(name);
    button->setEnabled(false);
    rotate->addWidget(button);
    return button;
  };
  addRotate(QStringLiteral("↺"), QStringLiteral("pcRotateCcw"));
  addRotate(QStringLiteral("↻"), QStringLiteral("pcRotateCw"));
  addRotate(QStringLiteral("⟳"), QStringLiteral("pcReRotate"));
  root->addLayout(rotate);
  auto *close = new QPushButton(QStringLiteral("Close"), this);
  close->setObjectName(QStringLiteral("pcPaletteClose"));
  root->addWidget(close, 0, Qt::AlignRight);
  connect(close, &QPushButton::clicked, this, [this] {
    emit cancelled();
    this->close();
  });
}

} // namespace ltc
