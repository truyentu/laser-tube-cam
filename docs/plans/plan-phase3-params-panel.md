# Plan: Phase 3 — Params Panel (Reactive)

> **For agentic workers:** Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Right panel với 3 tabs (Cutting/Process/Tube), hiển thị params per-feature khi selected, dirty tracking reactive.

**Specs Reference:**
- [spec-ui-layout-cam-mode.md](../UI/spec-ui-layout-cam-mode.md) §2 (Right Panel — Parameters)
- [spec-ui-func-toolpath-edit.md](../UI/spec-ui-func-toolpath-edit.md) (Lead-in, Comp, StartPoint params)
- [spec-ui-func-settings-process.md](../UI/spec-ui-func-settings-process.md) (Process/Global params)

**Architecture:** ParamsPanel widget với QTabWidget (3 tabs). Tab "Cutting" shows per-feature params (context từ selected feature). Tab "Process" shows global pipeline params. Tab "Tube" shows tube profile. Mỗi param change → emit paramChanged → controller marks dirty.

**Depends on:** Phase 1 (controller), Phase 2 (feature selection)

---

### Task 1: Create ParamsPanel widget with 3 tabs

**Files:**
- Create: `src/ui/ParamsPanel.h`
- Create: `src/ui/ParamsPanel.cpp`
- Modify: `CMakeLists.txt`

**Spec reference:** spec-ui-layout-cam-mode.md §2

- [ ] **Step 1: Create header**

```cpp
// src/ui/ParamsPanel.h
#pragma once

#include <QWidget>
#include <QTabWidget>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QCheckBox>
#include <QLabel>
#include <core/process_params.h>
#include <core/tube_document.h>

namespace ltc {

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
    void paramChanged(const QString& key, QVariant value);

private:
    void setupCuttingTab();
    void setupProcessTab();
    void setupTubeTab();
    void connectParamSignals();
    void blockAndSet(QDoubleSpinBox* spin, double value);

    QTabWidget* tabs_ = nullptr;

    // Cutting tab (per-feature)
    QLabel* featureLabel_ = nullptr;
    QDoubleSpinBox* feedrate_ = nullptr;
    QDoubleSpinBox* power_ = nullptr;
    QDoubleSpinBox* frequency_ = nullptr;
    QComboBox* gasType_ = nullptr;
    QComboBox* leadInType_ = nullptr;
    QComboBox* leadInSide_ = nullptr;
    QDoubleSpinBox* leadInLength_ = nullptr;
    QDoubleSpinBox* overcut_ = nullptr;
    QDoubleSpinBox* kerfWidth_ = nullptr;
    QComboBox* kerfSide_ = nullptr;
    QComboBox* startPointMode_ = nullptr;
    QCheckBox* thermalAware_ = nullptr;
    QDoubleSpinBox* cornerDist_ = nullptr;

    // Process tab (global)
    QComboBox* orderStrategy_ = nullptr;
    QCheckBox* optimizeTravel_ = nullptr;
    QCheckBox* orderThermal_ = nullptr;
    QDoubleSpinBox* thermalMinDist_ = nullptr;
    QComboBox* pierceStages_ = nullptr;
    QDoubleSpinBox* pierceDwell_ = nullptr;
    QCheckBox* cornerEnable_ = nullptr;
    QDoubleSpinBox* cornerSpeed_ = nullptr;
    QDoubleSpinBox* slowLeadDist_ = nullptr;
    QDoubleSpinBox* slowLeadSpeed_ = nullptr;

    // Tube tab
    QComboBox* tubeType_ = nullptr;
    QDoubleSpinBox* tubeRadius_ = nullptr;
    QDoubleSpinBox* tubeWidth_ = nullptr;
    QDoubleSpinBox* tubeHeight_ = nullptr;
    QDoubleSpinBox* tubeLength_ = nullptr;
    QDoubleSpinBox* wallThickness_ = nullptr;
    QDoubleSpinBox* seamAngle_ = nullptr;

    int currentFeatureId_ = -1;
    bool signalsBlocked_ = false;
};

} // namespace ltc
```

- [ ] **Step 2: Implement setupCuttingTab()**

Create QFormLayout with all cutting params (feedrate, power, frequency, gas, lead-in, kerf, start point sections). Use section labels (QLabel bold) to separate groups.

- [ ] **Step 3: Implement setupProcessTab()**

Create ordering params, pierce params, corner params, slow lead/stop params.

- [ ] **Step 4: Implement setupTubeTab()**

Create tube profile params (type, dimensions, wall, seam).

- [ ] **Step 5: Implement connectParamSignals()**

Connect every spinbox/combo valueChanged → emit paramChanged(key, value):
```cpp
connect(feedrate_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
    this, [this](double v) { emit paramChanged("cutting.feedrate", v); });
```

- [ ] **Step 6: Add to CMakeLists, build**

- [ ] **Step 7: Commit**

