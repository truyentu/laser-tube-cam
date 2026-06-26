#include "MachineConfigDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QSettings>

namespace ltc {

MachineConfigDialog::MachineConfigDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Machine Configuration");
    setMinimumSize(450, 350);

    auto* layout = new QVBoxLayout(this);

    tabs_ = new QTabWidget();
    setupConnectionTab();
    setupAxesTab();
    setupLaserTab();
    layout->addWidget(tabs_);

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        saveSettings();
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    loadSettings();
}

void MachineConfigDialog::setupConnectionTab() {
    auto* widget = new QWidget();
    auto* form = new QFormLayout(widget);

    ipEdit_ = new QLineEdit("127.0.0.1");
    form->addRow("IP Address:", ipEdit_);

    portEdit_ = new QSpinBox();
    portEdit_->setRange(1, 65535);
    portEdit_->setValue(5007);
    form->addRow("Port:", portEdit_);

    connectPassEdit_ = new QLineEdit("EMC");
    form->addRow("Connect Password:", connectPassEdit_);

    enablePassEdit_ = new QLineEdit("EMCTOO");
    form->addRow("Enable Password:", enablePassEdit_);

    pollRateEdit_ = new QSpinBox();
    pollRateEdit_->setRange(50, 1000);
    pollRateEdit_->setValue(100);
    pollRateEdit_->setSuffix(" ms");
    form->addRow("Poll Rate:", pollRateEdit_);

    tabs_->addTab(widget, "Connection");
}

void MachineConfigDialog::setupAxesTab() {
    auto* widget = new QWidget();
    auto* form = new QFormLayout(widget);

    xMaxVel_ = new QDoubleSpinBox();
    xMaxVel_->setRange(0, 100000);
    xMaxVel_->setValue(20000);
    xMaxVel_->setSuffix(" mm/min");
    form->addRow("X Max Velocity:", xMaxVel_);

    xMaxAccel_ = new QDoubleSpinBox();
    xMaxAccel_->setRange(0, 50000);
    xMaxAccel_->setValue(500);
    xMaxAccel_->setSuffix(" mm/s²");
    form->addRow("X Max Accel:", xMaxAccel_);

    aMaxVel_ = new QDoubleSpinBox();
    aMaxVel_->setRange(0, 100000);
    aMaxVel_->setValue(36000);
    aMaxVel_->setSuffix(" °/min");
    form->addRow("A Max Velocity:", aMaxVel_);

    aMaxAccel_ = new QDoubleSpinBox();
    aMaxAccel_->setRange(0, 50000);
    aMaxAccel_->setValue(7200);
    aMaxAccel_->setSuffix(" °/s²");
    form->addRow("A Max Accel:", aMaxAccel_);

    zMaxVel_ = new QDoubleSpinBox();
    zMaxVel_->setRange(0, 10000);
    zMaxVel_->setValue(5000);
    zMaxVel_->setSuffix(" mm/min");
    form->addRow("Z Max Velocity:", zMaxVel_);

    tabs_->addTab(widget, "Axes");
}

void MachineConfigDialog::setupLaserTab() {
    auto* widget = new QWidget();
    auto* form = new QFormLayout(widget);

    sValueMax_ = new QSpinBox();
    sValueMax_->setRange(100, 100000);
    sValueMax_->setValue(1000);
    form->addRow("S Value Max:", sValueMax_);

    laserOnCode_ = new QLineEdit("M3");
    form->addRow("Laser ON:", laserOnCode_);

    laserOffCode_ = new QLineEdit("M5");
    form->addRow("Laser OFF:", laserOffCode_);

    gas1Code_ = new QLineEdit("M7");
    form->addRow("Gas 1 (O2):", gas1Code_);

    gas2Code_ = new QLineEdit("M8");
    form->addRow("Gas 2 (Air):", gas2Code_);

    tabs_->addTab(widget, "Laser");
}

ConnectionConfig MachineConfigDialog::getConnectionConfig() const {
    ConnectionConfig cfg;
    cfg.ip = ipEdit_->text();
    cfg.port = portEdit_->value();
    cfg.connectPass = connectPassEdit_->text();
    cfg.enablePass = enablePassEdit_->text();
    cfg.pollRateMs = pollRateEdit_->value();
    return cfg;
}

void MachineConfigDialog::setConnectionConfig(const ConnectionConfig& cfg) {
    ipEdit_->setText(cfg.ip);
    portEdit_->setValue(cfg.port);
    connectPassEdit_->setText(cfg.connectPass);
    enablePassEdit_->setText(cfg.enablePass);
    pollRateEdit_->setValue(cfg.pollRateMs);
}

void MachineConfigDialog::loadSettings() {
    QSettings s("laser_asking", "machine");
    ipEdit_->setText(s.value("connection/ip", "127.0.0.1").toString());
    portEdit_->setValue(s.value("connection/port", 5007).toInt());
    connectPassEdit_->setText(s.value("connection/connectPass", "EMC").toString());
    enablePassEdit_->setText(s.value("connection/enablePass", "EMCTOO").toString());
    pollRateEdit_->setValue(s.value("connection/pollRate", 100).toInt());

    xMaxVel_->setValue(s.value("axes/xMaxVel", 20000).toDouble());
    xMaxAccel_->setValue(s.value("axes/xMaxAccel", 500).toDouble());
    aMaxVel_->setValue(s.value("axes/aMaxVel", 36000).toDouble());
    aMaxAccel_->setValue(s.value("axes/aMaxAccel", 7200).toDouble());
    zMaxVel_->setValue(s.value("axes/zMaxVel", 5000).toDouble());

    sValueMax_->setValue(s.value("laser/sMax", 1000).toInt());
    laserOnCode_->setText(s.value("laser/onCode", "M3").toString());
    laserOffCode_->setText(s.value("laser/offCode", "M5").toString());
    gas1Code_->setText(s.value("laser/gas1", "M7").toString());
    gas2Code_->setText(s.value("laser/gas2", "M8").toString());
}

void MachineConfigDialog::saveSettings() {
    QSettings s("laser_asking", "machine");
    s.setValue("connection/ip", ipEdit_->text());
    s.setValue("connection/port", portEdit_->value());
    s.setValue("connection/connectPass", connectPassEdit_->text());
    s.setValue("connection/enablePass", enablePassEdit_->text());
    s.setValue("connection/pollRate", pollRateEdit_->value());

    s.setValue("axes/xMaxVel", xMaxVel_->value());
    s.setValue("axes/xMaxAccel", xMaxAccel_->value());
    s.setValue("axes/aMaxVel", aMaxVel_->value());
    s.setValue("axes/aMaxAccel", aMaxAccel_->value());
    s.setValue("axes/zMaxVel", zMaxVel_->value());

    s.setValue("laser/sMax", sValueMax_->value());
    s.setValue("laser/onCode", laserOnCode_->text());
    s.setValue("laser/offCode", laserOffCode_->text());
    s.setValue("laser/gas1", gas1Code_->text());
    s.setValue("laser/gas2", gas2Code_->text());
}

} // namespace ltc
