# Plan: Phase 1 — DocumentController (Foundation)

> **For agentic workers:** Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Tạo DocumentController class làm mediator giữa UI và Core, tách logic khỏi MainWindow.

**Specs Reference:**
- [spec-ui-architecture.md](../UI/spec-ui-architecture.md) §2-4 (Target Architecture, DocumentController, Widget binding)

**Architecture:** DocumentController owns TubeDocument + PipelineRunner. MainWindow gọi controller methods thay vì trực tiếp manipulate doc_/runner_. Controller emit signals khi data thay đổi → UI widgets react. Phase này giữ pipeline synchronous (async = Phase 5).

**⚠ Design Notes:**
- `doc()` trả về `const TubeDocument&` cho read. Write CHỈ qua controller methods. Đảm bảo thread-safe khi Phase 5 thêm worker thread.
- `runner_` owned ở đây tạm thời. Phase 5 sẽ move runner sang PipelineWorker class.
- Phase 3 sẽ thay thế các spinboxes bằng ParamsPanel → onGenerate() sẽ được refactor lại. Phase 1 code = intermediate step.

**Depends on:** None (foundation phase)

---

### Task 1: Create DocumentController class (header + minimal impl)

**Files:**
- Create: `src/ui/DocumentController.h`
- Create: `src/ui/DocumentController.cpp`
- Modify: `CMakeLists.txt` (add new files)

**Spec reference:** spec-ui-architecture.md §3

- [ ] **Step 1: Create header file**

```cpp
// src/ui/DocumentController.h
#pragma once

#include <QObject>
#include <core/tube_document.h>
#include <pipeline/PipelineRunner.h>

namespace ltc {

class DocumentController : public QObject {
    Q_OBJECT

public:
    explicit DocumentController(QObject* parent = nullptr);

    // --- Document access ---
    const TubeDocument& doc() const;

    // Mutable access — CHỈ dùng trước generate() để sync params.
    // Phase 5 (async) sẽ thay bằng setParams() method riêng.
    TubeDocument& docMutable();

    // --- Pipeline commands (synchronous for now) ---
    void importStep(const QString& path);
    void importDxf(const QString& path);
    void generate();
    void exportGcode(const QString& path);

    // --- State ---
    bool isDirty() const;
    bool hasToolpaths() const;
    bool hasFeatures() const;

signals:
    // --- Pipeline feedback ---
    void importComplete(bool success, const QString& message);
    void generateStarted();
    void generateComplete(bool success, const QStringList& warnings);

    // --- Data changed ---
    void documentChanged();
    void featuresChanged();
    void toolpathsChanged();
    void dirtyStateChanged(bool dirty);

private:
    TubeDocument doc_;
    PipelineRunner runner_;
    bool dirty_ = false;

    void setDirty(bool d);
};

} // namespace ltc
```

- [ ] **Step 2: Create minimal implementation**

```cpp
// src/ui/DocumentController.cpp
#include "DocumentController.h"

namespace ltc {

DocumentController::DocumentController(QObject* parent)
    : QObject(parent) {}

TubeDocument& DocumentController::docMutable() { return doc_; }
const TubeDocument& DocumentController::doc() const { return doc_; }

bool DocumentController::isDirty() const { return dirty_; }

bool DocumentController::hasToolpaths() const {
    return !doc_.toolpaths.paths.empty();
}

bool DocumentController::hasFeatures() const {
    return !doc_.features.features.empty();
}

void DocumentController::setDirty(bool d) {
    if (dirty_ != d) {
        dirty_ = d;
        emit dirtyStateChanged(d);
    }
}

void DocumentController::importStep(const QString& /*path*/) {
    // TODO: move from MainWindow::onOpenStep in Task 2
    emit importComplete(false, "Not implemented yet");
}

void DocumentController::importDxf(const QString& /*path*/) {
    // TODO: move from MainWindow::onOpenDxf in Task 2
    emit importComplete(false, "Not implemented yet");
}

void DocumentController::generate() {
    // TODO: move from MainWindow::onGenerate in Task 3
    emit generateComplete(false, {"Not implemented yet"});
}

void DocumentController::exportGcode(const QString& /*path*/) {
    // TODO: move from MainWindow in Task 4
}

} // namespace ltc
```

- [ ] **Step 3: Add to CMakeLists.txt**

Add `src/ui/DocumentController.cpp` to the source list.

- [ ] **Step 4: Build — verify compiles**

Run: `cmake --build build`
Expected: builds without error (class exists but not yet used).

- [ ] **Step 5: Commit**

