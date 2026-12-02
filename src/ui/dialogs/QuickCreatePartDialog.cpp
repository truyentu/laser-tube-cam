#include "QuickCreatePartDialog.h"
#include "../DocumentController.h"
#include "../TubeViewerWidget.h"
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/IPartBuilder.h>
#include <geometry/api/ITubeAnalyzer.h>
#include <pipeline/SourceGeometry.h>

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QRadioButton>
#include <QScreen>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTabBar>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace ltc {
namespace {

QString fmtNum(double v, int maxDec = 3) {
    if (!std::isfinite(v)) return QStringLiteral("0");
    if (std::abs(v) < 1e-9) v = 0.0;
    QString s = QString::number(v, 'f', maxDec);
    while (s.contains('.') && (s.endsWith('0') || s.endsWith('.'))) {
        const bool dot = s.endsWith('.');
        s.chop(1);
        if (dot) break;
    }
    return s.isEmpty() ? QStringLiteral("0") : s;
}

double parseDoubleOr(const QLineEdit *ed, double fallback, bool *okOut = nullptr) {
    if (!ed) {
        if (okOut) *okOut = false;
        return fallback;
    }
    bool ok = false;
    const double v = QLocale::c().toDouble(ed->text().trimmed(), &ok);
    if (okOut) *okOut = ok && std::isfinite(v);
    return (ok && std::isfinite(v)) ? v : fallback;
}

QIcon makeEndCutIcon(QuickEndCutKind kind, bool rightEnd) {
    QPixmap pm(24, 16);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(QColor("#1e293b"), 1.3));
    p.setBrush(QColor("#dbeafe"));

    QPainterPath path;
    if (!rightEnd) {
        switch (kind) {
        case QuickEndCutKind::StraightCut:
            path.addRect(QRectF(4, 2, 16, 12));
            break;
        case QuickEndCutKind::ConcaveArc:
            path.moveTo(4, 2);
            path.lineTo(20, 2);
            path.lineTo(20, 14);
            path.lineTo(4, 14);
            path.quadTo(10, 8, 4, 2);
            break;
        case QuickEndCutKind::ConvexArc:
            path.moveTo(8, 2);
            path.lineTo(20, 2);
            path.lineTo(20, 14);
            path.lineTo(8, 14);
            path.quadTo(2, 8, 8, 2);
            break;
        case QuickEndCutKind::ConcaveRhombus:
            path.moveTo(4, 2);
            path.lineTo(20, 2);
            path.lineTo(20, 14);
            path.lineTo(4, 14);
            path.lineTo(9, 8);
            path.closeSubpath();
            break;
        case QuickEndCutKind::ConvexRhombus:
            path.moveTo(9, 2);
            path.lineTo(20, 2);
            path.lineTo(20, 14);
            path.lineTo(9, 14);
            path.lineTo(3, 8);
            path.closeSubpath();
            break;
        }
    } else {
        switch (kind) {
        case QuickEndCutKind::StraightCut:
            path.addRect(QRectF(4, 2, 16, 12));
            break;
        case QuickEndCutKind::ConcaveArc:
            path.moveTo(4, 2);
            path.lineTo(20, 2);
            path.quadTo(14, 8, 20, 14);
            path.lineTo(4, 14);
            path.closeSubpath();
            break;
        case QuickEndCutKind::ConvexArc:
            path.moveTo(4, 2);
            path.lineTo(16, 2);
            path.quadTo(22, 8, 16, 14);
            path.lineTo(4, 14);
            path.closeSubpath();
            break;
        case QuickEndCutKind::ConcaveRhombus:
            path.moveTo(4, 2);
            path.lineTo(20, 2);
            path.lineTo(15, 8);
            path.lineTo(20, 14);
            path.lineTo(4, 14);
            path.closeSubpath();
            break;
        case QuickEndCutKind::ConvexRhombus:
            path.moveTo(4, 2);
            path.lineTo(15, 2);
            path.lineTo(21, 8);
            path.lineTo(15, 14);
            path.lineTo(4, 14);
            path.closeSubpath();
            break;
        }
    }
    p.drawPath(path);
    return QIcon(pm);
}

QIcon makeHoleShapeIcon(QuickHoleShape shape) {
    QPixmap pm(16, 16);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(QColor("#0284c7"), 1.4));
    p.setBrush(QColor("#e0f2fe"));
    switch (shape) {
    case QuickHoleShape::Circular:
        p.drawEllipse(QRectF(2.5, 2.5, 11, 11));
        break;
    case QuickHoleShape::Square:
        p.drawRect(QRectF(2.5, 2.5, 11, 11));
        break;
    case QuickHoleShape::Rhombus:
        p.drawPolygon(QPolygonF{{8, 2}, {14, 8}, {8, 14}, {2, 8}});
        break;
    case QuickHoleShape::Waist:
        p.drawRoundedRect(QRectF(1.5, 4, 13, 8), 4, 4);
        break;
    }
    return QIcon(pm);
}

QString holeSizeSummary(const QuickHoleRow &row, SystemUnitMode unitMode, CircleExpressionMode circleMode) {
    const int dec = (unitMode == SystemUnitMode::Imperial) ? 4 : 3;
    const auto toU = [unitMode](double mmVal) { return mmToSystemUnit(mmVal, unitMode); };
    switch (row.shape) {
    case QuickHoleShape::Circular:
        return (circleMode == CircleExpressionMode::Radius)
            ? QStringLiteral("R: %1").arg(fmtNum(toU(row.diameterMm * 0.5), dec))
            : QStringLiteral("Dia: %1").arg(fmtNum(toU(row.diameterMm), dec));
    case QuickHoleShape::Square:
        return row.chamferRMm > 1e-6
            ? QStringLiteral("%1×%2 R%3")
                  .arg(fmtNum(toU(row.widthMm), dec),
                       fmtNum(toU(row.heightMm), dec),
                       fmtNum(toU(row.chamferRMm), dec))
            : QStringLiteral("%1×%2")
                  .arg(fmtNum(toU(row.widthMm), dec),
                       fmtNum(toU(row.heightMm), dec));
    case QuickHoleShape::Rhombus:
    case QuickHoleShape::Waist:
        return QStringLiteral("%1×%2")
            .arg(fmtNum(toU(row.widthMm), dec),
                 fmtNum(toU(row.heightMm), dec));
    }
    return QStringLiteral("D=10");
}

class QuickSchematicWidget final : public QWidget {
public:
    explicit QuickSchematicWidget(QWidget *parent = nullptr) : QWidget(parent) {
        setFixedHeight(78);
    }
    void setState(const QuickCreateTubeSpec &tube,
                  const QuickPartTabSpec &tab,
                  SystemUnitMode unitMode,
                  CircleExpressionMode circleMode) {
        tube_ = tube;
        tab_ = tab;
        unitMode_ = unitMode;
        circleMode_ = circleMode;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), QColor("#1f242b"));
        p.setPen(QPen(QColor("#334155"), 1.0));
        p.drawRect(rect().adjusted(0, 0, -1, -1));

        const double x0 = 24.0;
        const double x1 = std::max(x0 + 40.0, width() - 24.0);
        const double yMid = height() * 0.52;
        const double halfH = 16.0;

        p.setPen(QPen(QColor("#38bdf8"), 1.5));
        p.setBrush(QColor(56, 189, 248, 28));
        p.drawRect(QRectF(x0, yMid - halfH, x1 - x0, 2.0 * halfH));

        // Centerline
        p.setPen(QPen(QColor("#64748b"), 1.0, Qt::DashLine));
        p.drawLine(QPointF(x0 - 8, yMid), QPointF(x1 + 8, yMid));

        // Hole markers
        const double totalL = std::max(1.0, tab_.totalLengthMm);
        for (const auto &row : tab_.holes) {
            const auto sp = computeQuickHoleSpacing(tab_.basicLengthMm, row);
            if (!sp.valid) continue;
            p.setPen(QPen(row.isMark ? QColor("#facc15") : QColor("#22c55e"), 1.3));
            p.setBrush(Qt::NoBrush);
            for (double cLocal : sp.centersMm) {
                const double frac = std::clamp((tab_.leftEndDepthMm + cLocal) / totalL, 0.03, 0.97);
                const double px = x0 + frac * (x1 - x0);
                p.drawEllipse(QPointF(px, yMid), 3.8, 3.8);
            }
        }

        // Dimension caption
        p.setPen(QColor("#e2e8f0"));
        QFont f("Segoe UI");
        f.setPixelSize(10);
        p.setFont(f);
        const int dec = (unitMode_ == SystemUnitMode::Imperial) ? 4 : 3;
        const auto toU = [this](double mmVal) { return mmToSystemUnit(mmVal, unitMode_); };
        const QString unitTag = QString::fromLatin1(systemUnitSuffix(unitMode_));
        const QString circleCap = (circleMode_ == CircleExpressionMode::Radius)
            ? QStringLiteral("Circle R%1×t%2").arg(fmtNum(toU(tube_.diameterMm * 0.5), dec), fmtNum(toU(tube_.wallThicknessMm), dec))
            : QStringLiteral("Circle D%1×t%2").arg(fmtNum(toU(tube_.diameterMm), dec), fmtNum(toU(tube_.wallThicknessMm), dec));
        const QString cap = QStringLiteral("%1  |  Basic %2 / Total %3 %4  ×%5")
            .arg(tube_.isCircle
                     ? circleCap
                     : QStringLiteral("Rect %1×%2×t%3").arg(fmtNum(toU(tube_.widthMm), dec), fmtNum(toU(tube_.heightMm), dec), fmtNum(toU(tube_.wallThicknessMm), dec)))
            .arg(fmtNum(toU(tab_.basicLengthMm), dec))
            .arg(fmtNum(toU(tab_.totalLengthMm), dec))
            .arg(unitTag)
            .arg(tab_.tubeCount);
        p.drawText(QRectF(8, 3, width() - 16, 16), Qt::AlignCenter, cap);
    }

private:
    QuickCreateTubeSpec tube_;
    QuickPartTabSpec tab_;
    SystemUnitMode unitMode_ = SystemUnitMode::Metric;
    CircleExpressionMode circleMode_ = CircleExpressionMode::Diameter;
};

} // namespace

QuickCreatePartDialog::QuickCreatePartDialog(DocumentController &controller, QWidget *parent)
    : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint), controller_(controller) {
    setObjectName("quickCreatePartDialog");
    setWindowTitle("Quick create part");
    setFixedSize(1340, 668);

    QuickPartTabSpec first;
    first.name = "Part1#";
    first.basicLengthMm = 100.0;
    first.singleSideLengthMm = 100.0;
    first.totalLengthMm = 100.0;
    first.tubeCount = 1;
    tabs_.push_back(first);

    setupUi();
    loadModelToActiveWidgets();
    refreshPreview();
}

QuickCreatePartDialog::~QuickCreatePartDialog() = default;

