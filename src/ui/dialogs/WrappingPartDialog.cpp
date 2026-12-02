#include "WrappingPartDialog.h"
#include "../DocumentController.h"
#include <core/part_draw_spec.h>
#include <QCheckBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPainter>
#include <QPushButton>
#include <algorithm>
#include <cmath>

namespace ltc {
namespace {

bool parseFiniteNumber(const QString &text, double &outValue) {
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) return false;
    bool ok = false;
    double v = QLocale::c().toDouble(trimmed, &ok);
    if (!ok) v = trimmed.toDouble(&ok);
    if (!ok || !std::isfinite(v)) return false;
    outValue = v;
    return true;
}

QColor profileStrokeColor(ProfileType type) {
    switch (type) {
    case ProfileType::Round: return QColor("#ff6535");
    case ProfileType::Square: return QColor("#009a24");
    case ProfileType::Rectangular: return QColor("#4356ff");
    case ProfileType::Ellipse: return QColor("#ab13c1");
    case ProfileType::Stadium: return QColor("#ff2929");
    default: return QColor("#173d65");
    }
}

void drawSectionOutline(QPainter &p, const QRectF &box, ProfileType type, double ratioWH = 1.65) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    const QPointF c = box.center();
    const double maxW = box.width();
    const double maxH = box.height();

    if (type == ProfileType::Round) {
        const double r = 0.44 * std::min(maxW, maxH);
        p.drawEllipse(c, r, r);
    } else if (type == ProfileType::Square) {
        const double s = 0.82 * std::min(maxW, maxH);
        const QRectF r(c.x() - s * 0.5, c.y() - s * 0.5, s, s);
        const double cr = s * 0.10;
        p.drawRoundedRect(r, cr, cr);
    } else if (type == ProfileType::Rectangular) {
        const double clamped = std::clamp(ratioWH, 0.55, 2.2);
        double w = maxW * 0.90;
        double h = w / clamped;
        if (h > maxH * 0.86) {
            h = maxH * 0.86;
            w = h * clamped;
        }
        const QRectF r(c.x() - w * 0.5, c.y() - h * 0.5, w, h);
        const double cr = std::min(w, h) * 0.12;
        p.drawRoundedRect(r, cr, cr);
    } else if (type == ProfileType::Ellipse) {
        const double clamped = std::clamp(ratioWH, 0.6, 2.2);
        double w = maxW * 0.90;
        double h = w / clamped;
        if (h > maxH * 0.84) {
            h = maxH * 0.84;
            w = h * clamped;
        }
        p.drawEllipse(QRectF(c.x() - w * 0.5, c.y() - h * 0.5, w, h));
    } else {
        const double clamped = std::clamp(ratioWH, 1.15, 2.3);
        double w = maxW * 0.90;
        double h = w / clamped;
        if (h > maxH * 0.84) {
            h = maxH * 0.84;
            w = h * clamped;
        }
        const QRectF r(c.x() - w * 0.5, c.y() - h * 0.5, w, h);
        const double cr = h * 0.5;
        p.drawRoundedRect(r, cr, cr);
    }
    p.restore();
}

// Borderless 1-row section icon button matching TubeKit Standard part -> Wrap
class BorderlessProfileIcon : public QPushButton {
public:
    BorderlessProfileIcon(ProfileType type, const QString &caption, QWidget *parent)
        : QPushButton(parent), type_(type), caption_(caption) {
        setCursor(Qt::PointingHandCursor);
    }

    ProfileType profileType() const { return type_; }
    void setSelectedTile(bool selected) {
        if (selected_ == selected) return;
        selected_ = selected;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        if (underMouse() || selected_) {
            p.setBrush(underMouse() ? QColor("#e6f0fa") : QColor("#eef4fb"));
            p.setPen(QPen(QColor("#b8cee8"), 1.0));
            p.drawRoundedRect(QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0), 3.0, 3.0);
        }

        const QRectF iconBox(8.0, 10.0, width() - 16.0, height() - 40.0);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(profileStrokeColor(type_), 2.0));
        drawSectionOutline(p, iconBox, type_);

        p.setPen(QColor("#1e293b"));
        QFont f = font();
        f.setPixelSize(11);
        p.setFont(f);
        p.drawText(QRect(2, height() - 28, width() - 4, 24), Qt::AlignCenter | Qt::TextWordWrap, caption_);
    }

