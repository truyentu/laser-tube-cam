#include "StairRailingDialog.h"
#include "../DocumentController.h"
#include "../TubeViewerWidget.h"
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/IPartBuilder.h>
#include <geometry/api/ITubeAnalyzer.h>

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPainter>
#include <QPushButton>
#include <QRadioButton>
#include <QScreen>
#include <QScrollArea>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <optional>

namespace ltc {
namespace {

std::optional<StairRailingSpec> g_sessionStairPrefs;

double parseStairNum(const QLineEdit *ed, double fallback) {
    if (!ed) return fallback;
    bool ok = false;
    const double v = QLocale::c().toDouble(ed->text().trimmed(), &ok);
    return (ok && std::isfinite(v)) ? v : fallback;
}

QString fmtStairNum(double v, int maxDec = 3) {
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

class StairAssemblyPreviewWidget final : public QWidget {
public:
    explicit StairAssemblyPreviewWidget(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumHeight(236);
    }

    void setAssembly(const StairRailingSpec &spec,
                     const StairAssemblyMetrics &metrics,
                     bool showAnnot,
                     SystemUnitMode unitMode = SystemUnitMode::Metric) {
        spec_ = spec;
        metrics_ = metrics;
        showAnnot_ = showAnnot;
        unitMode_ = unitMode;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), QColor("#1c2026"));
        p.setPen(QPen(QColor("#334155"), 1.0));
        p.drawRect(rect().adjusted(0, 0, -1, -1));

        const double slopeRad = (metrics_.valid ? metrics_.slopeDeg : 0.0) * M_PI / 180.0;
        const double xStart = 44.0;
        const double xEnd = std::max(xStart + 100.0, width() - 44.0);
        const double spanX = xEnd - xStart;
        const double dyTotal = spanX * std::tan(slopeRad) * 0.42;

        const double yTopLeft = 86.0 + 0.5 * dyTotal;
        const double yTopRight = 86.0 - 0.5 * dyTotal;
        const double colPx = 88.0;

        // Draw stair steps background if handrail
        if (spec_.style == StairStyleKind::Handrail) {
            p.setPen(QPen(QColor("#334155"), 1.1, Qt::DotLine));
            const int steps = 8;
            for (int i = 0; i < steps; ++i) {
                const double t0 = static_cast<double>(i) / steps;
                const double t1 = static_cast<double>(i + 1) / steps;
                const double sx0 = xStart + t0 * spanX;
                const double sx1 = xStart + t1 * spanX;
                const double sy0 = yTopLeft + colPx - t0 * dyTotal;
                const double sy1 = yTopLeft + colPx - t1 * dyTotal;
                p.drawLine(QPointF(sx0, sy0), QPointF(sx1, sy0));
                p.drawLine(QPointF(sx1, sy0), QPointF(sx1, sy1));
            }
        }

        // Column X fractions
        const int nSec = std::clamp(spec_.sectionCount, 1, 3);
        const bool dblMid = (nSec >= 2 && spec_.midPillar != StairMidPillarKind::SingleColumn);
        std::vector<double> colFracs;
        colFracs.push_back(0.06);
        for (int s = 1; s < nSec; ++s) {
            const double baseF = 0.06 + 0.88 * (static_cast<double>(s) / nSec);
            if (dblMid) {
                colFracs.push_back(baseF - 0.025);
                colFracs.push_back(baseF + 0.025);
            } else {
                colFracs.push_back(baseF);
            }
        }
        colFracs.push_back(0.94);

        const auto topYAt = [&](double frac) {
            return yTopLeft + frac * (yTopRight - yTopLeft);
        };

        // Columns
        p.setPen(QPen(QColor("#94a3b8"), 3.2));
        for (double cf : colFracs) {
            const double cx = xStart + cf * spanX;
            const double cy0 = topYAt(cf);
            p.drawLine(QPointF(cx, cy0), QPointF(cx, cy0 + colPx));
        }

        // Sections (Horizontal rails + Vertical posts)
        int colCursor = 0;
        for (int s = 0; s < nSec; ++s) {
            const double fL = colFracs[static_cast<std::size_t>(colCursor)];
            const double fR = colFracs[static_cast<std::size_t>(colCursor + 1)];
            colCursor += (s < nSec - 1 && dblMid) ? 2 : 1;

            const double x0 = xStart + fL * spanX;
            const double x1 = xStart + fR * spanX;
            const double yLower0 = topYAt(fL) + colPx - 16.0;
            const double yLower1 = topYAt(fR) + colPx - 16.0;
            const double yUpper0 = spec_.doubleHorizontalBar ? (topYAt(fL) + 16.0) : topYAt(fL);
            const double yUpper1 = spec_.doubleHorizontalBar ? (topYAt(fR) + 16.0) : topYAt(fR);

            p.setPen(QPen(QColor("#38bdf8"), 2.4));
            p.drawLine(QPointF(x0, yLower0), QPointF(x1, yLower1));
            if (spec_.doubleHorizontalBar) {
                p.drawLine(QPointF(x0, yUpper0), QPointF(x1, yUpper1));
            }

            const int nPosts = metrics_.valid ? std::clamp(metrics_.postsPerSection[static_cast<std::size_t>(s)], 1, 24) : 5;
            p.setPen(QPen(QColor("#cbd5e1"), 1.6));
            for (int k = 1; k <= nPosts; ++k) {
                const double t = static_cast<double>(k) / (nPosts + 1);
                const double px = x0 + t * (x1 - x0);
                const double py0 = yUpper0 + t * (yUpper1 - yUpper0);
                const double py1 = yLower0 + t * (yLower1 - yLower0);
                p.drawLine(QPointF(px, py0), QPointF(px, py1));
            }
        }

        // Face tube (top continuous handrail)
        p.setPen(QPen(QColor("#22c55e"), 4.0));
        p.drawLine(QPointF(xStart, yTopLeft), QPointF(xEnd, yTopRight));

        // Orange A / B / C connection callouts + annotations
        if (showAnnot_) {
            QFont af("Segoe UI");
            af.setPixelSize(10);
            af.setBold(true);
            p.setFont(af);

            const double c0x = xStart + colFracs.front() * spanX;
            const double c0y = topYAt(colFracs.front());
            p.setBrush(spec_.locAInsert ? QColor("#f97316") : QColor("#eab308"));
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(c0x, c0y), 5.0, 5.0);
            p.setPen(QColor("#fed7aa"));
            p.drawText(QPointF(c0x + 7, c0y - 4), spec_.locAInsert ? "A (Insert)" : "A (Mark)");

            p.setBrush(spec_.locBInsert ? QColor("#f97316") : QColor("#eab308"));
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(c0x, c0y + colPx - 16.0), 4.5, 4.5);
            p.setPen(QColor("#fed7aa"));
            p.drawText(QPointF(c0x + 7, c0y + colPx - 12.0), spec_.locBInsert ? "B (Insert)" : "B (Mark)");

            const double midX = 0.5 * (xStart + xEnd);
            const double midY = topYAt(0.5) + colPx - 16.0;
            p.setBrush(spec_.locCInsert ? QColor("#f97316") : QColor("#eab308"));
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(midX, midY), 4.5, 4.5);
            p.setPen(QColor("#fed7aa"));
            p.drawText(QPointF(midX + 6, midY + 12), spec_.locCInsert ? "C (Insert)" : "C (Mark)");

            if (metrics_.valid) {
                p.setPen(QColor("#93c5fd"));
                const bool isImp = (unitMode_ == SystemUnitMode::Imperial);
                const int dec = isImp ? 4 : 3;
                const QString unitTag = isImp ? QStringLiteral("in") : QStringLiteral("mm");
                p.drawText(QRectF(8, height() - 20, width() - 16, 16),
                           Qt::AlignCenter,
                           QStringLiteral("Face: %1 %5  |  Sec1: %2 %5  |  Cols: %3  |  Posts/set: %4")
                               .arg(fmtStairNum(mmToSystemUnit(spec_.faceLengthMm, unitMode_), dec))
                               .arg(fmtStairNum(mmToSystemUnit(metrics_.effectiveSectionLengthsMm[0], unitMode_), dec))
                               .arg(metrics_.columnCountPerSet)
                               .arg(metrics_.totalPostsPerSet)
                               .arg(unitTag));
            }
        }
    }

private:
    StairRailingSpec spec_;
    StairAssemblyMetrics metrics_;
    bool showAnnot_ = true;
    SystemUnitMode unitMode_ = SystemUnitMode::Metric;
};

} // namespace

