#include "AddRailingPartDialog.h"
#include "../DocumentController.h"
#include "../TubeViewerWidget.h"
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/IPartBuilder.h>
#include <geometry/api/ITubeAnalyzer.h>

#include <QButtonGroup>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPainter>
#include <QPushButton>
#include <QRadioButton>
#include <QScreen>
#include <QShowEvent>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace ltc {
namespace {

double parseRailingNum(const QLineEdit *ed, double fallback) {
    if (!ed) return fallback;
    bool ok = false;
    const double v = QLocale::c().toDouble(ed->text().trimmed(), &ok);
    return (ok && std::isfinite(v)) ? v : fallback;
}

class RailingAssemblyHighlightWidget final : public QWidget {
public:
    explicit RailingAssemblyHighlightWidget(QWidget *parent = nullptr) : QWidget(parent) {
        setFixedHeight(205);
    }

    void setState(RailingComponentKind comp, double thetaDeg) {
        comp_ = comp;
        thetaDeg_ = thetaDeg;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), QColor("#20242b"));
        p.setPen(QPen(QColor("#334155"), 1.0));
        p.drawRect(rect().adjusted(0, 0, -1, -1));

        const double slopeRad = std::clamp(90.0 - thetaDeg_, -45.0, 45.0) * M_PI / 180.0;
        const double xL = 78.0;
        const double xR = width() - 78.0;
        const double dy = (xR - xL) * std::tan(slopeRad) * 0.48;

        const double yFaceL = 62.0 + 0.5 * dy;
        const double yFaceR = 62.0 - 0.5 * dy;
        const double yBotL = 176.0 + 0.5 * dy;
        const double yBotR = 176.0 - 0.5 * dy;

        const QColor dimCol("#8e949d");
        const QColor hiCol("#4f7eff");

        // 1. Columns (left & right)
        p.setPen(QPen(comp_ == RailingComponentKind::Column ? hiCol : dimCol,
                      comp_ == RailingComponentKind::Column ? 5.5 : 4.0));
        p.drawLine(QPointF(xL, yFaceL), QPointF(xL, yBotL));
        p.drawLine(QPointF(xR, yFaceR), QPointF(xR, yBotR));

        // 2. Horizontal rails (upper & lower crossbars)
        p.setPen(QPen(comp_ == RailingComponentKind::HorizontalRail ? hiCol : dimCol,
                      comp_ == RailingComponentKind::HorizontalRail ? 5.2 : 3.4));
        const double yRailTopL = yFaceL + 22.0, yRailTopR = yFaceR + 22.0;
        const double yRailBotL = yBotL - 22.0,  yRailBotR = yBotR - 22.0;
        p.drawLine(QPointF(xL, yRailTopL), QPointF(xR, yRailTopR));
        p.drawLine(QPointF(xL, yRailBotL), QPointF(xR, yRailBotR));

        // 3. Vertical posts (4 interior balusters)
        p.setPen(QPen(comp_ == RailingComponentKind::VerticalPost ? hiCol : dimCol,
                      comp_ == RailingComponentKind::VerticalPost ? 4.4 : 2.6));
        for (int i = 1; i <= 4; ++i) {
            const double t = i / 5.0;
            const double px = xL + t * (xR - xL);
            const double py0 = yRailTopL + t * (yRailTopR - yRailTopL);
            const double py1 = yRailBotL + t * (yRailBotR - yRailBotL);
            p.drawLine(QPointF(px, py0), QPointF(px, py1));
        }

        // 4. Face tube (top handrail)
        p.setPen(QPen(comp_ == RailingComponentKind::FaceTube ? hiCol : dimCol,
                      comp_ == RailingComponentKind::FaceTube ? 5.8 : 4.2));
        p.drawLine(QPointF(xL - 22.0, yFaceL + 22.0 * std::tan(slopeRad) * 0.48),
                   QPointF(xR + 22.0, yFaceR - 22.0 * std::tan(slopeRad) * 0.48));

        // Angle label
        p.setPen(QColor("#38bdf8"));
        QFont f("Segoe UI");
        f.setPixelSize(11);
        f.setBold(true);
        p.setFont(f);
        const char *compName =
            comp_ == RailingComponentKind::HorizontalRail ? "Horizontal rail" :
            comp_ == RailingComponentKind::Column ? "Column" :
            comp_ == RailingComponentKind::VerticalPost ? "Vertical post" : "Face tube";
        p.drawText(QRectF(10, 6, width() - 20, 18), Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("Active: %1   |   θ = %2°").arg(compName).arg(thetaDeg_, 0, 'f', 2));
    }

private:
    RailingComponentKind comp_ = RailingComponentKind::HorizontalRail;
    double thetaDeg_ = 80.0;
};

} // namespace

AddRailingPartDialog::AddRailingPartDialog(DocumentController &controller, QWidget *parent)
    : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint), controller_(controller) {
    setObjectName("addRailingPartDialog");
    setWindowTitle("Add railing part");
    setFixedSize(943, 624);

    setupUi();
    syncControlEnablement();
    refreshPreview();
}

AddRailingPartDialog::~AddRailingPartDialog() = default;

