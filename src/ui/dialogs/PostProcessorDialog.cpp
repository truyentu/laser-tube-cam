#include "PostProcessorDialog.h"
#include "../DocumentController.h"
#include "../IndustrialHmiTheme.h"

#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QSaveFile>
#include <QScreen>
#include <QSettings>
#include <QVBoxLayout>
#include <algorithm>

namespace ltc {

namespace {

void clampDialogToScreen(QDialog *dlg, QWidget *parent) {
    if (!dlg) return;
    QRect avail(0, 0, 1366, 728);
    if (parent && parent->screen()) avail = parent->screen()->availableGeometry();
    else if (dlg->screen()) avail = dlg->screen()->availableGeometry();
    constexpr int kFrameTop = 36;
    QRect ref = avail;
    if (parent && parent->window()) {
        const QRect inter = parent->window()->frameGeometry().intersected(avail);
        if (inter.width() >= 320 && inter.height() >= 240) ref = inter;
    }
    QPoint pos(ref.center().x() - dlg->width() / 2,
               ref.center().y() - (dlg->height() + kFrameTop) / 2);
    pos.setX(std::clamp(pos.x(), avail.left() + 8, std::max(avail.left() + 8, avail.right() - dlg->width() - 8)));
    pos.setY(std::clamp(pos.y(), avail.top() + 8, std::max(avail.top() + 8, avail.bottom() - dlg->height() - kFrameTop - 6)));
    dlg->move(pos);
}

} // namespace

PostProcessorDialog::PostProcessorDialog(QWidget *parent)
    : QDialog(parent), controller_(nullptr) {
    buildUi();
}

PostProcessorDialog::PostProcessorDialog(DocumentController *controller,
                                         QWidget *parent,
                                         const QStringList &checkedResultIds)
    : QDialog(parent), controller_(controller), checkedResultIds_(checkedResultIds) {
    buildUi();
}

void PostProcessorDialog::buildUi() {
    setObjectName(QStringLiteral("postProcessorDialog"));
    setWindowTitle(QStringLiteral("4-Axis G4 PostProcessor Settings"));
    if (controller_) {
        resize(860, 628);
        setMinimumSize(760, 540);
    } else {
        resize(480, 580);
        setMinimumSize(430, 500);
    }

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(12, 8, 12, 8);
    root->setSpacing(6);

    auto *columns = new QHBoxLayout;
    columns->setSpacing(12);

    auto *leftCol = new QVBoxLayout;
    leftCol->setSpacing(6);

    // 4-Axis mapping (strictly 4-axis per ADR-001; 5-axis B/C/W prohibited)
    auto *axisGroup = new QGroupBox(QStringLiteral("4-Axis Mapping && Safety"), this);
    auto *axisForm = new QFormLayout(axisGroup);
    axisForm->setContentsMargins(8, 6, 8, 6);
    axisForm->setSpacing(4);

    dialectCombo_ = new QComboBox(axisGroup);
    dialectCombo_->setObjectName(QStringLiteral("postDialectCombo"));
    dialectCombo_->addItem(QStringLiteral("Standard 4-Axis (XYZA)"), static_cast<int>(PostControllerDialect::Standard4AxisXYZA));
    dialectCombo_->addItem(QStringLiteral("Empower 4-Axis (YXZU)"), static_cast<int>(PostControllerDialect::Empower4AxisYXZU));
    axisForm->addRow(QStringLiteral("Dialect:"), dialectCombo_);

    const QStringList fourAxes{QStringLiteral("X"), QStringLiteral("Y"), QStringLiteral("Z"), QStringLiteral("A")};
    axialAxis_ = new QComboBox(axisGroup);
    axialAxis_->setObjectName(QStringLiteral("postAxialAxis"));
    axialAxis_->addItems(fourAxes);
    axisForm->addRow(QStringLiteral("Axial (feed):"), axialAxis_);

    heightAxis_ = new QComboBox(axisGroup);
    heightAxis_->setObjectName(QStringLiteral("postHeightAxis"));
    heightAxis_->addItems(fourAxes);
    axisForm->addRow(QStringLiteral("Vertical (standoff):"), heightAxis_);

    transverseAxis_ = new QComboBox(axisGroup);
    transverseAxis_->setObjectName(QStringLiteral("postTransverseAxis"));
    transverseAxis_->addItems(fourAxes);
    axisForm->addRow(QStringLiteral("Transverse:"), transverseAxis_);

    auto *rotRow = new QHBoxLayout;
    rotRow->setSpacing(6);
    rotaryAxis_ = new QComboBox(axisGroup);
    rotaryAxis_->setObjectName(QStringLiteral("postRotaryAxis"));
    rotaryAxis_->addItems(fourAxes);
    rotarySignCombo_ = new QComboBox(axisGroup);
    rotarySignCombo_->setObjectName(QStringLiteral("postRotarySignCombo"));
    rotarySignCombo_->addItem(QStringLiteral("+1 (Standard)"), 1);
    rotarySignCombo_->addItem(QStringLiteral("-1 (Inverted)"), -1);
    rotRow->addWidget(rotaryAxis_, 1);
    rotRow->addWidget(rotarySignCombo_, 1);
    axisForm->addRow(QStringLiteral("Rotary (chuck):"), rotRow);

    tailDeadZoneSpin_ = new QDoubleSpinBox(axisGroup);
    tailDeadZoneSpin_->setObjectName(QStringLiteral("postTailDeadZone"));
    tailDeadZoneSpin_->setRange(0.0, 1000.0);
    tailDeadZoneSpin_->setDecimals(1);
    tailDeadZoneSpin_->setValue(0.0);
    tailDeadZoneSpin_->setSuffix(QStringLiteral(" mm"));
    axisForm->addRow(QStringLiteral("Tail chuck zone:"), tailDeadZoneSpin_);

    auto *safetyChecksRow = new QHBoxLayout;
    safetyChecksRow->setSpacing(8);
    rotaryLimitCheck_ = new QCheckBox(QStringLiteral("±360° limit"), axisGroup);
    rotaryLimitCheck_->setObjectName(QStringLiteral("postRotaryLimitCheck"));
    collinearFilterCheck_ = new QCheckBox(QStringLiteral("4D collinear filter"), axisGroup);
    collinearFilterCheck_->setObjectName(QStringLiteral("postCollinearCheck"));
    collinearFilterCheck_->setChecked(true);
    enableMergedExportCheck_ = new QCheckBox(QStringLiteral("Merged NC"), axisGroup);
    enableMergedExportCheck_->setObjectName(QStringLiteral("postEnableMergedCheck"));
    safetyChecksRow->addWidget(rotaryLimitCheck_);
    safetyChecksRow->addWidget(collinearFilterCheck_);
    safetyChecksRow->addWidget(enableMergedExportCheck_);
    axisForm->addRow(safetyChecksRow);

    probingMacroEdit_ = new QLineEdit(axisGroup);
    probingMacroEdit_->setObjectName(QStringLiteral("postProbingMacroEdit"));
    probingMacroEdit_->setPlaceholderText(QStringLiteral("Optional bar-start probing G-code hook"));
    axisForm->addRow(QStringLiteral("Bar probe:"), probingMacroEdit_);
    leftCol->addWidget(axisGroup);

    auto syncAxisChoicesForDialect = [this](PostControllerDialect d, bool applyPreset) {
        const QStringList allowed = (d == PostControllerDialect::Empower4AxisYXZU)
            ? QStringList{QStringLiteral("X"), QStringLiteral("Y"), QStringLiteral("Z"), QStringLiteral("U"), QStringLiteral("A")}
            : QStringList{QStringLiteral("X"), QStringLiteral("Y"), QStringLiteral("Z"), QStringLiteral("A")};
        for (QComboBox *cb : {axialAxis_, heightAxis_, transverseAxis_, rotaryAxis_}) {
            const QString prev = cb->currentText();
            const QSignalBlocker blk(cb);
            cb->clear();
            cb->addItems(allowed);
            if (allowed.contains(prev)) cb->setCurrentText(prev);
        }
        if (applyPreset) {
            const QSignalBlocker b1(axialAxis_), b2(heightAxis_), b3(transverseAxis_), b4(rotaryAxis_);
            if (d == PostControllerDialect::Empower4AxisYXZU) {
                axialAxis_->setCurrentText(QStringLiteral("Y"));
                heightAxis_->setCurrentText(QStringLiteral("Z"));
                transverseAxis_->setCurrentText(QStringLiteral("X"));
                rotaryAxis_->setCurrentText(QStringLiteral("U"));
            } else {
                axialAxis_->setCurrentText(QStringLiteral("X"));
                heightAxis_->setCurrentText(QStringLiteral("Y"));
                transverseAxis_->setCurrentText(QStringLiteral("Z"));
                rotaryAxis_->setCurrentText(QStringLiteral("A"));
            }
        }
    };
    connect(dialectCombo_, &QComboBox::currentIndexChanged, this, [this, syncAxisChoicesForDialect](int) {
        const auto d = static_cast<PostControllerDialect>(dialectCombo_->currentData().toInt());
        syncAxisChoicesForDialect(d, !loadingSettings_);
        if (!loadingSettings_ && controller_) refreshG4Preview();
    });

    // M-codes
    auto *mGroup = new QGroupBox(QStringLiteral("M-codes"), this);
    auto *mForm = new QFormLayout(mGroup);
    mForm->setContentsMargins(10, 8, 10, 8);
    mForm->setSpacing(5);
    laserOn_ = new QLineEdit(QStringLiteral("M62 P0"), mGroup);
    laserOn_->setObjectName(QStringLiteral("postLaserOn"));
    mForm->addRow(QStringLiteral("Laser ON:"), laserOn_);
    laserOff_ = new QLineEdit(QStringLiteral("M63 P0"), mGroup);
    laserOff_->setObjectName(QStringLiteral("postLaserOff"));
    mForm->addRow(QStringLiteral("Laser OFF:"), laserOff_);
    gas1On_ = new QLineEdit(QStringLiteral("M62 P1"), mGroup);
    gas1On_->setObjectName(QStringLiteral("postGasCutOn"));
    mForm->addRow(QStringLiteral("Cut Gas ON:"), gas1On_);
    gas2On_ = new QLineEdit(QStringLiteral("M62 P2"), mGroup);
    gas2On_->setObjectName(QStringLiteral("postGasMarkOn"));
    mForm->addRow(QStringLiteral("Mark Gas ON:"), gas2On_);
    gasOff_ = new QLineEdit(QStringLiteral("M63 P1"), mGroup);
    gasOff_->setObjectName(QStringLiteral("postGasOff"));
    mForm->addRow(QStringLiteral("Cut Gas OFF:"), gasOff_);
    gasMarkOff_ = new QLineEdit(QStringLiteral("M63 P2"), mGroup);
    gasMarkOff_->setObjectName(QStringLiteral("postGasMarkOff"));
    mForm->addRow(QStringLiteral("Mark Gas OFF:"), gasMarkOff_);
    leftCol->addWidget(mGroup);

    // Format & Heights side-by-side compact row
    auto *bottomLeft = new QHBoxLayout;
    bottomLeft->setSpacing(8);

    auto *fmtGroup = new QGroupBox(QStringLiteral("Format"), this);
    auto *fmtForm = new QFormLayout(fmtGroup);
    fmtForm->setContentsMargins(8, 6, 8, 6);
    fmtForm->setSpacing(5);
    decimals_ = new QSpinBox(fmtGroup);
    decimals_->setObjectName(QStringLiteral("postDecimals"));
    decimals_->setRange(1, 6);
    decimals_->setValue(3);
    fmtForm->addRow(QStringLiteral("Decimals:"), decimals_);
    includeComments_ = new QCheckBox(QStringLiteral("Include comments"), fmtGroup);
    includeComments_->setObjectName(QStringLiteral("postIncludeComments"));
    includeComments_->setChecked(true);
    fmtForm->addRow(includeComments_);
    includeLineNumbers_ = new QCheckBox(QStringLiteral("Line numbers"), fmtGroup);
    includeLineNumbers_->setObjectName(QStringLiteral("postIncludeLineNumbers"));
    includeLineNumbers_->setChecked(false);
    fmtForm->addRow(includeLineNumbers_);
    programEnd_ = new QLineEdit(QStringLiteral("M2"), fmtGroup);
    programEnd_->setObjectName(QStringLiteral("postProgramEnd"));
    fmtForm->addRow(QStringLiteral("End code:"), programEnd_);
    bottomLeft->addWidget(fmtGroup, 1);

    auto *zGroup = new QGroupBox(QStringLiteral("Standoff Heights"), this);
    auto *zForm = new QFormLayout(zGroup);
    zForm->setContentsMargins(8, 6, 8, 6);
    zForm->setSpacing(5);
    cuttingHeight_ = new QDoubleSpinBox(zGroup);
    cuttingHeight_->setObjectName(QStringLiteral("postCuttingHeight"));
    cuttingHeight_->setRange(0.0, 50.0);
    cuttingHeight_->setDecimals(2);
    cuttingHeight_->setValue(1.0);
    cuttingHeight_->setSuffix(QStringLiteral(" mm"));
    zForm->addRow(QStringLiteral("Cutting:"), cuttingHeight_);
    pierceHeight_ = new QDoubleSpinBox(zGroup);
    pierceHeight_->setObjectName(QStringLiteral("postPierceHeight"));
    pierceHeight_->setRange(0.0, 60.0);
    pierceHeight_->setDecimals(2);
    pierceHeight_->setValue(5.0);
    pierceHeight_->setSuffix(QStringLiteral(" mm"));
    zForm->addRow(QStringLiteral("Pierce:"), pierceHeight_);
    safeHeight_ = new QDoubleSpinBox(zGroup);
    safeHeight_->setObjectName(QStringLiteral("postSafeHeight"));
    safeHeight_->setRange(0.5, 150.0);
    safeHeight_->setDecimals(2);
    safeHeight_->setValue(20.0);
    safeHeight_->setSuffix(QStringLiteral(" mm"));
    zForm->addRow(QStringLiteral("Safe:"), safeHeight_);
    bottomLeft->addWidget(zGroup, 1);

    leftCol->addLayout(bottomLeft);
    leftCol->addStretch(1);
    columns->addLayout(leftCol, controller_ ? 5 : 1);

    if (controller_) {
        auto *rightGroup = new QGroupBox(QStringLiteral("G4 4-Axis NC Pre-Hardware Verification && Export"), this);
        auto *rightLay = new QVBoxLayout(rightGroup);
        rightLay->setContentsMargins(10, 8, 10, 8);
        rightLay->setSpacing(6);

        auto *scopeRow = new QHBoxLayout;
        scopeRow->setSpacing(8);
        auto *scopeLbl = new QLabel(QStringLiteral("Export scope:"), rightGroup);
        scopeCombo_ = new QComboBox(rightGroup);
        scopeCombo_->setObjectName(QStringLiteral("postScopeCombo"));
        scopeCombo_->addItem(QStringLiteral("All fresh results"));
        scopeCombo_->addItem(QStringLiteral("Current result"));
        scopeCombo_->addItem(QStringLiteral("Checked results"));
        scopeCombo_->setCurrentIndex(0);
        scopeRow->addWidget(scopeLbl);
        scopeRow->addWidget(scopeCombo_, 1);
        rightLay->addLayout(scopeRow);

        auto *badgeRow = new QHBoxLayout;
        badgeRow->setSpacing(6);
        auto makeBadge = [rightGroup](const QString &objName, const QString &initialText) {
            auto *lbl = new QLabel(initialText, rightGroup);
            lbl->setObjectName(objName);
            lbl->setAlignment(Qt::AlignCenter);
            lbl->setStyleSheet(QStringLiteral(
                "QLabel { background:#DCFCE7; color:#166534; border:1px solid #86EFAC; "
                "border-radius:10px; padding:2px 8px; font:600 10px 'Segoe UI'; }"));
            return lbl;
        };
        safetyBadge4Axis_ = makeBadge(QStringLiteral("postSafetyBadge4Axis"), QStringLiteral("✓ 4-Axis ADR-001"));
        safetyBadgeChuck_ = makeBadge(QStringLiteral("postSafetyBadgeChuck"), QStringLiteral("✓ Chuck Safe"));
        safetyBadgeRotary_ = makeBadge(QStringLiteral("postSafetyBadgeRotary"), QStringLiteral("✓ Rotary OK"));
        safetyBadgeCompress_ = makeBadge(QStringLiteral("postSafetyBadgeCompress"), QStringLiteral("⚡ 4D Compressed"));
        badgeRow->addWidget(safetyBadge4Axis_);
        badgeRow->addWidget(safetyBadgeChuck_);
        badgeRow->addWidget(safetyBadgeRotary_);
        badgeRow->addWidget(safetyBadgeCompress_);
        badgeRow->addStretch(1);
        rightLay->addLayout(badgeRow);

        auditSummaryLabel_ = new QLabel(
            QStringLiteral("Ready to compile active/unmerged G4 Nest results."), rightGroup);
        auditSummaryLabel_->setObjectName(QStringLiteral("postAuditSummaryLabel"));
        auditSummaryLabel_->setWordWrap(true);
        auditSummaryLabel_->setStyleSheet(QStringLiteral("color:#334155; font:11px 'Segoe UI';"));
        rightLay->addWidget(auditSummaryLabel_);

        previewEdit_ = new QPlainTextEdit(rightGroup);
        previewEdit_->setObjectName(QStringLiteral("postGcodePreview"));
        previewEdit_->setReadOnly(true);
        previewEdit_->setLineWrapMode(QPlainTextEdit::NoWrap);
        new GCodeSyntaxHighlighter(previewEdit_->document());
        previewEdit_->setStyleSheet(
            QStringLiteral("QPlainTextEdit { font:11px 'Consolas'; background:#F8FAFC; color:#0F172A; border:1px solid #CBD5E1; border-radius:4px; }"));
        rightLay->addWidget(previewEdit_, 1);

        auto *actRow = new QHBoxLayout;
        actRow->setSpacing(8);
        refreshPreviewBtn_ = new QPushButton(QStringLiteral("Refresh G4 Preview"), rightGroup);
        refreshPreviewBtn_->setObjectName(QStringLiteral("postRefreshPreviewBtn"));
        exportGcodeBtn_ = new QPushButton(QStringLiteral("Export 4-Axis G-Code…"), rightGroup);
        exportGcodeBtn_->setObjectName(QStringLiteral("postExportGcodeBtn"));
        actRow->addWidget(refreshPreviewBtn_);
        actRow->addWidget(exportGcodeBtn_);
        actRow->addStretch(1);
        rightLay->addLayout(actRow);

        connect(scopeCombo_, &QComboBox::currentIndexChanged, this, [this]() {
            if (!loadingSettings_) refreshG4Preview();
        });
        connect(refreshPreviewBtn_, &QPushButton::clicked, this, [this]() {
            refreshG4Preview();
        });
        connect(exportGcodeBtn_, &QPushButton::clicked, this, [this]() {
            QString err;
            if (!validateCurrentOptions(&err)) {
                errorLabel_->setStyleSheet(QStringLiteral("color:#dc2626; font:11px 'Segoe UI';"));
                errorLabel_->setText(err);
                return;
            }
            const QString path = QFileDialog::getSaveFileName(
                this,
                QStringLiteral("Export 4-Axis G-Code"),
                QStringLiteral("tube-job-4axis.ngc"),
                QStringLiteral("LinuxCNC G-Code (*.ngc);;NC Program (*.nc *.gcode);;All Files (*)"));
            if (path.isEmpty()) return;
            if (!exportG4GcodeToPath(path, &err)) {
                errorLabel_->setStyleSheet(QStringLiteral("color:#dc2626; font:11px 'Segoe UI';"));
                errorLabel_->setText(err);
            } else {
                errorLabel_->setStyleSheet(QStringLiteral("color:#15803d; font:11px 'Segoe UI';"));
                errorLabel_->setText(QStringLiteral("Exported 4-axis G-code: %1").arg(path));
            }
        });

        columns->addWidget(rightGroup, 6);
    }

    root->addLayout(columns, 1);

    auto *footer = new QHBoxLayout;
    footer->setSpacing(8);
    errorLabel_ = new QLabel(this);
    errorLabel_->setObjectName(QStringLiteral("postErrorLabel"));
    errorLabel_->setStyleSheet(QStringLiteral("color:#dc2626; font:11px 'Segoe UI';"));
    errorLabel_->setWordWrap(true);
    footer->addWidget(errorLabel_, 1);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->setObjectName(QStringLiteral("postDialogButtons"));
    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        QString err;
        if (!validateCurrentOptions(&err)) {
            errorLabel_->setStyleSheet(QStringLiteral("color:#dc2626; font:11px 'Segoe UI';"));
            errorLabel_->setText(err);
            return;
        }
        saveSettings();
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    footer->addWidget(buttons);
    root->addLayout(footer);

    if (controller_) {
        const auto liveRefresh = [this]() {
            if (!loadingSettings_) refreshG4Preview();
        };
        for (QComboBox *cb : {axialAxis_, heightAxis_, transverseAxis_, rotaryAxis_, rotarySignCombo_}) {
            if (cb) connect(cb, &QComboBox::currentIndexChanged, this, liveRefresh);
        }
        connect(decimals_, &QSpinBox::valueChanged, this, liveRefresh);
        for (QCheckBox *ck : {includeComments_, includeLineNumbers_, rotaryLimitCheck_,
                              collinearFilterCheck_, enableMergedExportCheck_}) {
            if (ck) connect(ck, &QCheckBox::toggled, this, liveRefresh);
        }
        for (QDoubleSpinBox *sb : {cuttingHeight_, pierceHeight_, safeHeight_, tailDeadZoneSpin_}) {
            if (sb) connect(sb, &QDoubleSpinBox::valueChanged, this, liveRefresh);
        }
        for (QLineEdit *ed : {laserOn_, laserOff_, gas1On_, gas2On_, gasOff_, gasMarkOff_, programEnd_, probingMacroEdit_}) {
            if (ed) connect(ed, &QLineEdit::editingFinished, this, liveRefresh);
        }
    }

    applyUnifiedDialogCardStyle(this);
    if (previewEdit_) {
        previewEdit_->setStyleSheet(
            QStringLiteral("QPlainTextEdit { font:11px 'Consolas'; background:#F8FAFC; color:#0F172A; border:1px solid #CBD5E1; border-radius:4px; }"));
    }
    loadSettings();
    if (controller_) {
        refreshG4Preview();
    } else {
        updateSafetyBadges(validateCurrentOptions(), -1, 0.0);
    }
    clampDialogToScreen(this, parentWidget());
}

void PostProcessorDialog::updateSafetyBadges(bool valid, int collapsedMoves, double maxDeltaDeg) {
    if (!safetyBadge4Axis_) return;
    const QString greenCss = QStringLiteral(
        "QLabel { background:#DCFCE7; color:#166534; border:1px solid #86EFAC; "
        "border-radius:10px; padding:2px 8px; font:600 10px 'Segoe UI'; }");
    const QString redCss = QStringLiteral(
        "QLabel { background:#FEE2E2; color:#991B1B; border:1px solid #FCA5A5; "
        "border-radius:10px; padding:2px 8px; font:600 10px 'Segoe UI'; }");
    const QString blueCss = QStringLiteral(
        "QLabel { background:#E0F2FE; color:#075985; border:1px solid #7DD3FC; "
        "border-radius:10px; padding:2px 8px; font:600 10px 'Segoe UI'; }");
    const QString slateCss = QStringLiteral(
        "QLabel { background:#F1F5F9; color:#475569; border:1px solid #CBD5E1; "
        "border-radius:10px; padding:2px 8px; font:600 10px 'Segoe UI'; }");

    const PostProcessorOptions opts = options();
    const QString dialectTag = (opts.dialect == PostControllerDialect::Empower4AxisYXZU)
        ? QStringLiteral("YXZU")
        : QStringLiteral("XYZA");
    safetyBadge4Axis_->setText(valid
        ? QStringLiteral("✓ 4-Axis %1").arg(dialectTag)
        : QStringLiteral("✗ Axis Conflict"));
    safetyBadge4Axis_->setStyleSheet(valid ? greenCss : redCss);

    if (opts.tailChuckDeadZoneMm > 0.05) {
        safetyBadgeChuck_->setText(QStringLiteral("✓ Chuck %1 mm").arg(opts.tailChuckDeadZoneMm, 0, 'f', 0));
        safetyBadgeChuck_->setStyleSheet(greenCss);
    } else {
        safetyBadgeChuck_->setText(QStringLiteral("✓ Chuck Safe"));
        safetyBadgeChuck_->setStyleSheet(greenCss);
    }

    if (!valid) {
        safetyBadgeRotary_->setText(QStringLiteral("⚠ Check Rotary"));
        safetyBadgeRotary_->setStyleSheet(slateCss);
    } else if (opts.enableRotaryAngleLimit) {
        safetyBadgeRotary_->setText(QStringLiteral("✓ ±360° Guard"));
        safetyBadgeRotary_->setStyleSheet(greenCss);
    } else {
        safetyBadgeRotary_->setText(maxDeltaDeg > 0.01
            ? QStringLiteral("✓ ΔA %1°").arg(maxDeltaDeg, 0, 'f', 1)
            : QStringLiteral("✓ Rotary OK"));
        safetyBadgeRotary_->setStyleSheet(greenCss);
    }

    if (!opts.enableCollinearFilter) {
        safetyBadgeCompress_->setText(QStringLiteral("Collinear OFF"));
        safetyBadgeCompress_->setStyleSheet(slateCss);
    } else if (collapsedMoves >= 0) {
        safetyBadgeCompress_->setText(QStringLiteral("⚡ -%1 Moves").arg(collapsedMoves));
        safetyBadgeCompress_->setStyleSheet(blueCss);
    } else {
        safetyBadgeCompress_->setText(QStringLiteral("⚡ 4D Filter ON"));
        safetyBadgeCompress_->setStyleSheet(blueCss);
    }
}

PostProcessorOptions PostProcessorDialog::loadStoredOptions() {
    PostProcessorOptions opts;
    QSettings s(QStringLiteral("laser_asking"), QStringLiteral("postprocessor_g4"));
    const int dRaw = s.value(QStringLiteral("axis/dialect"), 0).toInt();
    opts.dialect = (dRaw == 1) ? PostControllerDialect::Empower4AxisYXZU : PostControllerDialect::Standard4AxisXYZA;
    opts.axialAxis = s.value(QStringLiteral("axis/axial"), QStringLiteral("X")).toString().toStdString();
    opts.verticalAxis = s.value(QStringLiteral("axis/vertical"), QStringLiteral("Y")).toString().toStdString();
    opts.transverseAxis = s.value(QStringLiteral("axis/transverse"), QStringLiteral("Z")).toString().toStdString();
    opts.rotaryAxis = s.value(QStringLiteral("axis/rotary"), QStringLiteral("A")).toString().toStdString();
    opts.rotarySign = (s.value(QStringLiteral("axis/rotarySign"), 1).toInt() < 0) ? -1 : 1;
    opts.laserOnCode = s.value(QStringLiteral("mcode/laserOn"), QStringLiteral("M62 P0")).toString().toStdString();
    opts.laserOffCode = s.value(QStringLiteral("mcode/laserOff"), QStringLiteral("M63 P0")).toString().toStdString();
    opts.gasCutOnCode = s.value(QStringLiteral("mcode/gasCutOn"), QStringLiteral("M62 P1")).toString().toStdString();
    opts.gasMarkOnCode = s.value(QStringLiteral("mcode/gasMarkOn"), QStringLiteral("M62 P2")).toString().toStdString();
    opts.gasOffCode = s.value(QStringLiteral("mcode/gasOff"), QStringLiteral("M63 P1")).toString().toStdString();
    opts.gasMarkOffCode = s.value(QStringLiteral("mcode/gasMarkOff"), QStringLiteral("M63 P2")).toString().toStdString();
    opts.programEndCode = s.value(QStringLiteral("format/programEnd"), QStringLiteral("M2")).toString().toStdString();
    opts.decimals = s.value(QStringLiteral("format/decimals"), 3).toInt();
    opts.includeComments = s.value(QStringLiteral("format/comments"), true).toBool();
    opts.includeLineNumbers = s.value(QStringLiteral("format/lineNumbers"), false).toBool();
    opts.cuttingHeightMm = s.value(QStringLiteral("zheight/cutting"), 1.0).toDouble();
    opts.pierceHeightMm = s.value(QStringLiteral("zheight/pierce"), 5.0).toDouble();
    opts.safeHeightMm = s.value(QStringLiteral("zheight/safe"), 20.0).toDouble();
    opts.tailChuckDeadZoneMm = s.value(QStringLiteral("safety/tailDeadZone"), 0.0).toDouble();
    opts.enableRotaryAngleLimit = s.value(QStringLiteral("safety/rotaryLimit"), false).toBool();
    opts.enableCollinearFilter = s.value(QStringLiteral("opt/collinearFilter"), true).toBool();
    opts.enableMergedResultExport = s.value(QStringLiteral("opt/enableMergedExport"), false).toBool();
    opts.perBarProbingMacro = s.value(QStringLiteral("opt/probingMacro"), QString()).toString().toStdString();
    if (!validatePostProcessorOptions(opts)) {
        opts = PostProcessorOptions{};
    }
    return opts;
}

void PostProcessorDialog::setOptions(const PostProcessorOptions &opts) {
    loadingSettings_ = true;
    baseOpts_ = opts;
    if (dialectCombo_) {
        const int dIdx = dialectCombo_->findData(static_cast<int>(opts.dialect));
        if (dIdx >= 0) dialectCombo_->setCurrentIndex(dIdx);
    }
    const QStringList allowed = (opts.dialect == PostControllerDialect::Empower4AxisYXZU)
        ? QStringList{QStringLiteral("X"), QStringLiteral("Y"), QStringLiteral("Z"), QStringLiteral("U"), QStringLiteral("A")}
        : QStringList{QStringLiteral("X"), QStringLiteral("Y"), QStringLiteral("Z"), QStringLiteral("A")};
    for (QComboBox *cb : {axialAxis_, heightAxis_, transverseAxis_, rotaryAxis_}) {
        const QSignalBlocker blk(cb);
        cb->clear();
        cb->addItems(allowed);
    }
    axialAxis_->setCurrentText(QString::fromStdString(opts.axialAxis));
    heightAxis_->setCurrentText(QString::fromStdString(opts.verticalAxis));
    transverseAxis_->setCurrentText(QString::fromStdString(opts.transverseAxis));
    rotaryAxis_->setCurrentText(QString::fromStdString(opts.rotaryAxis));
    if (rotarySignCombo_) {
        const int sIdx = rotarySignCombo_->findData(opts.rotarySign < 0 ? -1 : 1);
        if (sIdx >= 0) rotarySignCombo_->setCurrentIndex(sIdx);
    }
    if (tailDeadZoneSpin_) tailDeadZoneSpin_->setValue(std::max(0.0, opts.tailChuckDeadZoneMm));
    if (rotaryLimitCheck_) rotaryLimitCheck_->setChecked(opts.enableRotaryAngleLimit);
    if (collinearFilterCheck_) collinearFilterCheck_->setChecked(opts.enableCollinearFilter);
    if (enableMergedExportCheck_) enableMergedExportCheck_->setChecked(opts.enableMergedResultExport);
    if (probingMacroEdit_) probingMacroEdit_->setText(QString::fromStdString(opts.perBarProbingMacro));
    laserOn_->setText(QString::fromStdString(opts.laserOnCode));
    laserOff_->setText(QString::fromStdString(opts.laserOffCode));
    gas1On_->setText(QString::fromStdString(opts.gasCutOnCode));
    gas2On_->setText(QString::fromStdString(opts.gasMarkOnCode));
    gasOff_->setText(QString::fromStdString(opts.gasOffCode));
    if (gasMarkOff_) gasMarkOff_->setText(QString::fromStdString(opts.gasMarkOffCode));
    decimals_->setValue(std::clamp(opts.decimals, 1, 6));
    includeComments_->setChecked(opts.includeComments);
    includeLineNumbers_->setChecked(opts.includeLineNumbers);
    programEnd_->setText(QString::fromStdString(opts.programEndCode));
    cuttingHeight_->setValue(opts.cuttingHeightMm);
    pierceHeight_->setValue(opts.pierceHeightMm);
    safeHeight_->setValue(opts.safeHeightMm);
    loadingSettings_ = false;
}

PostProcessorOptions PostProcessorDialog::options() const {
    PostProcessorOptions opts = baseOpts_;
    if (dialectCombo_) {
        opts.dialect = static_cast<PostControllerDialect>(dialectCombo_->currentData().toInt());
    }
    opts.axialAxis = axialAxis_->currentText().toStdString();
    opts.verticalAxis = heightAxis_->currentText().toStdString();
    opts.transverseAxis = transverseAxis_->currentText().toStdString();
    opts.rotaryAxis = rotaryAxis_->currentText().toStdString();
    if (rotarySignCombo_) {
        opts.rotarySign = (rotarySignCombo_->currentData().toInt() < 0) ? -1 : 1;
    }
    if (tailDeadZoneSpin_) opts.tailChuckDeadZoneMm = tailDeadZoneSpin_->value();
    if (rotaryLimitCheck_) opts.enableRotaryAngleLimit = rotaryLimitCheck_->isChecked();
    if (collinearFilterCheck_) opts.enableCollinearFilter = collinearFilterCheck_->isChecked();
    if (enableMergedExportCheck_) opts.enableMergedResultExport = enableMergedExportCheck_->isChecked();
    if (probingMacroEdit_) opts.perBarProbingMacro = probingMacroEdit_->text().trimmed().toStdString();
    opts.laserOnCode = laserOn_->text().trimmed().toStdString();
    opts.laserOffCode = laserOff_->text().trimmed().toStdString();
    opts.gasCutOnCode = gas1On_->text().trimmed().toStdString();
    opts.gasMarkOnCode = gas2On_->text().trimmed().toStdString();
    opts.gasOffCode = gasOff_->text().trimmed().toStdString();
    opts.gasMarkOffCode = gasMarkOff_
        ? gasMarkOff_->text().trimmed().toStdString()
        : std::string("M63 P2");
    opts.programEndCode = programEnd_->text().trimmed().toStdString();
    opts.decimals = decimals_->value();
    opts.includeComments = includeComments_->isChecked();
    opts.includeLineNumbers = includeLineNumbers_->isChecked();
    opts.cuttingHeightMm = cuttingHeight_->value();
    opts.pierceHeightMm = pierceHeight_->value();
    opts.safeHeightMm = safeHeight_->value();
    return opts;
}

bool PostProcessorDialog::validateCurrentOptions(QString *error) const {
    std::string msg;
    if (!validatePostProcessorOptions(options(), &msg)) {
        if (error) *error = QString::fromStdString(msg);
        return false;
    }
    return true;
}

void PostProcessorDialog::loadSettings() {
    setOptions(loadStoredOptions());
}

void PostProcessorDialog::saveSettings() {
    const PostProcessorOptions opts = options();
    QSettings s(QStringLiteral("laser_asking"), QStringLiteral("postprocessor_g4"));
    s.setValue(QStringLiteral("axis/dialect"), static_cast<int>(opts.dialect));
    s.setValue(QStringLiteral("axis/axial"), QString::fromStdString(opts.axialAxis));
    s.setValue(QStringLiteral("axis/vertical"), QString::fromStdString(opts.verticalAxis));
    s.setValue(QStringLiteral("axis/transverse"), QString::fromStdString(opts.transverseAxis));
    s.setValue(QStringLiteral("axis/rotary"), QString::fromStdString(opts.rotaryAxis));
    s.setValue(QStringLiteral("axis/rotarySign"), opts.rotarySign);
    s.setValue(QStringLiteral("mcode/laserOn"), QString::fromStdString(opts.laserOnCode));
    s.setValue(QStringLiteral("mcode/laserOff"), QString::fromStdString(opts.laserOffCode));
    s.setValue(QStringLiteral("mcode/gasCutOn"), QString::fromStdString(opts.gasCutOnCode));
    s.setValue(QStringLiteral("mcode/gasMarkOn"), QString::fromStdString(opts.gasMarkOnCode));
    s.setValue(QStringLiteral("mcode/gasOff"), QString::fromStdString(opts.gasOffCode));
    s.setValue(QStringLiteral("mcode/gasMarkOff"), QString::fromStdString(opts.gasMarkOffCode));
    s.setValue(QStringLiteral("format/decimals"), opts.decimals);
    s.setValue(QStringLiteral("format/comments"), opts.includeComments);
    s.setValue(QStringLiteral("format/lineNumbers"), opts.includeLineNumbers);
    s.setValue(QStringLiteral("format/programEnd"), QString::fromStdString(opts.programEndCode));
    s.setValue(QStringLiteral("zheight/cutting"), opts.cuttingHeightMm);
    s.setValue(QStringLiteral("zheight/pierce"), opts.pierceHeightMm);
    s.setValue(QStringLiteral("zheight/safe"), opts.safeHeightMm);
    s.setValue(QStringLiteral("safety/tailDeadZone"), opts.tailChuckDeadZoneMm);
    s.setValue(QStringLiteral("safety/rotaryLimit"), opts.enableRotaryAngleLimit);
    s.setValue(QStringLiteral("opt/collinearFilter"), opts.enableCollinearFilter);
    s.setValue(QStringLiteral("opt/enableMergedExport"), opts.enableMergedResultExport);
    s.setValue(QStringLiteral("opt/probingMacro"), QString::fromStdString(opts.perBarProbingMacro));
}

bool PostProcessorDialog::refreshG4Preview(QString *error) {
    if (!controller_) return false;
    errorLabel_->clear();
    QString optErr;
    if (!validateCurrentOptions(&optErr)) {
        updateSafetyBadges(false, -1, 0.0);
        if (previewEdit_) previewEdit_->setPlainText(QString());
        if (auditSummaryLabel_) {
            auditSummaryLabel_->setText(QStringLiteral("Invalid post-processor configuration: %1").arg(optErr));
        }
        if (exportGcodeBtn_) exportGcodeBtn_->setEnabled(false);
        errorLabel_->setStyleSheet(QStringLiteral("color:#dc2626; font:11px 'Segoe UI';"));
        errorLabel_->setText(optErr);
        if (error) *error = optErr;
        return false;
    }

    const PostProcessorOptions curOpts = options();
    QStringList eligibleFreshIds;
    for (const auto &res : controller_->layerProject().results) {
        if (res.stale.empty() && (curOpts.enableMergedResultExport || res.mergeGroups.empty())) {
            eligibleFreshIds << QString::fromStdString(res.id);
        }
    }
    const QString curId = QString::fromStdString(controller_->layerWorkspace().resultId);
    const int scopeIdx = scopeCombo_ ? scopeCombo_->currentIndex() : 0;
    ResultScope scope = ResultScope::All;
    QStringList checkedIds;
    if (scopeIdx == 1) {
        scope = ResultScope::Current;
    } else if (scopeIdx == 2) {
        scope = ResultScope::Selected;
        checkedIds = checkedResultIds_;
    } else if (!eligibleFreshIds.isEmpty() &&
               static_cast<std::size_t>(eligibleFreshIds.size()) < controller_->layerProject().results.size()) {
        scope = ResultScope::Selected;
        checkedIds = eligibleFreshIds;
    }

    PostProcessAuditReport audit;
    const auto compiled = controller_->compileG4Gcode(scope, curId, checkedIds, curOpts, &audit);
    if (compiled.isErr()) {
        updateSafetyBadges(true, -1, 0.0);
        if (previewEdit_) previewEdit_->setPlainText(QString());
        if (auditSummaryLabel_) {
            auditSummaryLabel_->setText(QStringLiteral("G4 preview unavailable: %1").arg(compiled.error()));
        }
        if (exportGcodeBtn_) exportGcodeBtn_->setEnabled(false);
        if (error) *error = compiled.error();
        return false;
    }

    const QString fullText = QString::fromStdString(compiled.value());
    if (previewEdit_) {
        // Cap displayed preview text to 120 KB so multi-bar large-batch jobs render instantaneously
        if (fullText.size() > 120000) {
            previewEdit_->setPlainText(
                fullText.left(120000) +
                QStringLiteral("\n; ... [Preview truncated at 120 KB; full %1 lines written on Export] ...")
                    .arg(audit.totalLines));
        } else {
            previewEdit_->setPlainText(fullText);
        }
    }
    updateSafetyBadges(true, audit.collinearCollapsedMoves, audit.maxAdjacentRotaryStepDeg);
    if (auditSummaryLabel_) {
        auditSummaryLabel_->setText(
            QStringLiteral("PASS · Contours: %1 · Samples: %2 · Lines: %3 · Collapsed: %4 · max|nx|=%5 · max ΔA=%6°")
                .arg(audit.emittedContours)
                .arg(audit.totalEvaluatedPoints)
                .arg(audit.totalLines)
                .arg(audit.collinearCollapsedMoves)
                .arg(audit.maxAbsLocalNormalX, 0, 'e', 2)
                .arg(audit.maxAdjacentRotaryStepDeg, 0, 'f', 2));
    }
    if (exportGcodeBtn_) exportGcodeBtn_->setEnabled(true);
    return true;
}

bool PostProcessorDialog::exportG4GcodeToPath(const QString &path, QString *error) {
    if (!controller_) {
        if (error) *error = QStringLiteral("No active DocumentController attached");
        return false;
    }
    if (!validateCurrentOptions(error)) {
        return false;
    }
    const PostProcessorOptions curOpts = options();
    QStringList eligibleFreshIds;
    for (const auto &res : controller_->layerProject().results) {
        if (res.stale.empty() && (curOpts.enableMergedResultExport || res.mergeGroups.empty())) {
            eligibleFreshIds << QString::fromStdString(res.id);
        }
    }
    const QString curId = QString::fromStdString(controller_->layerWorkspace().resultId);
    const int scopeIdx = scopeCombo_ ? scopeCombo_->currentIndex() : 0;
    ResultScope scope = ResultScope::All;
    QStringList checkedIds;
    if (scopeIdx == 1) {
        scope = ResultScope::Current;
    } else if (scopeIdx == 2) {
        scope = ResultScope::Selected;
        checkedIds = checkedResultIds_;
    } else if (!eligibleFreshIds.isEmpty() &&
               static_cast<std::size_t>(eligibleFreshIds.size()) < controller_->layerProject().results.size()) {
        scope = ResultScope::Selected;
        checkedIds = eligibleFreshIds;
    }

    PostProcessAuditReport audit;
    const auto compiled = controller_->compileG4Gcode(scope, curId, checkedIds, curOpts, &audit);
    if (compiled.isErr()) {
        if (error) *error = compiled.error();
        return false;
    }

    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (error) *error = QStringLiteral("Cannot open destination file for writing: %1").arg(path);
        return false;
    }
    const QByteArray utf8 = QByteArray::fromStdString(compiled.value());
    if (out.write(utf8) != utf8.size() || !out.commit()) {
        if (error) *error = QStringLiteral("Atomic write failed for G-code file: %1").arg(path);
        return false;
    }
    return true;
}

} // namespace ltc
