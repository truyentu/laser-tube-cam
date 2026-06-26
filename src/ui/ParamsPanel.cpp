#include "ParamsPanel.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <core/tube_document.h>

namespace ltc {

ParamsPanel::ParamsPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);

    tabs_ = new QTabWidget();
    layout->addWidget(tabs_);

    setupCuttingTab();
    setupProcessTab();
    setupTubeTab();
    connectParamSignals();
}

void ParamsPanel::setupCuttingTab() {
    auto* widget = new QWidget();
    auto* layout = new QFormLayout(widget);
    layout->setContentsMargins(6, 6, 6, 6);

    featureLabel_ = new QLabel("No feature selected");
    featureLabel_->setStyleSheet("font-weight: bold;");
    layout->addRow(featureLabel_);

    // Cutting params
    feedrate_ = new QDoubleSpinBox();
    feedrate_->setRange(100.0, 50000.0);
    feedrate_->setValue(3000.0);
    feedrate_->setSuffix(" mm/min");
    layout->addRow("Feedrate:", feedrate_);

    power_ = new QDoubleSpinBox();
    power_->setRange(0.0, 10000.0);
    power_->setValue(1000.0);
    power_->setSuffix(" W");
    layout->addRow("Power:", power_);

    frequency_ = new QDoubleSpinBox();
    frequency_->setRange(0.0, 100000.0);
    frequency_->setValue(0.0);
    frequency_->setSuffix(" Hz");
    frequency_->setSpecialValueText("CW");
    layout->addRow("Frequency:", frequency_);

    // Kerf
    kerfWidth_ = new QDoubleSpinBox();
    kerfWidth_->setRange(0.0, 2.0);
    kerfWidth_->setValue(0.2);
    kerfWidth_->setSingleStep(0.01);
    kerfWidth_->setDecimals(3);
    kerfWidth_->setSuffix(" mm");
    layout->addRow("Kerf Width:", kerfWidth_);

    // Lead-in
    leadInType_ = new QComboBox();
    leadInType_->addItems({"Arc", "Line", "None"});
    layout->addRow("Lead-in:", leadInType_);

    leadInLength_ = new QDoubleSpinBox();
    leadInLength_->setRange(0.0, 50.0);
    leadInLength_->setValue(3.0);
    leadInLength_->setSuffix(" mm");
    layout->addRow("Lead-in R/L:", leadInLength_);

    cutSide_ = new QComboBox();
    cutSide_->addItems({"Auto", "Inner (keep outside)", "Outer (keep inside)"});
    layout->addRow("Lead-in Side:", cutSide_);

    overcut_ = new QDoubleSpinBox();
    overcut_->setRange(0.0, 10.0);
    overcut_->setValue(1.0);
    overcut_->setSuffix(" mm");
    layout->addRow("Overcut:", overcut_);

    tabs_->addTab(widget, "Cutting");
}