void AddRailingPartDialog::showEvent(QShowEvent *event) {
    QDialog::showEvent(event);
    const QRect avail = screen() ? screen()->availableGeometry() : QRect(0, 0, 1366, 728);
    QPoint pos = parentWidget()
        ? parentWidget()->mapToGlobal(
              QPoint((parentWidget()->width() - width()) / 2,
                     (parentWidget()->height() - height()) / 2))
        : QPoint(avail.left() + (avail.width() - width()) / 2,
                 avail.top() + (avail.height() - height()) / 2);
    pos.setX(std::clamp(pos.x(), avail.left() + 4, std::max(avail.left() + 4, avail.right() - width() - 4)));
    pos.setY(std::clamp(pos.y(), avail.top() + 4, std::max(avail.top() + 4, avail.bottom() - height() - 4)));
    move(pos);
    QTimer::singleShot(40, this, [this] { refreshPreview(); });
}

RailingPartSpec AddRailingPartDialog::currentSpec() const {
    return spec_;
}

void AddRailingPartDialog::setupUi() {
    setStyleSheet(
        "QDialog#addRailingPartDialog { background:#f0f2f5; border:1px solid #8fa3b8; }"
        "QGroupBox { background:#f8fafc; border:1px solid #cbd5e1; border-radius:2px; margin-top:7px; font:bold 11px 'Segoe UI'; color:#1e3a5f; }"
        "QGroupBox::title { subcontrol-origin: margin; left:8px; padding:0 4px; }"
        "QLabel { color:#1e293b; font:11px 'Segoe UI'; background:transparent; }"
        "QRadioButton, QCheckBox { color:#1e293b; font:11px 'Segoe UI'; spacing:5px; }"
        "QRadioButton:disabled, QLabel:disabled { color:#94a3b8; }"
        "QLineEdit, QComboBox, QSpinBox { background:#ffffff; border:1px solid #b0bec5; padding:1px 4px; font:11px 'Segoe UI'; min-height:20px; }"
        "QLineEdit:disabled, QComboBox:disabled, QSpinBox:disabled { background:#e9eef4; color:#94a3b8; }"
        "QPushButton { background:#ffffff; border:1px solid #94a3b8; padding:3px 12px; font:11px 'Segoe UI'; }"
        "QPushButton:hover { background:#e6f0fa; border-color:#2563eb; }");

    auto *rootLay = new QVBoxLayout(this);
    rootLay->setContentsMargins(0, 0, 0, 0);
    rootLay->setSpacing(0);

    // Title bar + TubeKit subtitle banner
    auto *titleBar = new QFrame(this);
    titleBar->setFixedHeight(28);
    titleBar->setStyleSheet("QFrame { background:#ffffff; border-bottom:1px solid #e2e8f0; }");
    auto *titleLay = new QHBoxLayout(titleBar);
    titleLay->setContentsMargins(10, 0, 2, 0);
    auto *titleLbl = new QLabel("Add railing part", titleBar);
    titleLbl->setStyleSheet("font:12px 'Segoe UI'; color:#0f172a;");
    titleLay->addWidget(titleLbl);
    titleLay->addStretch(1);
    auto *closeBtn = new QPushButton(QStringLiteral("×"), titleBar);
    closeBtn->setObjectName("railingCloseBtn");
    closeBtn->setFixedSize(34, 26);
    closeBtn->setAutoDefault(false);
    closeBtn->setStyleSheet(
        "QPushButton { border:0; background:transparent; font:16px 'Segoe UI'; color:#475569; }"
        "QPushButton:hover { background:#ef4444; color:#ffffff; }");
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    titleLay->addWidget(closeBtn);
    rootLay->addWidget(titleBar);

    auto *banner = new QFrame(this);
    banner->setFixedHeight(44);
    banner->setStyleSheet("QFrame { background:#f8fafc; border-bottom:1px solid #cbd5e1; }");
    auto *banLay = new QVBoxLayout(banner);
    banLay->setContentsMargins(10, 3, 10, 3);
    banLay->setSpacing(1);
    auto *h1 = new QLabel("Add railing part", banner);
    h1->setStyleSheet("font:bold 13px 'Segoe UI'; color:#0f172a;");
    auto *h2 = new QLabel("Enter para to create single part", banner);
    h2->setStyleSheet("font:11px 'Segoe UI'; color:#475569;");
    banLay->addWidget(h1);
    banLay->addWidget(h2);
    rootLay->addWidget(banner);

    // Body: [Left+Middle 3-column form matching TubeKit 06a] | [Right Assembly + 3D Preview]
    auto *body = new QWidget(this);
    auto *bodyLay = new QHBoxLayout(body);
    bodyLay->setContentsMargins(8, 6, 8, 6);
    bodyLay->setSpacing(8);

    auto *leftCol = new QWidget(body);
    leftCol->setFixedWidth(586);
    auto *leftLay = new QVBoxLayout(leftCol);
    leftLay->setContentsMargins(0, 0, 0, 0);
    leftLay->setSpacing(6);

    // 1. Select part (spans across Col 1 + Col 2)
    auto *selGroup = new QGroupBox("Select part", leftCol);
    auto *selLay = new QHBoxLayout(selGroup);
    selLay->setContentsMargins(10, 12, 10, 6);
    auto *compBtnGrp = new QButtonGroup(this);
    compHorizRadio_ = new QRadioButton("Horizontal rail", selGroup);
    compHorizRadio_->setObjectName("railingCompHoriz");
    compHorizRadio_->setChecked(true);
    compColRadio_ = new QRadioButton("Column", selGroup);
    compColRadio_->setObjectName("railingCompColumn");
    compPostRadio_ = new QRadioButton("Vertical post", selGroup);
    compPostRadio_->setObjectName("railingCompPost");
    compFaceRadio_ = new QRadioButton("Face tube", selGroup);
    compFaceRadio_->setObjectName("railingCompFace");
    compBtnGrp->addButton(compHorizRadio_, 0);
    compBtnGrp->addButton(compColRadio_, 1);
    compBtnGrp->addButton(compPostRadio_, 2);
    compBtnGrp->addButton(compFaceRadio_, 3);
    selLay->addWidget(compHorizRadio_);
    selLay->addWidget(compColRadio_);
    selLay->addWidget(compPostRadio_);
    selLay->addWidget(compFaceRadio_);
    leftLay->addWidget(selGroup);

    // Two side-by-side parameter columns: [Col 1: Part + Angle + End] | [Col 2: Tube surface hole]
    auto *colsWrap = new QWidget(leftCol);
    auto *colsLay = new QHBoxLayout(colsWrap);
    colsLay->setContentsMargins(0, 0, 0, 0);
    colsLay->setSpacing(8);

    auto *col1 = new QWidget(colsWrap);
    col1->setFixedWidth(262);
    auto *col1Lay = new QVBoxLayout(col1);
    col1Lay->setContentsMargins(0, 0, 0, 0);
    col1Lay->setSpacing(6);

    // 2. Part para (vertical form matching TubeKit 06a)
    const auto &sysCfg = controller_.systemConfig();
    const SystemUnitMode unitMode = sysCfg.systemUnit;
    const bool useRadius = (sysCfg.circleExpression == CircleExpressionMode::Radius);
    const QString unitStr = QString::fromLatin1(systemUnitSuffix(unitMode));
    const QString circleLabelStr = useRadius ? QStringLiteral("Radius:") : QStringLiteral("Dia:");
    const auto fmtInit = [unitMode](double mmVal) {
        return (unitMode == SystemUnitMode::Metric)
            ? QString::number(mmVal, 'g', 10)
            : QString::number(mmToSystemUnit(mmVal, unitMode), 'g', 8);
    };

    auto *partGroup = new QGroupBox("Part para", col1);
    auto *partGrid = new QGridLayout(partGroup);
    partGrid->setContentsMargins(8, 12, 8, 8);
    partGrid->setHorizontalSpacing(6);
    partGrid->setVerticalSpacing(6);

    partGrid->addWidget(new QLabel("Main tube:", partGroup), 0, 0);
    mainShapeCombo_ = new QComboBox(partGroup);
    mainShapeCombo_->setObjectName("railingMainShapeCombo");
    mainShapeCombo_->addItems({"Circle", "Rectangle"});
    mainShapeCombo_->setFixedWidth(96);
    partGrid->addWidget(mainShapeCombo_, 0, 1, 1, 2);

    partGrid->addWidget(new QLabel("Measure length:", partGroup), 1, 0);
    measureLenEdit_ = new QLineEdit(fmtInit(500.0), partGroup);
    measureLenEdit_->setObjectName("railingMeasureLenEdit");
    measureLenEdit_->setFixedWidth(74);
    partGrid->addWidget(measureLenEdit_, 1, 1);
    partGrid->addWidget(new QLabel(unitStr, partGroup), 1, 2);

    partGrid->addWidget(new QLabel("Thickness:", partGroup), 2, 0);
    wallEdit_ = new QLineEdit(fmtInit(3.0), partGroup);
    wallEdit_->setObjectName("railingWallEdit");
    wallEdit_->setFixedWidth(74);
    partGrid->addWidget(wallEdit_, 2, 1);
    partGrid->addWidget(new QLabel(unitStr, partGroup), 2, 2);

    mainDiaLbl_ = new QLabel(circleLabelStr, partGroup);
    mainDiaLbl_->setObjectName("railingMainDiaLabel");
    partGrid->addWidget(mainDiaLbl_, 3, 0);
    mainDiaEdit_ = new QLineEdit(fmtInit(useRadius ? 25.0 : 50.0), partGroup);
    mainDiaEdit_->setObjectName("railingMainDiaEdit");
    mainDiaEdit_->setFixedWidth(74);
    partGrid->addWidget(mainDiaEdit_, 3, 1);
    partGrid->addWidget(new QLabel(unitStr, partGroup), 3, 2);

    mainRectWidget_ = new QWidget(partGroup);
    auto *mrLay = new QHBoxLayout(mainRectWidget_);
    mrLay->setContentsMargins(0, 0, 0, 0);
    mrLay->setSpacing(3);
    mrLay->addWidget(new QLabel("W:", mainRectWidget_));
    mainWidthEdit_ = new QLineEdit(fmtInit(50.0), mainRectWidget_);
    mainWidthEdit_->setObjectName("railingMainWidthEdit");
    mainWidthEdit_->setFixedWidth(44);
    mrLay->addWidget(mainWidthEdit_);
    mrLay->addWidget(new QLabel("H:", mainRectWidget_));
    mainHeightEdit_ = new QLineEdit(fmtInit(30.0), mainRectWidget_);
    mainHeightEdit_->setObjectName("railingMainHeightEdit");
    mainHeightEdit_->setFixedWidth(44);
    mrLay->addWidget(mainHeightEdit_);
    mrLay->addWidget(new QLabel("R:", mainRectWidget_));
    mainCornerREdit_ = new QLineEdit(fmtInit(3.0), mainRectWidget_);
    mainCornerREdit_->setObjectName("railingMainCornerREdit");
    mainCornerREdit_->setFixedWidth(38);
    mrLay->addWidget(mainCornerREdit_);
    mrLay->addStretch(1);
    mainRectWidget_->setVisible(false);
    partGrid->addWidget(mainRectWidget_, 4, 0, 1, 3);
    col1Lay->addWidget(partGroup);

    // 3. Angle config (matching TubeKit 06a)
    auto *angGroup = new QGroupBox("Angle config", col1);
    auto *angGrid = new QGridLayout(angGroup);
    angGrid->setContentsMargins(8, 12, 8, 8);
    angGrid->setHorizontalSpacing(5);
    angGrid->setVerticalSpacing(6);
    auto *angBtnGrp = new QButtonGroup(this);
    angleRadio_ = new QRadioButton("Angle(θ):", angGroup);
    angleRadio_->setObjectName("railingAngleRadio");
    angleRadio_->setChecked(true);
    angBtnGrp->addButton(angleRadio_, 0);
    angGrid->addWidget(angleRadio_, 0, 0, 1, 2);
    angleEdit_ = new QLineEdit("80", angGroup);
    angleEdit_->setObjectName("railingAngleEdit");
    angleEdit_->setFixedWidth(68);
    angGrid->addWidget(angleEdit_, 0, 2);
    angGrid->addWidget(new QLabel(QStringLiteral("°"), angGroup), 0, 3);

    ratioRadio_ = new QRadioButton("Ratio:", angGroup);
    ratioRadio_->setObjectName("railingRatioRadio");
    angBtnGrp->addButton(ratioRadio_, 1);
    angGrid->addWidget(ratioRadio_, 1, 0);
    angGrid->addWidget(new QLabel("Railing W:", angGroup), 1, 1);
    ratioWEdit_ = new QLineEdit(fmtInit(200.0), angGroup);
    ratioWEdit_->setObjectName("railingRatioWEdit");
    ratioWEdit_->setFixedWidth(68);
    angGrid->addWidget(ratioWEdit_, 1, 2);
    angGrid->addWidget(new QLabel(unitStr, angGroup), 1, 3);

    angGrid->addWidget(new QLabel("Railing H:", angGroup), 2, 1);
    ratioHEdit_ = new QLineEdit(fmtInit(100.0), angGroup);
    ratioHEdit_->setObjectName("railingRatioHEdit");
    ratioHEdit_->setFixedWidth(68);
    angGrid->addWidget(ratioHEdit_, 2, 2);
    angGrid->addWidget(new QLabel(unitStr, angGroup), 2, 3);
    col1Lay->addWidget(angGroup);

    // 4. End surface para
    auto *endGroup = new QGroupBox("End surface para", col1);
    auto *endGrid = new QGridLayout(endGroup);
    endGrid->setContentsMargins(8, 12, 8, 8);
    endGrid->setHorizontalSpacing(6);
    endGrid->setVerticalSpacing(5);
    endGrid->addWidget(new QLabel("End surface tube:", endGroup), 0, 0);
    endShapeCombo_ = new QComboBox(endGroup);
    endShapeCombo_->setObjectName("railingEndShapeCombo");
    endShapeCombo_->addItems({"Rectangle", "Circle"});
    endShapeCombo_->setFixedWidth(96);
    endGrid->addWidget(endShapeCombo_, 0, 1, 1, 2);
    endDiaLbl_ = new QLabel(circleLabelStr, endGroup);
    endDiaEdit_ = new QLineEdit(fmtInit(useRadius ? 30.0 : 60.0), endGroup);
    endDiaEdit_->setObjectName("railingEndDiaEdit");
    endDiaEdit_->setFixedWidth(68);
    endDiaUnitLbl_ = new QLabel(unitStr, endGroup);
    endGrid->addWidget(endDiaLbl_, 1, 0);
    endGrid->addWidget(endDiaEdit_, 1, 1);
    endGrid->addWidget(endDiaUnitLbl_, 1, 2);
    col1Lay->addWidget(endGroup);
    col1Lay->addStretch(1);
    colsLay->addWidget(col1);

    // 5. Column 2: Tube surface hole (checkable, enabled only for Horizontal rail)
    surfaceHoleGroup_ = new QGroupBox("Tube surface hole", colsWrap);
    surfaceHoleGroup_->setObjectName("railingSurfaceHoleGroup");
    surfaceHoleGroup_->setCheckable(true);
    surfaceHoleGroup_->setChecked(true);
    auto *shLay = new QVBoxLayout(surfaceHoleGroup_);
    shLay->setContentsMargins(10, 14, 10, 8);
    shLay->setSpacing(6);

    auto *spTopRow = new QHBoxLayout();
    spTopRow->addWidget(new QLabel("Tube splicing:", surfaceHoleGroup_));
    splicingCombo_ = new QComboBox(surfaceHoleGroup_);
    splicingCombo_->setObjectName("railingSplicingCombo");
    splicingCombo_->addItems({"Rectangle", "Circle"});
    splicingCombo_->setFixedWidth(104);
    spTopRow->addWidget(splicingCombo_);
    spTopRow->addStretch(1);
    shLay->addLayout(spTopRow);

    splicingRectWidget_ = new QWidget(surfaceHoleGroup_);
    auto *srGrid = new QGridLayout(splicingRectWidget_);
    srGrid->setContentsMargins(0, 0, 0, 0);
    srGrid->setHorizontalSpacing(6);
    srGrid->setVerticalSpacing(5);
    srGrid->addWidget(new QLabel("Corner radius:", splicingRectWidget_), 0, 0);
    splicingCornerREdit_ = new QLineEdit(fmtInit(3.0), splicingRectWidget_);
    splicingCornerREdit_->setFixedWidth(78);
    srGrid->addWidget(splicingCornerREdit_, 0, 1);
    srGrid->addWidget(new QLabel(unitStr, splicingRectWidget_), 0, 2);

    srGrid->addWidget(new QLabel("Side (A):", splicingRectWidget_), 1, 0);
    sideAEdit_ = new QLineEdit(fmtInit(30.0), splicingRectWidget_);
    sideAEdit_->setObjectName("railingSideAEdit");
    sideAEdit_->setFixedWidth(78);
    srGrid->addWidget(sideAEdit_, 1, 1);
    srGrid->addWidget(new QLabel(unitStr, splicingRectWidget_), 1, 2);

    srGrid->addWidget(new QLabel("Side (B):", splicingRectWidget_), 2, 0);
    sideBEdit_ = new QLineEdit(fmtInit(30.0), splicingRectWidget_);
    sideBEdit_->setObjectName("railingSideBEdit");
    sideBEdit_->setFixedWidth(78);
    srGrid->addWidget(sideBEdit_, 2, 1);
    srGrid->addWidget(new QLabel(unitStr, splicingRectWidget_), 2, 2);
    srGrid->setColumnStretch(3, 1);
    shLay->addWidget(splicingRectWidget_);

    splicingCircWidget_ = new QWidget(surfaceHoleGroup_);
    auto *scLay = new QHBoxLayout(splicingCircWidget_);
    scLay->setContentsMargins(0, 0, 0, 0);
    scLay->setSpacing(6);
    scLay->addWidget(new QLabel(circleLabelStr, splicingCircWidget_));
    splicingDiaEdit_ = new QLineEdit(fmtInit(useRadius ? 12.5 : 25.0), splicingCircWidget_);
    splicingDiaEdit_->setObjectName("railingSplicingDiaEdit");
    splicingDiaEdit_->setFixedWidth(78);
    scLay->addWidget(splicingDiaEdit_);
    scLay->addWidget(new QLabel(unitStr, splicingCircWidget_));
    scLay->addStretch(1);
    splicingCircWidget_->setVisible(false);
    shLay->addWidget(splicingCircWidget_);

    shLay->addSpacing(6);

    // Array mode (2 rows matching TubeKit 06a)
    auto *arrGrid = new QGridLayout();
    arrGrid->setHorizontalSpacing(6);
    arrGrid->setVerticalSpacing(5);
    arrGrid->addWidget(new QLabel("Array mode:", surfaceHoleGroup_), 0, 0);
    auto *arrGrp = new QButtonGroup(this);
    maxIntRadio_ = new QRadioButton("Max interval:", surfaceHoleGroup_);
    maxIntRadio_->setObjectName("railingMaxIntervalRadio");
    maxIntRadio_->setChecked(true);
    arrGrp->addButton(maxIntRadio_, 0);
    arrGrid->addWidget(maxIntRadio_, 0, 1);
    maxIntEdit_ = new QLineEdit(fmtInit(80.0), surfaceHoleGroup_);
    maxIntEdit_->setObjectName("railingMaxIntervalEdit");
    maxIntEdit_->setFixedWidth(68);
    arrGrid->addWidget(maxIntEdit_, 0, 2);
    arrGrid->addWidget(new QLabel(unitStr, surfaceHoleGroup_), 0, 3);

    holeCntRadio_ = new QRadioButton("Hole count:", surfaceHoleGroup_);
    holeCntRadio_->setObjectName("railingHoleCountRadio");
    arrGrp->addButton(holeCntRadio_, 1);
    arrGrid->addWidget(holeCntRadio_, 1, 1);
    holeCntSpin_ = new QSpinBox(surfaceHoleGroup_);
    holeCntSpin_->setObjectName("railingHoleCountSpin");
    holeCntSpin_->setRange(1, 128);
    holeCntSpin_->setValue(3);
    holeCntSpin_->setFixedWidth(68);
    arrGrid->addWidget(holeCntSpin_, 1, 2);
    arrGrid->setColumnStretch(4, 1);
    shLay->addLayout(arrGrid);

    // End gap (2 rows matching TubeKit 06a)
    auto *gapGrid = new QGridLayout();
    gapGrid->setHorizontalSpacing(6);
    gapGrid->setVerticalSpacing(5);
    gapGrid->addWidget(new QLabel("End gap:", surfaceHoleGroup_), 0, 0);
    auto *gapGrp = new QButtonGroup(this);
    distGapRadio_ = new QRadioButton("Distributed", surfaceHoleGroup_);
    distGapRadio_->setObjectName("railingDistGapRadio");
    distGapRadio_->setChecked(true);
    gapGrp->addButton(distGapRadio_, 0);
    gapGrid->addWidget(distGapRadio_, 0, 1, 1, 2);

    custGapRadio_ = new QRadioButton("Custom:", surfaceHoleGroup_);
    custGapRadio_->setObjectName("railingCustomGapRadio");
    gapGrp->addButton(custGapRadio_, 1);
    gapGrid->addWidget(custGapRadio_, 1, 1);
    custGapEdit_ = new QLineEdit(fmtInit(80.0), surfaceHoleGroup_);
    custGapEdit_->setObjectName("railingCustomGapEdit");
    custGapEdit_->setFixedWidth(68);
    gapGrid->addWidget(custGapEdit_, 1, 2);
    gapGrid->addWidget(new QLabel(unitStr, surfaceHoleGroup_), 1, 3);
    gapGrid->setColumnStretch(4, 1);
    shLay->addLayout(gapGrid);

    // Hole type & Assembly type rows
    auto *htGrid = new QGridLayout();
    htGrid->setHorizontalSpacing(8);
    htGrid->setVerticalSpacing(5);
    htGrid->addWidget(new QLabel("Hole type:", surfaceHoleGroup_), 0, 0);
    auto *htGrp = new QButtonGroup(this);
    oneSideRadio_ = new QRadioButton("One side", surfaceHoleGroup_);
    oneSideRadio_->setObjectName("railingOneSideRadio");
    oneSideRadio_->setChecked(true);
    twoSideRadio_ = new QRadioButton("Two-side", surfaceHoleGroup_);
    twoSideRadio_->setObjectName("railingTwoSideRadio");
    htGrp->addButton(oneSideRadio_, 0);
    htGrp->addButton(twoSideRadio_, 1);
    htGrid->addWidget(oneSideRadio_, 0, 1);
    htGrid->addWidget(twoSideRadio_, 0, 2);

    htGrid->addWidget(new QLabel("Assembly type:", surfaceHoleGroup_), 1, 0);
    auto *asGrp = new QButtonGroup(this);
    markAssyRadio_ = new QRadioButton("Mark", surfaceHoleGroup_);
    markAssyRadio_->setObjectName("railingMarkRadio");
    insertAssyRadio_ = new QRadioButton("Insert", surfaceHoleGroup_);
    insertAssyRadio_->setObjectName("railingInsertRadio");
    insertAssyRadio_->setChecked(true);
    asGrp->addButton(markAssyRadio_, 0);
    asGrp->addButton(insertAssyRadio_, 1);
    htGrid->addWidget(markAssyRadio_, 1, 1);
    htGrid->addWidget(insertAssyRadio_, 1, 2);
    htGrid->setColumnStretch(3, 1);
    shLay->addLayout(htGrid);

    holeSummaryLbl_ = new QLabel(surfaceHoleGroup_);
    holeSummaryLbl_->setObjectName("railingHoleSummaryLbl");
    holeSummaryLbl_->setStyleSheet("color:#0369a1; font:10px 'Segoe UI';");
    shLay->addWidget(holeSummaryLbl_);
    shLay->addStretch(1);

    colsLay->addWidget(surfaceHoleGroup_, 1);
    leftLay->addWidget(colsWrap, 1);
    bodyLay->addWidget(leftCol);

    // Right preview column
    auto *rightCol = new QFrame(body);
    rightCol->setStyleSheet("QFrame { background:#20242b; border:1px solid #475569; }");
    auto *rightLay = new QVBoxLayout(rightCol);
    rightLay->setContentsMargins(4, 4, 4, 4);
    rightLay->setSpacing(4);

    auto *assyWidget = new RailingAssemblyHighlightWidget(rightCol);
    assyWidget->setObjectName("railingAssemblyHighlight");
    assemblyHighlight_ = assyWidget;
    rightLay->addWidget(assyWidget);

    previewViewer_ = new TubeViewerWidget(rightCol);
    previewViewer_->setObjectName("railingPreviewViewer");
    previewViewer_->setShowTubeInfo(false);
    rightLay->addWidget(previewViewer_, 1);
    bodyLay->addWidget(rightCol, 1);

    rootLay->addWidget(body, 1);

    // Footer
    auto *footer = new QFrame(this);
    footer->setFixedHeight(40);
    footer->setStyleSheet("QFrame { background:#e8edf3; border-top:1px solid #cbd5e1; }");
    auto *footLay = new QHBoxLayout(footer);
    footLay->setContentsMargins(10, 4, 10, 4);
    errorLabel_ = new QLabel(footer);
    errorLabel_->setObjectName("railingErrorLabel");
    errorLabel_->setStyleSheet("color:#b42318; font:11px 'Segoe UI';");
    footLay->addWidget(errorLabel_, 1);

    confirmBtn_ = new QPushButton("Confirm", footer);
    confirmBtn_->setObjectName("railingConfirmBtn");
    confirmBtn_->setFixedSize(84, 28);
    confirmBtn_->setAutoDefault(false);
    confirmBtn_->setStyleSheet(
        "QPushButton { background:#2563eb; border:1px solid #1d4ed8; color:#ffffff; font-weight:bold; }"
        "QPushButton:hover { background:#1d4ed8; }");
    footLay->addWidget(confirmBtn_);

    cancelBtn_ = new QPushButton("Cancel", footer);
    cancelBtn_->setObjectName("railingCancelBtn");
    cancelBtn_->setFixedSize(84, 28);
    cancelBtn_->setAutoDefault(false);
    footLay->addWidget(cancelBtn_);
    rootLay->addWidget(footer);

    // Connect signals
    const auto triggerSync = [this] {
        if (syncing_) return;
        syncControlEnablement();
        refreshPreview();
    };
    for (QRadioButton *rb : {compHorizRadio_, compColRadio_, compPostRadio_, compFaceRadio_,
                             angleRadio_, ratioRadio_, maxIntRadio_, holeCntRadio_,
                             distGapRadio_, custGapRadio_, oneSideRadio_, twoSideRadio_,
                             markAssyRadio_, insertAssyRadio_}) {
        connect(rb, &QRadioButton::toggled, this, triggerSync);
    }
    for (QComboBox *cb : {mainShapeCombo_, endShapeCombo_, splicingCombo_}) {
        connect(cb, &QComboBox::currentIndexChanged, this, triggerSync);
    }
    connect(surfaceHoleGroup_, &QGroupBox::toggled, this, triggerSync);
    connect(holeCntSpin_, &QSpinBox::valueChanged, this, triggerSync);
    for (QLineEdit *ed : {measureLenEdit_, wallEdit_, mainDiaEdit_, mainWidthEdit_,
                          mainHeightEdit_, mainCornerREdit_, angleEdit_, ratioWEdit_,
                          ratioHEdit_, endDiaEdit_, splicingCornerREdit_, sideAEdit_,
                          sideBEdit_, splicingDiaEdit_, maxIntEdit_, custGapEdit_}) {
        connect(ed, &QLineEdit::textEdited, this, triggerSync);
    }
    connect(confirmBtn_, &QPushButton::clicked, this, &AddRailingPartDialog::onConfirmClicked);
    connect(cancelBtn_, &QPushButton::clicked, this, &QDialog::reject);
}

