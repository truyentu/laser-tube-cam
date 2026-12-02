#include "LayerDialogs.h"
#include "../DocumentController.h"
#include <core/result_workflow.h>
#include <core/cam_surface.h>
#include <core/tube_profile.h>
#include <QColor>
#include <QComboBox>
#include <QCheckBox>
#include <QStyledItemDelegate>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QFrame>
#include <QGroupBox>
#include <QFontMetrics>
#include <QGraphicsEffect>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPalette>
#include <QPushButton>
#include <QRadioButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QTableWidget>
#include <QHeaderView>
#include <QListWidget>
#include <QtMath>
#include <cmath>
#include <unordered_map>
#include <vector>

namespace ltc {
// The catalogue and footer remain fixed while this live field surface owns
// scrolling. Horizontal anchors preserve the reviewed 1.2:1 and three-column
// grids when the native scrollbar consumes viewport width.
class ProjectLayerFields final : public QWidget {
public:
  void track(QWidget *widget, qreal left = 0, qreal span = 1) {
    const auto bounds = widget->geometry().translated(-239, -103);
    fields_.push_back({widget, bounds, left, span});
    layoutFields();
  }
  void setVertical(QWidget *widget, int top, int height) {
    for (auto &field : fields_)
      if (field.widget == widget) {
        field.bounds.setY(top - 103);
        field.bounds.setHeight(height);
        break;
      }
    layoutFields();
  }
  void fitRight(QWidget *widget, int right, int top) {
    widget->adjustSize();
    for (auto &field : fields_)
      if (field.widget == widget) {
        field.bounds = QRect(QPoint(right - widget->width() - 239, top - 103), widget->size());
        break;
      }
    layoutFields();
  }
protected:
  void resizeEvent(QResizeEvent *event) override {
    QWidget::resizeEvent(event);
    layoutFields();
  }
private:
  struct Field { QWidget *widget; QRect bounds; qreal left, span; };
  std::vector<Field> fields_;
  void layoutFields() {
    const int delta = width() - 744;
    for (const auto &field : fields_) {
      auto rect = field.bounds;
      const int left = qRound(delta * field.left);
      rect.translate(left, 0);
      rect.setWidth(rect.width() + qRound(delta * (field.left + field.span)) - left);
      field.widget->setGeometry(rect);
    }
  }
};
namespace {
class EditorScrollBar final : public QScrollBar {
public:
  explicit EditorScrollBar(QWidget *parent) : QScrollBar(Qt::Vertical, parent) {}
protected:
  void paintEvent(QPaintEvent *event) override {
    QScrollBar::paintEvent(event);
    QPainter p(this);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#8b8b8b"));
    const qreal x = width() / 2.;
    p.drawPolygon(QPolygonF({{x-4,10},{x+5,10},{x+.5,5}}));
    p.drawPolygon(QPolygonF({{x-4,height()-12.},{x+5,height()-12.},{x+.5,height()-7.}}));
  }
};
// Small captions use grayscale coverage; the approved large title uses LCD
// coverage on its opaque header background. Keep both choices local to these
// live widgets rather than changing Windows settings or the inherited shell.
class DialogRasterEffect final : public QGraphicsEffect {
public:
  explicit DialogRasterEffect(QObject *owner, bool opaqueHeader = false,
                              QPointF origin = {})
      : QGraphicsEffect(owner), opaqueHeader_(opaqueHeader), origin_(origin) {}

protected:
  void draw(QPainter *painter) override {
    const auto bounds = sourceBoundingRect(Qt::LogicalCoordinates).toAlignedRect();
    if (bounds.isEmpty())
      return;
    const auto dpr = painter->device()->devicePixelRatioF();
    QImage surface(QSize(qCeil(bounds.width() * dpr),
                         qCeil(bounds.height() * dpr)),
                   opaqueHeader_ ? QImage::Format_RGB32
                                 : QImage::Format_RGBA8888_Premultiplied);
    surface.setDevicePixelRatio(dpr);
    surface.fill(opaqueHeader_ ? QColor("#eef3f6") : QColor(Qt::transparent));
    QPainter sourcePainter(&surface);
    sourcePainter.translate(-bounds.topLeft() + origin_);
    drawSource(&sourcePainter);
    sourcePainter.end();
    painter->drawImage(bounds.topLeft(), surface);
  }

private:
  bool opaqueHeader_;
  QPointF origin_;
};

QString text(const std::string &s) { return QString::fromStdString(s); }
QString validationText(const LayerError &error) {
  auto message = text(error.what());
  if (error.field == "name")
    message.replace("1-40", QStringLiteral("1\u201340"));
  return message;
}
QLabel *label(QWidget *p, const QString &text, QRect r,
              const QString &style = {}) {
  auto *l = new QLabel(text, p);
  // QSS supplies the reviewed padding. QLabel's automatic framed-text indent
  // otherwise adds another half-character inside notices and role badges.
  l->setIndent(0);
  l->setGeometry(r);
  if (!style.isEmpty())
    l->setStyleSheet(style);
  return l;
}
QLineEdit *input(QWidget *p, const char *name, QRect r) {
  auto *e = new QLineEdit(p);
  e->setObjectName(name);
  e->setGeometry(r);
  // Browser placeholder gray is independent of the normal input foreground.
  auto palette = e->palette();
  palette.setColor(QPalette::Active, QPalette::PlaceholderText, QColor("#757575"));
  palette.setColor(QPalette::Inactive, QPalette::PlaceholderText, QColor("#757575"));
  palette.setColor(QPalette::Disabled, QPalette::PlaceholderText, QColor("#b7b8b8"));
  e->setPalette(palette);
  return e;
}
QFrame *rule(QWidget *p, QRect r) {
  auto *f = new QFrame(p);
  f->setGeometry(r);
  f->setStyleSheet("background:#d5dfe5;");
  return f;
}
QString intentName(LayerIntent intent) {
  return intent == LayerIntent::Cut ? "Cut" : "Mark / Engrave";
}
const QString muted = "font-size:10px;color:#728995;";
const QString notice = "background:#faf1de;border:1px solid "
                       "#ebdbb7;color:#8a6b32;padding:8px 10px;font-size:11px;";
} // namespace
LayerDialog::LayerDialog(QWidget *owner, const QString &objectName,
                         const QString &eyebrow, const QString &title,
                         QSize size)
    : QDialog(owner, Qt::Dialog | Qt::FramelessWindowHint) {
  setObjectName(objectName);
  setWindowTitle(title);
  setWindowModality(Qt::WindowModal);
  setFixedSize(size);
  QFont font("Segoe UI");
  font.setPixelSize(12);
  // Preserve fractional horizontal advances while hinting vertical strokes at
  // small pixel sizes, as verified against the approved browser text.
  font.setHintingPreference(QFont::PreferVerticalHinting);
  font.setStyleStrategy(QFont::StyleStrategy(QFont::PreferAntialias | QFont::NoSubpixelAntialias));
  setFont(font);
  setGraphicsEffect(new DialogRasterEffect(this));
  setStyleSheet(
      "QDialog {background:#f8fafb;border:1px solid #7d919f;color:#253340;}"
      "QLabel {background:transparent;border:0;color:#3b5364;font:12px 'Segoe "
      "UI';}"
      "QLineEdit,QComboBox {background:white;color:#253c4c;border:1px solid "
      "#acbdc9;border-radius:3px;padding:5px 8px;font:12px 'Segoe UI';}"
      // QLineEdit keeps a two-pixel internal text inset in addition to QSS
      // padding. Compensate locally to match the reviewed browser input origin.
      "QLineEdit {padding-left:6px;}"
      "QLineEdit:focus,QComboBox:focus {border:1px solid #237cb1;}"
      "QLineEdit:disabled,QComboBox:disabled "
      // Approved HTML applies opacity .5 over #f8fafb to the whole input.
      "{background:#f3f5f6;color:#c2c9cd;border-color:#d2dce2;}"
      "QPushButton {border:1px solid "
      "#adb9c2;background:white;color:#253340;border-radius:3px;font:11px "
      "'Segoe UI';padding:6px;}"
      "QPushButton:hover {background:#e5f0f7;border-color:#6495b5;}"
      "QPushButton:disabled {color:#8a9da8;}"
      "QPushButton[primary=true] "
      "{background:#246e98;border-color:#246e98;color:white;}"
      "QPushButton[primary=true]:disabled "
      "{background:#8bb1c7;border-color:#8bb1c7;color:#f6f9fa;}"
      "QComboBox::drop-down {border:0;width:16px;background:transparent;}"
      // The frozen HTML does not inherit the input font for select elements:
      // its computed native select font is Arial 13.333px (10pt at DPR1/96dpi).
      "QComboBox {padding-left:12px;font:10pt Arial;}"
      "QComboBox::down-arrow {image:url(:/icons/layer-chevron.png);width:10px;height:8px;}"
      "QComboBox::down-arrow:disabled {image:url(:/icons/layer-chevron-disabled.png);}"
      "QRadioButton::indicator {width:13px;height:13px;border:0;position:relative;top:-1px;image:url(:/icons/layer-radio-unchecked.png);}"
      "QRadioButton::indicator:checked {image:url(:/icons/layer-radio-checked.png);}"
      "QRadioButton {spacing:8px;font:12px 'Segoe "
      "UI';color:#3b5364;background:transparent;}"
      "QGroupBox {border:1px solid #cad6df;font:11px 'Segoe "
      "UI';color:#728997;margin-top:6px;}"
      "QGroupBox::title {subcontrol-origin:margin;left:13px;padding:0 5px;}"
      "QLineEdit[invalid=true] {border-color:#bd5960;}");
  auto *header = new QWidget(this);
  header->setObjectName("dialogHeader");
  header->setGeometry(1, 1, width() - 2, 66);
  header->setStyleSheet(
      "QWidget#dialogHeader {background:#eef3f6;border-bottom:1px solid "
      "#cad4db;}");
  label(header, eyebrow, {20, size.width()==646 ? 11 : 10, 500, 14},
        "font-size:9px;letter-spacing:1.1px;color:#658297;");
  auto *titleLabel = label(header, title, {20, 27, width() - 100, 29},
                          "font-size:20px;font-weight:600;color:#253340;");
  titleLabel->setObjectName("layerDialogTitle");
  // R02's centered browser dialogs have different fractional origins. An
  // isolated two-title probe verified these local text origins at DPR1;
  // do not translate the dialog bounds, controls or inherited workspace.
  titleLabel->setGraphicsEffect(new DialogRasterEffect(
      titleLabel, true, size.width()==646 ? QPointF(.25,0) : QPointF(0,-1)));
  auto *close = new QPushButton(QStringLiteral("\u00d7"), header);
  close->setObjectName("layerClose");
  close->setGeometry(width() - 51, 17, 30, 33);
  close->setStyleSheet(
      "border:0;background:transparent;font-size:24px;color:#647b8b;");
  connect(close, &QPushButton::clicked, this, &QDialog::reject);
  auto *footer = new QWidget(this);
  footer->setObjectName("dialogFooter");
  footer->setGeometry(1, height() - 59, width() - 2, 58);
  footer->setStyleSheet("QWidget#dialogFooter "
                        "{background:#eef3f6;border-top:1px solid #c9d4dc;}");
  footer_ = label(footer, "Changes are staged until Apply.",
                  {20, 13, width() - 235, 32}, "font-size:11px;color:#758895;");
  cancel_ = new QPushButton("Cancel", footer);
  cancel_->setGeometry(width() - 187, 13, 65, 32);
  apply_ = new QPushButton("Apply", footer);
  apply_->setProperty("primary", true);
  apply_->setGeometry(width() - 112, 13, 90, 32);
  close->setAutoDefault(false);
  cancel_->setAutoDefault(false);
  apply_->setDefault(true);
  connect(cancel_, &QPushButton::clicked, this, &QDialog::reject);
  if (owner) {
    auto *shade = new QWidget(owner);
    shade->setObjectName("processModalShade");
    shade->setGeometry(0, 27, owner->width(), owner->height() - 50);
    shade->setStyleSheet("background:rgba(20,35,49,102);");
    shade->show();
    shade->raise();
    connect(this, &QDialog::finished, shade, &QWidget::hide);
    connect(this, &QObject::destroyed, shade, &QObject::deleteLater);
    move(owner->mapToGlobal(
        QPoint((owner->width() - width()) / 2,
               27 + (owner->height() - 50 - height() + 1) / 2)));
  }
}
ProjectLayersDialog::ProjectLayersDialog(DocumentController &controller,
                                         QWidget *owner)
    : LayerDialog(owner, "projectLayersDialog", "PROJECT SETTINGS",
                  "Project layers", {984, 665}),
      controller_(controller), draft_(controller.beginLayerEdit()) {
  cancel_->setObjectName("layerCancel");
  apply_->setObjectName("layerApply");
  auto *units = new QWidget(this);
  units->setObjectName("projectUnits");
  units->setGeometry(1, 67, 982, 36);
  units->setStyleSheet("background:white;border-bottom:1px solid #d2dce2;");
  const QString unitStyle="font-size:11px;color:#234b80;border:0;";
  label(units,"Length:",{20,4,40,26},unitStyle);label(units,"mm",{66,4,30,26},unitStyle+"font-weight:700;");
  label(units,"Angle:",{118,4,38,26},unitStyle);label(units,"deg",{158,4,32,26},unitStyle+"font-weight:700;");
  label(units,"Language:",{210,4,55,26},unitStyle);label(units,"English (en-US)",{268,4,130,26},unitStyle+"font-weight:700;");
  rule(units,{102,11,1,13});rule(units,{194,11,1,13});
  label(units, "Fixed in V1", {885, 4, 77, 26},
        "font-size:11px;color:#81909b;border:0;")
      ->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  auto *list = new QWidget(this);
  list->setObjectName("layerCatalogue");
  list->setGeometry(1, 103, 238, 503);
  list->setStyleSheet("QWidget#layerCatalogue "
                      "{background:#eef2f5;border-right:1px solid #c8d2d9;}");
  label(list, "8 project layers", {14, 11, 200, 18},
        "font-size:12px;font-weight:600;color:#253340;");
  label(list, "Fixed catalogue", {14, 29, 200, 16},
        "font-size:9px;color:#7e8c97;");
  for (int i = 0; i < 8; ++i) {
    auto *b = new QPushButton(list);
    rows_[i] = b;
    b->setObjectName(QString("layerRow%1").arg(i + 1));
    b->setGeometry(10, 53 + i * 40, 217, 36);
    b->setAutoDefault(false);
    rowColors_[i] = label(b, "", {10, 11, 14, 14});
    label(b,QString("L%1").arg(i+1),{33,0,24,36},"font-size:12px;font-weight:700;color:#253340;")->setAttribute(Qt::WA_TransparentForMouseEvents);
    rowNames_[i]=label(b,"",{56,0,137,36},"font-size:12px;color:#253340;");rowNames_[i]->setTextFormat(Qt::PlainText);rowNames_[i]->setAttribute(Qt::WA_TransparentForMouseEvents);
    if(i==0 || i==7)label(b,QStringLiteral("\u25c6"),{198,0,14,36},"font-size:9px;color:#5e7a8d;")->setAttribute(Qt::WA_TransparentForMouseEvents);
    connect(b, &QPushButton::clicked, this, [this, i] {
      storeRow();
      error_->hide();
      loadRow(i);
    });
  }
  label(list, "Names and colors are labels.\nAssignments use stable layer IDs.",
        {15, 376, 213, 40}, muted);
  scroll_ = new QScrollArea(this);
  scroll_->setObjectName("layerFieldsScroll");
  scroll_->setGeometry(239, 103, 744, 503);
  scroll_->setFrameShape(QFrame::NoFrame);
  scroll_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  scroll_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  scroll_->setWidgetResizable(true);
  scroll_->setVerticalScrollBar(new EditorScrollBar(scroll_));
  scroll_->setStyleSheet(
      "QScrollArea {border:0;background:#f8fafb;} QScrollBar:vertical "
      "{width:15px;background:white;margin:18px 3px 17px 3px;} "
      "QScrollBar::handle:vertical {background:#8b8b8b;border-radius:4px;min-height:20px;} "
      "QScrollBar::add-line:vertical {height:17px;subcontrol-position:bottom;subcontrol-origin:margin;background:white;border:0;} "
      "QScrollBar::sub-line:vertical {height:17px;subcontrol-position:top;subcontrol-origin:margin;background:white;border:0;} "
      "QScrollBar::up-arrow:vertical,QScrollBar::down-arrow:vertical {width:8px;height:4px;} "
      "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical {background:transparent;}");
  // A scroll area's viewport fills from its palette; the dialog's QSS
  // background does not paint the custom field surface for it.
  auto fieldPalette = scroll_->viewport()->palette();
  fieldPalette.setColor(QPalette::Window, QColor("#f8fafb"));
  scroll_->viewport()->setPalette(fieldPalette);
  fields_ = new ProjectLayerFields;
  fields_->setObjectName("layerFields");
  fields_->setPalette(fieldPalette);
  fields_->setAutoFillBackground(true);
  fields_->resize(744, 503);
  scroll_->setWidget(fields_);
  auto fieldLabel = [this](const QString &text, QRect rect, const QString &style = {},
                           qreal left = 0, qreal span = 1) {
    auto *widget = label(fields_, text, rect, style);
    fields_->track(widget, left, span);
    return widget;
  };
  auto fieldInput = [this](const char *name, QRect rect, qreal left, qreal span) {
    auto *widget = input(fields_, name, rect);
    fields_->track(widget, left, span);
    return widget;
  };
  heading_ =
      fieldLabel("", {261, 118, 440, 22}, "font-size:14px;font-weight:600;color:#253340;", 0, 0);
  role_ = fieldLabel("", {750, 120, 211, 22},
                "font-size:10px;color:#38677f;background:#e3edf4;border:1px "
                "solid #c1d4e0;border-radius:3px;padding:3px 7px;", 1, 0);
  role_->setObjectName("layerRole");
  role_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  fieldLabel("Name", {261, 151, 371, 19}, {}, 0, 6./11);
  fieldLabel("Color <span style='font-size:11px;color:#72808a'>#RRGGBB</span>",
        {651, 151, 310, 19}, {}, 6./11, 5./11);
  name_ = fieldInput("layerName", {261, 174, 372, 32}, 0, 6./11);
  colorPreview_ = fieldLabel("", {651, 176, 32, 30}, {}, 6./11, 0);
  color_ = fieldInput("layerColor", {691, 175, 270, 32}, 6./11, 5./11);
  fieldLabel("Process intent", {261, 218, 370, 19}, {}, 0, 6./11);
  intent_ = new QComboBox(fields_);
  intent_->setObjectName("layerIntent");
  intent_->addItems({"Cut", "Mark / Engrave"});
  intent_->setGeometry(261, 241, 372, 32);
  fields_->track(intent_, 0, 6./11);
  roleDescription_ = fieldLabel("", {651, 225, 310, 42}, muted, 6./11, 5./11);
  roleDescription_->setWordWrap(true);
  fields_->track(rule(fields_, {261, 289, 700, 1}));
  fieldLabel("Preview suggestions", {261, 302, 400, 23},
        "font-size:14px;font-weight:600;color:#253340;", 0, 0);
  fieldLabel(QStringLiteral("Optional \u00b7 CAM preview only"), {781, 305, 180, 22},
        "font-size:10px;color:#728995;", 1, 0)
      ->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  fieldLabel("Blank means Not set. Actual machine recipes belong to Machine.",
        {261, 324, 700, 22}, "font-size:11px;color:#72808a;");
  fieldLabel("Feedrate", {261, 353, 130, 20}, {}, 0, 0);
  const QString unitCaption = "font-size:11px;color:#7a8e9c;";
  fieldLabel("mm/min", {417, 353, 68, 20}, unitCaption, 1./3, 0)
      ->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  fieldLabel("Power", {499, 353, 130, 20}, {}, 1./3, 0);
  fieldLabel("W", {680, 353, 44, 20}, unitCaption, 2./3, 0)
      ->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  fieldLabel("Pierce time", {737, 353, 160, 20}, {}, 2./3, 0);
  fieldLabel("ms", {915, 353, 46, 20}, unitCaption, 1, 0)
      ->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  feed_ = fieldInput("layerFeed", {261, 376, 224, 32}, 0, 1./3);
  power_ = fieldInput("layerPower", {499, 376, 224, 32}, 1./3, 1./3);
  pierce_ = fieldInput("layerPierce", {737, 376, 224, 32}, 2./3, 1./3);
  for (auto *e : {feed_, power_, pierce_})
    e->setPlaceholderText("Not set");
  pierceNote_ = fieldLabel(QStringLiteral("Not applicable \u2014 no pierce."), {261, 411, 700, 20},
                      "font-size:11px;color:#72808a;");
  readiness_ = fieldLabel("", {261, 417, 700, 33}, notice);
  readiness_->setObjectName("layerReadiness");
  error_ = fieldLabel("", {261, 459, 700, 32},
                 "font-size:12px;color:#a12f35;background:#fff0f0;border-left:"
                 "3px solid #bd5960;padding:8px 10px;");
  error_->setObjectName("layerError");
  error_->hide();
  impact_ = fieldLabel("", {261, 463, 700, 75});
  impact_->setObjectName("layerImpact");
  impact_->setStyleSheet("font-size:11px;color:#253340;");
  impactRule_ = rule(fields_, {261, 463, 700, 1});
  fields_->track(impactRule_);
  impact_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
  intentNotice_ = fieldLabel(
      "Intent changed: all staged suggestions for this layer were cleared.",
      {261, 480, 700, 37},
      "background:#eef4f8;border:1px solid #d0dfe8;color:#456b82;padding:8px "
      "11px;font-size:11px;");
  intentNotice_->hide();
  connect(intent_, &QComboBox::currentIndexChanged, this, [this](int index) {
    if (loading_)
      return;
    storeRow();
    setLayerIntent(draft_, static_cast<size_t>(row_),
                   index == 0 ? LayerIntent::Cut : LayerIntent::Engrave);
    intentChanged_.insert(row_);
    loadRow(row_);
  });
  for (auto *e : {name_, color_, feed_, power_, pierce_})
    connect(e, &QLineEdit::textChanged, this, [this] {
      if (!loading_) {
        storeRow();
        refresh();
      }
    });
  connect(apply_, &QPushButton::clicked, this, [this] { commit(); });
  connect(&controller_, &DocumentController::selectionChanged, this,
          [this] { refresh(); });
  connect(&controller_, &DocumentController::layersChanged, this,
          [this] { refresh(); });
  connect(&controller_, &DocumentController::generateStarted, this,
          [this] { refresh(); });
  // QScrollArea's local stylesheet resets inherited rendering preferences on
  // descendants. Retain their QSS family/size/weight while restoring the same
  // raster strategy used by the live dialog captions and fields before scrolling.
  for (auto *widget : fields_->findChildren<QWidget *>()) {
    widget->ensurePolished();
    auto font = widget->font();
    font.setHintingPreference(this->font().hintingPreference());
    font.setStyleStrategy(this->font().styleStrategy());
    widget->setFont(font);
  }
  loadRow(1);
}
void ProjectLayersDialog::storeRow() {
  if (loading_)
    return;
  auto &r = draft_.layers[row_];
  r.name = name_->text().toStdString();
  r.color = color_->text().toStdString();
  r.feed = feed_->text().toStdString();
  r.power = power_->text().toStdString();
  r.pierce = pierce_->text().toStdString();
}
void ProjectLayersDialog::loadRow(int row) {
  loading_ = true;
  row_ = row;
  const auto &r = draft_.layers[row];
  name_->setText(text(r.name));
  color_->setText(text(r.color));
  feed_->setText(text(r.feed));
  power_->setText(text(r.power));
  pierce_->setText(text(r.pierce));
  intent_->setCurrentIndex(r.intent == LayerIntent::Cut ? 0 : 1);
  intent_->setEnabled(row != 0 && row != 7);
  pierce_->setEnabled(r.intent == LayerIntent::Cut);
  role_->setText(row == 0   ? "Default Cut"
                 : row == 7 ? "Default Mark / Engrave"
                            : "Editable intent");
  fields_->fitRight(role_, 961, 119);
  roleDescription_->setText(
      row == 0 || row == 7
          ? "Protected role: intent stays fixed after rename."
          : "Changing intent clears staged suggestions for this layer.");
  loading_ = false;
  refresh();
}
void ProjectLayersDialog::refresh() {
  const auto &r = draft_.layers[row_];
  heading_->setText(QStringLiteral("L%1 \u00b7 %2")
                        .arg(row_ + 1)
                        .arg(r.name.empty() ? "Untitled" : text(r.name)));
  for (int i = 0; i < 8; ++i) {
    rows_[i]->setText("");
    rowNames_[i]->setText(QFontMetrics(rowNames_[i]->font()).elidedText(draft_.layers[i].name.empty()?"Untitled":text(draft_.layers[i].name),Qt::ElideRight,137));
    rows_[i]->setStyleSheet(
        QString("QPushButton {padding:0;border:1px solid "
                "%1;background:%2;font-size:12px;}")
            .arg(i == row_ ? "#699abc" : "transparent",
                 i == row_ ? "#dcecf7" : "#f7f9fa"));
    const QColor c(text(draft_.layers[i].color));
    rowColors_[i]->setStyleSheet(
        "background:" + (c.isValid() ? c.name() : QString("#ffffff")) +
        ";border:1px solid #83939d;");
  }
  const QColor c(text(r.color));
  colorPreview_->setStyleSheet(
      "background:" + (c.isValid() ? c.name() : QString("#ffffff")) +
      ";border:1px solid #a0b0bb;");
  const bool engrave = r.intent == LayerIntent::Engrave;
  // The reviewed intent-change state exposes the real vertical scrollbar;
  // short/default and invalid states keep the clean shell without an empty bar.
  scroll_->setVerticalScrollBarPolicy(
      intentChanged_.contains(row_) ? Qt::ScrollBarAlwaysOn : Qt::ScrollBarAsNeeded);
  pierceNote_->setVisible(engrave);
  fields_->setVertical(readiness_, engrave ? 438 : 417, 33);
  intentNotice_->setVisible(intentChanged_.contains(row_));
  fields_->setVertical(intentNotice_, engrave ? 480 : 459, 37);
  ProjectLayer staged = controller_.layerProject().layers[row_];
  staged.intent = r.intent;
  // Readiness is capability-gated even when all staged fields are present.
  staged.suggested.feedMmMin =
      r.feed.empty() ? std::nullopt : std::optional<double>(1);
  staged.suggested.powerW =
      r.power.empty() ? std::nullopt : std::optional<double>(1);
  staged.suggested.pierceMs =
      r.pierce.empty() ? std::nullopt : std::optional<double>(0);
  readiness_->setText(text(layerReadiness(staged)).replace(
      " - ", QStringLiteral(" \u00b7 ")));
  for (auto *e : {name_, color_, feed_, power_, pierce_}) {
    e->setProperty("invalid", false);
    e->setStyleSheet("");
  }
  try {
    const auto impact = previewLayers(controller_.layerProject(),
                                      controller_.layerWorkspace(), draft_);
    apply_->setEnabled(impact.changed > 0);
    apply_->setText(impact.changed ? "Apply" : "No changes");
    if (error_->isVisible())
      error_->hide();
    const int impactY=intentChanged_.contains(row_)?(engrave?530:509):(engrave?484:463);
    fields_->setVertical(impactRule_, impactY, 1);
    fields_->setVertical(impact_, impactY + 10, 64);
    // R02's intent state has 506px of content in a 503px viewport.
    fields_->setMinimumHeight(impactY - 24);
    impact_->setText(
        QStringLiteral("<div style='line-height:17px'> <b>Before "
                "Apply</b><br>%1 changed layer(s) \u00b7 %2 affected part(s) \u00b7 %3 "
                "result(s), %4 locked%5<br><span "
                "style='font-size:10px;color:#7f8e98'>Name/color changes "
                "refresh labels. Process edits keep affected results and mark "
                "them stale.</span></div>")
            .arg(impact.changed)
            .arg(impact.parts)
            .arg(impact.results)
            .arg(impact.locked)
            .arg(impact.results ? QStringLiteral(" \u2014 will be stale") : QString()));
  } catch (const LayerError &e) {
    apply_->setText("Apply");
    apply_->setEnabled(e.row >= 0);
    impact_->setText(
        QString("<div style='line-height:17px'><b>Before Apply</b><br>Check entered fields before Apply. %1"
                "<br><span style='font-size:10px;color:#7f8e98'>"
                "Name/color changes refresh labels. Process edits keep affected "
                "results and mark them stale.</span></div>")
            .arg(validationText(e).toHtmlEscaped()));
    if (e.row < 0)
      showError(e);
  }
}
void ProjectLayersDialog::showError(const LayerError &e) {
  error_->setText(validationText(e));
  error_->show();
  fields_->setVertical(impactRule_, 505, 1);
  fields_->setVertical(impact_, 514, 77);
  fields_->setMinimumHeight(491);
  if (e.row == row_) {
    QLineEdit *field = e.field == "name"     ? name_
                       : e.field == "color"  ? color_
                       : e.field == "feed"   ? feed_
                       : e.field == "power"  ? power_
                       : e.field == "pierce" ? pierce_
                                             : nullptr;
    if (field) {
      field->setStyleSheet("border:1px solid #bd5960;");
      field->setFocus();
    }
  }
}
void ProjectLayersDialog::commit() {
  storeRow();
  try {
    controller_.commitLayers(draft_);
    accept();
  } catch (const LayerError &e) {
    if (e.row >= 0 && e.row != row_)
      loadRow(e.row);
    showError(e);
  }
}
AssignLayerDialog::AssignLayerDialog(DocumentController &controller,
                                     QWidget *owner)
    : LayerDialog(owner, "assignLayerDialog", "GRAPHIC PROCESS",
                  "Assign contour layer", {646, 502}),
      controller_(controller), draft_(controller.beginLayerAssign()) {
  cancel_->setObjectName("assignCancel");
  apply_->setObjectName("assignApply");
  auto name = controller.doc().importedGeom.originalFile.stem().string();
  if (name.empty())
    name = "Current source";
  label(this,
        text(name) + QStringLiteral(" \u00b7 source ") +
            text(draft_.token.partId) +
            QStringLiteral(" \u00b7 current part only"),
        {25, 84, 596, 22}, "font-size:13px;font-weight:600;color:#3e6178;");
  auto *scope = new QGroupBox("Scope", this);
  scope->setGeometry(25, 117, 596, 64);
  selected_ = new QRadioButton("Selected contours", scope);
  selected_->setObjectName("assignSelected");
  selected_->setGeometry(14, 28, 140, 22);
  selected_->setChecked(true);
  all_ = new QRadioButton("All contours in current part", scope);
  all_->setObjectName("assignAll");
  all_->setGeometry(155, 28, 280, 22);
  label(this, "Geometry filter", {25, 195, 315, 20});
  label(this, "Target layer", {358, 195, 263, 20});
  filter_ = new QComboBox(this);
  filter_->setObjectName("assignFilter");
  filter_->addItems({"All", "Cutoff", "Hole", "Mark"});
  filter_->setGeometry(25, 218, 315, 32);
  target_ = new QComboBox(this);
  target_->setObjectName("assignTarget");
  target_->setGeometry(358, 218, 263, 32);
  int slot = 0;
  for (const auto &l : controller.layerProject().layers)
    target_->addItem(QStringLiteral("L%1 \u00b7 %2 \u00b7 %3")
                         .arg(++slot)
                         .arg(text(l.name), intentName(l.intent)));
  auto *counts = new QWidget(this);
  counts->setObjectName("assignCounts");
  counts->setGeometry(25, 267, 596, 77);
  counts->setStyleSheet(
      "QWidget#assignCounts {background:#eef5f9;border:1px solid #c7d8e3;}");
  const QStringList captions{"Matching contours", "Will change", "Before"};
  QLabel **values[] = {&matched_, &changed_, &before_};
  for (int i = 0; i < 3; ++i) {
    if (i) {
      auto *separator = new QFrame(counts);
      separator->setGeometry(198 * i, 0, 1, 77);
      separator->setStyleSheet("background:#d0dce4;");
    }
    label(counts, captions[i], {16 + 198 * i, 10, 180, 19}, muted);
    // Chromium resolves the approved CSS weight500 to Segoe UI Semibold;
    // Qt resolves 500 to Regular; Qt weight600 selects that Semibold face.
    *values[i] = label(counts, "", {16 + 198 * i, 27, 180, 35},
                       "font-size:23px;font-weight:600;color:#315f7b;");
  }
  impact_ = label(this, "", {25, 353, 596, 37},
                  "background:#eef4f8;border:1px solid "
                  "#d0dfe8;color:#456b82;padding:8px 11px;font-size:11px;");
  impact_->setObjectName("assignImpact");
  label(this,
        "Whole contours only. Geometry kinds, demand, locks and order stay "
        "unchanged.",
        {25, 396, 596, 22}, "font-size:11px;color:#72808a;");
  connect(selected_, &QRadioButton::toggled, this, [this] { refresh(); });
  connect(filter_, &QComboBox::currentIndexChanged, this,
          [this] { refresh(); });
  connect(target_, &QComboBox::currentIndexChanged, this,
          [this] { refresh(); });
  connect(apply_, &QPushButton::clicked, this, [this] { commit(); });
  connect(&controller_, &DocumentController::selectionChanged, this,
          [this] { refresh(); });
  connect(&controller_, &DocumentController::layersChanged, this,
          [this] { refresh(); });
  connect(&controller_, &DocumentController::generateStarted, this,
          [this] { refresh(); });
  refresh();
}
void AssignLayerDialog::refresh() {
  draft_.all = all_->isChecked();
  draft_.target = layerId(target_->currentIndex() + 1);
  draft_.filter.reset();
  if (filter_->currentIndex() > 0)
    draft_.filter = static_cast<ContourKind>(filter_->currentIndex() - 1);
  try {
    auto impact = previewAssign(controller_.layerProject(),
                                controller_.layerWorkspace(), draft_);
    matched_->setText(QString::number(impact.matched));
    changed_->setText(QString::number(impact.changed));
    before_->setText(text(impact.before));
    apply_->setEnabled(impact.changed > 0);
    footer_->setText(impact.changed   ? "Ready to assign"
                     : impact.matched ? "No changes"
                                      : "No matching contours");
    impact_->setText(
        QStringLiteral("Target L%1 \u00b7 %2. %3 affected result(s), %4 locked. %5")
            .arg(target_->currentIndex() + 1)
            .arg(intentName(controller_.layerProject()
                                .layers[target_->currentIndex()]
                                .intent))
            .arg(impact.results)
            .arg(impact.locked)
            .arg(impact.changed ? "Affected results will be stale."
                                : "No process change."));
  } catch (const LayerError &e) {
    apply_->setEnabled(false);
    impact_->setText(text(e.what()));
    footer_->setText("Context changed - reopen this dialog");
  }
}
void AssignLayerDialog::commit() {
  try {
    controller_.commitAssign(draft_);
    accept();
  } catch (const LayerError &e) {
    impact_->setText(text(e.what()));
    apply_->setEnabled(false);
  }
}
namespace {
class StockCellDelegate : public QStyledItemDelegate {
public:
  using QStyledItemDelegate::QStyledItemDelegate;
  void paint(QPainter *painter,const QStyleOptionViewItem &option,const QModelIndex &index) const override {
    if(index.column()==0){QStyledItemDelegate::paint(painter,option,index);return;}
    QStyleOptionViewItem cell(option);initStyleOption(&cell,index);cell.text.clear();
    option.widget->style()->drawControl(QStyle::CE_ItemViewItem,&cell,painter,option.widget);
  }
  void updateEditorGeometry(QWidget *editor,const QStyleOptionViewItem &option,const QModelIndex &) const override {
    editor->setGeometry(option.rect.x()+6,option.rect.y()+6,83,23);
  }
};
QString sectionName(const LibraryPart &source, const SystemConfig &sys) {
  const auto &p=source.profile;
  const auto u=[&](double mm){return mmToSystemUnit(mm,sys.systemUnit);};
  if(p.isRound()) {
    if(sys.circleExpression==CircleExpressionMode::Radius)
      return QStringLiteral("Circle R%1 \u00b7 t%2").arg(u(p.outerRadius),0,'g',8).arg(u(p.wallThickness),0,'g',8);
    return QStringLiteral("Circle D%1 \u00b7 t%2").arg(u(p.outerRadius*2),0,'g',8).arg(u(p.wallThickness),0,'g',8);
  }
  if(p.isRectangular())return QStringLiteral("Rectangle W%1 \u00d7 H%2 \u00b7 t%3").arg(u(p.width),0,'g',8).arg(u(p.height),0,'g',8).arg(u(p.wallThickness),0,'g',8);
  return QString::fromStdString(source.name);
}
}
NestDialog::NestDialog(DocumentController &controller,const QStringList &checkedPartIds,
                       QWidget *owner,const QString &manualPartId)
    : QDialog(owner,Qt::Dialog|Qt::FramelessWindowHint),controller_(controller),
      checkedPartIds_(checkedPartIds),manualPartId_(manualPartId),
      generation_(controller.layerProject().generation),revision_(controller.layerProject().contentRevision) {
  const bool manual=!manualPartId_.isEmpty();
  const QString title=manual?"Create manual stock":"Auto nest";
  setObjectName(manual?"manualStockDialog":"nestDialog");setWindowTitle(title);
  setFixedSize(820,516);setWindowModality(Qt::WindowModal);
  setStyleSheet("QDialog {background:#f0f0f0;border:1px solid #9ba9b7;} QLabel,QGroupBox {color:#12385e;font:11px 'Segoe UI';}"
    "QLabel {border:0;background:transparent;} QGroupBox {border:1px solid #b5b5b5;margin-top:7px;}"
    "QGroupBox::title {subcontrol-origin:margin;left:9px;padding:0 5px;}"
    "QLineEdit,QComboBox,QDoubleSpinBox {background:white;border:1px solid #aaa;border-radius:0;color:#12385e;font:11px 'Segoe UI';padding:2px 4px;}"
    "QLineEdit:disabled,QComboBox:disabled,QDoubleSpinBox:disabled {background:#f4f4f4;color:#888;}"
    "QCheckBox {color:#12385e;font:11px 'Segoe UI';background:transparent;border:0;spacing:6px;}"
    "QCheckBox:disabled {color:#888;} QCheckBox::indicator {width:12px;height:12px;} QCheckBox::indicator:disabled {border:1px solid #d5d5d5;background:#f4f4f4;}"
    "QPushButton {background:#fafafa;color:#12385e;border:1px solid #aaa;border-radius:0;padding:3px;font:11px 'Segoe UI';}"
    "QPushButton:hover {background:#dce8f4;} QPushButton:disabled {color:#929292;}"
    "QTableWidget {background:white;border:1px solid #aaa;gridline-color:#aaa;color:#12385e;font:11px 'Segoe UI';}"
    "QHeaderView::section {background:#e3e3e3;color:#777;border:0;border-right:1px solid #aaa;border-bottom:1px solid #aaa;padding:6px;font:11px 'Segoe UI';}");
  auto *bar=new QFrame(this);bar->setObjectName("nestTitleBar");bar->setGeometry(1,1,818,31);bar->setStyleSheet("QFrame#nestTitleBar {background:#f4f4f4;border:0;border-bottom:1px solid #ccc;}");
  label(bar,QStringLiteral("\u25aa ")+title,{10,0,700,30});
  auto *close=new QPushButton(QStringLiteral("\u00d7"),bar);close->setObjectName(manual?"manualStockClose":"nestClose");close->setGeometry(780,1,37,29);close->setStyleSheet("border:0;background:transparent;font-size:20px;color:#666;");
  connect(close,&QPushButton::clicked,this,&QDialog::reject);
  auto *heading=new QFrame(this);heading->setObjectName("nestHeading");heading->setGeometry(1,32,818,62);heading->setStyleSheet("QFrame#nestHeading {background:#f0f0f0;border:0;border-bottom:1px solid #aaa;}");
  label(heading,title,{10,5,760,20},"font-size:14px;font-weight:bold;color:#222;");
  label(heading,manual?"Create an empty stock result; place parts in a separate step":"Specify part scope and stock, then confirm to nest",{10,27,790,20});
  auto *applied=new QGroupBox("Applied to",this);applied->setObjectName("nestAppliedTo");applied->setGeometry(15,104,538,85);
  label(applied,manual?"Section":"Scope",{10,26,100,24});
  scope_=new QComboBox(applied);scope_->setObjectName(manual?"manualStockSection":"nestScope");scope_->setGeometry(368,27,160,24);
  if(!manual)scope_->addItems({"All parts","Checked parts only"});
  auto *note=label(applied,manual?"Creates one empty stock repeat; existing results are retained.":controller.layerProject().results.empty()?"Demand is separate from stock availability.":"Replaces all unlocked results, including manual stock; locked results are retained.",{10,54,515,24},"font-size:10px;color:#777;");note->setWordWrap(true);
  parts_=new QTableWidget(this);parts_->setObjectName("nestPartsTable");parts_->setGeometry(15,199,538,144);
  parts_->setColumnCount(3);parts_->setHorizontalHeaderLabels({"Section","Stock length","Available"});
  parts_->setColumnWidth(0,129);parts_->setColumnWidth(1,204);parts_->horizontalHeader()->setStretchLastSection(true);
  parts_->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft|Qt::AlignVCenter);parts_->horizontalHeader()->setFixedHeight(28);
  parts_->verticalHeader()->hide();parts_->verticalHeader()->setDefaultSectionSize(36);
  parts_->setSelectionMode(QAbstractItemView::NoSelection);parts_->setFocusPolicy(Qt::NoFocus);
  parts_->setItemDelegate(new StockCellDelegate(parts_));
  const auto &sysCfg=controller.systemConfig();
  const bool isImperial=(sysCfg.systemUnit==SystemUnitMode::Imperial);
  const QString uLabel=QString::fromUtf8(systemUnitSuffix(sysCfg.systemUnit));
  const QString defaultStockText=isImperial?QString::number(mmToSystemUnit(6000.0,sysCfg.systemUnit),'g',8):QStringLiteral("6000");
  std::vector<std::string> sectionKeys;
  for(const auto &part:controller.layerProject().parts) {
    const auto key=partStockSection(part);
    const auto found=std::find(sectionKeys.begin(),sectionKeys.end(),key);
    if(found!=sectionKeys.end()) {
      const int row=static_cast<int>(std::distance(sectionKeys.begin(),found));
      auto members=parts_->item(row,0)->data(Qt::UserRole+1).toStringList();
      members.push_back(QString::fromStdString(part.id));
      parts_->item(row,0)->setData(Qt::UserRole+1,members);
      continue;
    }
    const int row=parts_->rowCount();parts_->insertRow(row);sectionKeys.push_back(key);
    const auto source=std::find_if(controller.doc().library.begin(),controller.doc().library.end(),[&](const auto &p){return p.id==part.id;});
    const QString name=source==controller.doc().library.end()?QString::fromStdString(part.id):sectionName(*source,sysCfg);
    auto *section=new QTableWidgetItem(name);section->setData(Qt::UserRole,QString::fromStdString(part.id));
    section->setData(Qt::UserRole+1,QStringList{QString::fromStdString(part.id)});
    section->setFlags(section->flags()&~Qt::ItemIsEditable);
    section->setToolTip(name+" ? shared stock policy for compatible sources");
    parts_->setItem(row,0,section);parts_->setItem(row,1,new QTableWidgetItem(defaultStockText));parts_->setItem(row,2,new QTableWidgetItem("999"));
    parts_->openPersistentEditor(parts_->item(row,1));parts_->openPersistentEditor(parts_->item(row,2));
    if(manual)scope_->addItem(name,QString::fromStdString(part.id));
  }
  // QAbstractItemView selects text after the delegate has bound each persistent
  // editor. Clear only that construction-time selection, after opening them all.
  for(auto *line:parts_->findChildren<QLineEdit*>())line->deselect();
  if(manual)for(int row=0;row<parts_->rowCount();++row)
    if(parts_->item(row,0)->data(Qt::UserRole+1).toStringList().contains(manualPartId_))scope_->setCurrentIndex(row);
  auto *tailGroup=new QGroupBox("Place in tail",this);tailGroup->setObjectName("nestTailPlacement");tailGroup->setGeometry(15,353,538,104);
  auto checkbox=[&](QWidget *parent,const char *name,const QString &caption,int y,bool enabled=true) {
    auto *box=new QCheckBox(caption,parent);box->setObjectName(name);box->setGeometry(10,y,parent->width()-20,23);
    box->setEnabled(enabled);
    return box;
  };
  auto *placeTailBox=checkbox(tailGroup,"nestPlaceSpecificTail","Place in tail",24,!manual);
  placeTailBox->setGeometry(10,24,96,24);
  // Preserve the old object name for existing LayerUi fixtures while the
  // approved Wave 2B name is exposed on the visible control.
  auto *legacyTail=new QCheckBox(tailGroup);legacyTail->setObjectName("nestSpecificTail");legacyTail->setVisible(false);
  auto *tailPartType=new QComboBox(tailGroup);tailPartType->setObjectName("nestTailPartType");tailPartType->addItems({"Short part","Long part"});tailPartType->setGeometry(110,24,96,24);
  label(tailGroup,"(",{211,24,8,24});
  auto *tailMinLen=new QDoubleSpinBox(tailGroup);tailMinLen->setObjectName("nestTailMinLength");tailMinLen->setRange(0,100000);tailMinLen->setDecimals(isImperial?4:3);tailMinLen->setValue(0);tailMinLen->setButtonSymbols(QAbstractSpinBox::NoButtons);tailMinLen->setGeometry(221,24,76,24);
  label(tailGroup,isImperial?"in < part length <":"mm < part length <",{301,24,112,24});
  auto *tailMaxLen=new QDoubleSpinBox(tailGroup);tailMaxLen->setObjectName("nestTailMaxLength");tailMaxLen->setRange(0,100000);tailMaxLen->setDecimals(isImperial?4:3);tailMaxLen->setValue(0);tailMaxLen->setButtonSymbols(QAbstractSpinBox::NoButtons);tailMaxLen->setGeometry(415,24,76,24);
  label(tailGroup,isImperial?"in )":"mm )",{495,24,38,24});
  label(tailGroup,"Strategy prefer",{10,59,96,24});
  auto *tailStrategy=new QComboBox(tailGroup);tailStrategy->setObjectName("nestTailStrategyPrefer");tailStrategy->addItems({"Condition","Material save"});tailStrategy->setGeometry(110,59,114,24);
  label(tailGroup,"Tail interval",{264,59,78,24});
  auto *tailInterval=new QDoubleSpinBox(tailGroup);tailInterval->setObjectName("nestTailInterval");tailInterval->setRange(0,100000);tailInterval->setDecimals(isImperial?4:3);tailInterval->setValue(0);tailInterval->setButtonSymbols(QAbstractSpinBox::NoButtons);tailInterval->setGeometry(346,59,90,24);
  label(tailGroup,uLabel,{442,59,38,24});
  auto syncTailControls=[=](bool on){
    const bool en=on&&!manual;
    tailPartType->setEnabled(en);tailMinLen->setEnabled(en);tailMaxLen->setEnabled(en);tailStrategy->setEnabled(en);tailInterval->setEnabled(en);
  };
  connect(placeTailBox,&QCheckBox::toggled,this,syncTailControls);
  syncTailControls(false);