```
feat(ui): add DocumentController skeleton class

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 2: Move generate logic from MainWindow to DocumentController

**Files:**
- Modify: `src/ui/DocumentController.h` (update generate signature)
- Modify: `src/ui/DocumentController.cpp` (implement generate)
- Modify: `src/ui/MainWindow.h` (replace doc_/runner_ with controller_)
- Modify: `src/ui/MainWindow.cpp` (rewire onGenerate to use controller)

**Spec reference:** spec-ui-architecture.md §4 (Widget ↔ Controller binding)

- [ ] **Step 1: Implement generate() in DocumentController**

Move the pipeline logic from `MainWindow::onGenerate()` into `DocumentController::generate()`. The controller:
1. Calls `runner_.rebuildFrom(doc_, PipelineStage::Import)`
2. Checks results
3. Emits `generateComplete(success, warnings)`
4. Emits `toolpathsChanged()` on success
5. Sets dirty = false

```cpp
void DocumentController::generate() {
    emit generateStarted();

    // Run pipeline (synchronous for Phase 1)
    runner_.rebuildFrom(doc_, PipelineStage::Import);

    QStringList warnings;
    bool success = !doc_.toolpaths.paths.empty();

    if (success) {
        setDirty(false);
        emit toolpathsChanged();
    }

    emit generateComplete(success, warnings);
    emit documentChanged();
}
```

- [ ] **Step 2: Replace doc_/runner_ in MainWindow with controller_**

In `MainWindow.h`:
```cpp
// Remove:
TubeDocument doc_;
PipelineRunner runner_;

// Add:
DocumentController* controller_ = nullptr;
```

- [ ] **Step 3: Initialize controller in MainWindow constructor**

```cpp
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    controller_ = new DocumentController(this);
    setupUi();
    // ...
}
```

- [ ] **Step 4: Rewire onGenerate() to use controller**

```cpp
void MainWindow::onGenerate() {
    // Sync params from spinboxes to doc (same as before)
    // NOTE: Phase 3 sẽ thay thế bằng paramsPanel_->getProcessParams()
    auto& doc = controller_->docMutable();
    doc.profile.outerRadius = tubeRadius_->value();
    doc.profile.length = tubeLength_->value();
    doc.params.kerf.width = kerfWidth_->value();
    doc.params.cutting.feedrate = feedrate_->value();
    doc.params.cutting.power = power_->value();
    doc.params.leadInOut.cutSide = static_cast<CutSide>(cutSideCombo_->currentIndex());

    // Delegate to controller
    controller_->generate();
}
```

- [ ] **Step 5: Connect controller signals to UI updates**

```cpp
void MainWindow::setupUi() {
    // ... widget creation ...

    // Connect controller signals
    connect(controller_, &DocumentController::generateStarted,
            this, [this]() { appendLog("⚙ Generating..."); });

    connect(controller_, &DocumentController::generateComplete,
            this, &MainWindow::onPipelineComplete);

    connect(controller_, &DocumentController::toolpathsChanged,
            this, &MainWindow::refreshViewport);
}
```

- [ ] **Step 6: Create onPipelineComplete + refreshViewport helpers**

Extract viewport update code from current `onGenerate()` into `refreshViewport()`:

```cpp
void MainWindow::refreshViewport() {
    const auto& doc = controller_->doc();
    viewer_->clearAll();
    viewer_->displayTube(doc.profile);
    viewer_->displayFeatureBoundaries(doc.features);
    viewer_->setSeamAngle(doc.seamAngle);
    viewer_->displayToolpath(doc.toolpaths, doc.profile);
    // ... animation setup ...
}

void MainWindow::onPipelineComplete(bool success, const QStringList& warnings) {
    if (success) {
        appendLog("✓ Generated: " + QString::number(controller_->doc().features.features.size()) + " features");
        updateFeatureTree();
        updateStatus();
    } else {
        appendLog("✗ Generate failed");
    }
    for (const auto& w : warnings) appendLog("⚠ " + w);
}
```

- [ ] **Step 7: Update all references from doc_ to controller_->doc()**

Search MainWindow.cpp for `doc_.` and replace with `controller_->doc().`
(onOpenStep, onOpenDxf, onExport, updateFeatureTree, etc.)

- [ ] **Step 8: Build + test**

Run: `cmake --build build && ctest`
Expected: same behavior as before, all tests pass (96/97).

- [ ] **Step 9: Commit**

```
refactor(ui): move pipeline logic to DocumentController

MainWindow delegates generate/import to DocumentController.
Controller owns TubeDocument + PipelineRunner.
UI updates via signals (generateComplete, toolpathsChanged).

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 3: Move import logic to DocumentController

**Files:**
- Modify: `src/ui/DocumentController.cpp` (implement importStep/importDxf)
- Modify: `src/ui/MainWindow.cpp` (onOpenStep/onOpenDxf delegate to controller)

**Spec reference:** spec-ui-architecture.md §4, spec-ui-func-import.md §2

- [ ] **Step 1: Move STEP import logic to controller**

Extract the import code from `MainWindow::onOpenStep()` into `DocumentController::importStep()`:

```cpp
void DocumentController::importStep(const QString& path) {
    // Same logic as MainWindow::onOpenStep but on doc_ owned by controller
    // 1. Read STEP file
    // 2. Recognize features
    // 3. Unwrap
    // 4. Update doc_.features, doc_.profile, doc_.importedGeom

    emit importComplete(success, success ? "" : errorMsg);
    if (success) {
        emit featuresChanged();
        emit documentChanged();
        setDirty(true);  // new file loaded, needs Generate
    }
}
```

- [ ] **Step 2: Move DXF import logic to controller**