void AddRailingPartDialog::syncControlEnablement() {
    const bool mainRect = (mainShapeCombo_->currentIndex() == 1);
    mainDiaLbl_->setVisible(!mainRect);
    mainDiaEdit_->setVisible(!mainRect);
    mainRectWidget_->setVisible(mainRect);

    const bool useRatio = ratioRadio_->isChecked();
    angleEdit_->setEnabled(!useRatio);
    ratioWEdit_->setEnabled(useRatio);
    ratioHEdit_->setEnabled(useRatio);

    const bool endCircle = (endShapeCombo_->currentIndex() == 1);
    endDiaLbl_->setVisible(endCircle);
    endDiaEdit_->setVisible(endCircle);
    endDiaUnitLbl_->setVisible(endCircle);

    // Bounded ineligible guard per RS-01: Tube surface hole enabled ONLY for Horizontal rail
    const bool isHorizRail = compHorizRadio_->isChecked();
    surfaceHoleGroup_->setEnabled(isHorizRail);

    const bool spliceCircle = (splicingCombo_->currentIndex() == 1);
    splicingRectWidget_->setVisible(!spliceCircle);
    splicingCircWidget_->setVisible(spliceCircle);

    const bool useCount = holeCntRadio_->isChecked();
    maxIntEdit_->setEnabled(!useCount);
    holeCntSpin_->setEnabled(useCount);

    custGapEdit_->setEnabled(custGapRadio_->isChecked());
}