void StairRailingDialog::resetSessionPreferences() {
    g_sessionStairPrefs.reset();
}

StairRailingDialog::StairRailingDialog(DocumentController &controller, QWidget *parent)
    : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint), controller_(controller) {
    setObjectName("stairRailingDialog");
    setWindowTitle("Dismantling of stair railings");
    setFixedSize(1131, 668);

    if (g_sessionStairPrefs.has_value()) {
        spec_ = *g_sessionStairPrefs;
        // Per RS-02 Section 5: reopening restores all 4 BOM checks while retaining wizard prefs
        spec_.bomChecked = {true, true, true, true};
    }

    setupUi();
    loadSpecToUi();
    syncEnablementAndMetrics();
    updatePageButtons();
}

StairRailingDialog::~StairRailingDialog() {
    // Persist session-level wizard preferences on close/cancel (without writing disk)
    g_sessionStairPrefs = spec_;
}

void StairRailingDialog::showEvent(QShowEvent *event) {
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
    QTimer::singleShot(40, this, [this] { syncEnablementAndMetrics(); });
}

int StairRailingDialog::currentPage() const {
    return pageStack_ ? pageStack_->currentIndex() : 0;
}

void StairRailingDialog::setCurrentPage(int pageIdx) {
    if (!pageStack_) return;
    pageIdx = std::clamp(pageIdx, 0, 3);
    pageStack_->setCurrentIndex(pageIdx);
    updatePageButtons();
}

StairRailingSpec StairRailingDialog::currentSpec() const {
    return spec_;
}

StairAssemblyMetrics StairRailingDialog::currentMetrics() const {
    return metrics_;
}

void StairRailingDialog::setAllBomChecked(bool checked) {
    syncing_ = true;
    bomCheckAll_->setChecked(checked);
    for (int i = 0; i < 4; ++i) {
        spec_.bomChecked[static_cast<std::size_t>(i)] = checked;
        if (bomRowChecks_[static_cast<std::size_t>(i)]) {
            bomRowChecks_[static_cast<std::size_t>(i)]->setChecked(checked);
        }
    }
    syncing_ = false;
}

void StairRailingDialog::setupUi() {
    setStyleSheet(
        "QDialog#stairRailingDialog { background:#f0f2f5; border:1px solid #8fa3b8; }"
        "QGroupBox { background:#f8fafc; border:1px solid #cbd5e1; border-radius:2px; margin-top:7px; font:bold 11px 'Segoe UI'; color:#1e3a5f; }"
        "QGroupBox::title { subcontrol-origin: margin; left:8px; padding:0 4px; }"
        "QLabel { color:#1e293b; font:11px 'Segoe UI'; background:transparent; }"
        "QRadioButton, QCheckBox { color:#1e293b; font:11px 'Segoe UI'; spacing:5px; }"
        "QRadioButton:disabled, QCheckBox:disabled, QLabel:disabled { color:#94a3b8; }"
        "QLineEdit, QComboBox, QSpinBox { background:#ffffff; border:1px solid #b0bec5; padding:1px 4px; font:11px 'Segoe UI'; min-height:20px; }"
        "QLineEdit:disabled, QComboBox:disabled, QSpinBox:disabled { background:#e9eef4; color:#94a3b8; }"
        "QLineEdit:read-only { background:#eef2f7; color:#334155; }"
        "QPushButton { background:#ffffff; border:1px solid #94a3b8; padding:3px 10px; font:11px 'Segoe UI'; }"
        "QPushButton:hover { background:#e6f0fa; border-color:#2563eb; }");

    auto *rootLay = new QVBoxLayout(this);
    rootLay->setContentsMargins(0, 0, 0, 0);
    rootLay->setSpacing(0);

    // Title bar (Close X is the outer cancellation control per RS-02)
    auto *titleBar = new QFrame(this);
    titleBar->setFixedHeight(30);
    titleBar->setStyleSheet("QFrame { background:#ffffff; border-bottom:1px solid #cbd5e1; }");
    auto *titleLay = new QHBoxLayout(titleBar);
    titleLay->setContentsMargins(10, 0, 2, 0);
    auto *titleLbl = new QLabel("Dismantling of stair railings", titleBar);
    titleLbl->setStyleSheet("font:bold 12px 'Segoe UI'; color:#173d65;");
    titleLay->addWidget(titleLbl);
    titleLay->addStretch(1);
    auto *closeBtn = new QPushButton(QStringLiteral("×"), titleBar);
    closeBtn->setObjectName("stairCloseBtn");
    closeBtn->setFixedSize(34, 28);
    closeBtn->setAutoDefault(false);
    closeBtn->setStyleSheet(
        "QPushButton { border:0; background:transparent; font:16px 'Segoe UI'; color:#475569; }"
        "QPushButton:hover { background:#ef4444; color:#ffffff; }");
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    titleLay->addWidget(closeBtn);
    rootLay->addWidget(titleBar);

    // 4-step wizard navigation strip
    auto *stepBar = new QFrame(this);
    stepBar->setFixedHeight(34);
    stepBar->setStyleSheet("QFrame { background:#e2e8f0; border-bottom:1px solid #cbd5e1; }");
    auto *stepLay = new QHBoxLayout(stepBar);
    stepLay->setContentsMargins(8, 3, 8, 3);
    stepLay->setSpacing(6);
    const char *stepTitles[4] = {
        "1. appearance style",
        "2. Armrest param",
        "3. Relative position",
        "4. Processing List"};
    for (int i = 0; i < 4; ++i) {
        auto *b = new QPushButton(stepTitles[i], stepBar);
        b->setObjectName(QStringLiteral("stairStepTab_%1").arg(i));
        b->setAutoDefault(false);
        b->setFixedHeight(26);
        connect(b, &QPushButton::clicked, this, [this, i] { setCurrentPage(i); });
        stepTabBtns_[static_cast<std::size_t>(i)] = b;
        stepLay->addWidget(b);
    }
    stepLay->addStretch(1);
    rootLay->addWidget(stepBar);

    // Body: [Left 4-page Stack] | [Right Assembly & 3D Preview]
    auto *body = new QWidget(this);
    auto *bodyLay = new QHBoxLayout(body);
    bodyLay->setContentsMargins(8, 6, 8, 6);
    bodyLay->setSpacing(8);

    pageStack_ = new QStackedWidget(body);
    pageStack_->setObjectName("stairPageStack");
    pageStack_->setFixedWidth(556);
    pageStack_->addWidget(buildPageStyle(pageStack_));
    pageStack_->addWidget(buildPageArmrest(pageStack_));
    pageStack_->addWidget(buildPageRelative(pageStack_));
    pageStack_->addWidget(buildPageProcessing(pageStack_));
    bodyLay->addWidget(pageStack_);

    // Right preview column
    auto *rightCol = new QFrame(body);
    rightCol->setStyleSheet("QFrame { background:#1c2026; border:1px solid #475569; }");
    auto *rightLay = new QVBoxLayout(rightCol);
    rightLay->setContentsMargins(6, 4, 6, 6);
    rightLay->setSpacing(4);

    auto *rTop = new QHBoxLayout();
    headerAngleLbl_ = new QLabel("Angle: 30°", rightCol);
    headerAngleLbl_->setObjectName("stairHeaderAngleLbl");
    headerAngleLbl_->setStyleSheet("color:#38bdf8; font:bold 12px 'Segoe UI';");
    rTop->addWidget(headerAngleLbl_);
    rTop->addStretch(1);

    annotationCheck_ = new QCheckBox("Annotation", rightCol);
    annotationCheck_->setObjectName("stairAnnotationCheck");
    annotationCheck_->setChecked(true);
    annotationCheck_->setStyleSheet("color:#e2e8f0;");
    rTop->addWidget(annotationCheck_);

    initPosBtn_ = new QPushButton("Initial position", rightCol);
    initPosBtn_->setObjectName("stairInitPosBtn");
    initPosBtn_->setFixedHeight(22);
    initPosBtn_->setAutoDefault(false);
    rTop->addWidget(initPosBtn_);
    rightLay->addLayout(rTop);

    auto *assy = new StairAssemblyPreviewWidget(rightCol);
    assy->setObjectName("stairAssemblyPreview");
    assemblyCanvas_ = assy;
    rightLay->addWidget(assy);

    previewViewer_ = new TubeViewerWidget(rightCol);
    previewViewer_->setObjectName("stairPreviewViewer");
    previewViewer_->setShowTubeInfo(false);
    rightLay->addWidget(previewViewer_, 1);
    bodyLay->addWidget(rightCol, 1);

    rootLay->addWidget(body, 1);

    // Footer bar: Previous step | Next | errorLabel | Generate part
    auto *footer = new QFrame(this);
    footer->setFixedHeight(42);
    footer->setStyleSheet("QFrame { background:#e8edf3; border-top:1px solid #cbd5e1; }");
    auto *footLay = new QHBoxLayout(footer);
    footLay->setContentsMargins(10, 4, 10, 4);
    footLay->setSpacing(8);

    prevStepBtn_ = new QPushButton("Previous step", footer);
    prevStepBtn_->setObjectName("stairPrevBtn");
    prevStepBtn_->setFixedHeight(28);
    prevStepBtn_->setAutoDefault(false);
    footLay->addWidget(prevStepBtn_);

    nextStepBtn_ = new QPushButton("Next", footer);
    nextStepBtn_->setObjectName("stairNextBtn");
    nextStepBtn_->setFixedHeight(28);
    nextStepBtn_->setAutoDefault(false);
    footLay->addWidget(nextStepBtn_);

    errorLabel_ = new QLabel(footer);
    errorLabel_->setObjectName("stairErrorLabel");
    errorLabel_->setStyleSheet("color:#b42318; font:11px 'Segoe UI';");
    footLay->addWidget(errorLabel_, 1);

    generateBtn_ = new QPushButton("Generate part", footer);
    generateBtn_->setObjectName("stairGenerateBtn");
    generateBtn_->setFixedSize(118, 30);
    generateBtn_->setAutoDefault(false);
    generateBtn_->setStyleSheet(
        "QPushButton { background:#16a34a; border:1px solid #15803d; color:#ffffff; font:bold 12px 'Segoe UI'; }"
        "QPushButton:hover { background:#15803d; }");
    footLay->addWidget(generateBtn_);
    rootLay->addWidget(footer);

    connect(prevStepBtn_, &QPushButton::clicked, this, [this] { setCurrentPage(currentPage() - 1); });
    connect(nextStepBtn_, &QPushButton::clicked, this, [this] { setCurrentPage(currentPage() + 1); });
    connect(annotationCheck_, &QCheckBox::toggled, this, [this] { syncEnablementAndMetrics(); });
    connect(initPosBtn_, &QPushButton::clicked, this, [this] { previewViewer_->fitAll(); });
    connect(generateBtn_, &QPushButton::clicked, this, [this] {
        QString err;
        if (!triggerGeneratePart(&err) && !err.isEmpty()) {
            errorLabel_->setText(err);
        }
    });
}

