#include "MachineStatusBar.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QFont>

namespace ltc {

MachineStatusBar::MachineStatusBar(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(2, 2, 2, 2);
    layout->setSpacing(4);

    QFont monoFont("Consolas", 8);
    QFont titleFont("", 7, QFont::Bold);

    // --- Position group ---
    auto* posGroup = new QGroupBox("Current Position");
    posGroup->setFont(titleFont);
    auto* posGrid = new QGridLayout(posGroup);
    posGrid->setContentsMargins(4, 12, 4, 2);
    posGrid->setSpacing(1);
    posX_ = new QLabel("X   +0000.000 mm"); posX_->setFont(monoFont);
    posY_ = new QLabel("Y   +0000.000 mm"); posY_->setFont(monoFont);
    posZ_ = new QLabel("Z   +0000.000 mm"); posZ_->setFont(monoFont);
    posB_ = new QLabel("B   +0000.000 rad"); posB_->setFont(monoFont);
    posGrid->addWidget(posX_, 0, 0);
    posGrid->addWidget(posY_, 1, 0);
    posGrid->addWidget(posZ_, 2, 0);
    posGrid->addWidget(posB_, 3, 0);
    layout->addWidget(posGroup);

    // --- Speed group ---
    auto* speedGroup = new QGroupBox("Real-Time Speed");
    speedGroup->setFont(titleFont);
    auto* speedGrid = new QGridLayout(speedGroup);
    speedGrid->setContentsMargins(4, 12, 4, 2);
    speedGrid->setSpacing(1);
    speedTrace_ = new QLabel("Trace +0000.00 mm/s"); speedTrace_->setFont(monoFont);
    speedX_ = new QLabel("X     +0000.00 mm/s"); speedX_->setFont(monoFont);
    speedY_ = new QLabel("Y     +0000.00 mm/s"); speedY_->setFont(monoFont);
    speedB_ = new QLabel("B     +0000.00 rad/s"); speedB_->setFont(monoFont);
    speedGrid->addWidget(speedTrace_, 0, 0);
    speedGrid->addWidget(speedX_, 1, 0);
    speedGrid->addWidget(speedY_, 2, 0);
    speedGrid->addWidget(speedB_, 3, 0);
    layout->addWidget(speedGroup);

    // --- Laser group ---
    auto* laserGroup = new QGroupBox("Laser");
    laserGroup->setFont(titleFont);
    auto* laserGrid = new QGridLayout(laserGroup);
    laserGrid->setContentsMargins(4, 12, 4, 2);
    laserGrid->setSpacing(1);
    laserPower_ = new QLabel("Power  100.0 %"); laserPower_->setFont(monoFont);
    laserRatio_ = new QLabel("Ratio  100.0 %"); laserRatio_->setFont(monoFont);
    laserFreq_ = new QLabel("Freq   1000 Hz"); laserFreq_->setFont(monoFont);
    laserFocus_ = new QLabel("Focus  None mm"); laserFocus_->setFont(monoFont);
    laserGrid->addWidget(laserPower_, 0, 0);
    laserGrid->addWidget(laserRatio_, 1, 0);
    laserGrid->addWidget(laserFreq_, 2, 0);
    laserGrid->addWidget(laserFocus_, 3, 0);
    layout->addWidget(laserGroup);

    // --- Schedule group ---
    auto* schedGroup = new QGroupBox("Schedule");
    schedGroup->setFont(titleFont);
    auto* schedGrid = new QGridLayout(schedGroup);
    schedGrid->setContentsMargins(4, 12, 4, 2);
    schedGrid->setSpacing(1);
    schedProgress_ = new QLabel("Progress  0/0"); schedProgress_->setFont(monoFont);
    schedTotal_ = new QLabel("Total     0:00:00"); schedTotal_->setFont(monoFont);
    schedDone_ = new QLabel("Done      0"); schedDone_->setFont(monoFont);
    schedWork_ = new QLabel("Work Time 0"); schedWork_->setFont(monoFont);
    schedGrid->addWidget(schedProgress_, 0, 0);
    schedGrid->addWidget(schedTotal_, 1, 0);
    schedGrid->addWidget(schedDone_, 2, 0);
    schedGrid->addWidget(schedWork_, 3, 0);
    layout->addWidget(schedGroup);

    // --- Common Axis group ---
    auto* commonGroup = new QGroupBox("Common Axis");
    commonGroup->setFont(titleFont);
    auto* commonLayout = new QVBoxLayout(commonGroup);
    commonLayout->setContentsMargins(4, 12, 4, 2);
    commonAxis_ = new QLabel("Post-6");
    commonAxis_->setFont(monoFont);
    commonLayout->addWidget(commonAxis_);
    commonLayout->addStretch();
    layout->addWidget(commonGroup);

    setFixedHeight(90);
}

void MachineStatusBar::updateStatus(const MachineStatus& status) {
    posX_->setText(QString("X   %1 mm").arg(status.posX, 10, 'f', 3, ' '));
    posY_->setText(QString("Y   %1 mm").arg(status.posY, 10, 'f', 3, ' '));
    posZ_->setText(QString("Z   %1 mm").arg(status.posZ, 10, 'f', 3, ' '));
    posB_->setText(QString("B   %1 rad").arg(status.posA, 10, 'f', 3, ' '));

    speedTrace_->setText(QString("Trace %1 mm/s").arg(status.feedRate, 8, 'f', 2, ' '));
    speedX_->setText(QString("X     %1 mm/s").arg(0.0, 8, 'f', 2, ' '));
    speedY_->setText(QString("Y     %1 mm/s").arg(0.0, 8, 'f', 2, ' '));
    speedB_->setText(QString("B     %1 rad/s").arg(0.0, 8, 'f', 2, ' '));

    laserPower_->setText(QString("Power  %1 %").arg(status.spindleOn ? 100.0 : 0.0, 5, 'f', 1, ' '));
    laserRatio_->setText(QString("Ratio  %1 %").arg(100.0, 5, 'f', 1, ' '));
    laserFreq_->setText(QString("Freq   %1 Hz").arg(1000));
    laserFocus_->setText("Focus  None mm");

    schedProgress_->setText(QString("Progress  %1").arg(status.programLine));
    schedDone_->setText(QString("Done      %1").arg(0));
}

} // namespace ltc
