#pragma once

#include <QWidget>
#include <QTabWidget>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QComboBox>
#include <QCheckBox>
#include <QLabel>
#include <core/process_params.h>
#include <core/tube_profile.h>

namespace ltc {

class TubeDocument;

class ParamsPanel : public QWidget {
    Q_OBJECT

public:
    explicit ParamsPanel(QWidget* parent = nullptr);

    // Update display from document
    void setDocument(const TubeDocument& doc);
    void showFeatureParams(int featureId);
    void clearFeatureParams();

    // Read current values back
    ProcessParams getProcessParams() const;
    TubeProfile getTubeProfile() const;

signals:
    void paramChanged();

private:
    void setupCuttingTab();
    void setupProcessTab();
    void setupTubeTab();
    void connectParamSignals();
    void blockAndSet(QDoubleSpinBox* spin, double value);

    QTabWidget* tabs_ = nullptr;

    // Cutting tab
    QLabel* featureLabel_ = nullptr;
    QDoubleSpinBox* feedrate_ = nullptr;
    QDoubleSpinBox* power_ = nullptr;
    QDoubleSpinBox* frequency_ = nullptr;
    QDoubleSpinBox* kerfWidth_ = nullptr;
    QComboBox* leadInType_ = nullptr;
    QDoubleSpinBox* leadInLength_ = nullptr;
    QComboBox* cutSide_ = nullptr;
    QDoubleSpinBox* overcut_ = nullptr;

    // Process tab
    QComboBox* orderStrategy_ = nullptr;
    QCheckBox* optimizeTravel_ = nullptr;
    QCheckBox* thermalAware_ = nullptr;
    QDoubleSpinBox* thermalMinDist_ = nullptr;
    QDoubleSpinBox* pierceDwell_ = nullptr;
    QDoubleSpinBox* piercePower_ = nullptr;
    QDoubleSpinBox* slowLeadDist_ = nullptr;
    QDoubleSpinBox* slowLeadSpeed_ = nullptr;

    // Tube tab
    QComboBox* tubeType_ = nullptr;
    QDoubleSpinBox* tubeRadius_ = nullptr;
    QDoubleSpinBox* tubeLength_ = nullptr;
    QDoubleSpinBox* wallThickness_ = nullptr;
    QDoubleSpinBox* seamAngle_ = nullptr;

    int currentFeatureId_ = -1;
    bool updating_ = false;
};

} // namespace ltc