QWidget *StairRailingDialog::buildPageStyle(QWidget *parent) {
    auto *page = new QWidget(parent);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);
    lay->setSpacing(8);

    // 1. Style group
    auto *stGroup = new QGroupBox("Style", page);
    auto *stLay = new QHBoxLayout(stGroup);
    auto *stGrp = new QButtonGroup(this);
    styleHandrailRadio_ = new QRadioButton("handrail", stGroup);
    styleHandrailRadio_->setObjectName("stairStyleHandrail");
    styleHandrailRadio_->setChecked(true);
    styleGuardrailRadio_ = new QRadioButton("guardrail", stGroup);
    styleGuardrailRadio_->setObjectName("stairStyleGuardrail");
    styleAntiTheftRadio_ = new QRadioButton("anti-theft net", stGroup);
    styleAntiTheftRadio_->setObjectName("stairStyleAntiTheft");
    styleAntiTheftRadio_->setEnabled(false);
    styleAntiTheftRadio_->setToolTip("Disabled in TubeKit reference (non-railing grille template)");
    stGrp->addButton(styleHandrailRadio_, 0);
    stGrp->addButton(styleGuardrailRadio_, 1);
    stGrp->addButton(styleAntiTheftRadio_, 2);
    stLay->addWidget(styleHandrailRadio_);
    stLay->addWidget(styleGuardrailRadio_);
    stLay->addWidget(styleAntiTheftRadio_);
    stLay->addStretch(1);
    lay->addWidget(stGroup);

    // 2. Horizontal bar group
    auto *hbGroup = new QGroupBox("Horizontal bar", page);
    auto *hbLay = new QHBoxLayout(hbGroup);
    auto *hbGrp = new QButtonGroup(this);
    singleBarRadio_ = new QRadioButton("Single horizontal bar", hbGroup);
    singleBarRadio_->setObjectName("stairSingleBarRadio");
    singleBarRadio_->setChecked(true);
    doubleBarRadio_ = new QRadioButton("double horizontal bar", hbGroup);
    doubleBarRadio_->setObjectName("stairDoubleBarRadio");
    hbGrp->addButton(singleBarRadio_, 0);
    hbGrp->addButton(doubleBarRadio_, 1);
    hbLay->addWidget(singleBarRadio_);
    hbLay->addWidget(doubleBarRadio_);
    hbLay->addStretch(1);
    lay->addWidget(hbGroup);

    // 3. Number of sections
    auto *secGroup = new QGroupBox("Number of sections", page);
    auto *secLay = new QHBoxLayout(secGroup);
    auto *secGrp = new QButtonGroup(this);
    sec1Radio_ = new QRadioButton("1 section", secGroup);
    sec1Radio_->setObjectName("stairSec1Radio");
    sec1Radio_->setChecked(true);
    sec2Radio_ = new QRadioButton("2 sections", secGroup);
    sec2Radio_->setObjectName("stairSec2Radio");
    sec3Radio_ = new QRadioButton("3 sections", secGroup);
    sec3Radio_->setObjectName("stairSec3Radio");
    secGrp->addButton(sec1Radio_, 1);
    secGrp->addButton(sec2Radio_, 2);
    secGrp->addButton(sec3Radio_, 3);
    secLay->addWidget(sec1Radio_);
    secLay->addWidget(sec2Radio_);
    secLay->addWidget(sec3Radio_);
    secLay->addStretch(1);
    lay->addWidget(secGroup);

    // 4. Middle pillar (revealed when sections >= 2)
    midPillarBox_ = new QGroupBox("Middle pillar", page);
    midPillarBox_->setObjectName("stairMidPillarGroup");
    auto *mpLay = new QVBoxLayout(qobject_cast<QGroupBox *>(midPillarBox_));
    auto *mpRow1 = new QHBoxLayout();
    auto *mpGrp = new QButtonGroup(this);
    midSingleRadio_ = new QRadioButton("single column", midPillarBox_);
    midSingleRadio_->setObjectName("stairMidSingleRadio");
    midSingleRadio_->setChecked(true);
    midDoubleSameRadio_ = new QRadioButton(QString::fromUtf8("双立柱同踏 (Same step)"), midPillarBox_);
    midDoubleSameRadio_->setObjectName("stairMidDoubleSameRadio");
    midDoubleDiffRadio_ = new QRadioButton(QString::fromUtf8("双立柱异踏 (Diff step)"), midPillarBox_);
    midDoubleDiffRadio_->setObjectName("stairMidDoubleDiffRadio");
    mpGrp->addButton(midSingleRadio_, 0);
    mpGrp->addButton(midDoubleSameRadio_, 1);
    mpGrp->addButton(midDoubleDiffRadio_, 2);
    mpRow1->addWidget(midSingleRadio_);
    mpRow1->addWidget(midDoubleSameRadio_);
    mpRow1->addWidget(midDoubleDiffRadio_);
    mpLay->addLayout(mpRow1);

    auto *mpRow2 = new QHBoxLayout();
    mpRow2->addWidget(new QLabel("Middle double-column gap:", midPillarBox_));
    midGapEdit_ = new QLineEdit("100", midPillarBox_);
    midGapEdit_->setObjectName("stairMidGapEdit");
    midGapEdit_->setFixedWidth(64);
    mpRow2->addWidget(midGapEdit_);
    mpRow2->addWidget(new QLabel("mm", midPillarBox_));
    mpRow2->addStretch(1);
    mpLay->addLayout(mpRow2);
    lay->addWidget(midPillarBox_);

    lay->addStretch(1);

    const auto onStyleChanged = [this] {
        if (!syncing_) { readSpecFromUi(); syncEnablementAndMetrics(); }
    };
    for (QRadioButton *rb : {styleHandrailRadio_, styleGuardrailRadio_, singleBarRadio_,
                             doubleBarRadio_, sec1Radio_, sec2Radio_, sec3Radio_,
                             midSingleRadio_, midDoubleSameRadio_, midDoubleDiffRadio_}) {
        connect(rb, &QRadioButton::toggled, this, onStyleChanged);
    }
    connect(midGapEdit_, &QLineEdit::textEdited, this, onStyleChanged);
    return page;
}