void ParamsPanel::setupProcessTab() {
    auto* widget = new QWidget();
    auto* layout = new QFormLayout(widget);
    layout->setContentsMargins(6, 6, 6, 6);

    // Ordering
    auto* orderLabel = new QLabel("Ordering");
    orderLabel->setStyleSheet("font-weight: bold;");
    layout->addRow(orderLabel);

    optimizeTravel_ = new QCheckBox("Optimize travel");
    optimizeTravel_->setChecked(true);
    layout->addRow(optimizeTravel_);

    thermalAware_ = new QCheckBox("Thermal-aware");
    thermalAware_->setChecked(false);
    layout->addRow(thermalAware_);

    thermalMinDist_ = new QDoubleSpinBox();
    thermalMinDist_->setRange(1.0, 100.0);
    thermalMinDist_->setValue(8.0);
    thermalMinDist_->setSuffix(" mm");
    layout->addRow("Thermal min dist:", thermalMinDist_);

    // Pierce
    auto* pierceLabel = new QLabel("Pierce");
    pierceLabel->setStyleSheet("font-weight: bold;");
    layout->addRow(pierceLabel);

    pierceDwell_ = new QDoubleSpinBox();
    pierceDwell_->setRange(0.0, 5000.0);
    pierceDwell_->setValue(200.0);
    pierceDwell_->setSuffix(" ms");
    layout->addRow("Pierce time:", pierceDwell_);

    piercePower_ = new QDoubleSpinBox();
    piercePower_->setRange(0.0, 10000.0);
    piercePower_->setValue(1200.0);
    piercePower_->setSuffix(" W");
    layout->addRow("Pierce power:", piercePower_);

    // Slow lead
    auto* slowLabel = new QLabel("Slow Lead/Stop");
    slowLabel->setStyleSheet("font-weight: bold;");
    layout->addRow(slowLabel);

    slowLeadDist_ = new QDoubleSpinBox();
    slowLeadDist_->setRange(0.0, 50.0);
    slowLeadDist_->setValue(0.0);
    slowLeadDist_->setSuffix(" mm");
    layout->addRow("Lead dist:", slowLeadDist_);

    slowLeadSpeed_ = new QDoubleSpinBox();
    slowLeadSpeed_->setRange(0.0, 100.0);
    slowLeadSpeed_->setValue(50.0);
    slowLeadSpeed_->setSuffix(" %");
    layout->addRow("Lead speed %:", slowLeadSpeed_);

    tabs_->addTab(widget, "Process");
}

void ParamsPanel::setupTubeTab() {
    auto* widget = new QWidget();
    auto* layout = new QFormLayout(widget);
    layout->setContentsMargins(6, 6, 6, 6);

    tubeType_ = new QComboBox();
    tubeType_->addItems({"Round", "Rectangle"});
    layout->addRow("Profile:", tubeType_);

    tubeRadius_ = new QDoubleSpinBox();
    tubeRadius_->setRange(1.0, 500.0);
    tubeRadius_->setValue(30.0);
    tubeRadius_->setSuffix(" mm");
    layout->addRow("Radius:", tubeRadius_);

    tubeLength_ = new QDoubleSpinBox();
    tubeLength_->setRange(10.0, 12000.0);
    tubeLength_->setValue(1000.0);
    tubeLength_->setSuffix(" mm");
    layout->addRow("Length:", tubeLength_);

    wallThickness_ = new QDoubleSpinBox();
    wallThickness_->setRange(0.1, 50.0);
    wallThickness_->setValue(2.0);
    wallThickness_->setSuffix(" mm");
    layout->addRow("Wall:", wallThickness_);

    seamAngle_ = new QDoubleSpinBox();
    seamAngle_->setRange(0.0, 360.0);
    seamAngle_->setValue(0.0);
    seamAngle_->setSuffix(QString::fromUtf8("°"));
    layout->addRow("Seam Angle:", seamAngle_);

    tabs_->addTab(widget, "Tube");
}

void ParamsPanel::connectParamSignals() {
    auto emitChanged = [this]() {
        if (!updating_) emit paramChanged();
    };

    // Cutting tab
    connect(feedrate_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, emitChanged);
    connect(power_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, emitChanged);
    connect(frequency_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, emitChanged);
    connect(kerfWidth_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, emitChanged);
    connect(leadInType_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, emitChanged);
    connect(leadInLength_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, emitChanged);
    connect(cutSide_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, emitChanged);
    connect(overcut_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, emitChanged);

    // Process tab
    connect(optimizeTravel_, &QCheckBox::toggled, this, emitChanged);
    connect(thermalAware_, &QCheckBox::toggled, this, emitChanged);
    connect(thermalMinDist_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, emitChanged);
    connect(pierceDwell_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, emitChanged);
    connect(piercePower_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, emitChanged);
    connect(slowLeadDist_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, emitChanged);
    connect(slowLeadSpeed_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, emitChanged);

    // Tube tab
    connect(tubeType_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, emitChanged);
    connect(tubeRadius_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, emitChanged);
    connect(tubeLength_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, emitChanged);
    connect(wallThickness_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, emitChanged);
    connect(seamAngle_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, emitChanged);
}

