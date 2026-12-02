#include "MachineControlPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QFrame>

namespace ltc {

static QPushButton* makeToggleBtn(const QString& text, QWidget* parent = nullptr) {
    auto* btn = new QPushButton(text, parent);
    btn->setCheckable(true);
    btn->setFixedHeight(30);
    btn->setStyleSheet(
        "QPushButton { border: 1px solid #ccc; background: #f0f0f0; }"
        "QPushButton:checked { background: #4CAF50; color: white; border-color: #388E3C; }");
    return btn;
}

static QPushButton* makeJogBtn(const QString& text) {
    auto* btn = new QPushButton(text);
    btn->setFixedSize(48, 48);
    btn->setFont(QFont("", 14));
    return btn;
}

static QPushButton* makeActionBtn(const QString& text) {
    auto* btn = new QPushButton(text);
    btn->setFixedHeight(36);
    btn->setStyleSheet("QPushButton { border: 1px solid #bbb; }");
    return btn;
}

MachineControlPanel::MachineControlPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);

    setupLaserSection();
    setupFeedrateSection();
    setupJogSection();
    setupActionsSection();
    setupProcessSection();

    layout->addStretch();
}

void MachineControlPanel::setupLaserSection() {
    auto* vl = static_cast<QVBoxLayout*>(layout());

    // Row 1: Shutter | Aiming | Laser
    auto* row1 = new QHBoxLayout();
    row1->setSpacing(2);
    auto* shutterBtn = makeToggleBtn("Shutter");
    auto* aimingBtn = makeToggleBtn("Aiming");
    auto* laserBtn = makeToggleBtn("Laser");
    connect(shutterBtn, &QPushButton::toggled, this, &MachineControlPanel::shutterToggled);
    connect(aimingBtn, &QPushButton::toggled, this, &MachineControlPanel::aimingToggled);
    connect(laserBtn, &QPushButton::toggled, this, &MachineControlPanel::laserToggled);
    row1->addWidget(shutterBtn);
    row1->addWidget(aimingBtn);
    row1->addWidget(laserBtn);
    vl->addLayout(row1);

    // Row 2: Follow | Blow | O2
    auto* row2 = new QHBoxLayout();
    row2->setSpacing(2);
    auto* followBtn = makeToggleBtn("Follow");
    auto* blowBtn = makeToggleBtn("Blow");
    auto* o2Btn = makeToggleBtn("O2");
    connect(followBtn, &QPushButton::toggled, this, &MachineControlPanel::followToggled);
    connect(blowBtn, &QPushButton::toggled, this, &MachineControlPanel::blowToggled);
    connect(o2Btn, &QPushButton::toggled, this, &MachineControlPanel::o2Toggled);
    row2->addWidget(followBtn);
    row2->addWidget(blowBtn);
    row2->addWidget(o2Btn);
    vl->addLayout(row2);
}

void MachineControlPanel::setupFeedrateSection() {
    auto* vl = static_cast<QVBoxLayout*>(layout());

    auto* row = new QHBoxLayout();
    auto* label = new QLabel("Feedrate");
    auto* slider = new QSlider(Qt::Horizontal);
    slider->setRange(10, 200);
    slider->setValue(100);
    auto* pctLabel = new QLabel("100%");
    pctLabel->setFixedWidth(40);

    connect(slider, &QSlider::valueChanged, this, [this, pctLabel](int val) {
        pctLabel->setText(QString("%1%").arg(val));
        emit feedOverrideChanged(val);
    });

    row->addWidget(label);
    row->addWidget(slider, 1);
    row->addWidget(pctLabel);
    vl->addLayout(row);
}