QWidget *StairRailingDialog::buildPageArmrest(QWidget *parent) {
    auto *page = new QWidget(parent);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);
    lay->setSpacing(6);

    auto *slGroup = new QGroupBox("Slope && Step angle", page);
    slopeConfigBox_ = slGroup;
    auto *slGrid = new QGridLayout(slGroup);
    auto *slGrp = new QButtonGroup(this);
    slopeAngleRadio_ = new QRadioButton("Angle:", slGroup);
    slopeAngleRadio_->setObjectName("stairSlopeAngleRadio");
    slopeAngleRadio_->setChecked(true);
    slGrp->addButton(slopeAngleRadio_, 0);
    slGrid->addWidget(slopeAngleRadio_, 0, 0);
    slopeAngleEdit_ = new QLineEdit("30", slGroup);
    slopeAngleEdit_->setObjectName("stairSlopeAngleEdit");
    slopeAngleEdit_->setFixedWidth(58);
    slGrid->addWidget(slopeAngleEdit_, 0, 1);
    slGrid->addWidget(new QLabel(QStringLiteral("°"), slGroup), 0, 2);

    slopeStepRadio_ = new QRadioButton("Step W/H:", slGroup);
    slopeStepRadio_->setObjectName("stairSlopeStepRadio");
    slGrp->addButton(slopeStepRadio_, 1);
    slGrid->addWidget(slopeStepRadio_, 0, 3);
    slGrid->addWidget(new QLabel("W:", slGroup), 0, 4);
    stepWEdit_ = new QLineEdit("500", slGroup);
    stepWEdit_->setObjectName("stairStepWEdit");
    stepWEdit_->setFixedWidth(58);
    slGrid->addWidget(stepWEdit_, 0, 5);
    slGrid->addWidget(new QLabel("H:", slGroup), 0, 6);
    stepHEdit_ = new QLineEdit("250", slGroup);
    stepHEdit_->setObjectName("stairStepHEdit");
    stepHEdit_->setFixedWidth(58);
    slGrid->addWidget(stepHEdit_, 0, 7);
    slGrid->setColumnStretch(8, 1);
    lay->addWidget(slGroup);

    const auto makeMemberGroup = [&](const QString &title, const QString &prefix,
                                     double defDia, MemberSectionControls &ctrl) {
        auto *grp = new QGroupBox(title, page);
        auto *hl = new QHBoxLayout(grp);
        hl->setContentsMargins(8, 10, 8, 6);
        hl->setSpacing(5);

        ctrl.shapeCombo = new QComboBox(grp);
        ctrl.shapeCombo->setObjectName(prefix + "ShapeCombo");
        ctrl.shapeCombo->addItems({"Circle", "Rectangle"});
        ctrl.shapeCombo->setFixedWidth(86);
        hl->addWidget(ctrl.shapeCombo);

        ctrl.diaLabel = new QLabel(
            controller_.systemConfig().circleExpression == CircleExpressionMode::Radius ? "Radius:" : "Dia:",
            grp);
        ctrl.diaLabel->setObjectName(prefix + "DiaLabel");
        hl->addWidget(ctrl.diaLabel);
        ctrl.diaEdit = new QLineEdit(fmtStairNum(defDia), grp);
        ctrl.diaEdit->setObjectName(prefix + "DiaEdit");
        ctrl.diaEdit->setFixedWidth(48);
        hl->addWidget(ctrl.diaEdit);

        ctrl.rectBox = new QWidget(grp);
        auto *rl = new QHBoxLayout(ctrl.rectBox);
        rl->setContentsMargins(0, 0, 0, 0);
        rl->setSpacing(4);
        rl->addWidget(new QLabel("W:", ctrl.rectBox));
        ctrl.widthEdit = new QLineEdit(fmtStairNum(defDia), ctrl.rectBox);
        ctrl.widthEdit->setFixedWidth(42);
        rl->addWidget(ctrl.widthEdit);
        rl->addWidget(new QLabel("H:", ctrl.rectBox));
        ctrl.heightEdit = new QLineEdit(fmtStairNum(defDia), ctrl.rectBox);
        ctrl.heightEdit->setFixedWidth(42);
        rl->addWidget(ctrl.heightEdit);
        rl->addWidget(new QLabel("R:", ctrl.rectBox));
        ctrl.cornerREdit = new QLineEdit("2", ctrl.rectBox);
        ctrl.cornerREdit->setFixedWidth(36);
        rl->addWidget(ctrl.cornerREdit);
        ctrl.rectBox->setVisible(false);
        hl->addWidget(ctrl.rectBox);

        hl->addWidget(new QLabel("Thickness:", grp));
        ctrl.wallEdit = new QLineEdit("2", grp);
        ctrl.wallEdit->setObjectName(prefix + "WallEdit");
        ctrl.wallEdit->setFixedWidth(44);
        hl->addWidget(ctrl.wallEdit);
        hl->addWidget(new QLabel("mm", grp));
        hl->addStretch(1);

        const auto cb = [this] {
            if (!syncing_) { readSpecFromUi(); syncEnablementAndMetrics(); }
        };
        connect(ctrl.shapeCombo, &QComboBox::currentIndexChanged, this, cb);
        for (QLineEdit *ed : {ctrl.diaEdit, ctrl.widthEdit, ctrl.heightEdit, ctrl.cornerREdit, ctrl.wallEdit}) {
            connect(ed, &QLineEdit::textEdited, this, cb);
        }
        return grp;
    };

    lay->addWidget(makeMemberGroup("Face tube", "stairFace", 30.0, faceCtrl_));
    lay->addWidget(makeMemberGroup("Column", "stairCol", 25.0, colCtrl_));
    lay->addWidget(makeMemberGroup("Horizontal rail", "stairRail", 18.0, railCtrl_));
    lay->addWidget(makeMemberGroup("Vertical post", "stairPost", 15.0, postCtrl_));
    lay->addStretch(1);

    const auto onSlope = [this] {
        if (!syncing_) { readSpecFromUi(); syncEnablementAndMetrics(); }
    };
    connect(slopeAngleRadio_, &QRadioButton::toggled, this, onSlope);
    connect(slopeStepRadio_, &QRadioButton::toggled, this, onSlope);
    for (QLineEdit *ed : {slopeAngleEdit_, stepWEdit_, stepHEdit_}) {
        connect(ed, &QLineEdit::textEdited, this, onSlope);
    }
    return page;
}

