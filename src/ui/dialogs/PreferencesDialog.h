#pragma once

#include <QDialog>
#include <QComboBox>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QSpinBox>

namespace ltc {

class PreferencesDialog : public QDialog {
    Q_OBJECT

public:
    explicit PreferencesDialog(QWidget* parent = nullptr);

    void loadSettings();
    void saveSettings();

private:
    void setupUnitsSection();
    void setupViewportSection();
    void setupProductionSection();

    // Units
    QComboBox* unitsCombo_ = nullptr;
    QComboBox* angleUnits_ = nullptr;

    // Viewport
    QComboBox* bgColor_ = nullptr;
    QCheckBox* showGrid_ = nullptr;
    QCheckBox* showOrigin_ = nullptr;

    // Production
    QCheckBox* returnToOrigin_ = nullptr;
    QCheckBox* autoFitAfterGen_ = nullptr;
    QSpinBox* recentFilesCount_ = nullptr;
};

} // namespace ltc