```
feat(ui): create ParamsPanel with Cutting/Process/Tube tabs

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 2: Integrate ParamsPanel into MainWindow

**Files:**
- Modify: `src/ui/MainWindow.h` (replace old spinboxes with ParamsPanel*)
- Modify: `src/ui/MainWindow.cpp` (replace setupParamsPanel, wire signals)

**Spec reference:** spec-ui-architecture.md §4

- [ ] **Step 1: Replace old param spinboxes with ParamsPanel**

Remove individual spinbox members (kerfWidth_, feedrate_, power_, tubeRadius_, tubeLength_, cutSideCombo_). Replace with:
```cpp
ParamsPanel* paramsPanel_ = nullptr;
```

- [ ] **Step 2: Update setupParamsPanel()**

```cpp
void MainWindow::setupParamsPanel() {
    paramsPanel_ = new ParamsPanel();
    // Add to right panel layout
}
```

- [ ] **Step 3: Wire paramChanged → controller dirty**

```cpp
connect(paramsPanel_, &ParamsPanel::paramChanged,
        this, [this](const QString& key, QVariant value) {
    controller_->markDirty();
});
```

- [ ] **Step 4: Update onGenerate to read params from panel**

```cpp
void MainWindow::onGenerate() {
    auto& doc = controller_->doc();
    doc.params = paramsPanel_->getProcessParams();
    doc.profile = paramsPanel_->getTubeProfile();
    controller_->generate();
}
```

- [ ] **Step 5: Build + test**

Verify: old workflow still works (open → set params → generate → display).

- [ ] **Step 6: Commit**

```
refactor(ui): replace individual spinboxes with ParamsPanel

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 3: Show selected feature params in Cutting tab

**Files:**
- Modify: `src/ui/ParamsPanel.cpp` (implement showFeatureParams)
- Modify: `src/ui/MainWindow.cpp` (connect featureSelected → panel)

**Spec reference:** spec-ui-layout-cam-mode.md §2 (Tab 1: Cutting per-feature)

- [ ] **Step 1: Implement showFeatureParams()**

```cpp
void ParamsPanel::showFeatureParams(int featureId) {
    currentFeatureId_ = featureId;
    // Look up feature in current document → populate fields
    // For now: show global cutting params (per-feature overrides = future)
    featureLabel_->setText(QString("Feature #%1").arg(featureId));
    tabs_->setCurrentIndex(0);  // switch to Cutting tab
}
```

- [ ] **Step 2: Wire featureSelected → showFeatureParams**

```cpp
connect(controller_, &DocumentController::featureSelected,
        paramsPanel_, &ParamsPanel::showFeatureParams);
connect(controller_, &DocumentController::featureDeselected,
        paramsPanel_, &ParamsPanel::clearFeatureParams);
```

- [ ] **Step 3: Implement clearFeatureParams()**

```cpp
void ParamsPanel::clearFeatureParams() {
    currentFeatureId_ = -1;
    featureLabel_->setText("No feature selected");
}
```

- [ ] **Step 4: Build + test**

Test: Click feature in tree → Cutting tab shows "Feature #N", params populated.

- [ ] **Step 5: Commit**

```
feat(ui): show feature params when selected in tree

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 4: Update params panel after Generate (display computed values)

**Files:**
- Modify: `src/ui/ParamsPanel.h` (add setDocument method usage)
- Modify: `src/ui/MainWindow.cpp` (call setDocument after generate)

**Spec reference:** spec-ui-func-pipeline.md §5 (Post-Generate UI Updates)

- [ ] **Step 1: Implement setDocument() to refresh all values**

```cpp
void ParamsPanel::setDocument(const TubeDocument& doc) {
    signalsBlocked_ = true;  // don't emit paramChanged during refresh

    // Cutting tab
    blockAndSet(feedrate_, doc.params.cutting.feedrate);
    blockAndSet(power_, doc.params.cutting.power);
    blockAndSet(kerfWidth_, doc.params.kerf.width);
    // ... all params

    // Tube tab
    blockAndSet(tubeRadius_, doc.profile.outerRadius);
    blockAndSet(tubeLength_, doc.profile.length);
    // ...

    signalsBlocked_ = false;
}
```

- [ ] **Step 2: Call setDocument after pipeline complete**

```cpp
void MainWindow::onPipelineComplete(bool success, const QStringList&) {
    if (success) {
        paramsPanel_->setDocument(controller_->doc());
        // ... existing viewport refresh
    }
}
```

- [ ] **Step 3: blockAndSet helper (avoid emitting signals during refresh)**

```cpp
void ParamsPanel::blockAndSet(QDoubleSpinBox* spin, double value) {
    spin->blockSignals(true);
    spin->setValue(value);
    spin->blockSignals(false);
}
```

- [ ] **Step 4: Build + test**

Test: Generate → params panel shows current values without triggering dirty.

- [ ] **Step 5: Commit**

```
feat(ui): refresh params panel after Generate (no false dirty)

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

## Verification

- [ ] Build: `cmake --build build`
- [ ] Tests: `ctest` (96/97)
- [ ] 3 tabs visible: Cutting, Process, Tube
- [ ] Cutting tab: feedrate, power, freq, gas, lead-in, kerf, start point
- [ ] Process tab: ordering, pierce, corner, slow lead
- [ ] Tube tab: type, radius/width/height, length, wall, seam
- [ ] Click feature → Cutting tab shows feature info
- [ ] Change param → window title shows * (dirty)
- [ ] Generate → * disappears, params refresh without double-dirty

## Files Changed Summary

| File | Action |
|------|--------|
| `src/ui/ParamsPanel.h` | CREATE |
| `src/ui/ParamsPanel.cpp` | CREATE |
| `src/ui/MainWindow.h` | MODIFY (replace spinboxes) |
| `src/ui/MainWindow.cpp` | MODIFY (wire panel) |
| `CMakeLists.txt` | MODIFY |