  auto *params=new QGroupBox("Nest para",this);params->setObjectName("nestParameters");params->setGeometry(565,104,240,208);
  label(params,"Parts interval",{10,26,98,24});label(params,"Tailing length",{10,55,98,24});
  gap_=new QDoubleSpinBox(params);gap_->setObjectName(manual?"manualStockGap":"nestGap");gap_->setGeometry(112,27,95,24);gap_->setRange(0,100000);gap_->setDecimals(isImperial?4:3);gap_->setValue(mmToSystemUnit(2.0,sysCfg.systemUnit));gap_->setButtonSymbols(QAbstractSpinBox::NoButtons);
  tail_=new QDoubleSpinBox(params);tail_->setObjectName(manual?"manualStockTail":"nestTail");tail_->setGeometry(112,56,95,24);tail_->setRange(0,100000);tail_->setDecimals(isImperial?4:3);tail_->setButtonSymbols(QAbstractSpinBox::NoButtons);
  label(params,uLabel,{210,27,28,24},"font-size:10px;color:#777;");label(params,uLabel,{210,56,28,24},"font-size:10px;color:#777;");
  if(manual) {
    label(params,"Repeats",{10,86,100,24});
    repeats_=new QSpinBox(params);repeats_->setObjectName("stockRepeatsSpin");repeats_->setGeometry(112,86,95,24);repeats_->setRange(1,999);repeats_->setValue(1);
  }
  auto *prioritize=checkbox(params,"nestPrioritizeUtilization","Utilization prior",88,!manual);
  auto *freeCircle=checkbox(params,"nestFreeCircleRotation","Free rotate(circle)",116,!manual);
  auto *disableZ=checkbox(params,"nestDisableZRotation","Disable Z rotate",144,!manual);
  auto *disableY=checkbox(params,"nestDisableYRotation","Disable Y rotate",172,!manual);
  if(manual) for(auto *box:{prioritize,freeCircle,disableZ,disableY}) box->setVisible(false);
  // Legacy aliases remain discoverable for older tests and retained plugins.
  for(const auto *name:{"nestUtilization","nestFreeRotation","nestDisableZ","nestDisableY"}) { auto *alias=new QCheckBox(params);alias->setObjectName(name);alias->setVisible(false); }

