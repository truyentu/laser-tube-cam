#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QCheckBox>

namespace ltc {

class PostProcessorDialog : public QDialog {
    Q_OBJECT

public:
    explicit PostProcessorDialog(QWidget* parent = nullptr);

    void loadSettings();
    void saveSettings();

private:
    // Axis mapping
    QComboBox* axialAxis_ = nullptr;
    QComboBox* rotaryAxis_ = nullptr;
    QComboBox* heightAxis_ = nullptr;

    // M-codes
    QLineEdit* laserOn_ = nullptr;
    QLineEdit* laserOff_ = nullptr;
    QLineEdit* gas1On_ = nullptr;
    QLineEdit* gas2On_ = nullptr;
    QLineEdit* gasOff_ = nullptr;

    // Format
    QSpinBox* decimals_ = nullptr;
    QCheckBox* includeComments_ = nullptr;
    QCheckBox* includeLineNumbers_ = nullptr;
    QLineEdit* programEnd_ = nullptr;

    // Z heights
    QDoubleSpinBox* cuttingHeight_ = nullptr;
    QDoubleSpinBox* pierceHeight_ = nullptr;
    QDoubleSpinBox* safeHeight_ = nullptr;
};

} // namespace ltc