QWidget *StairRailingDialog::buildPageRelative(QWidget *parent) {
    auto *page = new QWidget(parent);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);
    lay->setSpacing(6);

    // Face & Section lengths
    auto *lenGroup = new QGroupBox("Face && Section lengths", page);
    auto *lg = new QGridLayout(lenGroup);
    lg->addWidget(new QLabel("Face tube length:", lenGroup), 0, 0);
    faceLenEdit_ = new QLineEdit("2000", lenGroup);
    faceLenEdit_->setObjectName("stairFaceLenEdit");
    faceLenEdit_->setFixedWidth(72);
    lg->addWidget(faceLenEdit_, 0, 1);
    lg->addWidget(new QLabel("mm", lenGroup), 0, 2);

    manualSecCheck_ = new QCheckBox("Manual section length", lenGroup);
    manualSecCheck_->setObjectName("stairManualSecCheck");
    lg->addWidget(manualSecCheck_, 0, 3, 1, 3);

    lg->addWidget(new QLabel("Left visible light:", lenGroup), 1, 0);
    leftLightEdit_ = new QLineEdit("110", lenGroup);
    leftLightEdit_->setObjectName("stairLeftLightEdit");
    leftLightEdit_->setFixedWidth(64);
    lg->addWidget(leftLightEdit_, 1, 1);
    lg->addWidget(new QLabel("mm", lenGroup), 1, 2);

    lg->addWidget(new QLabel("Right visible light:", lenGroup), 1, 3);
    rightLightEdit_ = new QLineEdit("110", lenGroup);
    rightLightEdit_->setObjectName("stairRightLightEdit");
    rightLightEdit_->setFixedWidth(64);
    lg->addWidget(rightLightEdit_, 1, 4);
    lg->addWidget(new QLabel("mm", lenGroup), 1, 5);

    for (int s = 0; s < 3; ++s) {
        auto *rowW = new QWidget(lenGroup);
        auto *rl = new QHBoxLayout(rowW);
        rl->setContentsMargins(0, 0, 0, 0);
        rl->addWidget(new QLabel(QStringLiteral("Section %1 length:").arg(s + 1), rowW));
        secLenEdits_[static_cast<std::size_t>(s)] = new QLineEdit("1688.231", rowW);
        secLenEdits_[static_cast<std::size_t>(s)]->setObjectName(QStringLiteral("stairSecLenEdit_%1").arg(s));
        secLenEdits_[static_cast<std::size_t>(s)]->setFixedWidth(86);
        rl->addWidget(secLenEdits_[static_cast<std::size_t>(s)]);
        rl->addWidget(new QLabel("mm", rowW));
        rl->addStretch(1);
        secLenRows_[static_cast<std::size_t>(s)] = rowW;
        lg->addWidget(rowW, 2 + s, 0, 1, 6);
    }
    lay->addWidget(lenGroup);

    // Column & Crossbars
    auto *colGroup = new QGroupBox("Column && Crossbar spacing", page);
    auto *cg = new QGridLayout(colGroup);
    cg->addWidget(new QLabel("Column length (L):", colGroup), 0, 0);
    colLenEdit_ = new QLineEdit("500", colGroup);
    colLenEdit_->setObjectName("stairColLenEdit");
    colLenEdit_->setFixedWidth(68);
    cg->addWidget(colLenEdit_, 0, 1);
    cg->addWidget(new QLabel("mm", colGroup), 0, 2);

    cg->addWidget(new QLabel("Upper crossbar spacing:", colGroup), 1, 0);
    upperSpacingEdit_ = new QLineEdit("50", colGroup);
    upperSpacingEdit_->setObjectName("stairUpperSpacingEdit");
    upperSpacingEdit_->setFixedWidth(68);
    cg->addWidget(upperSpacingEdit_, 1, 1);
    cg->addWidget(new QLabel("mm", colGroup), 1, 2);

    cg->addWidget(new QLabel("Lower crossbar spacing:", colGroup), 1, 3);
    lowerSpacingEdit_ = new QLineEdit("50", colGroup);
    lowerSpacingEdit_->setObjectName("stairLowerSpacingEdit");
    lowerSpacingEdit_->setFixedWidth(68);
    cg->addWidget(lowerSpacingEdit_, 1, 4);
    cg->addWidget(new QLabel("mm", colGroup), 1, 5);
    lay->addWidget(colGroup);

    // Vertical post spacing
    auto *vpGroup = new QGroupBox("Vertical post distribution", page);
    auto *vg = new QGridLayout(vpGroup);
    auto *vpGrp = new QButtonGroup(this);
    postMaxGapRadio_ = new QRadioButton("Max Gap:", vpGroup);
    postMaxGapRadio_->setObjectName("stairPostMaxGapRadio");
    postMaxGapRadio_->setChecked(true);
    vpGrp->addButton(postMaxGapRadio_, 0);
    vg->addWidget(postMaxGapRadio_, 0, 0);
    postMaxGapEdit_ = new QLineEdit("110", vpGroup);
    postMaxGapEdit_->setObjectName("stairPostMaxGapEdit");
    postMaxGapEdit_->setFixedWidth(64);
    vg->addWidget(postMaxGapEdit_, 0, 1);
    vg->addWidget(new QLabel("mm", vpGroup), 0, 2);

    postQtyRadio_ = new QRadioButton("Quantity:", vpGroup);
    postQtyRadio_->setObjectName("stairPostQtyRadio");
    vpGrp->addButton(postQtyRadio_, 1);
    vg->addWidget(postQtyRadio_, 0, 3);
    postQtySpin_ = new QSpinBox(vpGroup);
    postQtySpin_->setObjectName("stairPostQtySpin");
    postQtySpin_->setRange(1, 128);
    postQtySpin_->setValue(5);
    postQtySpin_->setFixedWidth(64);
    vg->addWidget(postQtySpin_, 0, 4);

    postCustomEndCheck_ = new QCheckBox("Custom End Gap:", vpGroup);
    postCustomEndCheck_->setObjectName("stairPostCustomEndCheck");
    vg->addWidget(postCustomEndCheck_, 1, 0, 1, 2);
    postEndGapEdit_ = new QLineEdit("110", vpGroup);
    postEndGapEdit_->setObjectName("stairPostEndGapEdit");
    postEndGapEdit_->setFixedWidth(64);
    vg->addWidget(postEndGapEdit_, 1, 2);
    vg->addWidget(new QLabel("mm", vpGroup), 1, 3);
    lay->addWidget(vpGroup);
    lay->addStretch(1);

    const auto onRelChanged = [this] {
        if (!syncing_) { readSpecFromUi(); syncEnablementAndMetrics(); }
    };
    connect(manualSecCheck_, &QCheckBox::toggled, this, onRelChanged);
    connect(postMaxGapRadio_, &QRadioButton::toggled, this, onRelChanged);
    connect(postQtyRadio_, &QRadioButton::toggled, this, onRelChanged);
    connect(postQtySpin_, &QSpinBox::valueChanged, this, onRelChanged);
    connect(postCustomEndCheck_, &QCheckBox::toggled, this, onRelChanged);
    for (QLineEdit *ed : {faceLenEdit_, leftLightEdit_, rightLightEdit_,
                          secLenEdits_[0], secLenEdits_[1], secLenEdits_[2],
                          colLenEdit_, postMaxGapEdit_, postEndGapEdit_,
                          upperSpacingEdit_, lowerSpacingEdit_}) {
        connect(ed, &QLineEdit::textEdited, this, onRelChanged);
    }
    return page;
}

