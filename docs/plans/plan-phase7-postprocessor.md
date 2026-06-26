# Plan: Phase 7 — PostProcessor + Export

> **For agentic workers:** Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** CLPoints → G-code file (.ngc) cho LinuxCNC, với pierce sequences, corner slow-down, slow lead/stop, micro-joint gaps, cooling points.

**Specs Reference:**
- [spec-ui-func-export.md](../UI/spec-ui-func-export.md) §2-14 (G-code structure, pierce, corner, ramp, gas, axis mapping)

**Architecture:** PostProcessor class nhận ordered ToolpathSet + ProcessParams → output G-code string. Export dialog cho user chọn path + options. G-code preview tab trong LogWidget.

**Depends on:** Phase 1 (pipeline output), Phase 5 (LogWidget for G-code preview tab — Task 3 only)

**⚠ Design Notes:**
- Tasks 1-2 independent, có thể chạy trước Phase 5.
- Task 3 (G-code preview) cần LogWidget từ Phase 5. Nếu Phase 5 chưa xong → dùng QPlainTextEdit tạm.
- Task 4 (corner/MJ/cooling): Micro-joint + Cooling point data CHƯA tồn tại trong CLPoint hiện tại. Cần thêm PointType (MicroJointStart, MicroJointEnd, CoolingPoint) hoặc metadata vector. Task 4 sẽ thêm types này vào core trước khi implement PostProcessor logic.

---

### Task 1: Create PostProcessor class

**Files:**
- Create: `src/pipeline/PostProcessor.h`
- Create: `src/pipeline/PostProcessor.cpp`
- Modify: `CMakeLists.txt`

**Spec reference:** spec-ui-func-export.md §3-4

- [ ] **Step 1: Define PostProcessorConfig**

```cpp
// src/pipeline/PostProcessor.h
#pragma once
#include <string>
#include <vector>
#include <core/types.h>
#include <core/process_params.h>

namespace ltc {

struct PostProcessorConfig {
    // Axis letters
    char axialAxis = 'X';
    char rotaryAxis = 'A';
    char heightAxis = 'Z';
    char feedAxis = 'Y';

    // Laser M-codes
    std::string laserOn = "M3";
    std::string laserOff = "M5";
    int sValueMax = 1000;

    // Gas M-codes
    std::string gas1On = "M7";   // O2
    std::string gas2On = "M8";   // Air
    std::string gasOff = "M9";

    // Z heights
    double cuttingHeight = 1.0;
    double pierceHeight = 5.0;
    double safeHeight = 20.0;
    double rapidHeight = 10.0;

    // Program structure
    bool includeComments = true;
    bool includeLineNumbers = true;
    int lineNumberStep = 10;
    std::string programEnd = "M2";
    bool returnToOrigin = true;

    // Format
    int decimals = 3;
};

class PostProcessor {
public:
    PostProcessor();

    void setConfig(const PostProcessorConfig& cfg);

    std::string process(const ToolpathSet& paths,
                        const FeatureList& features,
                        const ProcessParams& params,
                        const TubeProfile& profile);

private:
    std::string header(const TubeProfile& profile, const FeatureList& features);
    std::string footer();
    std::string processFeature(const Toolpath& path, const CutFeature& feature,
                               const ProcessParams& params, const TubeProfile& profile);
    std::string pierceSequence(const ProcessParams& params);
    std::string slowLead(const std::vector<CLPoint>& points, int startIdx,
                         const ProcessParams& params);
    std::string slowStop(const std::vector<CLPoint>& points, int endIdx,
                         const ProcessParams& params);
    std::string cornerProcess(const CLPoint& prev, const CLPoint& curr,
                              const CLPoint& next, const ProcessParams& params);
    std::string formatCoord(double x, double a);
    std::string formatLine(const std::string& gcode);
    int sValue(double powerPercent);

    PostProcessorConfig cfg_;
    int lineNumber_ = 0;
};

} // namespace ltc
```

- [ ] **Step 2: Implement process() main loop**

```cpp
std::string PostProcessor::process(const ToolpathSet& paths,
                                    const FeatureList& features,
                                    const ProcessParams& params,
                                    const TubeProfile& profile) {
    lineNumber_ = 0;
    std::string out;
    out += header(profile, features);
    out += formatLine("G90 G21 G94");  // absolute, metric, feed/min
    out += formatLine(cfg_.laserOff);
    out += formatLine("G0 " + std::string(1, cfg_.axialAxis) + "0 "
                      + std::string(1, cfg_.rotaryAxis) + "0");

    for (const auto& path : paths.paths) {
        const CutFeature* feat = features.findById(path.featureId);
        if (!feat) continue;
        out += processFeature(path, *feat, params, profile);
    }

    out += footer();
    return out;
}
```

- [ ] **Step 3: Implement processFeature (per-feature G-code block)**

For each feature: rapid → pierce → slow lead → cut points → slow stop → laser off.

- [ ] **Step 4: Implement pierceSequence (1/2/3 stage)**

Generate G-code for pierce based on params.pierce.stages.

- [ ] **Step 5: Implement slowLead/slowStop (feedrate ramp)**

Subdivide first/last N mm into ramp points with interpolated feedrate.

- [ ] **Step 6: Build + unit test**