void MachineControlPanel::setupJogSection() {
    auto* vl = static_cast<QVBoxLayout*>(layout());

    // Separator
    auto* sep = new QFrame();
    sep->setFrameShape(QFrame::HLine);
    vl->addWidget(sep);

    // 3x3 jog pad
    auto* grid = new QGridLayout();
    grid->setSpacing(3);

    // Row 0: CCW  UP  CW
    auto* ccw1 = makeJogBtn(QString::fromUtf8("↺"));  // ↺
    auto* up = makeJogBtn(QString::fromUtf8("▲"));    // ▲
    auto* cw1 = makeJogBtn(QString::fromUtf8("↻"));   // ↻

    // Row 1: LEFT  LOW/HIGH  RIGHT
    auto* left = makeJogBtn(QString::fromUtf8("◄"));  // ◄
    modeBadgeLow_ = new QPushButton("LOW");
    modeBadgeLow_->setFixedSize(48, 48);
    modeBadgeLow_->setCheckable(true);
    modeBadgeLow_->setChecked(false);
    modeBadgeLow_->setStyleSheet(
        "QPushButton { background: #2196F3; color: white; font-weight: bold; font-size: 10px; border: 2px solid #1976D2; }"
        "QPushButton:checked { background: #FF9800; border-color: #F57C00; }");
    auto* right = makeJogBtn(QString::fromUtf8("►")); // ►

    // Row 2: CCW  DOWN  CW
    auto* ccw2 = makeJogBtn(QString::fromUtf8("↺"));
    auto* down = makeJogBtn(QString::fromUtf8("▼"));  // ▼
    auto* cw2 = makeJogBtn(QString::fromUtf8("↻"));

    grid->addWidget(ccw1, 0, 0);
    grid->addWidget(up, 0, 1);
    grid->addWidget(cw1, 0, 2);
    grid->addWidget(left, 1, 0);
    grid->addWidget(modeBadgeLow_, 1, 1);
    grid->addWidget(right, 1, 2);
    grid->addWidget(ccw2, 2, 0);
    grid->addWidget(down, 2, 1);
    grid->addWidget(cw2, 2, 2);

    vl->addLayout(grid);

    // Speed toggle (LOW/HIGH)
    connect(modeBadgeLow_, &QPushButton::clicked, this, [this]() {
        bool isLow = modeBadgeLow_->isChecked();
        jogSpeedLinear_ = isLow ? 500.0 : 5000.0;   // mm/min
        jogSpeedRotary_ = isLow ? 360.0 : 3600.0;   // deg/min
        modeBadgeLow_->setText(isLow ? "LOW" : "HIGH");
    });

    // Jog connections (press=start, release=stop)
    // Axis 0=X, 2=Z (linear mm/min), Axis 3=A (rotary deg/min)
    auto connectJog = [this](QPushButton* btn, int axis, double dir) {
        connect(btn, &QPushButton::pressed, this, [this, axis, dir]() {
            double speed = (axis == 3) ? jogSpeedRotary_ : jogSpeedLinear_;
            emit jogRequested(axis, dir * speed);
        });
        connect(btn, &QPushButton::released, this, [this, axis]() {
            emit jogStopRequested(axis);
        });
    };

    connectJog(left, 0, -1.0);   // X-
    connectJog(right, 0, 1.0);   // X+
    connectJog(up, 2, 1.0);      // Z+
    connectJog(down, 2, -1.0);   // Z-
    connectJog(ccw1, 3, -1.0);   // A- (CCW)
    connectJog(cw1, 3, 1.0);     // A+ (CW)
    connectJog(ccw2, 3, -1.0);   // A- (CCW)
    connectJog(cw2, 3, 1.0);     // A+ (CW)

    // Focus + Step row
    auto* focusRow = new QHBoxLayout();
    focusRow->addWidget(new QLabel("Focus:"));
    auto* focusSpin = new QDoubleSpinBox();
    focusSpin->setRange(-50, 50);
    focusSpin->setValue(0);
    focusSpin->setDecimals(3);
    focusRow->addWidget(focusSpin, 1);
    auto* stepCheck = new QCheckBox("Step");
    focusRow->addWidget(stepCheck);
    vl->addLayout(focusRow);
}