QWidget *StairRailingDialog::buildPageProcessing(QWidget *parent) {
    auto *page = new QWidget(parent);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);
    lay->setSpacing(5);

    // Assembly connection A / B / C
    auto *connGroup = new QGroupBox("Assembly connection (A / B / C)", page);
    auto *cg = new QGridLayout(connGroup);
    cg->setContentsMargins(8, 10, 8, 6);
    cg->setVerticalSpacing(3);

    const auto makeJointRow = [&](int row, const QString &label, const QString &prefix,
                                  QRadioButton *&mkRad, QRadioButton *&insRad,
                                  const QString &depthLbl, QLineEdit *&depEd) {
        cg->addWidget(new QLabel(label, connGroup), row, 0);
        auto *grp = new QButtonGroup(this);
        mkRad = new QRadioButton("Mark", connGroup);
        mkRad->setObjectName(prefix + "MarkRadio");
        mkRad->setChecked(true);
        insRad = new QRadioButton("Insert", connGroup);
        insRad->setObjectName(prefix + "InsertRadio");
        grp->addButton(mkRad, 0);
        grp->addButton(insRad, 1);
        cg->addWidget(mkRad, row, 1);
        cg->addWidget(insRad, row, 2);
        cg->addWidget(new QLabel(depthLbl, connGroup), row, 3);
        depEd = new QLineEdit("2", connGroup);
        depEd->setObjectName(prefix + "TenonDepthEdit");
        depEd->setFixedWidth(48);
        cg->addWidget(depEd, row, 4);
        cg->addWidget(new QLabel("mm", connGroup), row, 5);
    };

    makeJointRow(0, "Location A (Col-Face):", "stairLocA", locAMarkRadio_, locAInsertRadio_, "Tenon depth:", colTenonEdit_);
    makeJointRow(1, "Location B (Rail-Col):", "stairLocB", locBMarkRadio_, locBInsertRadio_, "Tenon depth:", railTenonEdit_);
    makeJointRow(2, "Location C (Post-Rail):", "stairLocC", locCMarkRadio_, locCInsertRadio_, "Tenon depth:", postTenonEdit_);
    lay->addWidget(connGroup);

    // Extensions & Process options
    auto *procGroup = new QGroupBox("Extensions && Process", page);
    auto *pg = new QGridLayout(procGroup);
    pg->setContentsMargins(8, 10, 8, 6);
    pg->setVerticalSpacing(3);

    extFaceCheck_ = new QCheckBox("Face tube:  Extend ends", procGroup);
    extFaceCheck_->setObjectName("stairExtFaceCheck");
    pg->addWidget(extFaceCheck_, 0, 0, 1, 2);
    extFaceEdit_ = new QLineEdit("10", procGroup);
    extFaceEdit_->setObjectName("stairExtFaceEdit");
    extFaceEdit_->setFixedWidth(54);
    pg->addWidget(extFaceEdit_, 0, 2);
    pg->addWidget(new QLabel("mm", procGroup), 0, 3);

    extColCheck_ = new QCheckBox("Column:  Extend bottom", procGroup);
    extColCheck_->setObjectName("stairExtColCheck");
    pg->addWidget(extColCheck_, 1, 0, 1, 2);
    extColEdit_ = new QLineEdit("10", procGroup);
    extColEdit_->setObjectName("stairExtColEdit");
    extColEdit_->setFixedWidth(54);
    pg->addWidget(extColEdit_, 1, 2);
    pg->addWidget(new QLabel("mm", procGroup), 1, 3);

    pg->addWidget(new QLabel("Cutting line:", procGroup), 2, 0);
    cutLineProcCombo_ = new QComboBox(procGroup);
    cutLineProcCombo_->setObjectName("stairCutLineProcCombo");
    cutLineProcCombo_->addItems({"No process", "Weldseam compensation"});
    pg->addWidget(cutLineProcCombo_, 2, 1, 1, 2);

    pg->addWidget(new QLabel("Pipe face:", procGroup), 2, 3);
    pipeFaceProcCombo_ = new QComboBox(procGroup);
    pipeFaceProcCombo_->setObjectName("stairPipeFaceProcCombo");
    pipeFaceProcCombo_->addItems({"No process", "Intersect hole", "Max cutting"});
    pg->addWidget(pipeFaceProcCombo_, 2, 4, 1, 2);

    pg->addWidget(new QLabel("Armrest number (sets):", procGroup), 3, 0, 1, 2);
    armrestNumSpin_ = new QSpinBox(procGroup);
    armrestNumSpin_->setObjectName("stairArmrestNumSpin");
    armrestNumSpin_->setRange(1, 999);
    armrestNumSpin_->setValue(1);
    armrestNumSpin_->setFixedWidth(64);
    pg->addWidget(armrestNumSpin_, 3, 2);
    pg->setColumnStretch(5, 1);
    lay->addWidget(procGroup);

    // Parts List BOM table
    auto *bomGroup = new QGroupBox("Parts List", page);
    auto *bl = new QVBoxLayout(bomGroup);
    bl->setContentsMargins(6, 10, 6, 6);
    bl->setSpacing(3);

    bomCheckAll_ = new QCheckBox("Select all BOM component categories", bomGroup);
    bomCheckAll_->setObjectName("stairBomCheckAll");
    bomCheckAll_->setChecked(true);
    bl->addWidget(bomCheckAll_);

    bomTable_ = new QTableWidget(4, 4, bomGroup);
    bomTable_->setObjectName("stairBomTable");
    bomTable_->setHorizontalHeaderLabels({
        "Gen", "Part name", "Total", "Length*Total (for reference only)"});
    bomTable_->verticalHeader()->setVisible(false);
    bomTable_->setSelectionMode(QAbstractItemView::NoSelection);
    bomTable_->setColumnWidth(0, 40);
    bomTable_->setColumnWidth(1, 184);
    bomTable_->setColumnWidth(2, 62);
    bomTable_->horizontalHeader()->setStretchLastSection(true);
    bomTable_->setFixedHeight(140);

    for (int r = 0; r < 4; ++r) {
        bomTable_->setRowHeight(r, 27);
        auto *cw = new QWidget(bomTable_);
        auto *cl = new QHBoxLayout(cw);
        cl->setContentsMargins(0, 0, 0, 0);
        cl->setAlignment(Qt::AlignCenter);
        auto *chk = new QCheckBox(cw);
        chk->setObjectName(QStringLiteral("stairBomRowCheck_%1").arg(r));
        chk->setChecked(true);
        cl->addWidget(chk);
        bomRowChecks_[static_cast<std::size_t>(r)] = chk;
        bomTable_->setCellWidget(r, 0, cw);

        auto *nmEd = new QLineEdit(bomTable_);
        nmEd->setObjectName(QStringLiteral("stairBomNameEdit_%1").arg(r));
        bomNameEdits_[static_cast<std::size_t>(r)] = nmEd;
        bomTable_->setCellWidget(r, 1, nmEd);

        auto *totItem = new QTableWidgetItem("1");
        totItem->setFlags(Qt::ItemIsEnabled);
        totItem->setTextAlignment(Qt::AlignCenter);
        bomTable_->setItem(r, 2, totItem);

        auto *refItem = new QTableWidgetItem("2000*1");
        refItem->setFlags(Qt::ItemIsEnabled);
        refItem->setTextAlignment(Qt::AlignCenter);
        bomTable_->setItem(r, 3, refItem);

        connect(chk, &QCheckBox::toggled, this, [this, r](bool on) {
            if (syncing_) return;
            spec_.bomChecked[static_cast<std::size_t>(r)] = on;
            const bool allOn = spec_.bomChecked[0] && spec_.bomChecked[1] &&
                               spec_.bomChecked[2] && spec_.bomChecked[3];
            const QSignalBlocker b(bomCheckAll_);
            bomCheckAll_->setChecked(allOn);
        });
        connect(nmEd, &QLineEdit::textEdited, this, [this, r, nmEd] {
            if (!syncing_) spec_.bomNames[static_cast<std::size_t>(r)] = nmEd->text().trimmed().toStdString();
        });
    }
    bl->addWidget(bomTable_);
    lay->addWidget(bomGroup, 1);

    connect(bomCheckAll_, &QCheckBox::toggled, this, [this](bool on) {
        if (!syncing_) setAllBomChecked(on);
    });

    const auto onProcChanged = [this] {
        if (!syncing_) { readSpecFromUi(); syncEnablementAndMetrics(); }
    };
    for (QRadioButton *rb : {locAMarkRadio_, locAInsertRadio_, locBMarkRadio_,
                             locBInsertRadio_, locCMarkRadio_, locCInsertRadio_}) {
        connect(rb, &QRadioButton::toggled, this, onProcChanged);
    }
    for (QCheckBox *ck : {extFaceCheck_, extColCheck_}) {
        connect(ck, &QCheckBox::toggled, this, onProcChanged);
    }
    for (QComboBox *cb : {cutLineProcCombo_, pipeFaceProcCombo_}) {
        connect(cb, &QComboBox::currentIndexChanged, this, onProcChanged);
    }
    connect(armrestNumSpin_, &QSpinBox::valueChanged, this, onProcChanged);
    for (QLineEdit *ed : {colTenonEdit_, railTenonEdit_, postTenonEdit_, extFaceEdit_, extColEdit_}) {
        connect(ed, &QLineEdit::textEdited, this, onProcChanged);
    }
    return page;
}