private:
    ProfileType type_;
    QString caption_;
    bool selected_ = false;
};

class WrapSectionDiagram : public QWidget {
public:
    explicit WrapSectionDiagram(QWidget *parent) : QWidget(parent) {}

    void setPreviewState(ProfileType type, double widthOrD, double height) {
        type_ = type;
        w_ = widthOrD;
        h_ = height;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), Qt::white);
        p.setPen(QPen(QColor("#cbd5e1"), 1.0));
        p.drawRect(rect().adjusted(0, 0, -1, -1));

        const double ratio = (h_ > 1e-6 && w_ > 1e-6) ? (w_ / h_) : 1.6;
        const QRectF outerBox(12.0, 14.0, width() - 24.0, height() - 28.0);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(profileStrokeColor(type_), 2.1));
        drawSectionOutline(p, outerBox, type_, ratio);
    }

private:
    ProfileType type_ = ProfileType::Rectangular;
    double w_ = 90.0;
    double h_ = 50.0;
};

} // namespace

WrappingPartDialog::WrappingPartDialog(DocumentController &controller, QWidget *parent)
    : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint), controller_(controller) {
    setObjectName("wrappingPartDialog");
    setWindowTitle("Standard part");
    setFixedSize(511, 369);
    setStyleSheet(
        "QDialog#wrappingPartDialog { background: #efefef; border: 1px solid #9aadb9; }"
        "QLabel { color: #173d65; background: transparent; font: 11px 'Segoe UI'; }"
        "QLineEdit { background: #ffffff; border: 1px solid #9aa5b1; padding: 1px 4px; color: #102a43; font: 11px 'Segoe UI'; }"
        "QLineEdit:read-only { background: #f1f5f9; color: #475569; }"
        "QCheckBox { color: #173d65; font: 11px 'Segoe UI'; }"
        "QGroupBox { border: 1px solid #b8c4ce; margin-top: 7px; font: 11px 'Segoe UI'; color: #173d65; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 8px; padding: 0 3px; }"
        "QPushButton { background: #fafafa; border: 1px solid #9aa5b1; padding: 2px 8px; color: #173d65; font: 11px 'Segoe UI'; }"
        "QPushButton:hover { background: #e6f0fa; border-color: #1d5bbf; }");

    auto *titleBar = new QWidget(this);
    titleBar->setGeometry(1, 1, 509, 28);
    titleBar->setStyleSheet("background: #ffffff; border-bottom: 1px solid #d5dde5;");
    auto *titleLabel = new QLabel("Standard part", titleBar);
    titleLabel->setObjectName("wrapTitleLabel");
    titleLabel->setGeometry(10, 0, 440, 28);
    titleLabel->setStyleSheet("color: #1e293b; font: 12px 'Segoe UI'; border: 0;");

    auto *closeBtn = new QPushButton(QStringLiteral("×"), titleBar);
    closeBtn->setObjectName("wrapCloseBtn");
    closeBtn->setGeometry(474, 0, 34, 27);
    closeBtn->setStyleSheet("QPushButton { border: 0; background: transparent; color: #475569; font-size: 16px; } "
                            "QPushButton:hover { background: #e11d48; color: white; }");
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);

    auto *headerBand = new QWidget(this);
    headerBand->setGeometry(1, 29, 509, 54);
    headerBand->setStyleSheet("background: #ffffff; border-bottom: 1px solid #cbd5e1;");
    heading_ = new QLabel("Wrap", headerBand);
    heading_->setObjectName("wrapHeadingLabel");
    heading_->setGeometry(14, 6, 480, 20);
    heading_->setStyleSheet("font: bold 12px 'Segoe UI'; color: #0f172a; border: 0;");

    subtitle_ = new QLabel("Select wrapping para and graphic", headerBand);
    subtitle_->setObjectName("wrapSubtitle");
    subtitle_->setGeometry(24, 27, 470, 20);
    subtitle_->setStyleSheet("font: 11px 'Segoe UI'; color: #334155; border: 0;");

    // Page 0: Single-row 5-shape borderless chooser (509 x 238)
    chooserPage_ = new QWidget(this);
    chooserPage_->setObjectName("wrapChooserPage");
    chooserPage_->setGeometry(1, 83, 509, 238);

    struct TileDef {
        ProfileType type;
        const char *objName;
        const char *caption;
    };
    const std::array<TileDef, 5> defs{{
        {ProfileType::Round, "wrapProfileCircle", "Circle"},
        {ProfileType::Square, "wrapProfileSquare", "Square"},
        {ProfileType::Rectangular, "wrapProfileRectangle", "Rectangle"},
        {ProfileType::Ellipse, "wrapProfileEllipse", "Ellipse"},
        {ProfileType::Stadium, "wrapProfileStadium", "Stadium shape"},
    }};
    for (std::size_t i = 0; i < defs.size(); ++i) {
        auto *btn = new BorderlessProfileIcon(defs[i].type, QString::fromUtf8(defs[i].caption), chooserPage_);
        btn->setObjectName(defs[i].objName);
        btn->setGeometry(12 + static_cast<int>(i) * 98, 56, 92, 114);
        const ProfileType chosenType = defs[i].type;
        connect(btn, &QPushButton::clicked, this, [this, chosenType] {
            chooseProfile(chosenType);
            showPage(1);
        });
        profileButtons_[i] = btn;
    }

    // Page 1: Outer cross-sectional dimensions ONLY (TubeKit Page 1)
    sectionPage_ = new QWidget(this);
    sectionPage_->setObjectName("wrapSectionPage");
    sectionPage_->setGeometry(1, 83, 509, 238);

    sectionSketch_ = new WrapSectionDiagram(sectionPage_);
    sectionSketch_->setObjectName("wrapSectionSketch");
    sectionSketch_->setGeometry(24, 28, 132, 148);

    const auto &sysCfg = controller_.systemConfig();
    const SystemUnitMode initUnit = sysCfg.systemUnit;
    const QString initUnitStr = QString::fromLatin1(systemUnitSuffix(initUnit));
    const bool initRadius = (sysCfg.circleExpression == CircleExpressionMode::Radius);
    const auto fmtInit = [initUnit](double mmVal) {
        return (initUnit == SystemUnitMode::Metric)
            ? QString::number(mmVal, 'g', 10)
            : QString::number(mmToSystemUnit(mmVal, initUnit), 'g', 8);
    };

    const auto makeSectionRow = [&](const char *editName, const QString &labelText, const QString &defaultVal) {
        FieldRow row;
        row.label = new QLabel(labelText, sectionPage_);
        row.edit = new QLineEdit(defaultVal, sectionPage_);
        row.edit->setObjectName(editName);
        row.unit = new QLabel(initUnitStr, sectionPage_);
        connect(row.edit, &QLineEdit::textChanged, this, [this] {
            double d = 60.0, w = 90.0, h = 50.0;
            parseFiniteNumber(diameterRow_.edit->text(), d);
            parseFiniteNumber(widthRow_.edit->text(), w);
            parseFiniteNumber(heightRow_.edit->text(), h);
            const bool useRad = (controller_.systemConfig().circleExpression == CircleExpressionMode::Radius);
            const double mainDim = (profileType_ == ProfileType::Round) ? (useRad ? d * 2.0 : d) : w;
            const double secDim = (profileType_ == ProfileType::Square) ? w : h;
            static_cast<WrapSectionDiagram *>(sectionSketch_)->setPreviewState(profileType_, mainDim, secDim);
            if (sectionPreview_) {
                static_cast<WrapSectionDiagram *>(sectionPreview_)->setPreviewState(profileType_, mainDim, secDim);
            }
        });
        return row;
    };

    diameterRow_ = makeSectionRow("wrapDiameter", initRadius ? "Circle radius:" : "Circle diameter:", fmtInit(initRadius ? 30.0 : 60.0));
    widthRow_ = makeSectionRow("wrapWidth", "Long side (including chamfer):", fmtInit(90.0));
    heightRow_ = makeSectionRow("wrapHeight", "Short side (including chamfer):", fmtInit(50.0));
    cornerRadiusRow_ = makeSectionRow("wrapCornerRadius", "Chamfer r:", fmtInit(5.0));

    connect(heightRow_.edit, &QLineEdit::textChanged, this, [this] { syncStadiumRadius(); });

    // Page 2: DXF file + Rotate angle + Wrap para + Part para + Section preview (TubeKit Page 2)
    paramsPage_ = new QWidget(this);
    paramsPage_->setObjectName("wrapParamsPage");
    paramsPage_->setGeometry(1, 83, 509, 238);

    selectDxfBtn_ = new QPushButton("Select dxf file", paramsPage_);
    selectDxfBtn_->setObjectName("wrapSelectDxfBtn");
    selectDxfBtn_->setGeometry(12, 8, 98, 25);
    connect(selectDxfBtn_, &QPushButton::clicked, this, &WrappingPartDialog::onSelectDxfClicked);

    dxfPathEdit_ = new QLineEdit(paramsPage_);
    dxfPathEdit_->setObjectName("wrapDxfPathEdit");
    dxfPathEdit_->setReadOnly(true);
    dxfPathEdit_->setGeometry(116, 8, 381, 25);

    dxfSizeLabel_ = new QLabel("Dxf size: --", paramsPage_);
    dxfSizeLabel_->setObjectName("wrapDxfSizeLabel");
    dxfSizeLabel_->setGeometry(14, 38, 260, 22);

    auto *rotLbl = new QLabel("Rotate angle", paramsPage_);
    rotLbl->setGeometry(288, 38, 78, 22);
    rotateAngleEdit_ = new QLineEdit("0", paramsPage_);
    rotateAngleEdit_->setObjectName("wrapRotateAngle");
    rotateAngleEdit_->setGeometry(370, 38, 102, 23);
    auto *rotUnit = new QLabel(QStringLiteral("°"), paramsPage_);
    rotUnit->setGeometry(476, 38, 18, 22);

    connect(rotateAngleEdit_, &QLineEdit::textChanged, this, [this] { refreshDxfSizeLabel(); });

    wrapParaGroup_ = new QGroupBox("Wrap para", paramsPage_);
    wrapParaGroup_->setObjectName("wrapParaGroup");
    wrapParaGroup_->setGeometry(12, 66, 228, 146);

    const auto makeGroupRow = [&](QWidget *grp, const char *editName, const QString &lblText,
                                  const QString &defVal, int y) {
        auto *lbl = new QLabel(lblText, grp);
        lbl->setGeometry(8, y, 118, 22);
        auto *ed = new QLineEdit(defVal, grp);
        ed->setObjectName(editName);
        ed->setGeometry(128, y, 60, 22);
        auto *un = new QLabel(initUnitStr, grp);
        un->setGeometry(191, y, 34, 22);
        return ed;
    };

    wrapStartingEdit_ = makeGroupRow(wrapParaGroup_, "wrapStarting", "Wrap starting", fmtInit(0.0), 22);
    leftDistanceEdit_ = makeGroupRow(wrapParaGroup_, "wrapLeftDistance", "Left section distance", fmtInit(10.0), 52);
    rightDistanceEdit_ = makeGroupRow(wrapParaGroup_, "wrapRightDistance", "Right section distance", fmtInit(10.0), 82);

    nestedHoleCheck_ = new QCheckBox("Nested hole recognition", wrapParaGroup_);
    nestedHoleCheck_->setObjectName("wrapNestedHoleCheck");
    nestedHoleCheck_->setGeometry(8, 114, 210, 22);

    partParaGroup_ = new QGroupBox("Part para", paramsPage_);
    partParaGroup_->setObjectName("wrapPartParaGroup");
    partParaGroup_->setGeometry(246, 66, 134, 146);
    auto *wallLbl = new QLabel("Tube thickness", partParaGroup_);
    wallLbl->setGeometry(8, 24, 116, 20);
    wallThicknessEdit_ = new QLineEdit(fmtInit(2.0), partParaGroup_);
    wallThicknessEdit_->setObjectName("wrapWallThickness");
    wallThicknessEdit_->setGeometry(8, 48, 84, 23);
    auto *wallUnit = new QLabel(initUnitStr, partParaGroup_);
    wallUnit->setGeometry(95, 48, 35, 23);

    sectionPreview_ = new WrapSectionDiagram(paramsPage_);
    sectionPreview_->setObjectName("wrapSectionPreview");
    sectionPreview_->setGeometry(388, 72, 108, 112);

    auto *previewCaption = new QLabel("Section preview", paramsPage_);
    previewCaption->setObjectName("wrapPreviewCaption");
    previewCaption->setAlignment(Qt::AlignCenter);
    previewCaption->setGeometry(384, 188, 116, 20);

    errorLabel_ = new QLabel(this);
    errorLabel_->setObjectName("wrapError");
    errorLabel_->setGeometry(14, 300, 483, 22);
    errorLabel_->setWordWrap(true);
    errorLabel_->setStyleSheet("QLabel { color: #b42318; background: transparent; font: 11px 'Segoe UI'; }");

    auto *footerRule = new QFrame(this);
    footerRule->setGeometry(1, 323, 509, 1);
    footerRule->setStyleSheet("background: #cbd5e1;");

    backBtn_ = new QPushButton("Back", this);
    backBtn_->setObjectName("wrapBack");
    backBtn_->setGeometry(14, 332, 74, 26);
    connect(backBtn_, &QPushButton::clicked, this, [this] {
        if (page_ > 0) showPage(page_ - 1);
    });

    nextBtn_ = new QPushButton("Next", this);
    nextBtn_->setObjectName("wrapNext");
    nextBtn_->setGeometry(342, 332, 74, 26);
    connect(nextBtn_, &QPushButton::clicked, this, &WrappingPartDialog::onNextOrConfirm);

    cancelBtn_ = new QPushButton("Cancel", this);
    cancelBtn_->setObjectName("wrapCancel");
    cancelBtn_->setGeometry(424, 332, 74, 26);
    connect(cancelBtn_, &QPushButton::clicked, this, &QDialog::reject);

    chooseProfile(ProfileType::Rectangular);
    showPage(0);
}