void ParamsPanel::blockAndSet(QDoubleSpinBox* spin, double value) {
    spin->blockSignals(true);
    spin->setValue(value);
    spin->blockSignals(false);
}

void ParamsPanel::setDocument(const TubeDocument& doc) {
    updating_ = true;

    // Cutting tab
    blockAndSet(feedrate_, doc.params.cutting.feedrate);
    blockAndSet(power_, doc.params.cutting.power);
    blockAndSet(frequency_, doc.params.cutting.frequency);
    blockAndSet(kerfWidth_, doc.params.kerf.width);
    leadInType_->blockSignals(true);
    leadInType_->setCurrentIndex(static_cast<int>(doc.params.leadInOut.leadInType));
    leadInType_->blockSignals(false);
    blockAndSet(leadInLength_, doc.params.leadInOut.leadInLength);
    cutSide_->blockSignals(true);
    cutSide_->setCurrentIndex(static_cast<int>(doc.params.leadInOut.cutSide));
    cutSide_->blockSignals(false);
    blockAndSet(overcut_, doc.params.leadInOut.overcut);

    // Process tab
    optimizeTravel_->blockSignals(true);
    optimizeTravel_->setChecked(doc.params.ordering.optimizeTravel);
    optimizeTravel_->blockSignals(false);
    thermalAware_->blockSignals(true);
    thermalAware_->setChecked(doc.params.ordering.thermalAware);
    thermalAware_->blockSignals(false);
    blockAndSet(thermalMinDist_, doc.params.ordering.thermalMinDist);
    blockAndSet(pierceDwell_, doc.params.cutting.pierceTime);
    blockAndSet(piercePower_, doc.params.cutting.piercePower);

    // Tube tab
    tubeType_->blockSignals(true);
    tubeType_->setCurrentIndex(doc.profile.isRound() ? 0 : 1);
    tubeType_->blockSignals(false);
    blockAndSet(tubeRadius_, doc.profile.outerRadius);
    blockAndSet(tubeLength_, doc.profile.length);
    blockAndSet(wallThickness_, doc.profile.wallThickness);
    blockAndSet(seamAngle_, doc.seamAngle);

    updating_ = false;
}

void ParamsPanel::showFeatureParams(int featureId) {
    currentFeatureId_ = featureId;
    featureLabel_->setText(QString("Feature #%1").arg(featureId));
    tabs_->setCurrentIndex(0);
}

void ParamsPanel::clearFeatureParams() {
    currentFeatureId_ = -1;
    featureLabel_->setText("No feature selected");
}

ProcessParams ParamsPanel::getProcessParams() const {
    ProcessParams params;

    // Cutting
    params.cutting.feedrate = feedrate_->value();
    params.cutting.power = power_->value();
    params.cutting.frequency = frequency_->value();
    params.cutting.pierceTime = pierceDwell_->value();
    params.cutting.piercePower = piercePower_->value();

    // Kerf
    params.kerf.width = kerfWidth_->value();

    // Lead-in
    params.leadInOut.leadInType = static_cast<LeadInOutParams::LeadType>(leadInType_->currentIndex());
    params.leadInOut.leadInLength = leadInLength_->value();
    params.leadInOut.leadInRadius = leadInLength_->value();
    params.leadInOut.cutSide = static_cast<CutSide>(cutSide_->currentIndex());
    params.leadInOut.overcut = overcut_->value();

    // Ordering
    params.ordering.optimizeTravel = optimizeTravel_->isChecked();
    params.ordering.thermalAware = thermalAware_->isChecked();
    params.ordering.thermalMinDist = thermalMinDist_->value();

    return params;
}

TubeProfile ParamsPanel::getTubeProfile() const {
    TubeProfile profile;
    profile.type = (tubeType_->currentIndex() == 0) ? ProfileType::Round : ProfileType::Rectangular;
    profile.outerRadius = tubeRadius_->value();
    profile.length = tubeLength_->value();
    profile.wallThickness = wallThickness_->value();
    return profile;
}

} // namespace ltc