void StairRailingDialog::loadSpecToUi() {
    syncing_ = true;
    const auto &sysCfg = controller_.systemConfig();
    const SystemUnitMode unitMode = sysCfg.systemUnit;
    const bool useRadius = (sysCfg.circleExpression == CircleExpressionMode::Radius);
    const QString unitStr = QString::fromLatin1(systemUnitSuffix(unitMode));
    const int dec = (unitMode == SystemUnitMode::Imperial) ? 4 : 3;
    const auto fmtLin = [unitMode, dec](double mmVal) {
        return fmtStairNum(mmToSystemUnit(mmVal, unitMode), dec);
    };
    const auto fmtCircle = [unitMode, useRadius, dec](double diaMm) {
        return fmtStairNum(mmToSystemUnit(useRadius ? diaMm * 0.5 : diaMm, unitMode), dec);
    };
    for (QLabel *lbl : findChildren<QLabel *>()) {
        if (lbl->text() == QStringLiteral("mm") || lbl->text() == QStringLiteral("inch")) {
            lbl->setText(unitStr);
        }
    }

    styleHandrailRadio_->setChecked(spec_.style == StairStyleKind::Handrail);
    styleGuardrailRadio_->setChecked(spec_.style == StairStyleKind::Guardrail);
    singleBarRadio_->setChecked(!spec_.doubleHorizontalBar);
    doubleBarRadio_->setChecked(spec_.doubleHorizontalBar);
    sec1Radio_->setChecked(spec_.sectionCount == 1);
    sec2Radio_->setChecked(spec_.sectionCount == 2);
    sec3Radio_->setChecked(spec_.sectionCount == 3);
    midSingleRadio_->setChecked(spec_.midPillar == StairMidPillarKind::SingleColumn);
    midDoubleSameRadio_->setChecked(spec_.midPillar == StairMidPillarKind::DoubleSameStep);
    midDoubleDiffRadio_->setChecked(spec_.midPillar == StairMidPillarKind::DoubleDiffStep);
    midGapEdit_->setText(fmtLin(spec_.midColumnGapMm));

    slopeAngleRadio_->setChecked(!spec_.useStepWH);
    slopeStepRadio_->setChecked(spec_.useStepWH);
    slopeAngleEdit_->setText(fmtStairNum(spec_.angleDeg));
    stepWEdit_->setText(fmtLin(spec_.stepWMm));
    stepHEdit_->setText(fmtLin(spec_.stepHMm));

    const auto loadSec = [&](const StairMemberSection &s, MemberSectionControls &c) {
        c.shapeCombo->setCurrentIndex(s.isRectangle ? 1 : 0);
        if (c.diaLabel) c.diaLabel->setText(useRadius ? QStringLiteral("Radius:") : QStringLiteral("Dia:"));
        c.diaEdit->setText(fmtCircle(s.diameterMm));
        c.widthEdit->setText(fmtLin(s.widthMm));
        c.heightEdit->setText(fmtLin(s.heightMm));
        c.cornerREdit->setText(fmtLin(s.cornerRadiusMm));
        c.wallEdit->setText(fmtLin(s.wallMm));
    };
    loadSec(spec_.faceTube, faceCtrl_);
    loadSec(spec_.column, colCtrl_);
    loadSec(spec_.horizontalRail, railCtrl_);
    loadSec(spec_.verticalPost, postCtrl_);

    faceLenEdit_->setText(fmtLin(spec_.faceLengthMm));
    manualSecCheck_->setChecked(spec_.manualSectionLengths);
    leftLightEdit_->setText(fmtLin(spec_.leftVisibleLightMm));
    rightLightEdit_->setText(fmtLin(spec_.rightVisibleLightMm));
    for (int i = 0; i < 3; ++i) {
        secLenEdits_[static_cast<std::size_t>(i)]->setText(fmtLin(spec_.sectionLengthsMm[static_cast<std::size_t>(i)]));
    }
    colLenEdit_->setText(fmtLin(spec_.columnLengthMm));
    postMaxGapRadio_->setChecked(!spec_.usePostQuantity);
    postQtyRadio_->setChecked(spec_.usePostQuantity);
    postMaxGapEdit_->setText(fmtLin(spec_.postMaxGapMm));
    postQtySpin_->setValue(spec_.postQuantity);
    postCustomEndCheck_->setChecked(spec_.customPostEndGap);
    postEndGapEdit_->setText(fmtLin(spec_.postEndGapMm));
    upperSpacingEdit_->setText(fmtLin(spec_.upperCrossbarSpacingMm));
    lowerSpacingEdit_->setText(fmtLin(spec_.lowerCrossbarSpacingMm));

    locAMarkRadio_->setChecked(!spec_.locAInsert);
    locAInsertRadio_->setChecked(spec_.locAInsert);
    colTenonEdit_->setText(fmtLin(spec_.colTenonDepthMm));

    locBMarkRadio_->setChecked(!spec_.locBInsert);
    locBInsertRadio_->setChecked(spec_.locBInsert);
    railTenonEdit_->setText(fmtLin(spec_.railTenonDepthMm));

    locCMarkRadio_->setChecked(!spec_.locCInsert);
    locCInsertRadio_->setChecked(spec_.locCInsert);
    postTenonEdit_->setText(fmtLin(spec_.postTenonDepthMm));

    extFaceCheck_->setChecked(spec_.extendFaceEnds);
    extFaceEdit_->setText(fmtLin(spec_.faceExtendMm));
    extColCheck_->setChecked(spec_.extendColBottom);
    extColEdit_->setText(fmtLin(spec_.colExtendMm));
    cutLineProcCombo_->setCurrentIndex(spec_.cuttingLineProcess);
    pipeFaceProcCombo_->setCurrentIndex(spec_.pipeFaceProcess);
    armrestNumSpin_->setValue(spec_.armrestNumber);

    for (int i = 0; i < 4; ++i) {
        bomRowChecks_[static_cast<std::size_t>(i)]->setChecked(spec_.bomChecked[static_cast<std::size_t>(i)]);
    }
    bomCheckAll_->setChecked(spec_.bomChecked[0] && spec_.bomChecked[1] && spec_.bomChecked[2] && spec_.bomChecked[3]);
    syncing_ = false;
}

void StairRailingDialog::readSpecFromUi() {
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

    spec_.style = styleGuardrailRadio_->isChecked() ? StairStyleKind::Guardrail : StairStyleKind::Handrail;
    spec_.doubleHorizontalBar = doubleBarRadio_->isChecked();
    spec_.sectionCount = sec3Radio_->isChecked() ? 3 : (sec2Radio_->isChecked() ? 2 : 1);
    spec_.midPillar = midDoubleDiffRadio_->isChecked() ? StairMidPillarKind::DoubleDiffStep :
                      midDoubleSameRadio_->isChecked() ? StairMidPillarKind::DoubleSameStep :
                                                         StairMidPillarKind::SingleColumn;
    spec_.midColumnGapMm = parseLinMm(midGapEdit_, spec_.midColumnGapMm);

    spec_.useStepWH = slopeStepRadio_->isChecked();
    spec_.angleDeg = parseStairNum(slopeAngleEdit_, spec_.angleDeg);
    spec_.stepWMm = parseLinMm(stepWEdit_, spec_.stepWMm);
    spec_.stepHMm = parseLinMm(stepHEdit_, spec_.stepHMm);

    const auto readSec = [&](const MemberSectionControls &c, StairMemberSection &s) {
        s.isRectangle = (c.shapeCombo->currentIndex() == 1);
        s.diameterMm = parseCircleDiaMm(c.diaEdit, s.diameterMm);
        s.widthMm = parseLinMm(c.widthEdit, s.widthMm);
        s.heightMm = parseLinMm(c.heightEdit, s.heightMm);
        s.cornerRadiusMm = parseLinMm(c.cornerREdit, s.cornerRadiusMm);
        s.wallMm = parseLinMm(c.wallEdit, s.wallMm);
    };
    readSec(faceCtrl_, spec_.faceTube);
    readSec(colCtrl_, spec_.column);
    readSec(railCtrl_, spec_.horizontalRail);
    readSec(postCtrl_, spec_.verticalPost);

    spec_.faceLengthMm = parseLinMm(faceLenEdit_, spec_.faceLengthMm);
    spec_.manualSectionLengths = manualSecCheck_->isChecked();
    spec_.leftVisibleLightMm = parseLinMm(leftLightEdit_, spec_.leftVisibleLightMm);
    spec_.rightVisibleLightMm = parseLinMm(rightLightEdit_, spec_.rightVisibleLightMm);
    if (spec_.manualSectionLengths) {
        for (int i = 0; i < 3; ++i) {
            spec_.sectionLengthsMm[static_cast<std::size_t>(i)] =
                parseLinMm(secLenEdits_[static_cast<std::size_t>(i)], spec_.sectionLengthsMm[static_cast<std::size_t>(i)]);
        }
    }
    spec_.columnLengthMm = parseLinMm(colLenEdit_, spec_.columnLengthMm);
    spec_.usePostQuantity = postQtyRadio_->isChecked();
    spec_.postMaxGapMm = parseLinMm(postMaxGapEdit_, spec_.postMaxGapMm);
    spec_.postQuantity = postQtySpin_->value();
    spec_.customPostEndGap = postCustomEndCheck_->isChecked();
    spec_.postEndGapMm = parseLinMm(postEndGapEdit_, spec_.postEndGapMm);
    spec_.upperCrossbarSpacingMm = parseLinMm(upperSpacingEdit_, spec_.upperCrossbarSpacingMm);
    spec_.lowerCrossbarSpacingMm = parseLinMm(lowerSpacingEdit_, spec_.lowerCrossbarSpacingMm);

    spec_.locAInsert = locAInsertRadio_->isChecked();
    spec_.colTenonDepthMm = parseLinMm(colTenonEdit_, spec_.colTenonDepthMm);
    spec_.locBInsert = locBInsertRadio_->isChecked();
    spec_.railTenonDepthMm = parseLinMm(railTenonEdit_, spec_.railTenonDepthMm);
    spec_.locCInsert = locCInsertRadio_->isChecked();
    spec_.postTenonDepthMm = parseLinMm(postTenonEdit_, spec_.postTenonDepthMm);

    spec_.extendFaceEnds = extFaceCheck_->isChecked();
    spec_.faceExtendMm = parseLinMm(extFaceEdit_, spec_.faceExtendMm);
    spec_.extendColBottom = extColCheck_->isChecked();
    spec_.colExtendMm = parseLinMm(extColEdit_, spec_.colExtendMm);
    spec_.cuttingLineProcess = cutLineProcCombo_->currentIndex();
    spec_.pipeFaceProcess = pipeFaceProcCombo_->currentIndex();
    spec_.armrestNumber = armrestNumSpin_->value();
}