void WrappingPartDialog::chooseProfile(ProfileType type) {
    if (type != ProfileType::Round && type != ProfileType::Square &&
        type != ProfileType::Rectangular && type != ProfileType::Ellipse &&
        type != ProfileType::Stadium) {
        return;
    }
    profileType_ = type;
    for (QPushButton *btn : profileButtons_) {
        if (auto *tile = static_cast<BorderlessProfileIcon *>(btn)) {
            tile->setSelectedTile(tile->profileType() == profileType_);
        }
    }

    const auto &sysCfg = controller_.systemConfig();
    const SystemUnitMode unitMode = sysCfg.systemUnit;
    const bool useRadius = (sysCfg.circleExpression == CircleExpressionMode::Radius);
    const auto fmtDef = [unitMode](double mmVal) {
        return (unitMode == SystemUnitMode::Metric)
            ? QString::number(mmVal, 'g', 10)
            : QString::number(mmToSystemUnit(mmVal, unitMode), 'g', 8);
    };
    diameterRow_.label->setText(useRadius ? "Circle radius:" : "Circle diameter:");

    if (profileType_ == ProfileType::Round) {
        diameterRow_.edit->setText(fmtDef(useRadius ? 30.0 : 60.0));
        wallThicknessEdit_->setText(fmtDef(2.0));
    } else if (profileType_ == ProfileType::Square) {
        widthRow_.edit->setText(fmtDef(60.0));
        heightRow_.edit->setText(fmtDef(60.0));
        cornerRadiusRow_.edit->setText(fmtDef(4.0));
        wallThicknessEdit_->setText(fmtDef(2.0));
    } else if (profileType_ == ProfileType::Rectangular) {
        widthRow_.edit->setText(fmtDef(90.0));
        heightRow_.edit->setText(fmtDef(50.0));
        cornerRadiusRow_.edit->setText(fmtDef(5.0));
        wallThicknessEdit_->setText(fmtDef(2.0));
    } else if (profileType_ == ProfileType::Ellipse) {
        widthRow_.edit->setText(fmtDef(80.0));
        heightRow_.edit->setText(fmtDef(50.0));
        cornerRadiusRow_.edit->setText(fmtDef(0.0));
        wallThicknessEdit_->setText(fmtDef(2.0));
    } else if (profileType_ == ProfileType::Stadium) {
        widthRow_.edit->setText(fmtDef(90.0));
        heightRow_.edit->setText(fmtDef(50.0));
        cornerRadiusRow_.edit->setText(fmtDef(25.0));
        wallThicknessEdit_->setText(fmtDef(2.0));
    }

    updateSectionFields();
    syncStadiumRadius();
    if (errorLabel_) errorLabel_->clear();
}