void MachineControlPanel::setupActionsSection() {
    auto* vl = static_cast<QVBoxLayout*>(layout());

    auto* sep = new QFrame();
    sep->setFrameShape(QFrame::HLine);
    vl->addWidget(sep);

    // 3x3 actions grid
    auto* grid = new QGridLayout();
    grid->setSpacing(3);

    auto* frameBtn = makeActionBtn("Frame");
    auto* dryRunBtn = makeActionBtn("DryRun*");
    auto* returnZeroBtn = makeActionBtn("Return\nZero");
    auto* ptLocBtn = makeActionBtn("PtLOC");
    auto* backBtn = makeActionBtn("Back");
    auto* forwardBtn = makeActionBtn("Forward");
    auto* returnMidBtn = makeActionBtn("Return\nMid");
    auto* manCenterBtn = makeActionBtn("Manual\nCenter");
    auto* autoCenterBtn = makeActionBtn("Auto\nCenter");

    grid->addWidget(frameBtn, 0, 0);
    grid->addWidget(dryRunBtn, 0, 1);
    grid->addWidget(returnZeroBtn, 0, 2);
    grid->addWidget(ptLocBtn, 1, 0);
    grid->addWidget(backBtn, 1, 1);
    grid->addWidget(forwardBtn, 1, 2);
    grid->addWidget(returnMidBtn, 2, 0);
    grid->addWidget(manCenterBtn, 2, 1);
    grid->addWidget(autoCenterBtn, 2, 2);

    connect(frameBtn, &QPushButton::clicked, this, &MachineControlPanel::frameRequested);
    connect(dryRunBtn, &QPushButton::clicked, this, &MachineControlPanel::dryRunRequested);
    connect(returnZeroBtn, &QPushButton::clicked, this, &MachineControlPanel::returnZeroRequested);
    connect(ptLocBtn, &QPushButton::clicked, this, &MachineControlPanel::ptLocRequested);
    connect(backBtn, &QPushButton::clicked, this, &MachineControlPanel::backRequested);
    connect(forwardBtn, &QPushButton::clicked, this, &MachineControlPanel::forwardRequested);
    connect(returnMidBtn, &QPushButton::clicked, this, &MachineControlPanel::returnMidRequested);
    connect(manCenterBtn, &QPushButton::clicked, this, &MachineControlPanel::manualCenterRequested);
    connect(autoCenterBtn, &QPushButton::clicked, this, &MachineControlPanel::autoCenterRequested);

    vl->addLayout(grid);
}

void MachineControlPanel::setupProcessSection() {
    auto* vl = static_cast<QVBoxLayout*>(layout());

    auto* sep = new QFrame();
    sep->setFrameShape(QFrame::HLine);
    vl->addWidget(sep);

    // 2x2 process buttons
    auto* grid = new QGridLayout();
    grid->setSpacing(3);

    auto* startBtn = new QPushButton(QString::fromUtf8("▶ Start*"));
    startBtn->setFixedHeight(36);
    startBtn->setStyleSheet("QPushButton { background: #4CAF50; color: white; font-weight: bold; }");

    auto* pauseBtn = new QPushButton(QString::fromUtf8("‖ Pause"));
    pauseBtn->setFixedHeight(36);
    pauseBtn->setStyleSheet("QPushButton { background: #FF9800; color: white; }");

    auto* continueBtn = new QPushButton(QString::fromUtf8("▷ Continue"));
    continueBtn->setFixedHeight(36);

    auto* stopBtn = new QPushButton(QString::fromUtf8("■ Stop"));
    stopBtn->setFixedHeight(36);
    stopBtn->setStyleSheet("QPushButton { background: #F44336; color: white; font-weight: bold; }");

    grid->addWidget(startBtn, 0, 0);
    grid->addWidget(pauseBtn, 0, 1);
    grid->addWidget(continueBtn, 1, 0);
    grid->addWidget(stopBtn, 1, 1);

    connect(startBtn, &QPushButton::clicked, this, &MachineControlPanel::startRequested);
    connect(pauseBtn, &QPushButton::clicked, this, &MachineControlPanel::pauseRequested);
    connect(continueBtn, &QPushButton::clicked, this, &MachineControlPanel::resumeRequested);
    connect(stopBtn, &QPushButton::clicked, this, &MachineControlPanel::stopRequested);

    vl->addLayout(grid);

    // SampleCut checkbox
    auto* sampleCut = new QCheckBox("SampleCut");
    vl->addWidget(sampleCut);
}

} // namespace ltc