void StairRailingDialog::syncEnablementAndMetrics() {
    errorLabel_->clear();

    midPillarBox_->setVisible(spec_.sectionCount >= 2);
    midGapEdit_->setEnabled(spec_.midPillar != StairMidPillarKind::SingleColumn);

    const bool isGuardrail = (spec_.style == StairStyleKind::Guardrail);
    slopeConfigBox_->setEnabled(!isGuardrail);
    slopeAngleEdit_->setEnabled(!isGuardrail && !spec_.useStepWH);
    stepWEdit_->setEnabled(!isGuardrail && spec_.useStepWH);
    stepHEdit_->setEnabled(!isGuardrail && spec_.useStepWH);

    for (MemberSectionControls *mc : {&faceCtrl_, &colCtrl_, &railCtrl_, &postCtrl_}) {
        const bool isRect = (mc->shapeCombo->currentIndex() == 1);
        if (mc->diaLabel) mc->diaLabel->setVisible(!isRect);
        mc->diaEdit->setVisible(!isRect);
        mc->rectBox->setVisible(isRect);
    }

    manualSecCheck_->setEnabled(spec_.sectionCount >= 2);
    for (int s = 0; s < 3; ++s) {
        secLenRows_[static_cast<std::size_t>(s)]->setVisible(s < spec_.sectionCount);
        const bool editable = spec_.manualSectionLengths && spec_.sectionCount >= 2 && (s < spec_.sectionCount - 1);
        secLenEdits_[static_cast<std::size_t>(s)]->setReadOnly(!editable);
    }

    upperSpacingEdit_->setEnabled(spec_.doubleHorizontalBar);
    postMaxGapEdit_->setEnabled(!spec_.usePostQuantity);
    postQtySpin_->setEnabled(spec_.usePostQuantity);
    postEndGapEdit_->setEnabled(spec_.customPostEndGap);

    colTenonEdit_->setEnabled(spec_.locAInsert);
    railTenonEdit_->setEnabled(spec_.locBInsert);
    postTenonEdit_->setEnabled(spec_.locCInsert);
    extFaceEdit_->setEnabled(spec_.extendFaceEnds);
    extColEdit_->setEnabled(spec_.extendColBottom);

    metrics_ = computeStairAssemblyMetrics(spec_);
    headerAngleLbl_->setText(QStringLiteral("Angle: %1°").arg(fmtStairNum(metrics_.slopeDeg, 3)));

    if (auto *assy = static_cast<StairAssemblyPreviewWidget *>(assemblyCanvas_)) {
        assy->setAssembly(spec_, metrics_, annotationCheck_->isChecked(), controller_.systemConfig().systemUnit);
    }

    if (!metrics_.valid) {
        errorLabel_->setText(QString::fromStdString(metrics_.error));
        previewViewer_->clearAll();
        return;
    }

    syncing_ = true;
    const SystemUnitMode unitMode = controller_.systemConfig().systemUnit;
    const int dec = (unitMode == SystemUnitMode::Imperial) ? 4 : 3;
    for (int s = 0; s < spec_.sectionCount; ++s) {
        const bool editable = spec_.manualSectionLengths && spec_.sectionCount >= 2 && (s < spec_.sectionCount - 1);
        if (!editable) {
            secLenEdits_[static_cast<std::size_t>(s)]->setText(
                fmtStairNum(mmToSystemUnit(metrics_.effectiveSectionLengthsMm[static_cast<std::size_t>(s)], unitMode), dec));
        }
    }
    syncing_ = false;

    refreshBomTable(metrics_);

    // Render 3D OCCT preview of the first generated representative part (e.g. Face tube)
    std::vector<CompiledAuthoringPart> sampleParts;
    std::string compErr;
    StairRailingSpec previewSpec = spec_;
    previewSpec.bomChecked = {true, false, false, false};
    if (compileStairAssemblyParts(previewSpec, &sampleParts, &compErr) && !sampleParts.empty()) {
        try {
            PartDrawSpec pSpec = sampleParts.front().drawSpec;
            pSpec.authoredInSmartDraw = true;
            auto builder = GeometryFactory::createPartBuilder();
            auto analyzer = GeometryFactory::createTubeAnalyzer();
            auto extracted = builder->buildAndExtractSmartDraw(pSpec, 0.0, *analyzer);
            if (extracted.isOk()) {
                previewViewer_->clearAll();
                previewViewer_->setShowTube(true);
                previewViewer_->displayAnalyzerShape(*analyzer);
                previewViewer_->displayFeatureBoundaries(extracted.value().features);
                previewViewer_->fitAll();
            }
        } catch (...) {
        }
    }
}

void StairRailingDialog::refreshBomTable(const StairAssemblyMetrics &m) {
    syncing_ = true;
    const SystemUnitMode unitMode = controller_.systemConfig().systemUnit;
    for (int r = 0; r < 4; ++r) {
        const auto &row = m.bomRows[static_cast<std::size_t>(r)];
        if (spec_.bomNames[static_cast<std::size_t>(r)].empty()) {
            bomNameEdits_[static_cast<std::size_t>(r)]->setText(QString::fromStdString(row.defaultName));
        }
        if (auto *totItem = bomTable_->item(r, 2)) {
            totItem->setText(QString::number(row.totalCount));
        }
        if (auto *refItem = bomTable_->item(r, 3)) {
            if (unitMode == SystemUnitMode::Imperial) {
                refItem->setText(
                    row.totalCount <= 0
                        ? QStringLiteral("0*0")
                        : QStringLiteral("%1*%2")
                              .arg(fmtStairNum(mmToSystemUnit(row.referenceLengthMm, unitMode), 4))
                              .arg(row.totalCount));
            } else {
                refItem->setText(QString::fromStdString(row.lengthTotalDisplay));
            }
        }
    }
    syncing_ = false;
}

void StairRailingDialog::updatePageButtons() {
    const int idx = currentPage();
    prevStepBtn_->setEnabled(idx > 0);
    nextStepBtn_->setEnabled(idx < 3);
    for (int i = 0; i < 4; ++i) {
        stepTabBtns_[static_cast<std::size_t>(i)]->setStyleSheet(
            i == idx
                ? "QPushButton { background:#2563eb; color:#ffffff; border:1px solid #1d4ed8; font-weight:bold; }"
                : "QPushButton { background:#ffffff; color:#1e293b; border:1px solid #94a3b8; }");
    }
}

bool StairRailingDialog::triggerGeneratePart(QString *errorOut) {
    readSpecFromUi();
    errorLabel_->clear();

    const bool anyChecked = spec_.bomChecked[0] || spec_.bomChecked[1] ||
                            spec_.bomChecked[2] || spec_.bomChecked[3];
    if (!anyChecked) {
        // Per RS-02 Section 5: bounded empty-selection no-op; wizard stays open without warning
        return true;
    }

    std::vector<CompiledAuthoringPart> parts;
    std::string compErr;
    if (!compileStairAssemblyParts(spec_, &parts, &compErr)) {
        const QString msg = QString::fromStdString(compErr);
        errorLabel_->setText(msg);
        if (errorOut) *errorOut = msg;
        return false;
    }

    QString ctrlErr;
    if (!controller_.createCompiledAuthoringParts(parts, /*singleSmartDrawFlag=*/false, &ctrlErr)) {
        errorLabel_->setText(ctrlErr);
        if (errorOut) *errorOut = ctrlErr;
        return false;
    }

    g_sessionStairPrefs = spec_;
    accept();
    return true;
}

} // namespace ltc