void WrappingPartDialog::updateSectionFields() {
    const bool isRound = (profileType_ == ProfileType::Round);
    const bool isSquare = (profileType_ == ProfileType::Square);
    const bool isRect = (profileType_ == ProfileType::Rectangular);
    const bool isEllipse = (profileType_ == ProfileType::Ellipse);
    const bool isStadium = (profileType_ == ProfileType::Stadium);

    const bool showDiameter = isRound;
    const bool showWidth = !isRound;
    const bool showHeight = (isRect || isEllipse || isStadium);
    const bool showRadius = (isSquare || isRect || isStadium);

    if (isSquare) {
        widthRow_.label->setText("Side (including chamfer):");
        cornerRadiusRow_.label->setText("Chamfer r:");
    } else if (isEllipse) {
        widthRow_.label->setText("Elliptical tube long axis:");
        heightRow_.label->setText("Elliptical tube short axis:");
    } else if (isStadium) {
        widthRow_.label->setText("Width (including chamfer):");
        heightRow_.label->setText("Dia./height:");
        cornerRadiusRow_.label->setText("R:");
    } else {
        widthRow_.label->setText("Long side (including chamfer):");
        heightRow_.label->setText("Short side (including chamfer):");
        cornerRadiusRow_.label->setText("Chamfer r:");
    }

    cornerRadiusRow_.edit->setReadOnly(isStadium);
    cornerRadiusRow_.edit->setEnabled(!isStadium);

    const auto placeRow = [](FieldRow &row, bool vis, int &yCursor) {
        row.label->setVisible(vis);
        row.edit->setVisible(vis);
        row.unit->setVisible(vis);
        if (vis) {
            row.label->setGeometry(176, yCursor, 168, 24);
            row.edit->setGeometry(348, yCursor, 110, 24);
            row.unit->setGeometry(463, yCursor, 40, 24);
            yCursor += 36;
        }
    };

    int y = 44;
    placeRow(diameterRow_, showDiameter, y);
    placeRow(widthRow_, showWidth, y);
    placeRow(heightRow_, showHeight, y);
    placeRow(cornerRadiusRow_, showRadius, y);

    double d = 60.0, w = 90.0, h = 50.0;
    parseFiniteNumber(diameterRow_.edit->text(), d);
    parseFiniteNumber(widthRow_.edit->text(), w);
    parseFiniteNumber(heightRow_.edit->text(), h);
    const double mainDim = isRound ? d : w;
    const double secDim = isSquare ? w : h;
    static_cast<WrapSectionDiagram *>(sectionSketch_)->setPreviewState(profileType_, mainDim, secDim);
    static_cast<WrapSectionDiagram *>(sectionPreview_)->setPreviewState(profileType_, mainDim, secDim);
}