void QuickCreatePartDialog::showEvent(QShowEvent *event) {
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

int QuickCreatePartDialog::tabCount() const {
    return static_cast<int>(tabs_.size());
}

int QuickCreatePartDialog::currentTabIndex() const {
    return activeTab_;
}

QuickCreateTubeSpec QuickCreatePartDialog::currentTubeSpec() const {
    return tubeSpec_;
}

QuickPartTabSpec QuickCreatePartDialog::currentTabSpec() const {
    if (activeTab_ >= 0 && activeTab_ < static_cast<int>(tabs_.size())) {
        return tabs_[static_cast<std::size_t>(activeTab_)];
    }
    return {};
}

void QuickCreatePartDialog::setupUi() {
    setStyleSheet(
        "QDialog#quickCreatePartDialog { background:#f0f2f5; border:1px solid #8fa3b8; }"
        "QGroupBox { background:#f8fafc; border:1px solid #cbd5e1; border-radius:2px; margin-top:8px; font:bold 11px 'Segoe UI'; color:#1e3a5f; }"
        "QGroupBox::title { subcontrol-origin: margin; left:8px; padding:0 4px; }"
        "QLabel { color:#1e293b; font:11px 'Segoe UI'; background:transparent; }"
        "QLineEdit, QComboBox, QSpinBox { background:#ffffff; border:1px solid #b0bec5; padding:1px 4px; font:11px 'Segoe UI'; color:#0f172a; min-height:20px; }"
        "QLineEdit:disabled, QComboBox:disabled, QSpinBox:disabled { background:#e9eef4; color:#64748b; }"
        "QLineEdit:read-only { background:#eef2f7; color:#334155; }"
        "QPushButton { background:#ffffff; border:1px solid #94a3b8; padding:2px 8px; font:11px 'Segoe UI'; color:#1e293b; }"
        "QPushButton:hover { background:#e6f0fa; border-color:#2563eb; }"
        "QTableWidget { background:#ffffff; gridline-color:#dbe3ec; border:1px solid #cbd5e1; font:11px 'Segoe UI'; }");

    auto *rootLay = new QVBoxLayout(this);
    rootLay->setContentsMargins(0, 0, 0, 0);
    rootLay->setSpacing(0);

    // Custom title bar matching TubeKit frameless modal header
    auto *titleBar = new QFrame(this);
    titleBar->setFixedHeight(30);
    titleBar->setStyleSheet("QFrame { background:#ffffff; border-bottom:1px solid #cbd5e1; }");
    auto *titleLay = new QHBoxLayout(titleBar);
    titleLay->setContentsMargins(10, 0, 2, 0);
    auto *titleLbl = new QLabel("Quick create part", titleBar);
    titleLbl->setStyleSheet("font:bold 12px 'Segoe UI'; color:#173d65;");
    titleLay->addWidget(titleLbl);
    titleLay->addStretch(1);
    auto *closeBtn = new QPushButton(QStringLiteral("×"), titleBar);
    closeBtn->setObjectName("quickCloseBtn");
    closeBtn->setFixedSize(34, 28);
    closeBtn->setAutoDefault(false);
    closeBtn->setStyleSheet(
        "QPushButton { border:0; background:transparent; font:16px 'Segoe UI'; color:#475569; }"
        "QPushButton:hover { background:#ef4444; color:#ffffff; }");
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    titleLay->addWidget(closeBtn);
    rootLay->addWidget(titleBar);

    // Body horizontal layout: [Left Authoring Column] [Toggle Strip] [Right Preview Pane]
    auto *bodyWidget = new QWidget(this);
    auto *bodyLay = new QHBoxLayout(bodyWidget);
    bodyLay->setContentsMargins(6, 4, 6, 4);
    bodyLay->setSpacing(4);

    auto *leftCol = new QWidget(bodyWidget);
    auto *leftLay = new QVBoxLayout(leftCol);
    leftLay->setContentsMargins(0, 0, 0, 0);
    leftLay->setSpacing(4);

    // 1. Tube para group
    auto *tubeGroup = new QGroupBox("Tube para", leftCol);
    tubeGroup->setObjectName("quickTubeParaGroup");
    auto *tubeGrid = new QGridLayout(tubeGroup);
    tubeGrid->setContentsMargins(8, 12, 8, 6);
    tubeGrid->setHorizontalSpacing(6);
    tubeGrid->setVerticalSpacing(4);

    const QString unitTag = QString::fromLatin1(systemUnitSuffix(controller_.systemConfig().systemUnit));

    tubeGrid->addWidget(new QLabel("Section:", tubeGroup), 0, 0);
    sectionCombo_ = new QComboBox(tubeGroup);
    sectionCombo_->setObjectName("quickSectionCombo");
    sectionCombo_->addItems({"Rectangle", "Circle"});
    sectionCombo_->setFixedWidth(92);
    tubeGrid->addWidget(sectionCombo_, 0, 1);

    cornerRLabel_ = new QLabel("R-angle radius:", tubeGroup);
    tubeGrid->addWidget(cornerRLabel_, 0, 2);
    cornerREdit_ = new QLineEdit("2", tubeGroup);
    cornerREdit_->setObjectName("quickCornerREdit");
    cornerREdit_->setFixedWidth(54);
    tubeGrid->addWidget(cornerREdit_, 0, 3);
    tubeGrid->addWidget(new QLabel(unitTag, tubeGroup), 0, 4);

    heightLabel_ = new QLabel("Height:", tubeGroup);
    tubeGrid->addWidget(heightLabel_, 0, 5);
    heightEdit_ = new QLineEdit("40", tubeGroup);
    heightEdit_->setObjectName("quickHeightEdit");
    heightEdit_->setFixedWidth(56);
    tubeGrid->addWidget(heightEdit_, 0, 6);
    tubeGrid->addWidget(new QLabel(unitTag, tubeGroup), 0, 7);

    widthLabel_ = new QLabel("Width:", tubeGroup);
    widthLabel_->setObjectName("quickWidthLabel");
    tubeGrid->addWidget(widthLabel_, 0, 8);
    widthEdit_ = new QLineEdit("40", tubeGroup);
    widthEdit_->setObjectName("quickWidthEdit");
    widthEdit_->setFixedWidth(56);
    tubeGrid->addWidget(widthEdit_, 0, 9);
    tubeGrid->addWidget(new QLabel(unitTag, tubeGroup), 0, 10);

    tubeGrid->addWidget(new QLabel("Tube length:", tubeGroup), 0, 11);
    stockLenEdit_ = new QLineEdit("6000", tubeGroup);
    stockLenEdit_->setObjectName("quickStockLenEdit");
    stockLenEdit_->setFixedWidth(64);
    tubeGrid->addWidget(stockLenEdit_, 0, 12);
    tubeGrid->addWidget(new QLabel(unitTag, tubeGroup), 0, 13);

    tubeGrid->addWidget(new QLabel("Thickness:", tubeGroup), 0, 14);
    wallEdit_ = new QLineEdit("2", tubeGroup);
    wallEdit_->setObjectName("quickWallEdit");
    wallEdit_->setFixedWidth(48);
    tubeGrid->addWidget(wallEdit_, 0, 15);
    tubeGrid->addWidget(new QLabel(unitTag, tubeGroup), 0, 16);

    auto *interfRow = new QWidget(tubeGroup);
    auto *interfLay = new QHBoxLayout(interfRow);
    interfLay->setContentsMargins(0, 0, 0, 0);
    interfLay->setSpacing(6);
    interfLay->addWidget(new QLabel("Interference between hole and cutoff lines:", interfRow));
    interfCombo_ = new QComboBox(interfRow);
    interfCombo_->setObjectName("quickInterfCombo");
    interfCombo_->addItems({"Delete (default)", "Retain"});
    interfCombo_->setFixedWidth(124);
    interfLay->addWidget(interfCombo_);
    interfLay->addSpacing(18);
    interfLay->addWidget(new QLabel("Marking layer:", interfRow));
    markLayerCombo_ = new QComboBox(interfRow);
    markLayerCombo_->setObjectName("quickMarkLayerCombo");
    markLayerCombo_->setFixedWidth(104);
    for (int slot = 1; slot <= 8; ++slot) {
        QPixmap sw(12, 12);
        const auto &layers = controller_.layerProject().layers;
        sw.fill(QColor(QString::fromStdString(layers[static_cast<std::size_t>(slot - 1)].color)));
        markLayerCombo_->addItem(QIcon(sw), QStringLiteral("Layer %1").arg(slot), slot);
    }
    markLayerCombo_->setCurrentIndex(7);
    interfLay->addWidget(markLayerCombo_);
    interfLay->addStretch(1);
    tubeGrid->addWidget(interfRow, 1, 0, 1, 17);

    leftLay->addWidget(tubeGroup);

    // 2. Part para group (multi-tab + end cuts + Hole para + Text label)
    auto *partGroup = new QGroupBox("Part para", leftCol);
    partGroup->setObjectName("quickPartParaGroup");
    auto *partLay = new QVBoxLayout(partGroup);
    partLay->setContentsMargins(8, 12, 8, 6);
    partLay->setSpacing(5);

    // Tab bar header
    auto *tabRow = new QHBoxLayout();
    tabRow->setContentsMargins(0, 0, 0, 0);
    tabRow->setSpacing(4);
    partTabBar_ = new QTabBar(partGroup);
    partTabBar_->setObjectName("quickPartTabBar");
    partTabBar_->setTabsClosable(true);
    partTabBar_->setExpanding(false);
    partTabBar_->addTab("Part1#");
    tabRow->addWidget(partTabBar_);

    addTabBtn_ = new QPushButton("+", partGroup);
    addTabBtn_->setObjectName("quickAddTabBtn");
    addTabBtn_->setFixedSize(26, 24);
    addTabBtn_->setAutoDefault(false);
    addTabBtn_->setToolTip("Add part tab");
    tabRow->addWidget(addTabBtn_);

    copyTabBtn_ = new QPushButton("Copy part", partGroup);
    copyTabBtn_->setObjectName("quickCopyTabBtn");
    copyTabBtn_->setFixedHeight(24);
    copyTabBtn_->setAutoDefault(false);
    tabRow->addWidget(copyTabBtn_);
    tabRow->addStretch(1);
    partLay->addLayout(tabRow);

    // Length & Tube count row
    auto *lenRow = new QHBoxLayout();
    lenRow->setSpacing(6);
    lenRow->addWidget(new QLabel("Length:", partGroup));
    auto *lenGroup = new QButtonGroup(this);
    lenBasicRadio_ = new QRadioButton("Basic", partGroup);
    lenBasicRadio_->setObjectName("quickLenBasicRadio");
    lenBasicRadio_->setChecked(true);
    lenGroup->addButton(lenBasicRadio_, 0);
    lenRow->addWidget(lenBasicRadio_);
    basicLenEdit_ = new QLineEdit("100", partGroup);
    basicLenEdit_->setObjectName("quickBasicLenEdit");
    basicLenEdit_->setFixedWidth(68);
    lenRow->addWidget(basicLenEdit_);
    lenRow->addWidget(new QLabel(unitTag, partGroup));

    lenSingleRadio_ = new QRadioButton("Single side", partGroup);
    lenSingleRadio_->setObjectName("quickLenSingleRadio");
    lenGroup->addButton(lenSingleRadio_, 1);
    lenRow->addWidget(lenSingleRadio_);
    singleLenEdit_ = new QLineEdit("100", partGroup);
    singleLenEdit_->setObjectName("quickSingleLenEdit");
    singleLenEdit_->setFixedWidth(68);
    singleLenEdit_->setReadOnly(true);
    lenRow->addWidget(singleLenEdit_);
    lenRow->addWidget(new QLabel(unitTag, partGroup));

    lenTotalRadio_ = new QRadioButton("Total", partGroup);
    lenTotalRadio_->setObjectName("quickLenTotalRadio");
    lenGroup->addButton(lenTotalRadio_, 2);
    lenRow->addWidget(lenTotalRadio_);
    totalLenEdit_ = new QLineEdit("100", partGroup);
    totalLenEdit_->setObjectName("quickTotalLenEdit");
    totalLenEdit_->setFixedWidth(68);
    totalLenEdit_->setReadOnly(true);
    lenRow->addWidget(totalLenEdit_);
    lenRow->addWidget(new QLabel(unitTag, partGroup));

    lenRow->addSpacing(14);
    lenRow->addWidget(new QLabel("Tube count:", partGroup));
    tubeCountSpin_ = new QSpinBox(partGroup);
    tubeCountSpin_->setObjectName("quickTubeCountSpin");
    tubeCountSpin_->setRange(1, 9999);
    tubeCountSpin_->setValue(1);
    tubeCountSpin_->setFixedWidth(68);
    lenRow->addWidget(tubeCountSpin_);
    lenRow->addStretch(1);
    partLay->addLayout(lenRow);

    // End surface rows (Left & Right stacked full-width matching TubeKit AP-06)
    auto *endsCol = new QVBoxLayout();
    endsCol->setSpacing(4);

    const auto buildEndRow = [&](bool isRight, QComboBox *&endCombo,
                                 QCheckBox *&bxCheck, QLineEdit *&bxEdit,
                                 QCheckBox *&bzCheck, QLineEdit *&bzEdit,
                                 QLineEdit *&depEdit,
                                 QLabel *&diaLbl, QLineEdit *&diaEdit, QLabel *&diaUnit) {
        auto *box = new QFrame(partGroup);
        box->setStyleSheet("QFrame { background:#f1f5f9; border:1px solid #cbd5e1; border-radius:2px; } QLabel, QCheckBox { border:0; }");
        auto *hl = new QHBoxLayout(box);
        hl->setContentsMargins(6, 3, 6, 3);
        hl->setSpacing(5);

        auto *endTitle = new QLabel(isRight ? "Right end surface:" : "Left end surface:", box);
        endTitle->setFixedWidth(104);
        hl->addWidget(endTitle);

        endCombo = new QComboBox(box);
        endCombo->setObjectName(isRight ? "quickRightEndCombo" : "quickLeftEndCombo");
        endCombo->setIconSize(QSize(24, 16));
        const std::pair<QuickEndCutKind, const char *> items[] = {
            {QuickEndCutKind::StraightCut, "Straight cut"},
            {QuickEndCutKind::ConcaveArc, "Concave arc"},
            {QuickEndCutKind::ConvexArc, "Convex arc"},
            {QuickEndCutKind::ConcaveRhombus, "Concave rhombus"},
            {QuickEndCutKind::ConvexRhombus, "Convex rhombus"}};
        for (const auto &[k, lbl] : items) {
            endCombo->addItem(makeEndCutIcon(k, isRight), lbl, static_cast<int>(k));
        }
        endCombo->setFixedWidth(148);
        hl->addWidget(endCombo);
        hl->addSpacing(4);

        bxCheck = new QCheckBox(box);
        bxCheck->setObjectName(isRight ? "quickRightBevelXCheck" : "quickLeftBevelXCheck");
        bxCheck->setChecked(true);
        bxCheck->setVisible(false);
        hl->addWidget(bxCheck);
        hl->addWidget(new QLabel("Bevel angle:", box));
        bxEdit = new QLineEdit("0", box);
        bxEdit->setObjectName(isRight ? "quickRightBevelXEdit" : "quickLeftBevelXEdit");
        bxEdit->setFixedWidth(48);
        hl->addWidget(bxEdit);
        hl->addWidget(new QLabel(QStringLiteral("°"), box));
        hl->addSpacing(4);

        bzCheck = new QCheckBox(box);
        bzCheck->setObjectName(isRight ? "quickRightBevelZCheck" : "quickLeftBevelZCheck");
        bzCheck->setChecked(false);
        bzCheck->setVisible(false);
        hl->addWidget(bzCheck);
        hl->addWidget(new QLabel("Bevel angle Z:", box));
        bzEdit = new QLineEdit("0", box);
        bzEdit->setObjectName(isRight ? "quickRightBevelZEdit" : "quickLeftBevelZEdit");
        bzEdit->setFixedWidth(48);
        hl->addWidget(bzEdit);
        hl->addWidget(new QLabel(QStringLiteral("°"), box));
        hl->addSpacing(6);

        hl->addWidget(new QLabel("End face depth:", box));
        depEdit = new QLineEdit("0", box);
        depEdit->setObjectName(isRight ? "quickRightDepthEdit" : "quickLeftDepthEdit");
        depEdit->setFixedWidth(56);
        hl->addWidget(depEdit);
        hl->addWidget(new QLabel(unitTag, box));

        const bool useRadInit = (controller_.systemConfig().circleExpression == CircleExpressionMode::Radius);
        diaLbl = new QLabel(useRadInit ? "Radius:" : "Dia:", box);
        diaLbl->setObjectName(isRight ? "quickRightArcDiaLabel" : "quickLeftArcDiaLabel");
        diaLbl->setVisible(false);
        hl->addSpacing(4);
        hl->addWidget(diaLbl);

        diaEdit = new QLineEdit("50.10", box);
        diaEdit->setObjectName(isRight ? "quickRightArcDiaEdit" : "quickLeftArcDiaEdit");
        diaEdit->setFixedWidth(56);
        diaEdit->setVisible(false);
        hl->addWidget(diaEdit);

        diaUnit = new QLabel(unitTag, box);
        diaUnit->setVisible(false);
        hl->addWidget(diaUnit);

        hl->addStretch(1);
        return box;
    };

    endsCol->addWidget(buildEndRow(false, leftEndCombo_,
                                   leftBevelXCheck_, leftBevelXEdit_,
                                   leftBevelZCheck_, leftBevelZEdit_,
                                   leftDepthEdit_,
                                   leftArcDiaLabel_, leftArcDiaEdit_, leftArcDiaUnit_));
    endsCol->addWidget(buildEndRow(true, rightEndCombo_,
                                   rightBevelXCheck_, rightBevelXEdit_,
                                   rightBevelZCheck_, rightBevelZEdit_,
                                   rightDepthEdit_,
                                   rightArcDiaLabel_, rightArcDiaEdit_, rightArcDiaUnit_));
    partLay->addLayout(endsCol);

    // Weldseam + Nested hole row
    auto *optRow = new QHBoxLayout();
    optRow->setSpacing(8);
    weldseamCheck_ = new QCheckBox("Enable weldseam", partGroup);
    weldseamCheck_->setObjectName("quickWeldseamCheck");
    optRow->addWidget(weldseamCheck_);
    optRow->addWidget(new QLabel("Weldseam angle:", partGroup));
    weldseamEdit_ = new QLineEdit("0", partGroup);
    weldseamEdit_->setObjectName("quickWeldseamEdit");
    weldseamEdit_->setFixedWidth(54);
    weldseamEdit_->setEnabled(false);
    optRow->addWidget(weldseamEdit_);
    optRow->addWidget(new QLabel(QStringLiteral("°"), partGroup));
    optRow->addSpacing(18);
    nestedHoleCheck_ = new QCheckBox("Nested hole recognition", partGroup);
    nestedHoleCheck_->setObjectName("quickNestedHoleCheck");
    optRow->addWidget(nestedHoleCheck_);
    optRow->addStretch(1);
    partLay->addLayout(optRow);

    // Hole para header + table
    auto *holeHdr = new QHBoxLayout();
    auto *holeTitle = new QLabel("Hole para", partGroup);
    holeTitle->setStyleSheet("font:bold 11px 'Segoe UI'; color:#1e3a5f;");
    holeHdr->addWidget(holeTitle);
    addHoleRowBtn_ = new QPushButton("+ Add hole", partGroup);
    addHoleRowBtn_->setObjectName("quickAddHoleRowBtn");
    addHoleRowBtn_->setFixedHeight(22);
    addHoleRowBtn_->setAutoDefault(false);
    holeHdr->addWidget(addHoleRowBtn_);
    holeHdr->addStretch(1);
    partLay->addLayout(holeHdr);

    holeTable_ = new QTableWidget(0, 14, partGroup);
    holeTable_->setObjectName("quickHoleTable");
    holeTable_->setHorizontalHeaderLabels({
        "#", "Hole type", "Hole size", "Spacing mode", "Count",
        "Interval", "Head len", "Tail len", "Depth",
        "Face°", "Rot°", "Inter°", "Mark", "Op"});
    holeTable_->verticalHeader()->setVisible(false);
    holeTable_->setSelectionMode(QAbstractItemView::NoSelection);
    holeTable_->horizontalHeader()->setStretchLastSection(false);
    const int holeColWidths[14] = {24, 92, 82, 114, 48, 72, 62, 62, 92, 46, 46, 46, 38, 70};
    for (int c = 0; c < 14; ++c) holeTable_->setColumnWidth(c, holeColWidths[c]);
    holeTable_->setMinimumHeight(124);
    partLay->addWidget(holeTable_, 2);

    // Text label header + table
    auto *textHdr = new QHBoxLayout();
    auto *textTitle = new QLabel("Text label", partGroup);
    textTitle->setStyleSheet("font:bold 11px 'Segoe UI'; color:#1e3a5f;");
    textHdr->addWidget(textTitle);
    addTextRowBtn_ = new QPushButton("+ Add text", partGroup);
    addTextRowBtn_->setObjectName("quickAddTextRowBtn");
    addTextRowBtn_->setFixedHeight(22);
    addTextRowBtn_->setAutoDefault(false);
    textHdr->addWidget(addTextRowBtn_);
    textHdr->addStretch(1);
    partLay->addLayout(textHdr);

    textTable_ = new QTableWidget(0, 10, partGroup);
    textTable_->setObjectName("quickTextTable");
    textTable_->setHorizontalHeaderLabels({
        "#", "Content", "Font", "Height", "Width",
        "Direction", "Head len", "Face angle", "Mark", "Op"});
    textTable_->verticalHeader()->setVisible(false);
    textTable_->setSelectionMode(QAbstractItemView::NoSelection);
    const int textColWidths[10] = {26, 130, 108, 60, 60, 76, 68, 72, 42, 54};
    for (int c = 0; c < 10; ++c) textTable_->setColumnWidth(c, textColWidths[c]);
    textTable_->setMinimumHeight(92);
    partLay->addWidget(textTable_, 1);

    leftLay->addWidget(partGroup, 1);
    bodyLay->addWidget(leftCol, 1);

    // Collapse / expand strip
    previewToggleBtn_ = new QPushButton(QStringLiteral("▶"), bodyWidget);
    previewToggleBtn_->setObjectName("quickPreviewToggleBtn");
    previewToggleBtn_->setFixedSize(18, 84);
    previewToggleBtn_->setStyleSheet("QPushButton { padding:0px; font:bold 10px 'Segoe UI'; }");
    previewToggleBtn_->setAutoDefault(false);
    previewToggleBtn_->setToolTip("Collapse / expand preview");
    bodyLay->addWidget(previewToggleBtn_);

    // Right preview pane
    previewPane_ = new QFrame(bodyWidget);
    previewPane_->setObjectName("quickPreviewPane");
    previewPane_->setFixedWidth(338);
    previewPane_->setStyleSheet("QFrame#quickPreviewPane { background:#22262c; border:1px solid #475569; }");
    auto *prevLay = new QVBoxLayout(previewPane_);
    prevLay->setContentsMargins(4, 4, 4, 4);
    prevLay->setSpacing(4);

    auto *prevHdr = new QLabel("Preview (3D & Unfolded Schematic)", previewPane_);
    prevHdr->setStyleSheet("color:#e2e8f0; font:bold 11px 'Segoe UI';");
    prevLay->addWidget(prevHdr);

    auto *schem = new QuickSchematicWidget(previewPane_);
    schem->setObjectName("quickSchematicStrip");
    schematicStrip_ = schem;
    prevLay->addWidget(schem);

    previewViewer_ = new TubeViewerWidget(previewPane_);
    previewViewer_->setObjectName("quickPreviewViewer");
    previewViewer_->setShowTubeInfo(false);
    prevLay->addWidget(previewViewer_, 1);

    bodyLay->addWidget(previewPane_);
    rootLay->addWidget(bodyWidget, 1);

    // Footer bar
    auto *footer = new QFrame(this);
    footer->setFixedHeight(40);
    footer->setStyleSheet("QFrame { background:#e8edf3; border-top:1px solid #cbd5e1; }");
    auto *footLay = new QHBoxLayout(footer);
    footLay->setContentsMargins(10, 4, 10, 4);
    errorLabel_ = new QLabel(footer);
    errorLabel_->setObjectName("quickErrorLabel");
    errorLabel_->setStyleSheet("color:#b42318; font:11px 'Segoe UI';");
    footLay->addWidget(errorLabel_, 1);

    confirmBtn_ = new QPushButton("Confirm", footer);
    confirmBtn_->setObjectName("quickConfirmBtn");
    confirmBtn_->setFixedSize(86, 28);
    confirmBtn_->setAutoDefault(false);
    confirmBtn_->setStyleSheet(
        "QPushButton { background:#2563eb; border:1px solid #1d4ed8; color:#ffffff; font:bold 11px 'Segoe UI'; }"
        "QPushButton:hover { background:#1d4ed8; }");
    footLay->addWidget(confirmBtn_);

    cancelBtn_ = new QPushButton("Cancel", footer);
    cancelBtn_->setObjectName("quickCancelBtn");
    cancelBtn_->setFixedSize(86, 28);
    cancelBtn_->setAutoDefault(false);
    footLay->addWidget(cancelBtn_);
    rootLay->addWidget(footer);

    // Signal wiring
    connect(previewToggleBtn_, &QPushButton::clicked, this, [this] {
        previewExpanded_ = !previewExpanded_;
        previewPane_->setVisible(previewExpanded_);
        previewToggleBtn_->setText(previewExpanded_ ? QStringLiteral("▶") : QStringLiteral("◀"));
    });

    connect(sectionCombo_, &QComboBox::currentIndexChanged, this, [this](int idx) {
        if (syncingUi_) return;
        const bool isCircle = (idx == 1);
        const auto &sysCfg = controller_.systemConfig();
        const bool useRad = (sysCfg.circleExpression == CircleExpressionMode::Radius);
        const int dec = (sysCfg.systemUnit == SystemUnitMode::Imperial) ? 4 : 3;
        cornerREdit_->setEnabled(!isCircle);
        heightEdit_->setEnabled(!isCircle);
        widthLabel_->setText(isCircle ? (useRad ? "Radius:" : "Dia:") : "Width:");
        if (useRad && isCircle != tubeSpec_.isCircle) {
            syncingUi_ = true;
            const double mmTarget = isCircle ? (tubeSpec_.diameterMm * 0.5) : tubeSpec_.widthMm;
            widthEdit_->setText(fmtNum(mmToSystemUnit(mmTarget, sysCfg.systemUnit), dec));
            syncingUi_ = false;
        }
        saveActiveWidgetsToModel();
        syncLengthsFromUi(lenBasicRadio_->isChecked() ? 0 : (lenSingleRadio_->isChecked() ? 1 : 2));
        refreshPreview();
    });

    for (QLineEdit *ed : {cornerREdit_, heightEdit_, widthEdit_, stockLenEdit_, wallEdit_}) {
        connect(ed, &QLineEdit::textEdited, this, [this] {
            if (syncingUi_) return;
            saveActiveWidgetsToModel();
            syncLengthsFromUi(lenBasicRadio_->isChecked() ? 0 : (lenSingleRadio_->isChecked() ? 1 : 2));
            refreshPreview();
        });
    }
    connect(interfCombo_, &QComboBox::currentIndexChanged, this, [this] {
        if (syncingUi_) return;
        saveActiveWidgetsToModel();
        refreshPreview();
    });
    connect(markLayerCombo_, &QComboBox::currentIndexChanged, this, [this] {
        if (syncingUi_) return;
        saveActiveWidgetsToModel();
        refreshPreview();
    });

    // Tab bar operations
    connect(partTabBar_, &QTabBar::currentChanged, this, [this](int idx) {
        if (syncingUi_ || idx < 0 || idx >= static_cast<int>(tabs_.size())) return;
        saveActiveWidgetsToModel();
        activeTab_ = idx;
        loadModelToActiveWidgets();
        refreshPreview();
    });
    connect(partTabBar_, &QTabBar::tabCloseRequested, this, [this](int idx) {
        if (tabs_.size() <= 1 || idx < 0 || idx >= static_cast<int>(tabs_.size())) return;
        saveActiveWidgetsToModel();
        tabs_.erase(tabs_.begin() + idx);
        if (activeTab_ >= static_cast<int>(tabs_.size())) {
            activeTab_ = static_cast<int>(tabs_.size()) - 1;
        }
        {
            const QSignalBlocker block(partTabBar_);
            partTabBar_->removeTab(idx);
            partTabBar_->setCurrentIndex(activeTab_);
        }
        loadModelToActiveWidgets();
        refreshPreview();
    });
    connect(addTabBtn_, &QPushButton::clicked, this, &QuickCreatePartDialog::addNewPartTab);
    connect(copyTabBtn_, &QPushButton::clicked, this, &QuickCreatePartDialog::copyCurrentPartTab);

    // Length radios & edits
    const auto updateLenReadOnly = [this] {
        basicLenEdit_->setReadOnly(!lenBasicRadio_->isChecked());
        singleLenEdit_->setReadOnly(!lenSingleRadio_->isChecked());
        totalLenEdit_->setReadOnly(!lenTotalRadio_->isChecked());
    };
    connect(lenBasicRadio_, &QRadioButton::toggled, this, updateLenReadOnly);
    connect(lenSingleRadio_, &QRadioButton::toggled, this, updateLenReadOnly);
    connect(lenTotalRadio_, &QRadioButton::toggled, this, updateLenReadOnly);

    connect(basicLenEdit_, &QLineEdit::textEdited, this, [this] {
        if (!syncingUi_) syncLengthsFromUi(0);
    });
    connect(singleLenEdit_, &QLineEdit::textEdited, this, [this] {
        if (!syncingUi_) syncLengthsFromUi(1);
    });
    connect(totalLenEdit_, &QLineEdit::textEdited, this, [this] {
        if (!syncingUi_) syncLengthsFromUi(2);
    });
    connect(tubeCountSpin_, &QSpinBox::valueChanged, this, [this] {
        if (!syncingUi_) { saveActiveWidgetsToModel(); refreshPreview(); }
    });

    connect(leftEndCombo_, &QComboBox::currentIndexChanged, this, [this] {
        if (syncingUi_) return;
        syncEndSurfaceControls(false, true);
        saveActiveWidgetsToModel();
        syncLengthsFromUi(lenBasicRadio_->isChecked() ? 0 : (lenSingleRadio_->isChecked() ? 1 : 2));
    });
    connect(rightEndCombo_, &QComboBox::currentIndexChanged, this, [this] {
        if (syncingUi_) return;
        syncEndSurfaceControls(true, true);
        saveActiveWidgetsToModel();
        syncLengthsFromUi(lenBasicRadio_->isChecked() ? 0 : (lenSingleRadio_->isChecked() ? 1 : 2));
    });
    for (QCheckBox *ck : {leftBevelXCheck_, leftBevelZCheck_, rightBevelXCheck_, rightBevelZCheck_}) {
        connect(ck, &QCheckBox::toggled, this, [this] {
            if (syncingUi_) return;
            syncEndSurfaceControls(false, false);
            syncEndSurfaceControls(true, false);
            saveActiveWidgetsToModel();
            syncLengthsFromUi(lenBasicRadio_->isChecked() ? 0 : (lenSingleRadio_->isChecked() ? 1 : 2));
        });
    }
    for (QLineEdit *ed : {leftBevelXEdit_, leftBevelZEdit_, leftDepthEdit_, leftArcDiaEdit_,
                          rightBevelXEdit_, rightBevelZEdit_, rightDepthEdit_, rightArcDiaEdit_}) {
        connect(ed, &QLineEdit::textEdited, this, [this] {
            if (syncingUi_) return;
            saveActiveWidgetsToModel();
            syncLengthsFromUi(lenBasicRadio_->isChecked() ? 0 : (lenSingleRadio_->isChecked() ? 1 : 2));
        });
    }

    connect(weldseamCheck_, &QCheckBox::toggled, this, [this](bool on) {
        weldseamEdit_->setEnabled(on);
        if (!syncingUi_) { saveActiveWidgetsToModel(); refreshPreview(); }
    });
    connect(weldseamEdit_, &QLineEdit::textEdited, this, [this] {
        if (!syncingUi_) { saveActiveWidgetsToModel(); refreshPreview(); }
    });
    connect(nestedHoleCheck_, &QCheckBox::toggled, this, [this] {
        if (!syncingUi_) { saveActiveWidgetsToModel(); refreshPreview(); }
    });

    connect(addHoleRowBtn_, &QPushButton::clicked, this, &QuickCreatePartDialog::addHoleRow);
    connect(addTextRowBtn_, &QPushButton::clicked, this, &QuickCreatePartDialog::addTextRow);
    connect(confirmBtn_, &QPushButton::clicked, this, &QuickCreatePartDialog::onConfirmClicked);
    connect(cancelBtn_, &QPushButton::clicked, this, &QDialog::reject);
}

void QuickCreatePartDialog::addNewPartTab() {
    saveActiveWidgetsToModel();
    QuickPartTabSpec next;
    next.name = "Part" + std::to_string(tabs_.size() + 1) + "#";
    next.basicLengthMm = 100.0;
    next.singleSideLengthMm = 100.0;
    next.totalLengthMm = 100.0;
    next.tubeCount = 1;
    tabs_.push_back(next);
    activeTab_ = static_cast<int>(tabs_.size()) - 1;
    {
        const QSignalBlocker block(partTabBar_);
        partTabBar_->addTab(QString::fromStdString(next.name));
        partTabBar_->setCurrentIndex(activeTab_);
    }
    loadModelToActiveWidgets();
    refreshPreview();
}

void QuickCreatePartDialog::copyCurrentPartTab() {
    saveActiveWidgetsToModel();
    if (activeTab_ < 0 || activeTab_ >= static_cast<int>(tabs_.size())) return;
    QuickPartTabSpec copied = tabs_[static_cast<std::size_t>(activeTab_)];
    copied.name = "Part" + std::to_string(tabs_.size() + 1) + "#";
    tabs_.push_back(copied);
    activeTab_ = static_cast<int>(tabs_.size()) - 1;
    {
        const QSignalBlocker block(partTabBar_);
        partTabBar_->addTab(QString::fromStdString(copied.name));
        partTabBar_->setCurrentIndex(activeTab_);
    }
    loadModelToActiveWidgets();
    refreshPreview();
}

void QuickCreatePartDialog::addHoleRow() {
    saveActiveWidgetsToModel();
    auto &tab = tabs_[static_cast<std::size_t>(activeTab_)];
    QuickHoleRow row;
    row.shape = QuickHoleShape::Circular;
    row.diameterMm = 10.0;
    row.widthMm = 14.0;
    row.heightMm = 10.0;
    row.distribution = QuickHoleDistribution::EqualSpacing;
    row.holeCount = 3;
    const auto sp = computeQuickHoleSpacing(tab.basicLengthMm, row);
    if (sp.valid) {
        row.holeIntervalMm = sp.intervalMm;
        row.headLengthMm = sp.headLengthMm;
        row.tailLengthMm = sp.tailLengthMm;
    }
    tab.holes.push_back(row);
    rebuildHoleTable();
    refreshPreview();
}

void QuickCreatePartDialog::addTextRow() {
    saveActiveWidgetsToModel();
    auto &tab = tabs_[static_cast<std::size_t>(activeTab_)];
    QuickTextRow tr;
    tr.content = "PART" + std::to_string(activeTab_ + 1);
    tr.heightMm = 8.0;
    tr.widthMm = 6.0;
    tr.headLengthMm = 15.0;
    tr.isMark = true;
    tab.texts.push_back(tr);
    rebuildTextTable();
    refreshPreview();
}

void QuickCreatePartDialog::syncEndSurfaceControls(bool isRight, bool changedKind) {
    QComboBox *cb = isRight ? rightEndCombo_ : leftEndCombo_;
    QCheckBox *bxCk = isRight ? rightBevelXCheck_ : leftBevelXCheck_;
    QLineEdit *bxEd = isRight ? rightBevelXEdit_ : leftBevelXEdit_;
    QCheckBox *bzCk = isRight ? rightBevelZCheck_ : leftBevelZCheck_;
    QLineEdit *bzEd = isRight ? rightBevelZEdit_ : leftBevelZEdit_;
    QLineEdit *depEd = isRight ? rightDepthEdit_ : leftDepthEdit_;
    QLabel *diaLbl = isRight ? rightArcDiaLabel_ : leftArcDiaLabel_;
    QLineEdit *diaEd = isRight ? rightArcDiaEdit_ : leftArcDiaEdit_;
    QLabel *diaUnit = isRight ? rightArcDiaUnit_ : leftArcDiaUnit_;

    const auto kind = static_cast<QuickEndCutKind>(cb->currentData().toInt());
    const bool isStraight = (kind == QuickEndCutKind::StraightCut);
    const bool isArc = (kind == QuickEndCutKind::ConcaveArc || kind == QuickEndCutKind::ConvexArc);
    const bool isRhombus = (kind == QuickEndCutKind::ConcaveRhombus || kind == QuickEndCutKind::ConvexRhombus);

    bxCk->setVisible(!isStraight);
    bzCk->setVisible(!isStraight);
    bxEd->setEnabled(isStraight || bxCk->isChecked());
    bzEd->setEnabled(isStraight || bzCk->isChecked());

    diaLbl->setVisible(isArc);
    diaEd->setVisible(isArc);
    diaUnit->setVisible(isArc);

    depEd->setEnabled(!isStraight);
    depEd->setReadOnly(!isRhombus);

    const auto &sysCfg = controller_.systemConfig();
    const SystemUnitMode unitMode = sysCfg.systemUnit;
    const bool useRad = (sysCfg.circleExpression == CircleExpressionMode::Radius);
    const int dec = (unitMode == SystemUnitMode::Imperial) ? 4 : 2;
    diaLbl->setText(useRad ? "Radius:" : "Dia:");

    const double span = tubeSpec_.isCircle ? std::max(1.0, tubeSpec_.diameterMm)
                                           : std::max(1.0, std::max(tubeSpec_.widthMm, tubeSpec_.heightMm));
    if (changedKind) {
        const double curDiaMm = systemUnitToMm(parseDoubleOr(diaEd, 0.0) * (useRad ? 2.0 : 1.0), unitMode);
        const double curDepMm = systemUnitToMm(parseDoubleOr(depEd, 0.0), unitMode);
        if (isArc && curDiaMm <= span + 1e-4) {
            const double defDiaMm = span + 0.10;
            diaEd->setText(QString::number(mmToSystemUnit(useRad ? defDiaMm * 0.5 : defDiaMm, unitMode), 'f', dec));
        } else if (isRhombus && curDepMm <= 0.0) {
            depEd->setText(fmtNum(mmToSystemUnit(8.0, unitMode), (unitMode == SystemUnitMode::Imperial) ? 4 : 3));
        }
    }
}

void QuickCreatePartDialog::saveActiveWidgetsToModel() {
    const auto &sysCfg = controller_.systemConfig();
    const SystemUnitMode unitMode = sysCfg.systemUnit;
    const bool useRad = (sysCfg.circleExpression == CircleExpressionMode::Radius);
    const auto parseMm = [unitMode](const QLineEdit *ed, double fallbackMm) {
        bool ok = false;
        const double raw = parseDoubleOr(ed, 0.0, &ok);
        return ok ? systemUnitToMm(raw, unitMode) : fallbackMm;
    };

    tubeSpec_.isCircle = (sectionCombo_->currentIndex() == 1);
    tubeSpec_.cornerRadiusMm = parseMm(cornerREdit_, tubeSpec_.cornerRadiusMm);
    tubeSpec_.heightMm = parseMm(heightEdit_, tubeSpec_.heightMm);
    if (tubeSpec_.isCircle) {
        bool ok = false;
        const double rawC = parseDoubleOr(widthEdit_, 0.0, &ok);
        if (ok) tubeSpec_.diameterMm = systemUnitToMm(useRad ? rawC * 2.0 : rawC, unitMode);
    } else {
        tubeSpec_.widthMm = parseMm(widthEdit_, tubeSpec_.widthMm);
    }
    tubeSpec_.stockLengthMm = parseMm(stockLenEdit_, tubeSpec_.stockLengthMm);
    tubeSpec_.wallThicknessMm = parseMm(wallEdit_, tubeSpec_.wallThicknessMm);
    tubeSpec_.deleteInterference = (interfCombo_->currentIndex() == 0);
    tubeSpec_.markingLayerSlot = markLayerCombo_->currentData().toInt();

    if (activeTab_ < 0 || activeTab_ >= static_cast<int>(tabs_.size())) return;
    auto &tab = tabs_[static_cast<std::size_t>(activeTab_)];
    tab.tubeCount = tubeCountSpin_->value();
    tab.leftEnd = static_cast<QuickEndCutKind>(leftEndCombo_->currentData().toInt());
    tab.leftBevelXEnabled = leftBevelXCheck_->isChecked();
    tab.leftBevelXDeg = parseDoubleOr(leftBevelXEdit_, tab.leftBevelXDeg);
    tab.leftBevelZEnabled = leftBevelZCheck_->isChecked();
    tab.leftBevelZDeg = parseDoubleOr(leftBevelZEdit_, tab.leftBevelZDeg);
    if (tab.leftEnd == QuickEndCutKind::ConcaveArc || tab.leftEnd == QuickEndCutKind::ConvexArc) {
        bool ok = false;
        const double rawArc = parseDoubleOr(leftArcDiaEdit_, 0.0, &ok);
        if (ok) tab.leftArcDiaMm = systemUnitToMm(useRad ? rawArc * 2.0 : rawArc, unitMode);
    } else {
        tab.leftArcDiaMm = 0.0;
    }
    tab.leftEndDepthMm = parseMm(leftDepthEdit_, tab.leftEndDepthMm);

    tab.rightEnd = static_cast<QuickEndCutKind>(rightEndCombo_->currentData().toInt());
    tab.rightBevelXEnabled = rightBevelXCheck_->isChecked();
    tab.rightBevelXDeg = parseDoubleOr(rightBevelXEdit_, tab.rightBevelXDeg);
    tab.rightBevelZEnabled = rightBevelZCheck_->isChecked();
    tab.rightBevelZDeg = parseDoubleOr(rightBevelZEdit_, tab.rightBevelZDeg);
    if (tab.rightEnd == QuickEndCutKind::ConcaveArc || tab.rightEnd == QuickEndCutKind::ConvexArc) {
        bool ok = false;
        const double rawArc = parseDoubleOr(rightArcDiaEdit_, 0.0, &ok);
        if (ok) tab.rightArcDiaMm = systemUnitToMm(useRad ? rawArc * 2.0 : rawArc, unitMode);
    } else {
        tab.rightArcDiaMm = 0.0;
    }
    tab.rightEndDepthMm = parseMm(rightDepthEdit_, tab.rightEndDepthMm);

    tab.enableWeldseam = weldseamCheck_->isChecked();
    tab.weldseamAngleDeg = parseDoubleOr(weldseamEdit_, tab.weldseamAngleDeg);
    tab.nestedHoleRecognition = nestedHoleCheck_->isChecked();
}

void QuickCreatePartDialog::syncLengthsFromUi(int editedMode) {
    saveActiveWidgetsToModel();
    if (activeTab_ < 0 || activeTab_ >= static_cast<int>(tabs_.size())) return;
    auto &tab = tabs_[static_cast<std::size_t>(activeTab_)];
    const SystemUnitMode unitMode = controller_.systemConfig().systemUnit;
    const int dec = (unitMode == SystemUnitMode::Imperial) ? 4 : 3;
    const auto parseMm = [unitMode](const QLineEdit *ed, double fallbackMm) {
        bool ok = false;
        const double raw = parseDoubleOr(ed, 0.0, &ok);
        return ok ? systemUnitToMm(raw, unitMode) : fallbackMm;
    };

    // Recompute depths from current end kinds/angles/arcDia
    syncQuickTabLengthsFromBasic(tubeSpec_, tab);
    const double dSum = tab.leftEndDepthMm + tab.rightEndDepthMm;
    const double asymDelta = tab.singleSideLengthMm - tab.basicLengthMm;

    if (editedMode == 0) {
        tab.basicLengthMm = std::max(1.0, parseMm(basicLenEdit_, tab.basicLengthMm));
    } else if (editedMode == 1) {
        const double singleIn = std::max(1.0, parseMm(singleLenEdit_, tab.singleSideLengthMm));
        tab.basicLengthMm = std::max(1.0, singleIn - asymDelta);
    } else {
        const double totalIn = std::max(1.0, parseMm(totalLenEdit_, tab.totalLengthMm));
        tab.basicLengthMm = std::max(1.0, totalIn - dSum);
    }
    syncQuickTabLengthsFromBasic(tubeSpec_, tab);

    syncingUi_ = true;
    if (editedMode != 0) basicLenEdit_->setText(fmtNum(mmToSystemUnit(tab.basicLengthMm, unitMode), dec));
    if (editedMode != 1) singleLenEdit_->setText(fmtNum(mmToSystemUnit(tab.singleSideLengthMm, unitMode), dec));
    if (editedMode != 2) totalLenEdit_->setText(fmtNum(mmToSystemUnit(tab.totalLengthMm, unitMode), dec));
    if (tab.leftEnd != QuickEndCutKind::ConcaveRhombus && tab.leftEnd != QuickEndCutKind::ConvexRhombus) {
        leftDepthEdit_->setText(fmtNum(mmToSystemUnit(tab.leftEndDepthMm, unitMode), dec));
    }
    if (tab.rightEnd != QuickEndCutKind::ConcaveRhombus && tab.rightEnd != QuickEndCutKind::ConvexRhombus) {
        rightDepthEdit_->setText(fmtNum(mmToSystemUnit(tab.rightEndDepthMm, unitMode), dec));
    }
    syncingUi_ = false;

    for (int r = 0; r < static_cast<int>(tab.holes.size()); ++r) {
        syncHoleRowWidgets(r);
    }
    refreshPreview();
}

void QuickCreatePartDialog::loadModelToActiveWidgets() {
    const auto &sysCfg = controller_.systemConfig();
    const SystemUnitMode unitMode = sysCfg.systemUnit;
    const bool useRad = (sysCfg.circleExpression == CircleExpressionMode::Radius);
    const int dec = (unitMode == SystemUnitMode::Imperial) ? 4 : 3;
    const int arcDec = (unitMode == SystemUnitMode::Imperial) ? 4 : 2;
    const auto toU = [unitMode](double mmVal) { return mmToSystemUnit(mmVal, unitMode); };

    syncingUi_ = true;
    sectionCombo_->setCurrentIndex(tubeSpec_.isCircle ? 1 : 0);
    cornerREdit_->setEnabled(!tubeSpec_.isCircle);
    heightEdit_->setEnabled(!tubeSpec_.isCircle);
    widthLabel_->setText(tubeSpec_.isCircle ? (useRad ? "Radius:" : "Dia:") : "Width:");
    cornerREdit_->setText(fmtNum(toU(tubeSpec_.cornerRadiusMm), dec));
    heightEdit_->setText(fmtNum(toU(tubeSpec_.heightMm), dec));
    widthEdit_->setText(fmtNum(toU(tubeSpec_.isCircle
                                       ? (useRad ? tubeSpec_.diameterMm * 0.5 : tubeSpec_.diameterMm)
                                       : tubeSpec_.widthMm), dec));
    stockLenEdit_->setText(fmtNum(toU(tubeSpec_.stockLengthMm), dec));
    wallEdit_->setText(fmtNum(toU(tubeSpec_.wallThicknessMm), dec));
    interfCombo_->setCurrentIndex(tubeSpec_.deleteInterference ? 0 : 1);
    markLayerCombo_->setCurrentIndex(std::clamp(tubeSpec_.markingLayerSlot - 1, 0, 7));

    if (activeTab_ >= 0 && activeTab_ < static_cast<int>(tabs_.size())) {
        auto &tab = tabs_[static_cast<std::size_t>(activeTab_)];
        const double span = tubeSpec_.isCircle ? std::max(1.0, tubeSpec_.diameterMm)
                                               : std::max(1.0, std::max(tubeSpec_.widthMm, tubeSpec_.heightMm));
        if ((tab.leftEnd == QuickEndCutKind::ConcaveArc || tab.leftEnd == QuickEndCutKind::ConvexArc) &&
            tab.leftArcDiaMm <= span + 1e-4) {
            tab.leftArcDiaMm = span + 0.10;
        }
        if ((tab.rightEnd == QuickEndCutKind::ConcaveArc || tab.rightEnd == QuickEndCutKind::ConvexArc) &&
            tab.rightArcDiaMm <= span + 1e-4) {
            tab.rightArcDiaMm = span + 0.10;
        }
        syncQuickTabLengthsFromBasic(tubeSpec_, tab);
        basicLenEdit_->setText(fmtNum(toU(tab.basicLengthMm), dec));
        singleLenEdit_->setText(fmtNum(toU(tab.singleSideLengthMm), dec));
        totalLenEdit_->setText(fmtNum(toU(tab.totalLengthMm), dec));
        tubeCountSpin_->setValue(tab.tubeCount);

        leftEndCombo_->setCurrentIndex(static_cast<int>(tab.leftEnd));
        leftBevelXCheck_->setChecked(tab.leftBevelXEnabled);
        leftBevelXEdit_->setText(fmtNum(tab.leftBevelXDeg));
        leftBevelZCheck_->setChecked(tab.leftBevelZEnabled);
        leftBevelZEdit_->setText(fmtNum(tab.leftBevelZDeg));
        const double effLeftArcMm = tab.leftArcDiaMm > 0.0 ? tab.leftArcDiaMm : (span + 0.10);
        leftArcDiaEdit_->setText(QString::number(toU(useRad ? effLeftArcMm * 0.5 : effLeftArcMm), 'f', arcDec));
        leftDepthEdit_->setText(fmtNum(toU(tab.leftEndDepthMm), dec));
        syncEndSurfaceControls(false, false);

        rightEndCombo_->setCurrentIndex(static_cast<int>(tab.rightEnd));
        rightBevelXCheck_->setChecked(tab.rightBevelXEnabled);
        rightBevelXEdit_->setText(fmtNum(tab.rightBevelXDeg));
        rightBevelZCheck_->setChecked(tab.rightBevelZEnabled);
        rightBevelZEdit_->setText(fmtNum(tab.rightBevelZDeg));
        const double effRightArcMm = tab.rightArcDiaMm > 0.0 ? tab.rightArcDiaMm : (span + 0.10);
        rightArcDiaEdit_->setText(QString::number(toU(useRad ? effRightArcMm * 0.5 : effRightArcMm), 'f', arcDec));
        rightDepthEdit_->setText(fmtNum(toU(tab.rightEndDepthMm), dec));
        syncEndSurfaceControls(true, false);

        weldseamCheck_->setChecked(tab.enableWeldseam);
        weldseamEdit_->setEnabled(tab.enableWeldseam);
        weldseamEdit_->setText(fmtNum(tab.weldseamAngleDeg));
        nestedHoleCheck_->setChecked(tab.nestedHoleRecognition);
    }
    syncingUi_ = false;
    rebuildHoleTable();
    rebuildTextTable();
}

void QuickCreatePartDialog::rebuildHoleTable() {
    holeTable_->setRowCount(0);
    if (activeTab_ < 0 || activeTab_ >= static_cast<int>(tabs_.size())) return;
    auto &tab = tabs_[static_cast<std::size_t>(activeTab_)];
    const auto &sysCfg = controller_.systemConfig();
    const SystemUnitMode unitMode = sysCfg.systemUnit;
    const CircleExpressionMode circleMode = sysCfg.circleExpression;
    const int dec = (unitMode == SystemUnitMode::Imperial) ? 4 : 3;
    const auto toU = [unitMode](double mmVal) { return mmToSystemUnit(mmVal, unitMode); };

    for (int r = 0; r < static_cast<int>(tab.holes.size()); ++r) {
        holeTable_->insertRow(r);
        holeTable_->setRowHeight(r, 26);
        const auto &h = tab.holes[static_cast<std::size_t>(r)];

        auto *idxLbl = new QLabel(QString::number(r + 1), holeTable_);
        idxLbl->setAlignment(Qt::AlignCenter);
        holeTable_->setCellWidget(r, 0, idxLbl);

        auto *shapeCombo = new QComboBox(holeTable_);
        shapeCombo->addItem(makeHoleShapeIcon(QuickHoleShape::Square), "Square", 0);
        shapeCombo->addItem(makeHoleShapeIcon(QuickHoleShape::Circular), "Circular", 1);
        shapeCombo->addItem(makeHoleShapeIcon(QuickHoleShape::Rhombus), "Rhombus", 2);
        shapeCombo->addItem(makeHoleShapeIcon(QuickHoleShape::Waist), "Waist", 3);
        shapeCombo->setCurrentIndex(static_cast<int>(h.shape));
        holeTable_->setCellWidget(r, 1, shapeCombo);

        auto *sizeBtn = new QPushButton(holeSizeSummary(h, unitMode, circleMode), holeTable_);
        sizeBtn->setObjectName(QStringLiteral("quickHoleSizeBtn_%1").arg(r));
        sizeBtn->setAutoDefault(false);
        holeTable_->setCellWidget(r, 2, sizeBtn);

        auto *distCombo = new QComboBox(holeTable_);
        distCombo->addItems({"Equal spacing", "Middle fixed", "Both ends fixed", "Unequal spacing"});
        distCombo->setCurrentIndex(static_cast<int>(h.distribution));
        holeTable_->setCellWidget(r, 3, distCombo);

        auto *cntSpin = new QSpinBox(holeTable_);
        cntSpin->setRange(0, 256);
        cntSpin->setValue(h.holeCount);
        holeTable_->setCellWidget(r, 4, cntSpin);

        auto *intWrap = new QWidget(holeTable_);
        auto *intLay = new QHBoxLayout(intWrap);
        intLay->setContentsMargins(0, 0, 0, 0);
        intLay->setSpacing(1);
        auto *intEdit = new QLineEdit(fmtNum(toU(h.holeIntervalMm), dec), intWrap);
        intEdit->setObjectName("holeIntervalEdit");
        intLay->addWidget(intEdit, 1);
        auto *unequalBtn = new QPushButton("..", intWrap);
        unequalBtn->setObjectName("unequalIntervalsBtn");
        unequalBtn->setFixedWidth(18);
        unequalBtn->setAutoDefault(false);
        unequalBtn->setVisible(h.distribution == QuickHoleDistribution::UnequalSpacing);
        intLay->addWidget(unequalBtn);
        holeTable_->setCellWidget(r, 5, intWrap);

        auto *headEdit = new QLineEdit(fmtNum(toU(h.headLengthMm), dec), holeTable_);
        holeTable_->setCellWidget(r, 6, headEdit);

        auto *tailEdit = new QLineEdit(fmtNum(toU(h.tailLengthMm), dec), holeTable_);
        holeTable_->setCellWidget(r, 7, tailEdit);

        auto *depthCombo = new QComboBox(holeTable_);
        depthCombo->addItems({"Single hole", "Reverse hole", "Through hole"});
        depthCombo->setCurrentIndex(static_cast<int>(h.depth));
        holeTable_->setCellWidget(r, 8, depthCombo);

        auto *faceEd = new QLineEdit(fmtNum(h.faceTubeAngleDeg), holeTable_);
        auto *rotEd = new QLineEdit(fmtNum(h.holeRotationDeg), holeTable_);
        auto *interEd = new QLineEdit(fmtNum(h.intersectionAngleDeg), holeTable_);
        holeTable_->setCellWidget(r, 9, faceEd);
        holeTable_->setCellWidget(r, 10, rotEd);
        holeTable_->setCellWidget(r, 11, interEd);

        auto *mkWrap = new QWidget(holeTable_);
        auto *mkLay = new QHBoxLayout(mkWrap);
        mkLay->setContentsMargins(0, 0, 0, 0);
        mkLay->setAlignment(Qt::AlignCenter);
        auto *mkCheck = new QCheckBox(mkWrap);
        mkCheck->setChecked(h.isMark);
        mkLay->addWidget(mkCheck);
        holeTable_->setCellWidget(r, 12, mkWrap);

        auto *opWrap = new QWidget(holeTable_);
        auto *opLay = new QHBoxLayout(opWrap);
        opLay->setContentsMargins(1, 0, 1, 0);
        opLay->setSpacing(2);
        auto *cpBtn = new QPushButton("C", opWrap);
        cpBtn->setToolTip("Copy hole row");
        cpBtn->setFixedWidth(28);
        cpBtn->setAutoDefault(false);
        auto *delBtn = new QPushButton("×", opWrap);
        delBtn->setToolTip("Delete hole row");
        delBtn->setFixedWidth(28);
        delBtn->setAutoDefault(false);
        opLay->addWidget(cpBtn);
        opLay->addWidget(delBtn);
        holeTable_->setCellWidget(r, 13, opWrap);

        connect(shapeCombo, &QComboBox::currentIndexChanged, this, [this, r, shapeCombo, sizeBtn] {
            if (syncingUi_) return;
            auto &row = tabs_[static_cast<std::size_t>(activeTab_)].holes[static_cast<std::size_t>(r)];
            row.shape = static_cast<QuickHoleShape>(shapeCombo->currentIndex());
            if (row.shape == QuickHoleShape::Waist && row.widthMm <= row.heightMm) {
                row.widthMm = std::max(row.heightMm + 6.0, 18.0);
            }
            const auto &sc = controller_.systemConfig();
            sizeBtn->setText(holeSizeSummary(row, sc.systemUnit, sc.circleExpression));
            syncHoleRowWidgets(r);
            refreshPreview();
        });
        connect(sizeBtn, &QPushButton::clicked, this, [this, r] { openHoleSizePopup(r); });
        connect(distCombo, &QComboBox::currentIndexChanged, this, [this, r, distCombo] {
            if (syncingUi_) return;
            auto &row = tabs_[static_cast<std::size_t>(activeTab_)].holes[static_cast<std::size_t>(r)];
            row.distribution = static_cast<QuickHoleDistribution>(distCombo->currentIndex());
            syncHoleRowWidgets(r);
            refreshPreview();
        });
        connect(cntSpin, &QSpinBox::valueChanged, this, [this, r](int v) {
            if (syncingUi_) return;
            tabs_[static_cast<std::size_t>(activeTab_)].holes[static_cast<std::size_t>(r)].holeCount = v;
            syncHoleRowWidgets(r);
            refreshPreview();
        });
        connect(intEdit, &QLineEdit::textEdited, this, [this, r, intEdit] {
            if (syncingUi_) return;
            auto &row = tabs_[static_cast<std::size_t>(activeTab_)].holes[static_cast<std::size_t>(r)];
            bool ok = false;
            const double raw = parseDoubleOr(intEdit, 0.0, &ok);
            if (ok) row.holeIntervalMm = systemUnitToMm(raw, controller_.systemConfig().systemUnit);
            if (row.distribution == QuickHoleDistribution::UnequalSpacing) {
                row.unequalIntervalsMm.assign(
                    static_cast<std::size_t>(std::max(0, row.holeCount - 1)), row.holeIntervalMm);
            }
            syncHoleRowWidgets(r);
            refreshPreview();
        });
        connect(unequalBtn, &QPushButton::clicked, this, [this, r] { openUnequalIntervalsPopup(r); });
        connect(headEdit, &QLineEdit::textEdited, this, [this, r, headEdit] {
            if (syncingUi_) return;
            auto &row = tabs_[static_cast<std::size_t>(activeTab_)].holes[static_cast<std::size_t>(r)];
            bool ok = false;
            const double raw = parseDoubleOr(headEdit, 0.0, &ok);
            if (ok) row.headLengthMm = systemUnitToMm(raw, controller_.systemConfig().systemUnit);
            syncHoleRowWidgets(r);
            refreshPreview();
        });
        connect(tailEdit, &QLineEdit::textEdited, this, [this, r, tailEdit] {
            if (syncingUi_) return;
            auto &row = tabs_[static_cast<std::size_t>(activeTab_)].holes[static_cast<std::size_t>(r)];
            bool ok = false;
            const double raw = parseDoubleOr(tailEdit, 0.0, &ok);
            if (ok) row.tailLengthMm = systemUnitToMm(raw, controller_.systemConfig().systemUnit);
            syncHoleRowWidgets(r);
            refreshPreview();
        });
        connect(depthCombo, &QComboBox::currentIndexChanged, this, [this, r, depthCombo] {
            if (syncingUi_) return;
            tabs_[static_cast<std::size_t>(activeTab_)].holes[static_cast<std::size_t>(r)].depth =
                static_cast<QuickHoleDepth>(depthCombo->currentIndex());
            refreshPreview();
        });
        connect(faceEd, &QLineEdit::textEdited, this, [this, r, faceEd] {
            if (syncingUi_) return;
            auto &row = tabs_[static_cast<std::size_t>(activeTab_)].holes[static_cast<std::size_t>(r)];
            row.faceTubeAngleDeg = parseDoubleOr(faceEd, row.faceTubeAngleDeg);
            refreshPreview();
        });
        connect(rotEd, &QLineEdit::textEdited, this, [this, r, rotEd] {
            if (syncingUi_) return;
            auto &row = tabs_[static_cast<std::size_t>(activeTab_)].holes[static_cast<std::size_t>(r)];
            row.holeRotationDeg = parseDoubleOr(rotEd, row.holeRotationDeg);
            syncHoleRowWidgets(r);
            refreshPreview();
        });
        connect(interEd, &QLineEdit::textEdited, this, [this, r, interEd] {
            if (syncingUi_) return;
            auto &row = tabs_[static_cast<std::size_t>(activeTab_)].holes[static_cast<std::size_t>(r)];
            row.intersectionAngleDeg = parseDoubleOr(interEd, row.intersectionAngleDeg);
            refreshPreview();
        });
        connect(mkCheck, &QCheckBox::toggled, this, [this, r](bool on) {
            if (syncingUi_) return;
            tabs_[static_cast<std::size_t>(activeTab_)].holes[static_cast<std::size_t>(r)].isMark = on;
            refreshPreview();
        });
        connect(cpBtn, &QPushButton::clicked, this, [this, r] {
            auto &holes = tabs_[static_cast<std::size_t>(activeTab_)].holes;
            if (r < 0 || r >= static_cast<int>(holes.size())) return;
            holes.insert(holes.begin() + r + 1, holes[static_cast<std::size_t>(r)]);
            rebuildHoleTable();
            refreshPreview();
        });
        connect(delBtn, &QPushButton::clicked, this, [this, r] {
            auto &holes = tabs_[static_cast<std::size_t>(activeTab_)].holes;
            if (r < 0 || r >= static_cast<int>(holes.size())) return;
            holes.erase(holes.begin() + r);
            rebuildHoleTable();
            refreshPreview();
        });

        syncHoleRowWidgets(r);
    }
}

void QuickCreatePartDialog::syncHoleRowWidgets(int rowIdx) {
    if (activeTab_ < 0 || activeTab_ >= static_cast<int>(tabs_.size())) return;
    auto &tab = tabs_[static_cast<std::size_t>(activeTab_)];
    if (rowIdx < 0 || rowIdx >= static_cast<int>(tab.holes.size()) || rowIdx >= holeTable_->rowCount()) return;
    auto &row = tab.holes[static_cast<std::size_t>(rowIdx)];

    auto *intWrap = holeTable_->cellWidget(rowIdx, 5);
    auto *intEdit = intWrap ? intWrap->findChild<QLineEdit *>("holeIntervalEdit") : nullptr;
    auto *unequalBtn = intWrap ? intWrap->findChild<QPushButton *>("unequalIntervalsBtn") : nullptr;
    auto *headEdit = qobject_cast<QLineEdit *>(holeTable_->cellWidget(rowIdx, 6));
    auto *tailEdit = qobject_cast<QLineEdit *>(holeTable_->cellWidget(rowIdx, 7));
    if (!intEdit || !headEdit || !tailEdit) return;

    const bool intEditable = (row.distribution == QuickHoleDistribution::MiddleFixed ||
                              row.distribution == QuickHoleDistribution::UnequalSpacing);
    const bool headEditable = (row.distribution == QuickHoleDistribution::BothEndsFixed ||
                               row.distribution == QuickHoleDistribution::UnequalSpacing);
    const bool tailEditable = (row.distribution == QuickHoleDistribution::BothEndsFixed);

    intEdit->setReadOnly(!intEditable);
    headEdit->setReadOnly(!headEditable);
    tailEdit->setReadOnly(!tailEditable);
    if (unequalBtn) unequalBtn->setVisible(row.distribution == QuickHoleDistribution::UnequalSpacing);

    const SystemUnitMode unitMode = controller_.systemConfig().systemUnit;
    const int dec = (unitMode == SystemUnitMode::Imperial) ? 4 : 3;
    const auto sp = computeQuickHoleSpacing(tab.basicLengthMm, row);
    if (sp.valid) {
        syncingUi_ = true;
        if (!intEditable) {
            row.holeIntervalMm = sp.intervalMm;
            intEdit->setText(fmtNum(mmToSystemUnit(sp.intervalMm, unitMode), dec));
        }
        if (!headEditable) {
            row.headLengthMm = sp.headLengthMm;
            headEdit->setText(fmtNum(mmToSystemUnit(sp.headLengthMm, unitMode), dec));
        }
        if (!tailEditable) {
            row.tailLengthMm = sp.tailLengthMm;
            tailEdit->setText(fmtNum(mmToSystemUnit(sp.tailLengthMm, unitMode), dec));
        }
        syncingUi_ = false;
    }
}

void QuickCreatePartDialog::openHoleSizePopup(int rowIdx) {
    if (activeTab_ < 0 || activeTab_ >= static_cast<int>(tabs_.size())) return;
    auto &holes = tabs_[static_cast<std::size_t>(activeTab_)].holes;
    if (rowIdx < 0 || rowIdx >= static_cast<int>(holes.size())) return;
    QuickHoleRow &row = holes[static_cast<std::size_t>(rowIdx)];

    const auto &sysCfg = controller_.systemConfig();
    const SystemUnitMode unitMode = sysCfg.systemUnit;
    const CircleExpressionMode circleMode = sysCfg.circleExpression;
    const bool useRad = (circleMode == CircleExpressionMode::Radius);
    const QString unitTag = QString::fromLatin1(systemUnitSuffix(unitMode));
    const int dec = (unitMode == SystemUnitMode::Imperial) ? 4 : 3;
    const auto toU = [unitMode](double mmVal) { return mmToSystemUnit(mmVal, unitMode); };

    QDialog dlg(this, Qt::Dialog | Qt::WindowCloseButtonHint);
    dlg.setObjectName("quickHoleSizeDialog");
    dlg.setWindowTitle("Hole size");
    dlg.setFixedSize(268, 178);
    auto *lay = new QVBoxLayout(&dlg);
    auto *grid = new QGridLayout();

    QLineEdit *dEd = nullptr;
    QLineEdit *wEd = nullptr;
    QLineEdit *hEd = nullptr;
    QLineEdit *rEd = nullptr;

    if (row.shape == QuickHoleShape::Circular) {
        grid->addWidget(new QLabel(useRad ? "Radius (R):" : "Diameter (D):", &dlg), 0, 0);
        dEd = new QLineEdit(fmtNum(toU(useRad ? row.diameterMm * 0.5 : row.diameterMm), dec), &dlg);
        dEd->setObjectName("holeDiaEdit");
        grid->addWidget(dEd, 0, 1);
        grid->addWidget(new QLabel(unitTag, &dlg), 0, 2);
    } else {
        grid->addWidget(new QLabel("Axial length (L):", &dlg), 0, 0);
        wEd = new QLineEdit(fmtNum(toU(row.widthMm), dec), &dlg);
        wEd->setObjectName("holeLenEdit");
        grid->addWidget(wEd, 0, 1);
        grid->addWidget(new QLabel(unitTag, &dlg), 0, 2);

        grid->addWidget(new QLabel("Width (W):", &dlg), 1, 0);
        hEd = new QLineEdit(fmtNum(toU(row.heightMm), dec), &dlg);
        hEd->setObjectName("holeWidEdit");
        grid->addWidget(hEd, 1, 1);
        grid->addWidget(new QLabel(unitTag, &dlg), 1, 2);

        if (row.shape == QuickHoleShape::Square) {
            grid->addWidget(new QLabel("Corner R:", &dlg), 2, 0);
            rEd = new QLineEdit(fmtNum(toU(row.chamferRMm), dec), &dlg);
            rEd->setObjectName("holeChamferEdit");
            grid->addWidget(rEd, 2, 1);
            grid->addWidget(new QLabel(unitTag, &dlg), 2, 2);
        }
    }
    lay->addLayout(grid);
    lay->addStretch(1);

    auto *btns = new QHBoxLayout();
    btns->addStretch(1);
    auto *okBtn = new QPushButton("Confirm", &dlg);
    okBtn->setObjectName("holeSizeConfirmBtn");
    auto *cancelBtn = new QPushButton("Cancel", &dlg);
    btns->addWidget(okBtn);
    btns->addWidget(cancelBtn);
    lay->addLayout(btns);

    connect(okBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, &dlg, &QDialog::reject);

    if (dlg.exec() == QDialog::Accepted) {
        bool ok = false;
        if (dEd) {
            const double raw = parseDoubleOr(dEd, 0.0, &ok);
            if (ok) row.diameterMm = std::max(0.1, systemUnitToMm(useRad ? raw * 2.0 : raw, unitMode));
        }
        if (wEd) {
            const double raw = parseDoubleOr(wEd, 0.0, &ok);
            if (ok) row.widthMm = std::max(0.2, systemUnitToMm(raw, unitMode));
        }
        if (hEd) {
            const double raw = parseDoubleOr(hEd, 0.0, &ok);
            if (ok) row.heightMm = std::max(0.2, systemUnitToMm(raw, unitMode));
        }
        if (rEd) {
            const double raw = parseDoubleOr(rEd, 0.0, &ok);
            if (ok) row.chamferRMm = std::max(0.0, systemUnitToMm(raw, unitMode));
        }
        if (auto *btn = qobject_cast<QPushButton *>(holeTable_->cellWidget(rowIdx, 2))) {
            btn->setText(holeSizeSummary(row, unitMode, circleMode));
        }
        syncHoleRowWidgets(rowIdx);
        refreshPreview();
    }
}

void QuickCreatePartDialog::openUnequalIntervalsPopup(int rowIdx) {
    if (activeTab_ < 0 || activeTab_ >= static_cast<int>(tabs_.size())) return;
    auto &holes = tabs_[static_cast<std::size_t>(activeTab_)].holes;
    if (rowIdx < 0 || rowIdx >= static_cast<int>(holes.size())) return;
    QuickHoleRow &row = holes[static_cast<std::size_t>(rowIdx)];
    const SystemUnitMode unitMode = controller_.systemConfig().systemUnit;
    const QString unitTag = QString::fromLatin1(systemUnitSuffix(unitMode));
    const int dec = (unitMode == SystemUnitMode::Imperial) ? 4 : 3;

    QDialog dlg(this, Qt::Dialog | Qt::WindowCloseButtonHint);
    dlg.setWindowTitle(QStringLiteral("Unequal hole intervals (%1)").arg(unitTag));
    dlg.setFixedSize(320, 128);
    auto *lay = new QVBoxLayout(&dlg);
    lay->addWidget(new QLabel(QStringLiteral("Comma-separated intervals g1, g2, ... (%1):").arg(unitTag), &dlg));
    QStringList initial;
    const int needed = std::max(0, row.holeCount - 1);
    for (int i = 0; i < needed; ++i) {
        const double v = (static_cast<std::size_t>(i) < row.unequalIntervalsMm.size())
            ? row.unequalIntervalsMm[static_cast<std::size_t>(i)]
            : row.holeIntervalMm;
        initial << fmtNum(mmToSystemUnit(v, unitMode), dec);
    }
    auto *ed = new QLineEdit(initial.join(", "), &dlg);
    lay->addWidget(ed);
    auto *btns = new QHBoxLayout();
    btns->addStretch(1);
    auto *okBtn = new QPushButton("Confirm", &dlg);
    auto *cancelBtn = new QPushButton("Cancel", &dlg);
    btns->addWidget(okBtn);
    btns->addWidget(cancelBtn);
    lay->addLayout(btns);
    connect(okBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, &dlg, &QDialog::reject);

    if (dlg.exec() == QDialog::Accepted) {
        std::vector<double> parsed;
        for (const QString &tok : ed->text().split(',', Qt::SkipEmptyParts)) {
            bool ok = false;
            const double val = QLocale::c().toDouble(tok.trimmed(), &ok);
            if (ok && std::isfinite(val) && val >= 0.0) parsed.push_back(systemUnitToMm(val, unitMode));
        }
        if (!parsed.empty()) {
            row.unequalIntervalsMm = std::move(parsed);
            row.holeIntervalMm = row.unequalIntervalsMm.front();
            if (auto *w = holeTable_->cellWidget(rowIdx, 5)) {
                if (auto *ie = w->findChild<QLineEdit *>("holeIntervalEdit"))
                    ie->setText(fmtNum(mmToSystemUnit(row.holeIntervalMm, unitMode), dec));
            }
            syncHoleRowWidgets(rowIdx);
            refreshPreview();
        }
    }
}

void QuickCreatePartDialog::rebuildTextTable() {
    textTable_->setRowCount(0);
    if (activeTab_ < 0 || activeTab_ >= static_cast<int>(tabs_.size())) return;
    auto &tab = tabs_[static_cast<std::size_t>(activeTab_)];
    const SystemUnitMode unitMode = controller_.systemConfig().systemUnit;
    const int dec = (unitMode == SystemUnitMode::Imperial) ? 4 : 3;
    const auto toU = [unitMode](double mmVal) { return mmToSystemUnit(mmVal, unitMode); };

    for (int r = 0; r < static_cast<int>(tab.texts.size()); ++r) {
        textTable_->insertRow(r);
        textTable_->setRowHeight(r, 26);
        const auto &t = tab.texts[static_cast<std::size_t>(r)];

        auto *idxLbl = new QLabel(QString::number(r + 1), textTable_);
        idxLbl->setAlignment(Qt::AlignCenter);
        textTable_->setCellWidget(r, 0, idxLbl);

        auto *contentEd = new QLineEdit(QString::fromStdString(t.content), textTable_);
        textTable_->setCellWidget(r, 1, contentEd);

        auto *fontCombo = new QComboBox(textTable_);
        fontCombo->addItems({"SimHei", "Hershey Sans"});
        textTable_->setCellWidget(r, 2, fontCombo);

        auto *hEd = new QLineEdit(fmtNum(toU(t.heightMm), dec), textTable_);
        auto *wEd = new QLineEdit(fmtNum(toU(t.widthMm), dec), textTable_);
        textTable_->setCellWidget(r, 3, hEd);
        textTable_->setCellWidget(r, 4, wEd);

        auto *dirCombo = new QComboBox(textTable_);
        dirCombo->addItem("0°", 0.0);
        dirCombo->addItem("90°", 90.0);
        dirCombo->addItem("180°", 180.0);
        dirCombo->addItem("270°", 270.0);
        const int dirIdx = (std::abs(t.directionDeg - 90.0) < 1.0) ? 1 :
                           (std::abs(t.directionDeg - 180.0) < 1.0) ? 2 :
                           (std::abs(t.directionDeg - 270.0) < 1.0) ? 3 : 0;
        dirCombo->setCurrentIndex(dirIdx);
        textTable_->setCellWidget(r, 5, dirCombo);

        auto *headEd = new QLineEdit(fmtNum(toU(t.headLengthMm), dec), textTable_);
        auto *faceEd = new QLineEdit(fmtNum(t.faceTubeAngleDeg), textTable_);
        textTable_->setCellWidget(r, 6, headEd);
        textTable_->setCellWidget(r, 7, faceEd);

        auto *mkWrap = new QWidget(textTable_);
        auto *mkLay = new QHBoxLayout(mkWrap);
        mkLay->setContentsMargins(0, 0, 0, 0);
        mkLay->setAlignment(Qt::AlignCenter);
        auto *mkCheck = new QCheckBox(mkWrap);
        mkCheck->setChecked(t.isMark);
        mkLay->addWidget(mkCheck);
        textTable_->setCellWidget(r, 8, mkWrap);

        auto *delBtn = new QPushButton("×", textTable_);
        delBtn->setAutoDefault(false);
        textTable_->setCellWidget(r, 9, delBtn);

        connect(contentEd, &QLineEdit::textEdited, this, [this, r, contentEd] {
            tabs_[static_cast<std::size_t>(activeTab_)].texts[static_cast<std::size_t>(r)].content =
                contentEd->text().toStdString();
            refreshPreview();
        });
        connect(hEd, &QLineEdit::textEdited, this, [this, r, hEd] {
            auto &tr = tabs_[static_cast<std::size_t>(activeTab_)].texts[static_cast<std::size_t>(r)];
            bool ok = false;
            const double raw = parseDoubleOr(hEd, 0.0, &ok);
            if (ok) tr.heightMm = systemUnitToMm(raw, controller_.systemConfig().systemUnit);
            refreshPreview();
        });
        connect(wEd, &QLineEdit::textEdited, this, [this, r, wEd] {
            auto &tr = tabs_[static_cast<std::size_t>(activeTab_)].texts[static_cast<std::size_t>(r)];
            bool ok = false;
            const double raw = parseDoubleOr(wEd, 0.0, &ok);
            if (ok) tr.widthMm = systemUnitToMm(raw, controller_.systemConfig().systemUnit);
            refreshPreview();
        });
        connect(dirCombo, &QComboBox::currentIndexChanged, this, [this, r, dirCombo] {
            tabs_[static_cast<std::size_t>(activeTab_)].texts[static_cast<std::size_t>(r)].directionDeg =
                dirCombo->currentData().toDouble();
            refreshPreview();
        });
        connect(headEd, &QLineEdit::textEdited, this, [this, r, headEd] {
            auto &tr = tabs_[static_cast<std::size_t>(activeTab_)].texts[static_cast<std::size_t>(r)];
            bool ok = false;
            const double raw = parseDoubleOr(headEd, 0.0, &ok);
            if (ok) tr.headLengthMm = systemUnitToMm(raw, controller_.systemConfig().systemUnit);
            refreshPreview();
        });
        connect(faceEd, &QLineEdit::textEdited, this, [this, r, faceEd] {
            auto &tr = tabs_[static_cast<std::size_t>(activeTab_)].texts[static_cast<std::size_t>(r)];
            tr.faceTubeAngleDeg = parseDoubleOr(faceEd, tr.faceTubeAngleDeg);
            refreshPreview();
        });
        connect(mkCheck, &QCheckBox::toggled, this, [this, r](bool on) {
            tabs_[static_cast<std::size_t>(activeTab_)].texts[static_cast<std::size_t>(r)].isMark = on;
            refreshPreview();
        });
        connect(delBtn, &QPushButton::clicked, this, [this, r] {
            auto &txts = tabs_[static_cast<std::size_t>(activeTab_)].texts;
            if (r < 0 || r >= static_cast<int>(txts.size())) return;
            txts.erase(txts.begin() + r);
            rebuildTextTable();
            refreshPreview();
        });
    }
}

void QuickCreatePartDialog::refreshPreview() {
    errorLabel_->clear();
    if (activeTab_ < 0 || activeTab_ >= static_cast<int>(tabs_.size())) return;
    const auto &tab = tabs_[static_cast<std::size_t>(activeTab_)];
    if (auto *schem = static_cast<QuickSchematicWidget *>(schematicStrip_)) {
        const auto &sc = controller_.systemConfig();
        schem->setState(tubeSpec_, tab, sc.systemUnit, sc.circleExpression);
    }

    CompiledAuthoringPart compiled;
    std::string err;
    if (!compileQuickCreatePartTab(tubeSpec_, tab, &compiled, &err)) {
        errorLabel_->setText(QString::fromStdString(err));
        previewViewer_->clearAll();
        return;
    }

    try {
        PartDrawSpec previewSpec = compiled.drawSpec;
        previewSpec.authoredInSmartDraw = true; // Force OCCT solid + contour extraction for preview
        auto builder = GeometryFactory::createPartBuilder();
        auto analyzer = GeometryFactory::createTubeAnalyzer();
        auto extracted = builder->buildAndExtractSmartDraw(previewSpec, 0.0, *analyzer);
        if (extracted.isErr()) {
            errorLabel_->setText(QString::fromStdString(extracted.error()));
            previewViewer_->clearAll();
            return;
        }
        LibraryPart previewPart;
        previewPart.profile = extracted.value().effectiveProfile;
        previewPart.geometry.source = ImportSource::Drawn;
        previewPart.geometry.drawSpec = previewSpec;
        previewPart.features = std::move(extracted.value().features);
        if (!compiled.twoDEdits.empty()) {
            appendTwoDEditsToFeatures(previewPart, compiled.twoDEdits);
        }
        if (isVisible()) {
            previewViewer_->clearAll();
            previewViewer_->setShowTube(true);
            previewViewer_->displayAnalyzerShape(*analyzer);
            previewViewer_->displayFeatureBoundaries(previewPart.features);
            previewViewer_->fitAll();
        }
    } catch (const std::exception &e) {
        errorLabel_->setText(QString::fromUtf8(e.what()));
        if (isVisible()) previewViewer_->clearAll();
    } catch (...) {
    }
}

void QuickCreatePartDialog::onConfirmClicked() {
    saveActiveWidgetsToModel();
    errorLabel_->clear();

    std::vector<CompiledAuthoringPart> batch;
    batch.reserve(tabs_.size());
    for (std::size_t i = 0; i < tabs_.size(); ++i) {
        CompiledAuthoringPart cp;
        std::string err;
        if (!compileQuickCreatePartTab(tubeSpec_, tabs_[i], &cp, &err)) {
            errorLabel_->setText(
                QStringLiteral("%1: %2").arg(QString::fromStdString(tabs_[i].name), QString::fromStdString(err)));
            return;
        }
        batch.push_back(std::move(cp));
    }

    QString ctrlErr;
    if (!controller_.createCompiledAuthoringParts(batch, /*singleSmartDrawFlag=*/false, &ctrlErr)) {
        errorLabel_->setText(ctrlErr.isEmpty() ? QStringLiteral("Failed to create quick part.") : ctrlErr);
        return;
    }
    accept();
}

} // namespace ltc
