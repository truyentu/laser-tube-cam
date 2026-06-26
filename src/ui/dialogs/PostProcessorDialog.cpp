#include "PostProcessorDialog.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QDialogButtonBox>
#include <QSettings>

namespace ltc {

PostProcessorDialog::PostProcessorDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("PostProcessor Settings");
    setMinimumSize(400, 400);

    auto* layout = new QVBoxLayout(this);

    // Axis mapping
    auto* axisGroup = new QGroupBox("Axis Mapping");
    auto* axisForm = new QFormLayout(axisGroup);
    axialAxis_ = new QComboBox();
    axialAxis_->addItems({"X", "Y", "Z", "A", "B", "C"});
    axisForm->addRow("Axial (feed):", axialAxis_);
    rotaryAxis_ = new QComboBox();
    rotaryAxis_->addItems({"A", "B", "C", "X", "Y", "Z"});
    axisForm->addRow("Rotary:", rotaryAxis_);
    heightAxis_ = new QComboBox();
    heightAxis_->addItems({"Z", "Y", "X", "W"});
    axisForm->addRow("Height:", heightAxis_);
    layout->addWidget(axisGroup);

    // M-codes
    auto* mGroup = new QGroupBox("M-codes");
    auto* mForm = new QFormLayout(mGroup);
    laserOn_ = new QLineEdit("M3");
    mForm->addRow("Laser ON:", laserOn_);
    laserOff_ = new QLineEdit("M5");
    mForm->addRow("Laser OFF:", laserOff_);
    gas1On_ = new QLineEdit("M7");
    mForm->addRow("Gas 1 ON (O2):", gas1On_);
    gas2On_ = new QLineEdit("M8");
    mForm->addRow("Gas 2 ON (Air):", gas2On_);
    gasOff_ = new QLineEdit("M9");
    mForm->addRow("Gas OFF:", gasOff_);
    layout->addWidget(mGroup);

    // Format
    auto* fmtGroup = new QGroupBox("Format");
    auto* fmtForm = new QFormLayout(fmtGroup);
    decimals_ = new QSpinBox();
    decimals_->setRange(1, 6);
    decimals_->setValue(3);
    fmtForm->addRow("Decimals:", decimals_);
    includeComments_ = new QCheckBox("Include comments");
    includeComments_->setChecked(true);
    fmtForm->addRow(includeComments_);
    includeLineNumbers_ = new QCheckBox("Include line numbers");
    includeLineNumbers_->setChecked(false);
    fmtForm->addRow(includeLineNumbers_);
    programEnd_ = new QLineEdit("M2");
    fmtForm->addRow("Program end:", programEnd_);
    layout->addWidget(fmtGroup);

    // Z heights
    auto* zGroup = new QGroupBox("Z Heights");
    auto* zForm = new QFormLayout(zGroup);
    cuttingHeight_ = new QDoubleSpinBox();
    cuttingHeight_->setRange(0, 50);
    cuttingHeight_->setValue(1.0);
    cuttingHeight_->setSuffix(" mm");
    zForm->addRow("Cutting:", cuttingHeight_);
    pierceHeight_ = new QDoubleSpinBox();
    pierceHeight_->setRange(0, 50);
    pierceHeight_->setValue(5.0);
    pierceHeight_->setSuffix(" mm");
    zForm->addRow("Pierce:", pierceHeight_);
    safeHeight_ = new QDoubleSpinBox();
    safeHeight_->setRange(0, 100);
    safeHeight_->setValue(20.0);
    safeHeight_->setSuffix(" mm");
    zForm->addRow("Safe:", safeHeight_);
    layout->addWidget(zGroup);

    // Buttons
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

void PostProcessorDialog::loadSettings() {
    QSettings s("laser_asking", "postprocessor");
    axialAxis_->setCurrentText(s.value("axis/axial", "X").toString());
    rotaryAxis_->setCurrentText(s.value("axis/rotary", "A").toString());
    heightAxis_->setCurrentText(s.value("axis/height", "Z").toString());
    laserOn_->setText(s.value("mcode/laserOn", "M3").toString());
    laserOff_->setText(s.value("mcode/laserOff", "M5").toString());
    gas1On_->setText(s.value("mcode/gas1On", "M7").toString());
    gas2On_->setText(s.value("mcode/gas2On", "M8").toString());
    gasOff_->setText(s.value("mcode/gasOff", "M9").toString());
    decimals_->setValue(s.value("format/decimals", 3).toInt());
    includeComments_->setChecked(s.value("format/comments", true).toBool());
    includeLineNumbers_->setChecked(s.value("format/lineNumbers", false).toBool());
    programEnd_->setText(s.value("format/programEnd", "M2").toString());
    cuttingHeight_->setValue(s.value("zheight/cutting", 1.0).toDouble());
    pierceHeight_->setValue(s.value("zheight/pierce", 5.0).toDouble());
    safeHeight_->setValue(s.value("zheight/safe", 20.0).toDouble());
}

void PostProcessorDialog::saveSettings() {
    QSettings s("laser_asking", "postprocessor");
    s.setValue("axis/axial", axialAxis_->currentText());
    s.setValue("axis/rotary", rotaryAxis_->currentText());
    s.setValue("axis/height", heightAxis_->currentText());
    s.setValue("mcode/laserOn", laserOn_->text());
    s.setValue("mcode/laserOff", laserOff_->text());
    s.setValue("mcode/gas1On", gas1On_->text());
    s.setValue("mcode/gas2On", gas2On_->text());
    s.setValue("mcode/gasOff", gasOff_->text());
    s.setValue("format/decimals", decimals_->value());
    s.setValue("format/comments", includeComments_->isChecked());
    s.setValue("format/lineNumbers", includeLineNumbers_->isChecked());
    s.setValue("format/programEnd", programEnd_->text());
    s.setValue("zheight/cutting", cuttingHeight_->value());
    s.setValue("zheight/pierce", pierceHeight_->value());
    s.setValue("zheight/safe", safeHeight_->value());
}

} // namespace ltc