void WrappingPartDialog::syncStadiumRadius() {
    if (profileType_ != ProfileType::Stadium) return;
    double h = 0.0;
    if (parseFiniteNumber(heightRow_.edit->text(), h) && h > 0.0) {
        cornerRadiusRow_.edit->setText(QString::number(h * 0.5, 'g', 12));
    }
}

void WrappingPartDialog::showPage(int page) {
    page_ = std::clamp(page, 0, 2);
    chooserPage_->setVisible(page_ == 0);
    sectionPage_->setVisible(page_ == 1);
    paramsPage_->setVisible(page_ == 2);
    backBtn_->setVisible(page_ > 0);
    nextBtn_->setVisible(page_ > 0);
    nextBtn_->setText("Next");
    subtitle_->setText("Select wrapping para and graphic");
    errorLabel_->clear();
}

void WrappingPartDialog::setDxfFilePath(const QString &path) {
    dxfPath_ = path.trimmed();
    dxfPathEdit_->setText(dxfPath_);
    errorLabel_->clear();
    refreshDxfSizeLabel();
}

void WrappingPartDialog::refreshDxfSizeLabel() {
    if (!dxfSizeLabel_) return;
    if (dxfPath_.trimmed().isEmpty()) {
        dxfSizeLabel_->setText("Dxf size: --");
        return;
    }
    double rotDeg = 0.0;
    if (!parseFiniteNumber(rotateAngleEdit_->text(), rotDeg)) {
        rotDeg = 0.0;
    }
    Vec2 boundsMm{};
    QString err;
    if (!DocumentController::measureWrappingDxfBounds(dxfPath_, rotDeg, &boundsMm, &err)) {
        dxfSizeLabel_->setText("Dxf size: --");
        return;
    }
    const SystemUnitMode unitMode = controller_.systemConfig().systemUnit;
    dxfSizeLabel_->setText(QStringLiteral("Dxf size: %1 × %2 %3")
                               .arg(QString::number(mmToSystemUnit(boundsMm.x, unitMode), 'g', 6),
                                    QString::number(mmToSystemUnit(boundsMm.y, unitMode), 'g', 6),
                                    QString::fromLatin1(systemUnitSuffix(unitMode))));
}

