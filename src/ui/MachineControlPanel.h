#pragma once

#include <QWidget>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QDoubleSpinBox>
#include <QCheckBox>

namespace ltc {

class MachineControlPanel : public QWidget {
    Q_OBJECT

public:
    explicit MachineControlPanel(QWidget* parent = nullptr);

signals:
    // Laser/Gas
    void shutterToggled(bool on);
    void aimingToggled(bool on);
    void laserToggled(bool on);
    void followToggled(bool on);
    void blowToggled(bool on);
    void o2Toggled(bool on);

    // Jog
    void jogRequested(int axis, double speed);
    void jogStopRequested(int axis);

    // Actions
    void homeRequested();
    void frameRequested();
    void dryRunRequested();
    void returnZeroRequested();
    void ptLocRequested();
    void backRequested();
    void forwardRequested();
    void returnMidRequested();
    void manualCenterRequested();
    void autoCenterRequested();

    // Process
    void startRequested();
    void pauseRequested();
    void resumeRequested();
    void stopRequested();

    // Override
    void feedOverrideChanged(int percent);

private:
    void setupLaserSection();
    void setupFeedrateSection();
    void setupJogSection();
    void setupActionsSection();
    void setupProcessSection();

    QWidget* container_ = nullptr;
    QPushButton* modeBadgeLow_ = nullptr;
    QPushButton* modeBadgeHigh_ = nullptr;
    double jogSpeedLinear_ = 5000.0;   // mm/min (HIGH default)
    double jogSpeedRotary_ = 3600.0;   // deg/min (HIGH default)
};

} // namespace ltc