void AddRailingPartDialog::readSpecFromUi() {
    const auto &sysCfg = controller_.systemConfig();
    const SystemUnitMode unitMode = sysCfg.systemUnit;
    const bool useRadius = (sysCfg.circleExpression == CircleExpressionMode::Radius);
    const auto parseLinMm = [unitMode](const QLineEdit *ed, double fallbackMm) {
        if (!ed) return fallbackMm;
        bool ok = false;
        const double v = QLocale::c().toDouble(ed->text().trimmed(), &ok);
        return (ok && std::isfinite(v)) ? systemUnitToMm(v, unitMode) : fallbackMm;
    };
    const auto parseCircleDiaMm = [unitMode, useRadius](const QLineEdit *ed, double fallbackDiaMm) {
        if (!ed) return fallbackDiaMm;
        bool ok = false;
        const double v = QLocale::c().toDouble(ed->text().trimmed(), &ok);
        if (!ok || !std::isfinite(v)) return fallbackDiaMm;
        return systemUnitToMm(useRadius ? v * 2.0 : v, unitMode);
    };

    if (compHorizRadio_->isChecked()) spec_.component = RailingComponentKind::HorizontalRail;
    else if (compColRadio_->isChecked()) spec_.component = RailingComponentKind::Column;
    else if (compPostRadio_->isChecked()) spec_.component = RailingComponentKind::VerticalPost;
    else spec_.component = RailingComponentKind::FaceTube;

    spec_.mainIsRectangle = (mainShapeCombo_->currentIndex() == 1);
    spec_.measureLengthMm = parseLinMm(measureLenEdit_, spec_.measureLengthMm);
    spec_.wallThicknessMm = parseLinMm(wallEdit_, spec_.wallThicknessMm);
    spec_.diameterMm = parseCircleDiaMm(mainDiaEdit_, spec_.diameterMm);
    spec_.widthMm = parseLinMm(mainWidthEdit_, spec_.widthMm);
    spec_.heightMm = parseLinMm(mainHeightEdit_, spec_.heightMm);
    spec_.cornerRadiusMm = parseLinMm(mainCornerREdit_, spec_.cornerRadiusMm);

    spec_.useRatio = ratioRadio_->isChecked();
    spec_.angleDeg = parseRailingNum(angleEdit_, spec_.angleDeg);
    spec_.railingWMm = parseLinMm(ratioWEdit_, spec_.railingWMm);
    spec_.railingHMm = parseLinMm(ratioHEdit_, spec_.railingHMm);

    spec_.endIsCircle = (endShapeCombo_->currentIndex() == 1);
    spec_.endDiameterMm = parseCircleDiaMm(endDiaEdit_, spec_.endDiameterMm);

    spec_.surfaceHoleEnabled = surfaceHoleGroup_->isEnabled() && surfaceHoleGroup_->isChecked();
    spec_.splicingIsCircle = (splicingCombo_->currentIndex() == 1);
    spec_.splicingCornerRMm = parseLinMm(splicingCornerREdit_, spec_.splicingCornerRMm);
    spec_.sideAMm = parseLinMm(sideAEdit_, spec_.sideAMm);
    spec_.sideBMm = parseLinMm(sideBEdit_, spec_.sideBMm);
    spec_.splicingDiameterMm = parseCircleDiaMm(splicingDiaEdit_, spec_.splicingDiameterMm);

    spec_.useHoleCount = holeCntRadio_->isChecked();
    spec_.maxIntervalMm = parseLinMm(maxIntEdit_, spec_.maxIntervalMm);
    spec_.holeCount = holeCntSpin_->value();

    spec_.customEndGap = custGapRadio_->isChecked();
    spec_.customEndGapMm = parseLinMm(custGapEdit_, spec_.customEndGapMm);

    spec_.twoSide = twoSideRadio_->isChecked();
    spec_.insertAssembly = insertAssyRadio_->isChecked();
}

