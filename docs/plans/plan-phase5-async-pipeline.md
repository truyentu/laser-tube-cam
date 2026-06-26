# Plan: Phase 5 — Async Pipeline + Error Handling

> **For agentic workers:** Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Pipeline chạy trên worker thread, progress feedback per-stage, error surface lên UI/Log.

**Specs Reference:**
- [spec-ui-func-pipeline.md](../UI/spec-ui-func-pipeline.md) §3-6 (Progress, Stage details, Error handling)
- [spec-ui-architecture.md](../UI/spec-ui-architecture.md) §3,6 (Thread model, Error propagation)

**Architecture:** PipelineRunner chạy trên QThread riêng. DocumentController invoke qua signal → worker executes → emit stageComplete per stage → UI hiện progress. Errors trả về qua StageResult struct. LogWidget hiện log entries realtime.

**⚠ Design Notes:**
- Phase 1 có `runner_` trong DocumentController (sync). Phase này THAY THẾ bằng PipelineWorker (owns runner_). Sau phase này, DocumentController KHÔNG còn own runner_ trực tiếp.
- PipelineWorker lives trên worker thread, owns QThread + PipelineRunner.
- `doc_` vẫn owned by DocumentController (UI thread). Worker nhận pointer → đọc/ghi. Thread safety: generate() block UI interaction trong lúc pipeline chạy (disable buttons). Full lock-free pattern = future optimization.

**Depends on:** Phase 1 (DocumentController)

---

### Task 1: Create PipelineWorker (QThread wrapper)

**Files:**
- Create: `src/ui/PipelineWorker.h`
- Create: `src/ui/PipelineWorker.cpp`
- Modify: `CMakeLists.txt`

**Spec reference:** spec-ui-architecture.md §3 (Thread Model)

- [ ] **Step 1: Create PipelineWorker class**

```cpp
// src/ui/PipelineWorker.h
#pragma once

#include <QObject>
#include <QThread>
#include <core/tube_document.h>
#include <pipeline/PipelineRunner.h>

namespace ltc {

struct StageResult {
    bool success = true;
    QString errorMessage;
    QStringList warnings;
};

class PipelineWorker : public QObject {
    Q_OBJECT

public:
    explicit PipelineWorker(QObject* parent = nullptr);

public slots:
    void runPipeline(TubeDocument* doc);

signals:
    void stageStarted(int stageIndex, const QString& stageName);
    void stageComplete(int stageIndex, StageResult result);
    void pipelineComplete(bool success, QStringList allWarnings);

private:
    PipelineRunner runner_;
};

} // namespace ltc
```

- [ ] **Step 2: Implement runPipeline (execute stages, emit per-stage)**

```cpp
void PipelineWorker::runPipeline(TubeDocument* doc) {
    QStringList allWarnings;
    bool success = true;
    
    const QStringList stageNames = {
        "Import", "Recognition", "Unwrap", "Toolpath",
        "Compensation", "Ordering", "Kinematics", "PostProcess"
    };

    // Run pipeline, emit signals between stages
    // (Requires refactoring PipelineRunner to expose per-stage execution)
    emit stageStarted(0, stageNames[0]);
    // ... runner executes each stage ...
    // After each: emit stageComplete(i, result)

    emit pipelineComplete(success, allWarnings);
}
```

- [ ] **Step 3: Add to CMakeLists, build**

- [ ] **Step 4: Commit**

```
feat(ui): create PipelineWorker for threaded pipeline execution

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 2: Integrate worker thread into DocumentController

**Files:**
- Modify: `src/ui/DocumentController.h`
- Modify: `src/ui/DocumentController.cpp`

**Spec reference:** spec-ui-architecture.md §3

- [ ] **Step 1: Add QThread + PipelineWorker to controller**

```cpp
// DocumentController.h (private):
QThread* workerThread_ = nullptr;
PipelineWorker* worker_ = nullptr;
bool pipelineRunning_ = false;
```

- [ ] **Step 2: Initialize in constructor**

```cpp
DocumentController::DocumentController(QObject* parent) : QObject(parent) {
    workerThread_ = new QThread(this);
    worker_ = new PipelineWorker();
    worker_->moveToThread(workerThread_);

    connect(workerThread_, &QThread::finished, worker_, &QObject::deleteLater);
    connect(this, &DocumentController::startPipeline, worker_, &PipelineWorker::runPipeline);
    connect(worker_, &PipelineWorker::stageStarted, this, &DocumentController::onStageStarted);
    connect(worker_, &PipelineWorker::stageComplete, this, &DocumentController::onStageComplete);
    connect(worker_, &PipelineWorker::pipelineComplete, this, &DocumentController::onPipelineComplete);

    workerThread_->start();
}
```

- [ ] **Step 3: generate() dispatches to worker**

```cpp
void DocumentController::generate() {
    if (pipelineRunning_) return;  // block double-invoke
    pipelineRunning_ = true;
    emit generateStarted();
    emit startPipeline(&doc_);  // queued connection → runs on worker thread
}