Test: create simple ToolpathSet → process() → verify G-code output contains expected structure.

- [ ] **Step 7: Commit**

```
feat(pipeline): PostProcessor — CLPoints to G-code for LinuxCNC

Pierce sequences, slow lead/stop, axis mapping, configurable M-codes.

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 2: Integrate PostProcessor into pipeline

**Files:**
- Modify: `src/pipeline/PipelineRunner.h/cpp` (add PostProcess stage call)
- Modify: `src/ui/DocumentController.cpp` (exportGcode uses PostProcessor)

**Spec reference:** spec-ui-func-export.md §2

- [ ] **Step 1: Add PostProcessor to pipeline stage 7 (PostProcess)**

In PipelineRunner, after Kinematics stage:
```cpp
PostProcessor pp;
pp.setConfig(doc.postConfig);
doc.gcode = pp.process(doc.toolpaths, doc.features, doc.params, doc.profile);
```

- [ ] **Step 2: Update DocumentController::exportGcode()**

```cpp
void DocumentController::exportGcode(const QString& path) {
    if (doc_.gcode.empty()) {
        // Auto-generate if not yet done
        generate();  // or just PostProcess stage
    }
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        file.write(QByteArray::fromStdString(doc_.gcode));
        emit exportComplete(true, path);
    } else {
        emit exportComplete(false, "Cannot write: " + path);
    }
}
```

- [ ] **Step 3: Build + test end-to-end**

Open STEP → Generate → Export → verify .ngc file valid.

- [ ] **Step 4: Commit**

```
feat(pipeline): integrate PostProcessor into pipeline stage 7

Generate now produces G-code. Export writes .ngc file.

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 3: Export dialog + G-code preview

**Files:**
- Modify: `src/ui/MainWindow.cpp` (export dialog with options)
- Modify: `src/ui/LogWidget.cpp` (G-code tab shows preview)

**Spec reference:** spec-ui-func-export.md §2, §13

- [ ] **Step 1: Enhanced export dialog**

```cpp
void MainWindow::onExport() {
    // Show dialog with options (target, comments, line numbers)
    QString path = QFileDialog::getSaveFileName(this, "Export G-code",
        lastExportPath_, "G-code (*.ngc);;All (*)");
    if (path.isEmpty()) return;
    lastExportPath_ = path;
    controller_->exportGcode(path);
}
```

- [ ] **Step 2: Show G-code in preview tab after export**

```cpp
connect(controller_, &DocumentController::exportComplete,
    this, [this](bool ok, const QString& path) {
    if (ok) {
        logWidget_->setGcodePreview(
            QString::fromStdString(controller_->doc().gcode));
        logWidget_->appendLog("✓ Exported: " + path, LogWidget::Success);
    }
});
```

- [ ] **Step 3: Build + test**

Test: Export → G-code tab shows syntax-highlighted preview.

- [ ] **Step 4: Commit**

```
feat(ui): export dialog + G-code preview in Log panel

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 4: Corner detection + micro-joint + cooling in PostProcessor

**Files:**
- Modify: `src/pipeline/PostProcessor.cpp`
- Create: `tests/test_postprocessor.cpp`

**Spec reference:** spec-ui-func-export.md §7-9

- [ ] **Step 1: Implement corner detection + slow-down**

Detect angle between consecutive segments. If < threshold → insert reduced F/S.

- [ ] **Step 2: Implement micro-joint G-code**

At MJ positions: M5 → G1 (traverse, no laser) → M3 → continue.

- [ ] **Step 3: Implement cooling point G-code**

At CP positions: M5 → G4 P{dwell} → M3 → continue.

- [ ] **Step 4: Write unit tests**

```cpp
TEST(PostProcessor, PierceSequence1Stage) { ... }
TEST(PostProcessor, SlowLeadRamp) { ... }
TEST(PostProcessor, CornerSlowDown) { ... }
TEST(PostProcessor, MicroJointGap) { ... }
TEST(PostProcessor, CoolingPointDwell) { ... }
```

- [ ] **Step 5: Build + run tests**

- [ ] **Step 6: Commit**

```
feat(pipeline): PostProcessor corner/microjoint/cooling support + tests

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

## Verification

- [ ] Build: `cmake --build build`
- [ ] Tests: `ctest` (all pass including new PostProcessor tests)
- [ ] Open → Generate → Export → .ngc file contains valid G-code
- [ ] G-code has: header comments, pierce sequence, slow lead/stop, M3/M5
- [ ] G-code preview visible in Log panel G-code tab
- [ ] Corner slow-down present when angle < threshold
- [ ] Micro-joint → M5 gap in output
- [ ] Cooling point → G4 dwell in output

## Files Changed Summary

| File | Action |
|------|--------|
| `src/pipeline/PostProcessor.h` | CREATE |
| `src/pipeline/PostProcessor.cpp` | CREATE |
| `src/pipeline/PipelineRunner.cpp` | MODIFY |
| `src/ui/DocumentController.cpp` | MODIFY |
| `src/ui/MainWindow.cpp` | MODIFY |
| `src/ui/LogWidget.cpp` | MODIFY |
| `tests/test_postprocessor.cpp` | CREATE |
| `CMakeLists.txt` | MODIFY |