void WrappingPartDialog::onSelectDxfClicked() {
    const QString selected = QFileDialog::getOpenFileName(
        this, "Select DXF file", QString(), "DXF files (*.dxf *.DXF)");
    if (!selected.isEmpty()) {
        setDxfFilePath(selected);
    }
}

bool WrappingPartDialog::buildValidatedOuterSection(TubeProfile &outProfile, QString *error) const {
    const auto &sysCfg = controller_.systemConfig();
    const SystemUnitMode unitMode = sysCfg.systemUnit;
    const bool useRadius = (sysCfg.circleExpression == CircleExpressionMode::Radius);
    TubeProfile prof;
    prof.type = profileType_;
    prof.length = 100.0;

    if (profileType_ == ProfileType::Round) {
        double rawCircle = 0.0;
        if (!parseFiniteNumber(diameterRow_.edit->text(), rawCircle) || rawCircle <= 0.0) {
            if (error) *error = useRadius ? "Radius must be a positive finite number."
                                          : "Diameter must be a positive finite number.";
            return false;
        }
        const double diameter = systemUnitToMm(useRadius ? rawCircle * 2.0 : rawCircle, unitMode);
        prof.outerRadius = diameter * 0.5;
        prof.wallThickness = std::min(1.0, diameter * 0.1);
    } else if (profileType_ == ProfileType::Square) {
        double rawSide = 0.0, rawCr = 0.0;
        if (!parseFiniteNumber(widthRow_.edit->text(), rawSide) || rawSide <= 0.0 ||
            !parseFiniteNumber(cornerRadiusRow_.edit->text(), rawCr) || rawCr < 0.0) {
            if (error) *error = "Square side and chamfer radius must be valid finite numbers.";
            return false;
        }
        const double side = systemUnitToMm(rawSide, unitMode);
        const double cr = systemUnitToMm(rawCr, unitMode);
        if (cr > side * 0.5 + 1e-5) {
            if (error) *error = "Square side and chamfer radius must be valid finite numbers.";
            return false;
        }
        prof.width = side;
        prof.height = side;
        prof.cornerRadius = std::min(cr, side * 0.5);
        prof.wallThickness = std::min(1.0, side * 0.1);
    } else if (profileType_ == ProfileType::Rectangular) {
        double rawW = 0.0, rawH = 0.0, rawCr = 0.0;
        if (!parseFiniteNumber(widthRow_.edit->text(), rawW) || rawW <= 0.0 ||
            !parseFiniteNumber(heightRow_.edit->text(), rawH) || rawH <= 0.0 ||
            !parseFiniteNumber(cornerRadiusRow_.edit->text(), rawCr) || rawCr < 0.0) {
            if (error) *error = "Rectangle dimensions and chamfer radius must be valid finite numbers.";
            return false;
        }
        const double w = systemUnitToMm(rawW, unitMode);
        const double h = systemUnitToMm(rawH, unitMode);
        const double cr = systemUnitToMm(rawCr, unitMode);
        if (cr > 0.5 * std::min(w, h) + 1e-5) {
            if (error) *error = "Rectangle dimensions and chamfer radius must be valid finite numbers.";
            return false;
        }
        prof.width = w;
        prof.height = h;
        prof.cornerRadius = std::min(cr, 0.5 * std::min(w, h));
        prof.wallThickness = std::min(1.0, std::min(w, h) * 0.1);
    } else if (profileType_ == ProfileType::Ellipse) {
        double rawW = 0.0, rawH = 0.0;
        if (!parseFiniteNumber(widthRow_.edit->text(), rawW) || rawW <= 0.0 ||
            !parseFiniteNumber(heightRow_.edit->text(), rawH) || rawH <= 0.0 || rawW < rawH) {
            if (error) *error = "Ellipse long axis must be >= short axis and positive.";
            return false;
        }
        const double w = systemUnitToMm(rawW, unitMode);
        const double h = systemUnitToMm(rawH, unitMode);
        prof.width = w;
        prof.height = h;
        prof.cornerRadius = 0.0;
        prof.wallThickness = std::min(1.0, h * 0.1);
    } else if (profileType_ == ProfileType::Stadium) {
        double rawW = 0.0, rawH = 0.0;
        if (!parseFiniteNumber(widthRow_.edit->text(), rawW) || rawW <= 0.0 ||
            !parseFiniteNumber(heightRow_.edit->text(), rawH) || rawH <= 0.0) {
            if (error) *error = "Stadium width and height must be positive finite numbers.";
            return false;
        }
        if (rawW <= rawH) {
            if (error) *error = "Width must exceed height for Stadium section";
            return false;
        }
        const double w = systemUnitToMm(rawW, unitMode);
        const double h = systemUnitToMm(rawH, unitMode);
        prof.width = w;
        prof.height = h;
        prof.cornerRadius = h * 0.5;
        prof.wallThickness = std::min(1.0, h * 0.1);
    } else {
        if (error) *error = "Unsupported wrapping section profile.";
        return false;
    }

    outProfile = prof;
    return true;
}