  auto *common=new QGroupBox("Co-edge type",this);common->setObjectName("nestCommonLine");common->setGeometry(565,321,240,136);
  auto *identical=checkbox(common,"nestIdenticalCommonLine","Identical",19,true);
  auto *islandBox=checkbox(common,"nestIslandCommonLine","Island co-edge",42,true);
  auto *islandSameOnly=new QCheckBox("apply to same parts only",common);
  islandSameOnly->setObjectName("nestIslandSamePartsOnly");
  islandSameOnly->setGeometry(24,65,206,22);
  label(common,"Island toolpath",{24,87,180,18});
  auto *islandToolpath=new QComboBox(common);
  islandToolpath->setObjectName("nestIslandToolpath");
  islandToolpath->addItems({"Island chaining cut","Island triple-cut","Single part cut"});
  islandToolpath->setGeometry(24,105,204,24);
  auto syncIslandControls=[=](bool on){
    islandSameOnly->setEnabled(on);
    islandToolpath->setEnabled(on);
  };
  connect(islandBox,&QCheckBox::toggled,this,syncIslandControls);
  syncIslandControls(false);
  (void)identical;

  auto *addStock=new QPushButton("+ Stock",applied);addStock->setObjectName("nestAddStockRow");addStock->setToolTip("Add a stock row");addStock->setGeometry(178,27,84,24);addStock->setVisible(!manual);
  auto *removeStock=new QPushButton("- Stock",applied);removeStock->setObjectName("nestRemoveStockRow");removeStock->setToolTip("Remove a duplicate stock row");removeStock->setGeometry(268,27,88,24);removeStock->setVisible(!manual);
  auto cloneStockRow=[this,defaultStockText](int sourceRow) {
    if(!parts_||parts_->rowCount()>=8||sourceRow<0||sourceRow>=parts_->rowCount())return;
    const int row=sourceRow+1;parts_->insertRow(row);
    auto *source=parts_->item(sourceRow,0);auto *section=new QTableWidgetItem(*source);parts_->setItem(row,0,section);
    parts_->setItem(row,1,new QTableWidgetItem(defaultStockText));parts_->setItem(row,2,new QTableWidgetItem("999"));
    parts_->openPersistentEditor(parts_->item(row,1));parts_->openPersistentEditor(parts_->item(row,2));
    for(auto *line:parts_->findChildren<QLineEdit*>())line->deselect();
  };
  connect(addStock,&QPushButton::clicked,this,[this,cloneStockRow]{cloneStockRow(parts_&&parts_->rowCount()?0:-1);});
  connect(removeStock,&QPushButton::clicked,this,[this]{
    if(!parts_)return;
    for(int row=parts_->rowCount()-1;row>=0;--row) {
      const auto rep=parts_->item(row,0)->data(Qt::UserRole).toString();
      int sameSection=0;
      for(int i=0;i<parts_->rowCount();++i)if(parts_->item(i,0)->data(Qt::UserRole).toString()==rep)++sameSection;
      if(sameSection>1){parts_->removeRow(row);return;}
    }
  });
  if(!manual) {
    if(const auto &saved=controller_.nestSessionSettings();saved.has_value()) {
      gap_->setValue(mmToSystemUnit(saved->gapMm,sysCfg.systemUnit));tail_->setValue(mmToSystemUnit(saved->reservedTailMm,sysCfg.systemUnit));
      if(auto *box=findChild<QCheckBox*>("nestPrioritizeUtilization"))box->setChecked(saved->prioritizeUtilization);
      if(auto *box=findChild<QCheckBox*>("nestFreeCircleRotation"))box->setChecked(saved->freeCircleRotation);
      if(auto *box=findChild<QCheckBox*>("nestDisableZRotation"))box->setChecked(saved->disableZRotation);
      if(auto *box=findChild<QCheckBox*>("nestDisableYRotation"))box->setChecked(saved->disableYRotation);
      if(auto *box=findChild<QCheckBox*>("nestIdenticalCommonLine"))box->setChecked(saved->identicalCommonLine);
      if(auto *box=findChild<QCheckBox*>("nestIslandCommonLine"))box->setChecked(saved->islandCommonLine);
      if(auto *box=findChild<QCheckBox*>("nestIslandSamePartsOnly"))box->setChecked(saved->islandSamePartsOnly);
      if(auto *cb=findChild<QComboBox*>("nestIslandToolpath"))cb->setCurrentIndex(static_cast<int>(saved->islandToolpath));
      if(auto *box=findChild<QCheckBox*>("nestPlaceSpecificTail"))box->setChecked(saved->tailPolicy.enabled);
      if(auto *cb=findChild<QComboBox*>("nestTailPartType"))cb->setCurrentIndex(static_cast<int>(saved->tailPolicy.preference));
      if(auto *sp=findChild<QDoubleSpinBox*>("nestTailMinLength"))sp->setValue(mmToSystemUnit(saved->tailPolicy.minLengthMm,sysCfg.systemUnit));
      if(auto *sp=findChild<QDoubleSpinBox*>("nestTailMaxLength"))sp->setValue(mmToSystemUnit(saved->tailPolicy.maxLengthMm,sysCfg.systemUnit));
      if(auto *cb=findChild<QComboBox*>("nestTailStrategyPrefer"))cb->setCurrentIndex(static_cast<int>(saved->tailPolicy.strategyPrefer));
      if(auto *sp=findChild<QDoubleSpinBox*>("nestTailInterval"))sp->setValue(mmToSystemUnit(saved->tailPolicy.tailIntervalMm,sysCfg.systemUnit));
      for(const auto &stock:saved->stockRows) {
        int match=-1;
        for(int row=0;row<parts_->rowCount();++row) {
          const auto id=parts_->item(row,0)->data(Qt::UserRole).toString().toStdString();
          const auto part=std::find_if(controller_.layerProject().parts.begin(),controller_.layerProject().parts.end(),[&](const auto &item){return item.id==id;});
          if(part!=controller_.layerProject().parts.end()&&part->sectionKey==stock.sectionKey){match=row;break;}
        }
        if(match<0)continue;
        const QString savedLenText=QString::number(mmToSystemUnit(stock.lengthMm,sysCfg.systemUnit),'g',12);
        if(parts_->item(match,1)->text()==defaultStockText&&parts_->item(match,2)->text()=="999") {
          parts_->item(match,1)->setText(savedLenText);parts_->item(match,2)->setText(QString::number(stock.available));
        } else {cloneStockRow(match);parts_->item(match+1,1)->setText(savedLenText);parts_->item(match+1,2)->setText(QString::number(stock.available));}
      }
    }
  }
  error_=label(this,"",{15,463,790,36},"background:#ffebe2;color:#892c16;border-left:3px solid #bf6643;padding:4px;font-size:11px;");error_->setObjectName(manual?"manualStockError":"nestError");error_->setWordWrap(true);error_->hide();
  auto *foot=new QFrame(this);foot->setObjectName("nestFooter");foot->setGeometry(1,468,818,47);foot->setStyleSheet("QFrame#nestFooter {background:#f0f0f0;border:0;border-top:1px solid #aaa;}");
  label(foot,"Staged until confirmed",{14,9,540,27},"font-size:10px;color:#888;");
  apply_=new QPushButton("Confirm",foot);apply_->setObjectName(manual?"manualStockConfirm":"nestConfirm");apply_->setGeometry(663,10,67,27);apply_->setDefault(true);apply_->setStyleSheet("background:#e8f0fc;border:1px solid #7497c5;");
  auto *cancel=new QPushButton("Cancel",foot);cancel->setObjectName(manual?"manualStockCancel":"nestCancel");cancel->setGeometry(739,10,65,27);
  connect(cancel,&QPushButton::clicked,this,&QDialog::reject);connect(apply_,&QPushButton::clicked,this,[this]{confirm();});
  if(owner) {
    auto *shade=new QWidget(owner);shade->setObjectName("nestModalShade");shade->setGeometry(owner->rect());shade->setStyleSheet("background:rgba(0,0,0,45);");shade->show();shade->raise();
    connect(this,&QDialog::finished,shade,&QWidget::hide);connect(this,&QObject::destroyed,shade,&QObject::deleteLater);
    move(owner->mapToGlobal(QPoint((owner->width()-width())/2,(owner->height()-height())/2)));
  }
}
void NestDialog::confirm() {
  auto fail=[&](const QString &error){
    setFixedSize(820,556);
    findChild<QFrame*>("nestFooter")->move(1,508);
    error_->setText(error);error_->show();
    if(auto *owner=parentWidget())move(owner->mapToGlobal(QPoint((owner->width()-width())/2,(owner->height()-height())/2)));
  };
  if(controller_.layerProject().generation!=generation_||controller_.layerProject().contentRevision!=revision_) {fail("Context changed - reopen this dialog");return;}
  const auto unit=controller_.systemConfig().systemUnit;
  const auto toMm=[&](double v){return systemUnitToMm(v,unit);};
  const double gapMmVal=toMm(gap_->value());
  const double tailMmVal=toMm(tail_->value());
  std::vector<std::string> checked;for(const auto &id:checkedPartIds_)checked.push_back(id.toStdString());
  const bool manual=!manualPartId_.isEmpty();const auto scope=scope_->currentIndex()==0?NestScope::All:NestScope::Checked;
  const QString manualId=manual?scope_->currentData().toString():QString();
  std::unordered_map<std::string,double> lengths;std::unordered_map<std::string,int> available;
  for(int row=0;row<parts_->rowCount();++row) {
    const auto id=parts_->item(row,0)->data(Qt::UserRole).toString();
    if(manual && id!=manualId)continue;
    const auto members=parts_->item(row,0)->data(Qt::UserRole+1).toStringList();
    if(!manual && scope==NestScope::Checked && std::none_of(members.begin(),members.end(),[&](const auto &member){return checkedPartIds_.contains(member);}))continue;
    bool lengthOk=false,countOk=false;
    const double rawLength=parts_->item(row,1)->text().trimmed().toDouble(&lengthOk);
    const double length=toMm(rawLength);
    const int count=parts_->item(row,2)->text().trimmed().toInt(&countOk);
    if(!lengthOk||!std::isfinite(length)||length<=0||!countOk||count<=0||count>9999||tailMmVal>=length) {
      fail("Use positive stock length, integer availability 0-9999 and tail smaller than stock; availability must be sufficient.");return;
    }
    for(const auto &member:members){lengths[member.toStdString()]=length;available[member.toStdString()]=count;}
  }
  const bool allowIdentical=findChild<QCheckBox*>("nestIdenticalCommonLine")->isChecked();
  const bool allowIsland=findChild<QCheckBox*>("nestIslandCommonLine")->isChecked();
  const bool islandSameOnly=findChild<QCheckBox*>("nestIslandSamePartsOnly")->isChecked();
  const auto islandMode=static_cast<IslandToolpathMode>(std::clamp(findChild<QComboBox*>("nestIslandToolpath")->currentIndex(),0,2));
  QString error;
  if(manual) {
    if(!lengths.contains(manualId.toStdString())||available[manualId.toStdString()]<1) {fail("At least one stock repeat is required.");return;}
    if(!controller_.createManualStock(manualId.toStdString(),lengths[manualId.toStdString()],gapMmVal,tailMmVal,&error,repeats_?repeats_->value():1,
                                      allowIdentical,allowIsland,islandSameOnly,islandMode)){fail(error);return;}
    controller_.setLayerResultContext(controller_.layerProject().results.back().id);
  } else {
    NestRequest request; request.scope=scope;request.gapMm=gapMmVal;request.reservedTailMm=tailMmVal;
    request.prioritizeUtilization=findChild<QCheckBox*>("nestPrioritizeUtilization")->isChecked();request.freeCircleRotation=findChild<QCheckBox*>("nestFreeCircleRotation")->isChecked();
    request.disableZRotation=findChild<QCheckBox*>("nestDisableZRotation")->isChecked();request.disableYRotation=findChild<QCheckBox*>("nestDisableYRotation")->isChecked();
    request.identicalCommonLine=allowIdentical;
    request.islandCommonLine=allowIsland;
    request.islandSamePartsOnly=islandSameOnly;
    request.islandToolpath=islandMode;
    request.tailPolicy.enabled=findChild<QCheckBox*>("nestPlaceSpecificTail")->isChecked();
    request.tailPolicy.preference=findChild<QComboBox*>("nestTailPartType")->currentIndex()==0?TailPartPreference::ShortPart:TailPartPreference::LongPart;
    request.tailPolicy.minLengthMm=toMm(findChild<QDoubleSpinBox*>("nestTailMinLength")->value());
    request.tailPolicy.maxLengthMm=toMm(findChild<QDoubleSpinBox*>("nestTailMaxLength")->value());
    request.tailPolicy.strategyPrefer=findChild<QComboBox*>("nestTailStrategyPrefer")->currentIndex()==0?TailStrategyPrefer::Condition:TailStrategyPrefer::MaterialSave;
    request.tailPolicy.tailIntervalMm=toMm(findChild<QDoubleSpinBox*>("nestTailInterval")->value());
    for(const auto &part:controller_.layerProject().parts) {
      const auto source=std::find_if(controller_.doc().library.begin(),controller_.doc().library.end(),[&](const auto &item){return item.id==part.id;});
      if(source==controller_.doc().library.end())continue;
      request.parts.push_back({part.id,source->name,source->profile.length,source->demand,checkedPartIds_.contains(QString::fromStdString(part.id))});
    }
    for(int row=0;row<parts_->rowCount();++row) {
      bool lengthOk=false,countOk=false;const double rawLength=parts_->item(row,1)->text().trimmed().toDouble(&lengthOk);const int count=parts_->item(row,2)->text().trimmed().toInt(&countOk);
      if(!lengthOk||!countOk)continue;
      const double length=toMm(rawLength);
      const auto representative=parts_->item(row,0)->data(Qt::UserRole).toString().toStdString();
      const auto part=std::find_if(controller_.layerProject().parts.begin(),controller_.layerProject().parts.end(),[&](const auto &item){return item.id==representative;});
      if(part!=controller_.layerProject().parts.end())request.stockRows.push_back({part->sectionKey,length,count});
    }
    if(!controller_.autoNest(std::move(request),&error)) {fail(error);return;}
  }
  accept();
}
ManualSortDialog::ManualSortDialog(DocumentController &controller, const QString &resultId,
                                   QWidget *owner)
    : LayerDialog(owner, "manualSortDialog", "SORT", "Manual sort", {500, 420}),
      controller_(controller), resultId_(resultId) {
  apply_->setObjectName("manualFinish"); apply_->setText("Finish");
  cancel_->setObjectName("manualCancel"); footer_->setText("Order is staged until Finish");
  label(this, "Reorder the current result, then finish or cancel", {20, 73, 450, 27},
        "font-size:11px;color:#728995;");
  label(this, "Current contour order", {25, 108, 260, 22}, "font-weight:600;color:#526c7c;");
  order_ = new QListWidget(this); order_->setObjectName("manualOrderList"); order_->setGeometry(25, 135, 300, 210);
  order_->setSelectionMode(QAbstractItemView::SingleSelection);
  auto result = std::find_if(controller_.layerProject().results.begin(), controller_.layerProject().results.end(),
      [&](const auto &item) { return item.id == resultId_.toStdString(); });
  if (result == controller_.layerProject().results.end()) {
    error_ = label(this, "Result is not available", {25, 350, 450, 28},
      "background:#ffebe3;color:#a43f21;border-left:3px solid #cf653b;padding:6px;");
    error_->setObjectName("manualSortError"); error_->show(); apply_->setEnabled(false); return;
  }
  for (const auto &id : result->order) {
    auto *item = new QListWidgetItem(QString::fromStdString(id), order_);
    item->setData(Qt::UserRole, QString::fromStdString(id));
  }
  if (order_->count()) order_->setCurrentRow(0);
  auto *up = new QPushButton("Move up", this); up->setObjectName("manualMoveUp"); up->setGeometry(345, 155, 120, 32);
  auto *down = new QPushButton("Move down", this); down->setObjectName("manualMoveDown"); down->setGeometry(345, 197, 120, 32);
  error_ = label(this, "", {25, 350, 450, 28}, "background:#ffebe3;color:#a43f21;border-left:3px solid #cf653b;padding:6px;");
  error_->setObjectName("manualSortError"); error_->hide();
  connect(up, &QPushButton::clicked, this, [this] { moveItem(-1); });
  connect(down, &QPushButton::clicked, this, [this] { moveItem(1); });
  connect(apply_, &QPushButton::clicked, this, [this] { commit(); });
}
void ManualSortDialog::moveItem(int delta) {
  const int row = order_->currentRow(), target = row + delta;
  if (row < 0 || target < 0 || target >= order_->count()) return;
  auto *item = order_->takeItem(row);
  order_->insertItem(target, item); order_->setCurrentRow(target);
}
void ManualSortDialog::commit() {
  std::vector<std::string> order;
  for (int row = 0; row < order_->count(); ++row)
    order.push_back(order_->item(row)->data(Qt::UserRole).toString().toStdString());
  QString error;
  if (!controller_.sortResult(resultId_.toStdString(), order, &error)) {
    error_->setText(error); error_->show(); return;
  }
  accept();
}
PlacementMenuDialog::PlacementMenuDialog(DocumentController &controller,const QString &resultId,
                                                   const QString &placementId,QWidget *owner)
    :QDialog(owner,Qt::Dialog|Qt::FramelessWindowHint),controller_(controller),resultId_(resultId),placementId_(placementId),
      generation_(controller.layerProject().generation),revision_(controller.layerProject().contentRevision) {
  setObjectName("placementMenuDialog");setFixedSize(250,276);setWindowModality(Qt::WindowModal);
  setStyleSheet("QDialog {background:#f0f0f0;border:1px solid #9ba9b7;} QLabel {font:11px 'Segoe UI';color:#12385e;border:0;background:transparent;} QPushButton {font:12px 'Segoe UI';color:#222;background:transparent;border:0;text-align:left;padding:10px;} QPushButton:hover {background:#dce8f4;} QPushButton:disabled {color:#929292;}");
  const auto &results=controller.layerProject().results;
  const auto result=std::find_if(results.begin(),results.end(),[&](const auto &r){return r.id==resultId.toStdString();});
  int index=-1;if(result!=results.end())for(size_t i=0;i<result->placementItems.size();++i)if(result->placementItems[i].id==placementId.toStdString())index=static_cast<int>(i);
  const bool enabled=index>=0 && !controller.layerWorkspace().busy && checkResultAction(controller.layerProject(),result->id,ResultAction::ManualEdit).allowed;
  const QString title=index>=0?QString("Placement %1").arg(index+1):QString("Placement unavailable");setWindowTitle(title);
  auto *header=new QFrame(this);header->setObjectName("placementHeader");header->setGeometry(1,1,248,31);header->setStyleSheet("QFrame#placementHeader {background:#f4f4f4;border:0;border-bottom:1px solid #ccc;}");
  label(header,title,{9,0,200,30});auto *close=new QPushButton(QStringLiteral("\u00d7"),header);close->setObjectName("placementClose");close->setGeometry(214,0,30,30);close->setStyleSheet("font-size:20px;text-align:center;padding:0;");connect(close,&QPushButton::clicked,this,&QDialog::reject);
  auto *earlier=new QPushButton("Move one position earlier",this);earlier->setObjectName("placementEarlier");earlier->setGeometry(6,38,238,36);earlier->setEnabled(enabled && index>0);
  auto *later=new QPushButton("Move one position later",this);later->setObjectName("placementLater");later->setGeometry(6,77,238,36);later->setEnabled(enabled && index+1<static_cast<int>(result->placementItems.size()));
  auto *remove=new QPushButton("Remove from current stock",this);remove->setObjectName("placementRemove");remove->setGeometry(6,116,238,36);remove->setEnabled(enabled);
  auto *rotateCcw=new QPushButton("Rotate -step",this);rotateCcw->setObjectName("placementRotateCcw");rotateCcw->setGeometry(6,155,238,36);
  auto *rotateCw=new QPushButton("Rotate +step",this);rotateCw->setObjectName("placementRotateCw");rotateCw->setGeometry(6,194,238,36);
  auto *flip=new QPushButton("Flip Z",this);flip->setObjectName("placementFlipZ");flip->setGeometry(6,233,238,36);
  const auto placementPart=[&]() -> std::optional<CamProfile> {
    if(result==results.end()||index<0)return std::nullopt;
    const auto &item=result->placementItems[static_cast<size_t>(index)];
    const auto source=std::find_if(controller.doc().library.begin(),controller.doc().library.end(),[&](const auto &part){return part.id==item.partId;});
    if(source==controller.doc().library.end())return std::nullopt;
    return source->geometry.camProfile.has_value()?source->geometry.camProfile:std::optional<CamProfile>(camProfileFor(source->profile,source->seamAngle));
  }();
  rotationStepDeg_=placementPart.has_value()?manualRotationStepDeg(placementPart->kind):0;
  const bool rotateEnabled=enabled&&rotationStepDeg_>0;
  rotateCcw->setEnabled(rotateEnabled);rotateCw->setEnabled(rotateEnabled);
  const bool flipEnabled=enabled&&placementPart.has_value()&&canFlipPlacementZ(placementPart->kind);
  flip->setEnabled(flipEnabled);if(!flipEnabled)flip->setToolTip("Flip Z is unavailable for Angle/Channel asymmetric sections");
  error_=label(this,"",{6,273,238,40},"background:#ffebe2;color:#892c16;padding:4px;");error_->setObjectName("placementMenuError");error_->setWordWrap(true);error_->hide();
  connect(earlier,&QPushButton::clicked,this,[this]{perform(-1);});connect(later,&QPushButton::clicked,this,[this]{perform(1);});connect(remove,&QPushButton::clicked,this,[this]{perform(0);});
  connect(rotateCcw,&QPushButton::clicked,this,[this]{perform(-2);});connect(rotateCw,&QPushButton::clicked,this,[this]{perform(2);});connect(flip,&QPushButton::clicked,this,[this]{perform(3);});
  if(owner)move(owner->mapToGlobal(QPoint((owner->width()-width())/2,(owner->height()-height())/2)));
}
void PlacementMenuDialog::perform(int action) {
  QString error;
  if(controller_.layerProject().generation!=generation_||controller_.layerProject().contentRevision!=revision_)error="Context changed - reopen placement menu";
  else if(action==0) {if(controller_.removeManualPlacement(resultId_.toStdString(),placementId_.toStdString(),&error)){accept();return;}}
  else if(action==-2) {if(controller_.rotateManualPlacement(resultId_.toStdString(),placementId_.toStdString(),-rotationStepDeg_,&error)){accept();return;}}
  else if(action==2) {if(controller_.rotateManualPlacement(resultId_.toStdString(),placementId_.toStdString(),rotationStepDeg_,&error)){accept();return;}}
  else if(action==3) {if(controller_.flipManualPlacement(resultId_.toStdString(),placementId_.toStdString(),&error)){accept();return;}}
  else if(controller_.moveManualPlacement(resultId_.toStdString(),placementId_.toStdString(),action,&error)){accept();return;}
  setFixedHeight(320);error_->setText(error);error_->show();
  for(auto *button:findChildren<QPushButton*>())if(button->objectName()!="placementClose")button->setEnabled(false);
}
AutoMergeDialog::AutoMergeDialog(DocumentController &controller,QWidget *owner)
    : QDialog(owner,Qt::Dialog|Qt::FramelessWindowHint),controller_(controller) {
  setObjectName("autoMergeDialog");setWindowTitle("Auto merge");setFixedSize(436,418);setWindowModality(Qt::WindowModal);
  setStyleSheet("QDialog{background:#f0f0f0;border:1px solid #9ba9b7;} QLabel,QGroupBox{font:11px 'Segoe UI';color:#12385e;}"
                "QGroupBox{border:1px solid #b5b5b5;margin-top:7px;} QGroupBox::title{subcontrol-origin:margin;left:9px;padding:0 5px;}"
                "QComboBox,QDoubleSpinBox{background:white;border:1px solid #aaa;padding:2px 4px;color:#12385e;font:11px 'Segoe UI';}"
                "QComboBox:disabled,QDoubleSpinBox:disabled{background:#f4f4f4;color:#888;}"
                "QCheckBox{font:11px 'Segoe UI';color:#12385e;spacing:6px;} QPushButton{background:#fafafa;color:#12385e;border:1px solid #aaa;padding:4px 10px;font:11px 'Segoe UI';}"
                "QPushButton:hover{background:#dce8f4;} QPushButton:disabled{color:#929292;}");
  auto *header=new QFrame(this);header->setGeometry(1,1,434,31);header->setStyleSheet("background:#f4f4f4;border-bottom:1px solid #ccc;");
  label(header,"Auto merge",{10,0,340,30},"font-size:14px;font-weight:bold;color:#222;");
  auto *close=new QPushButton(QStringLiteral("\u00d7"),header);close->setObjectName("autoMergeClose");close->setGeometry(400,0,32,30);close->setStyleSheet("border:0;background:transparent;font-size:20px;color:#555;");connect(close,&QPushButton::clicked,this,&QDialog::reject);
  label(this,"Applied to",{18,42,110,24});
  scope_=new QComboBox(this);scope_->setObjectName("autoMergeScope");scope_->addItems({"Current result","All results"});scope_->setGeometry(190,42,230,24);

  const auto mergeUnit=controller.systemConfig().systemUnit;
  const bool mergeImperial=(mergeUnit==SystemUnitMode::Imperial);
  const QString mergeUnitStr=QString::fromUtf8(systemUnitSuffix(mergeUnit));

  auto *condGroup=new QGroupBox("Merge condition",this);condGroup->setObjectName("autoMergeConditionGroup");condGroup->setGeometry(14,74,408,92);
  tailEnabled_=new QCheckBox("Merge parts in tail",condGroup);tailEnabled_->setObjectName("mergePartsInTail");tailEnabled_->setGeometry(12,26,175,24);tailEnabled_->setChecked(true);
  tailThreshold_=new QDoubleSpinBox(condGroup);tailThreshold_->setObjectName("tailThresholdMm");tailThreshold_->setRange(mergeImperial?0.0001:0.001,1e6);tailThreshold_->setDecimals(mergeImperial?4:3);tailThreshold_->setValue(mmToSystemUnit(500.0,mergeUnit));tailThreshold_->setButtonSymbols(QAbstractSpinBox::NoButtons);tailThreshold_->setGeometry(226,26,130,24);
  label(condGroup,mergeUnitStr,{362,26,40,24});
  shortEnabled_=new QCheckBox("Merge short parts",condGroup);shortEnabled_->setObjectName("mergeShortParts");shortEnabled_->setGeometry(12,58,175,24);shortEnabled_->setChecked(true);
  minLength_=new QDoubleSpinBox(condGroup);minLength_->setObjectName("minPartLengthMm");minLength_->setRange(mergeImperial?0.0001:0.001,1e6);minLength_->setDecimals(mergeImperial?4:3);minLength_->setValue(mmToSystemUnit(800.0,mergeUnit));minLength_->setButtonSymbols(QAbstractSpinBox::NoButtons);minLength_->setGeometry(226,58,130,24);
  label(condGroup,mergeUnitStr,{362,58,40,24});
  connect(tailEnabled_,&QCheckBox::toggled,tailThreshold_,&QWidget::setEnabled);
  connect(shortEnabled_,&QCheckBox::toggled,minLength_,&QWidget::setEnabled);

  auto *paramGroup=new QGroupBox("Merge parameter",this);paramGroup->setObjectName("autoMergeParamGroup");paramGroup->setGeometry(14,174,408,154);
  changeCutoffLayer_=new QCheckBox("Change cutoff line layer",paramGroup);changeCutoffLayer_->setObjectName("mergeChangeCutoffLayer");changeCutoffLayer_->setGeometry(12,26,200,24);
  cutoffLayerCombo_=new QComboBox(paramGroup);cutoffLayerCombo_->setObjectName("mergeCutoffLayerCombo");cutoffLayerCombo_->setGeometry(226,26,168,24);
  int slot=0;
  for(const auto &l:controller.layerProject().layers) {
    ++slot;
    cutoffLayerCombo_->addItem(QStringLiteral("Layer%1 (%2)").arg(slot).arg(text(l.name)),QString::fromStdString(l.id));
  }
  if(cutoffLayerCombo_->count()>1)cutoffLayerCombo_->setCurrentIndex(1);
  cutoffLayerCombo_->setEnabled(false);
  connect(changeCutoffLayer_,&QCheckBox::toggled,cutoffLayerCombo_,&QWidget::setEnabled);

  autoMicrojoint_=new QCheckBox("Enable automatic micro connection",paramGroup);autoMicrojoint_->setObjectName("mergeAutoMicrojoint");autoMicrojoint_->setGeometry(12,56,280,24);
  microjointMode_=new QComboBox(paramGroup);microjointMode_->setObjectName("mergeMicrojointMode");
  microjointMode_->addItems({"Microjoint by count","Microjoint by interval"});microjointMode_->setGeometry(28,86,186,24);
  microjointValue_=new QDoubleSpinBox(paramGroup);microjointValue_->setObjectName("mergeMicrojointValue");
  microjointValue_->setRange(1.0,100000.0);microjointValue_->setDecimals(0);microjointValue_->setValue(4.0);microjointValue_->setButtonSymbols(QAbstractSpinBox::NoButtons);microjointValue_->setGeometry(226,86,130,24);
  auto *mjValUnit=label(paramGroup,"",{362,86,40,24});
  label(paramGroup,"Microjoint size",{28,118,160,24});
  microjointSize_=new QDoubleSpinBox(paramGroup);microjointSize_->setObjectName("mergeMicrojointSize");
  microjointSize_->setRange(mmToSystemUnit(0.05,mergeUnit),mmToSystemUnit(50.0,mergeUnit));microjointSize_->setDecimals(mergeImperial?4:3);microjointSize_->setValue(mmToSystemUnit(1.0,mergeUnit));microjointSize_->setButtonSymbols(QAbstractSpinBox::NoButtons);microjointSize_->setGeometry(226,118,130,24);
  label(paramGroup,mergeUnitStr,{362,118,40,24});
  auto syncMicrojoint=[=](bool on){
    microjointMode_->setEnabled(on);
    microjointValue_->setEnabled(on);
    microjointSize_->setEnabled(on);
  };
  connect(autoMicrojoint_,&QCheckBox::toggled,this,syncMicrojoint);
  connect(microjointMode_,&QComboBox::currentIndexChanged,this,[this,mjValUnit,mergeUnit,mergeImperial,mergeUnitStr](int idx){
    if(idx==0){microjointValue_->setDecimals(0);microjointValue_->setRange(1.0,64.0);microjointValue_->setValue(4.0);mjValUnit->setText("");}
    else {microjointValue_->setDecimals(mergeImperial?4:3);microjointValue_->setRange(mmToSystemUnit(0.5,mergeUnit),100000.0);microjointValue_->setValue(mmToSystemUnit(50.0,mergeUnit));mjValUnit->setText(mergeUnitStr);}
  });
  syncMicrojoint(false);

  error_=label(this,"",{14,334,408,36},"background:#ffebe2;color:#892c16;padding:4px;");error_->setObjectName("autoMergeError");error_->setWordWrap(true);error_->hide();
  auto *cancel=new QPushButton("Cancel",this);cancel->setObjectName("autoMergeCancel");cancel->setGeometry(260,378,78,28);connect(cancel,&QPushButton::clicked,this,&QDialog::reject);
  auto *apply=new QPushButton("Confirm",this);apply->setObjectName("autoMergeConfirm");apply->setGeometry(344,378,78,28);apply->setDefault(true);apply->setStyleSheet("background:#e8f0fc;border:1px solid #7497c5;");connect(apply,&QPushButton::clicked,this,[this]{this->confirm();});
  if(owner)move(owner->mapToGlobal(QPoint((owner->width()-width())/2,(owner->height()-height())/2)));
}
void AutoMergeDialog::confirm() {
  const auto mergeUnit=controller_.systemConfig().systemUnit;
  const auto toMm=[&](double v){return systemUnitToMm(v,mergeUnit);};
  AutoMergeRequest request;request.scope=scope_->currentIndex()==0?AutoMergeScope::CurrentResult:AutoMergeScope::AllResults;
  request.mergeInTail=tailEnabled_->isChecked();request.tailThresholdMm=toMm(tailThreshold_->value());request.mergeShortParts=shortEnabled_->isChecked();request.minPartLengthMm=toMm(minLength_->value());
  request.changeCutoffLayer=changeCutoffLayer_->isChecked();
  request.cutoffLayerId=cutoffLayerCombo_->currentData().toString().toStdString();
  request.autoMicrojoint=autoMicrojoint_->isChecked();
  request.microjointByInterval=(microjointMode_->currentIndex()==1);
  if(request.microjointByInterval)request.microjointIntervalMm=toMm(microjointValue_->value());
  else request.microjointCount=static_cast<int>(std::lround(microjointValue_->value()));
  request.microjointSizeMm=toMm(microjointSize_->value());
  QString error;if(!controller_.applyAutoMerge(request,&error)){error_->setText(error);error_->show();return;}accept();
}
} // namespace ltc