void AddRailingPartDialog::refreshPreview() {
    readSpecFromUi();
    errorLabel_->clear();

    const double theta = effectiveRailingAngleDeg(spec_);
    if (auto *assy = static_cast<RailingAssemblyHighlightWidget *>(assemblyHighlight_)) {
        assy->setState(spec_.component, theta);
    }

    if (spec_.component == RailingComponentKind::HorizontalRail && spec_.surfaceHoleEnabled) {
        const auto layout = computeRailingHoleLayout(spec_);
        if (layout.valid) {
            const SystemUnitMode unitMode = controller_.systemConfig().systemUnit;
            holeSummaryLbl_->setText(
                QStringLiteral("Computed holes: %1   |   Horizontal clear gap: %2 %3")
                    .arg(layout.holeCount)
                    .arg(mmToSystemUnit(layout.actualHorizontalGapMm, unitMode), 0, 'f',
                         unitMode == SystemUnitMode::Imperial ? 3 : 2)
                    .arg(QString::fromLatin1(systemUnitSuffix(unitMode))));
        } else {
            holeSummaryLbl_->setText(QString::fromStdString(layout.error));
        }
    } else {
        holeSummaryLbl_->clear();
    }

    CompiledAuthoringPart compiled;
    std::string err;
    if (!compileRailingPart(spec_, &compiled, &err)) {
        errorLabel_->setText(QString::fromStdString(err));
        previewViewer_->clearAll();
        return;
    }

    try {
        auto builder = GeometryFactory::createPartBuilder();
        auto analyzer = GeometryFactory::createTubeAnalyzer();
        auto extracted = builder->buildAndExtractSmartDraw(compiled.drawSpec, 0.0, *analyzer);
        if (extracted.isErr()) {
            errorLabel_->setText(QString::fromStdString(extracted.error()));
            previewViewer_->clearAll();
            return;
        }
        if (isVisible()) {
            previewViewer_->clearAll();
            previewViewer_->setShowTube(true);
            previewViewer_->displayAnalyzerShape(*analyzer);
            previewViewer_->displayFeatureBoundaries(extracted.value().features);
            previewViewer_->fitAll();
        }
    } catch (const std::exception &e) {
        errorLabel_->setText(QString::fromUtf8(e.what()));
        if (isVisible()) previewViewer_->clearAll();
    } catch (...) {
    }
}

void AddRailingPartDialog::onConfirmClicked() {
    readSpecFromUi();
    errorLabel_->clear();

    CompiledAuthoringPart compiled;
    std::string err;
    if (!compileRailingPart(spec_, &compiled, &err)) {
        errorLabel_->setText(QString::fromStdString(err));
        return;
    }

    QString ctrlErr;
    if (!controller_.createCompiledAuthoringParts({compiled}, /*singleSmartDrawFlag=*/true, &ctrlErr)) {
        errorLabel_->setText(ctrlErr.isEmpty() ? QStringLiteral("Failed to create railing part.") : ctrlErr);
        return;
    }
    accept();
}

} // namespace ltc