bool WrappingPartDialog::buildValidatedSectionProfile(TubeProfile &outProfile, QString *error) const {
    TubeProfile prof;
    if (!buildValidatedOuterSection(prof, error)) return false;

    double rawWall = 0.0;
    if (!parseFiniteNumber(wallThicknessEdit_->text(), rawWall) || rawWall <= 0.0) {
        if (error) *error = "Tube thickness must be a positive finite number.";
        return false;
    }
    prof.wallThickness = systemUnitToMm(rawWall, controller_.systemConfig().systemUnit);

    PartDrawSpec checkSpec;
    checkSpec.profile = prof;
    if (!checkSpec.isValid()) {
        if (error) *error = "Invalid cross-section dimensions, corner radius, or tube thickness.";
        return false;
    }
    outProfile = prof;
    return true;
}

void WrappingPartDialog::onNextOrConfirm() {
    errorLabel_->clear();
    if (page_ == 0) {
        showPage(1);
        return;
    }

    if (page_ == 1) {
        TubeProfile outerCheck;
        QString outerErr;
        if (!buildValidatedOuterSection(outerCheck, &outerErr)) {
            errorLabel_->setText(outerErr);
            return;
        }
        showPage(2);
        return;
    }

    TubeProfile validatedSection;
    QString sectionErr;
    if (!buildValidatedSectionProfile(validatedSection, &sectionErr)) {
        errorLabel_->setText(sectionErr);
        return;
    }

    if (dxfPath_.trimmed().isEmpty() || !QFileInfo::exists(dxfPath_.trimmed())) {
        errorLabel_->setText("File does not exist.");
        return;
    }

    double rotDeg = 0.0, startMm = 0.0, leftMm = 0.0, rightMm = 0.0;
    if (!parseFiniteNumber(rotateAngleEdit_->text(), rotDeg) ||
        !parseFiniteNumber(wrapStartingEdit_->text(), startMm) ||
        !parseFiniteNumber(leftDistanceEdit_->text(), leftMm) ||
        !parseFiniteNumber(rightDistanceEdit_->text(), rightMm)) {
        errorLabel_->setText("Wrapping parameters must be finite numeric values.");
        return;
    }
    if (leftMm < 0.0 || rightMm < 0.0) {
        errorLabel_->setText("Left and right section distances must be non-negative.");
        return;
    }

    const SystemUnitMode unitMode = controller_.systemConfig().systemUnit;
    WrappingPartSpec spec;
    spec.sectionProfile = validatedSection;
    spec.dxfPath = dxfPath_.trimmed();
    spec.rotateAngleDeg = rotDeg;
    spec.wrapStartingMm = systemUnitToMm(startMm, unitMode);
    spec.leftDistanceMm = systemUnitToMm(leftMm, unitMode);
    spec.rightDistanceMm = systemUnitToMm(rightMm, unitMode);
    spec.nestedHoleRecognition = nestedHoleCheck_ && nestedHoleCheck_->isChecked();

    QString createErr;
    if (!controller_.createWrappingPart(spec, &createErr)) {
        errorLabel_->setText(createErr.isEmpty() ? "Failed to create wrapped part." : createErr);
        return;
    }
    accept();
}

} // namespace ltc