void DocumentController::onPipelineComplete(bool success, QStringList warnings) {
    pipelineRunning_ = false;
    if (success) {
        setDirty(false);
        emit toolpathsChanged();
    }
    emit generateComplete(success, warnings);
}
```

- [ ] **Step 4: Build + test**

Verify: Generate no longer blocks UI (for large files).

- [ ] **Step 5: Commit**

```
feat(ui): pipeline runs on worker thread (non-blocking Generate)

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 3: Progress UI (per-stage feedback)

**Files:**
- Modify: `src/ui/MainWindow.cpp` (progress display during Generate)
- Modify: `src/ui/MainWindow.h` (add progress indicator)

**Spec reference:** spec-ui-func-pipeline.md §3 (Progress UI)

- [ ] **Step 1: Connect stageComplete → progress display**

```cpp
connect(controller_, &DocumentController::stageComplete,
    this, [this](int stage, int total, const QString& name) {
    appendLog(QString("● Stage %1/%2: %3").arg(stage+1).arg(total).arg(name));
    // Optional: progress bar
});
```

- [ ] **Step 2: Disable Generate button while running**

```cpp
connect(controller_, &DocumentController::generateStarted, this, [this]() {
    generateBtn_->setEnabled(false);
    appendLog("⚙ Generating toolpaths...");
});
connect(controller_, &DocumentController::generateComplete, this, [this](bool, const QStringList&) {
    generateBtn_->setEnabled(true);
});
```

- [ ] **Step 3: Build + test**

Test: Generate → log shows per-stage progress → button re-enables on complete.

- [ ] **Step 4: Commit**

```
feat(ui): progress feedback during pipeline (per-stage log)

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 4: Error propagation + LogWidget

**Files:**
- Create: `src/ui/LogWidget.h`
- Create: `src/ui/LogWidget.cpp`
- Modify: `src/ui/MainWindow.h/cpp` (replace QPlainTextEdit with LogWidget)
- Modify: `CMakeLists.txt`

**Spec reference:** spec-ui-architecture.md §6, spec-ui-layout-shared.md §4

- [ ] **Step 1: Create LogWidget with tabs (Log/Alarm/G-code/Console)**

```cpp
class LogWidget : public QWidget {
    Q_OBJECT
public:
    explicit LogWidget(QWidget* parent = nullptr);

    void appendLog(const QString& msg, LogLevel level = Info);
    void appendAlarm(const QString& msg);
    void setGcodePreview(const QString& gcode);

    enum LogLevel { Info, Success, Warning, Error };

private:
    QTabWidget* tabs_;
    QPlainTextEdit* logView_;
    QPlainTextEdit* alarmView_;
    QPlainTextEdit* gcodeView_;
    QPlainTextEdit* consoleView_;
};
```

- [ ] **Step 2: Color-code log entries by level**

```cpp
void LogWidget::appendLog(const QString& msg, LogLevel level) {
    QString prefix;
    QColor color;
    switch (level) {
        case Success: prefix = "✓"; color = QColor("#1a8c3a"); break;
        case Info:    prefix = "●"; color = QColor("#0891b2"); break;
        case Warning: prefix = "⚠"; color = QColor("#c8a000"); break;
        case Error:   prefix = "✗"; color = QColor("#cc2222"); break;
    }
    // Append with timestamp + color
}
```

- [ ] **Step 3: Wire pipeline errors → LogWidget**

```cpp
connect(controller_, &DocumentController::generateComplete,
    this, [this](bool success, const QStringList& warnings) {
    if (success) {
        logWidget_->appendLog("Generated successfully", LogWidget::Success);
    } else {
        logWidget_->appendLog("Generate failed", LogWidget::Error);
    }
    for (const auto& w : warnings) {
        logWidget_->appendLog(w, LogWidget::Warning);
    }
});
```

- [ ] **Step 4: Replace old logView_ in MainWindow with LogWidget**

- [ ] **Step 5: Build + test**

Test: Generate with warnings → colored entries in log. Error → red entry.

- [ ] **Step 6: Commit**

```
feat(ui): LogWidget with tabs + color-coded levels

Replaces plain text log with tabbed widget (Log/Alarm/G-code/Console).
Pipeline errors surface as red entries.

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

## Verification

- [ ] Build: `cmake --build build`
- [ ] Tests: `ctest` (96/97)
- [ ] Generate does NOT freeze UI (responsive during pipeline)
- [ ] Log shows per-stage progress
- [ ] Errors/warnings displayed with color
- [ ] Generate button disabled while running
- [ ] Double-click Generate while running → no crash (blocked)

## Files Changed Summary

| File | Action |
|------|--------|
| `src/ui/PipelineWorker.h` | CREATE |
| `src/ui/PipelineWorker.cpp` | CREATE |
| `src/ui/LogWidget.h` | CREATE |
| `src/ui/LogWidget.cpp` | CREATE |
| `src/ui/DocumentController.h` | MODIFY (thread, stageComplete) |
| `src/ui/DocumentController.cpp` | MODIFY (async generate) |
| `src/ui/MainWindow.h` | MODIFY (LogWidget, progress) |
| `src/ui/MainWindow.cpp` | MODIFY (wire progress, replace log) |
| `CMakeLists.txt` | MODIFY |