Same pattern for `importDxf()`.

- [ ] **Step 3: Rewire MainWindow::onOpenStep()**

```cpp
void MainWindow::onOpenStep() {
    QString path = QFileDialog::getOpenFileName(this, "Open STEP", "",
        "STEP files (*.step *.stp);;All (*)");
    if (path.isEmpty()) return;

    controller_->importStep(path);
}
```

- [ ] **Step 4: Connect importComplete signal**

```cpp
connect(controller_, &DocumentController::importComplete,
        this, [this](bool ok, const QString& msg) {
    if (ok) {
        appendLog("✓ Imported: " + msg);
        refreshViewport();
        updateFeatureTree();
    } else {
        appendLog("✗ Import failed: " + msg);
    }
});

connect(controller_, &DocumentController::featuresChanged,
        this, &MainWindow::updateFeatureTree);
```

- [ ] **Step 5: Build + test**

Run: `cmake --build build && ctest`
Expected: Open STEP/DXF → same behavior as before.

- [ ] **Step 6: Commit**

```
refactor(ui): move import logic to DocumentController

Import STEP/DXF now goes through controller.
Controller emits importComplete + featuresChanged.
MainWindow only handles file dialog + UI update.

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 4: Add dirty state tracking + export via controller

**Files:**
- Modify: `src/ui/DocumentController.cpp` (dirty tracking, export)
- Modify: `src/ui/MainWindow.cpp` (param changes → setDirty, export via controller)
- Modify: `src/ui/MainWindow.h` (add dirty indicator widget)

**Spec reference:** spec-ui-architecture.md §3 (dirty state), spec-ui-func-export.md §2

- [ ] **Step 1: Track dirty state when params change**

In MainWindow, connect spinbox valueChanged → controller dirty:

```cpp
// In setupParamsPanel():
connect(kerfWidth_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
        this, [this]() { controller_->setDirty(true); });
connect(feedrate_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
        this, [this]() { controller_->setDirty(true); });
connect(power_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
        this, [this]() { controller_->setDirty(true); });
// ... same for all params
```

Add public method to DocumentController:
```cpp
void DocumentController::markDirty() { setDirty(true); }
```

- [ ] **Step 2: Visual dirty indicator**

```cpp
connect(controller_, &DocumentController::dirtyStateChanged,
        this, [this](bool dirty) {
    // Show * in title or highlight Generate button
    setWindowTitle(QString("laser_asking%1").arg(dirty ? " *" : ""));
});
```

- [ ] **Step 3: Move export to controller**

```cpp
void DocumentController::exportGcode(const QString& path) {
    if (doc_.gcode.empty()) {
        emit exportComplete(false, "No G-code generated. Run Generate first.");
        return;
    }
    // Write doc_.gcode to file
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << QString::fromStdString(doc_.gcode);
        emit exportComplete(true, path);
    } else {
        emit exportComplete(false, "Cannot write file: " + path);
    }
}
```

Add signal to header:
```cpp
signals:
    void exportComplete(bool success, const QString& message);
```

- [ ] **Step 4: Rewire MainWindow::onExport()**

```cpp
void MainWindow::onExport() {
    if (controller_->isDirty()) {
        // Warn: params changed since last Generate
        appendLog("⚠ Params changed — re-generate recommended");
    }
    QString path = QFileDialog::getSaveFileName(this, "Export G-code", "",
        "G-code (*.ngc *.gcode);;All (*)");
    if (path.isEmpty()) return;
    controller_->exportGcode(path);
}
```

Connect signal:
```cpp
connect(controller_, &DocumentController::exportComplete,
        this, [this](bool ok, const QString& msg) {
    appendLog(ok ? ("✓ Exported: " + msg) : ("✗ Export failed: " + msg));
});
```

- [ ] **Step 5: Build + test full workflow**

Run: `cmake --build build && ctest`
Test manually: Open → Generate → change param → title shows * → Generate → * gone → Export

- [ ] **Step 6: Commit**

```
feat(ui): dirty state tracking + export via DocumentController

- Params change → dirty indicator (* in title)
- Generate → clears dirty
- Export delegates to controller with success/fail signal

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

## Verification (sau tất cả tasks)

- [ ] Build passes: `cmake --build build`
- [ ] Tests pass: `ctest` (96/97, recognition pre-existing fail)
- [ ] Open STEP → features detected (same as before)
- [ ] Generate → toolpaths displayed (same as before)
- [ ] Animation works (same as before)
- [ ] Change param → title shows *
- [ ] Generate → * disappears
- [ ] Export → file written
- [ ] MainWindow no longer owns doc_ or runner_ directly
- [ ] All pipeline logic goes through DocumentController

## Files Changed Summary

| File | Action |
|------|--------|
| `src/ui/DocumentController.h` | CREATE |
| `src/ui/DocumentController.cpp` | CREATE |
| `src/ui/MainWindow.h` | MODIFY (remove doc_/runner_, add controller_) |
| `src/ui/MainWindow.cpp` | MODIFY (delegate to controller, signal connections) |
| `CMakeLists.txt` | MODIFY (add new source files) |
