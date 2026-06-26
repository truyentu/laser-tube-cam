#include "PreferencesDialog.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QDialogButtonBox>
#include <QSettings>

namespace ltc {

PreferencesDialog::PreferencesDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Preferences");
    setMinimumSize(400, 300);

    auto* layout = new QVBoxLayout(this);

    setupUnitsSection();
    setupViewportSection();
    setupProductionSection();

    layout->addStretch();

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

void PreferencesDialog::setupUnitsSection() {
    auto* group = new QGroupBox("Units");
    auto* form = new QFormLayout(group);

    unitsCombo_ = new QComboBox();
    unitsCombo_->addItems({"Metric (mm)", "Imperial (inch)"});
    form->addRow("Length Units:", unitsCombo_);

    angleUnits_ = new QComboBox();
    angleUnits_->addItems({"Degrees", "Radians"});
    form->addRow("Angle Units:", angleUnits_);

    static_cast<QVBoxLayout*>(layout())->addWidget(group);
}

void PreferencesDialog::setupViewportSection() {
    auto* group = new QGroupBox("Viewport");
    auto* form = new QFormLayout(group);

    bgColor_ = new QComboBox();
    bgColor_->addItems({"Light Gray", "Dark Gray", "Black", "White"});
    form->addRow("Background:", bgColor_);

    showGrid_ = new QCheckBox("Show grid");
    showGrid_->setChecked(true);
    form->addRow(showGrid_);

    showOrigin_ = new QCheckBox("Show origin triad");
    showOrigin_->setChecked(true);
    form->addRow(showOrigin_);

    static_cast<QVBoxLayout*>(layout())->addWidget(group);
}

void PreferencesDialog::setupProductionSection() {
    auto* group = new QGroupBox("Production");
    auto* form = new QFormLayout(group);

    returnToOrigin_ = new QCheckBox("Return to origin after job");
    returnToOrigin_->setChecked(true);
    form->addRow(returnToOrigin_);

    autoFitAfterGen_ = new QCheckBox("Auto-fit viewport after Generate");
    autoFitAfterGen_->setChecked(true);
    form->addRow(autoFitAfterGen_);

    recentFilesCount_ = new QSpinBox();
    recentFilesCount_->setRange(0, 20);
    recentFilesCount_->setValue(10);
    form->addRow("Recent files:", recentFilesCount_);

    static_cast<QVBoxLayout*>(layout())->addWidget(group);
}

void PreferencesDialog::loadSettings() {
    QSettings s("laser_asking", "preferences");
    unitsCombo_->setCurrentIndex(s.value("units/length", 0).toInt());
    angleUnits_->setCurrentIndex(s.value("units/angle", 0).toInt());
    bgColor_->setCurrentIndex(s.value("viewport/bgColor", 0).toInt());
    showGrid_->setChecked(s.value("viewport/showGrid", true).toBool());
    showOrigin_->setChecked(s.value("viewport/showOrigin", true).toBool());
    returnToOrigin_->setChecked(s.value("production/returnToOrigin", true).toBool());
    autoFitAfterGen_->setChecked(s.value("production/autoFit", true).toBool());
    recentFilesCount_->setValue(s.value("production/recentFiles", 10).toInt());
}

void PreferencesDialog::saveSettings() {
    QSettings s("laser_asking", "preferences");
    s.setValue("units/length", unitsCombo_->currentIndex());
    s.setValue("units/angle", angleUnits_->currentIndex());
    s.setValue("viewport/bgColor", bgColor_->currentIndex());
    s.setValue("viewport/showGrid", showGrid_->isChecked());
    s.setValue("viewport/showOrigin", showOrigin_->isChecked());
    s.setValue("production/returnToOrigin", returnToOrigin_->isChecked());
    s.setValue("production/autoFit", autoFitAfterGen_->isChecked());
    s.setValue("production/recentFiles", recentFilesCount_->value());
}

} // namespace ltc
