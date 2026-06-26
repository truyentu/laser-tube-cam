#pragma once

#include <QDialog>
#include <QTabWidget>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include "../MachineStatus.h"

namespace ltc {

class MachineConfigDialog : public QDialog {
    Q_OBJECT

public:
    explicit MachineConfigDialog(QWidget* parent = nullptr);

    ConnectionConfig getConnectionConfig() const;
    void setConnectionConfig(const ConnectionConfig& cfg);

    void loadSettings();
    void saveSettings();

private:
    void setupConnectionTab();
    void setupAxesTab();
    void setupLaserTab();

    QTabWidget* tabs_ = nullptr;

    // Connection tab
    QLineEdit* ipEdit_ = nullptr;
    QSpinBox* portEdit_ = nullptr;
    QLineEdit* connectPassEdit_ = nullptr;
    QLineEdit* enablePassEdit_ = nullptr;
    QSpinBox* pollRateEdit_ = nullptr;

    // Axes tab
    QDoubleSpinBox* xMaxVel_ = nullptr;
    QDoubleSpinBox* xMaxAccel_ = nullptr;
    QDoubleSpinBox* aMaxVel_ = nullptr;
    QDoubleSpinBox* aMaxAccel_ = nullptr;
    QDoubleSpinBox* zMaxVel_ = nullptr;

    // Laser tab
    QSpinBox* sValueMax_ = nullptr;
    QLineEdit* laserOnCode_ = nullptr;
    QLineEdit* laserOffCode_ = nullptr;
    QLineEdit* gas1Code_ = nullptr;
    QLineEdit* gas2Code_ = nullptr;
};

} // namespace ltc
