# UI ↔ Core Architecture Spec

Mô tả cách UI layer kết nối với Core pipeline. Dựa trên code hiện tại + mockUI mới.

---

## 1. Hiện trạng (As-Is)

```
┌─ UI Layer (MainWindow) ─────────────────────────────────────┐
│                                                              │
│  onOpenStep() ──► importStage ──► doc_.importedGeom          │
│  onGenerate() ──► sync spinboxes ──► runner_.rebuildFrom()   │
│       (synchronous, blocks UI)       │                       │
│                                      ▼                       │
│  viewer_->displayTube/Toolpath ◄── doc_ (updated in-place)   │
│  animController_->setData() ◄──── doc_.machinePaths          │
│                                                              │
│  TubeDocument = flat struct, no signals, no encapsulation    │
│  PipelineRunner = void return, errors swallowed              │
│  Feature tree = display-only, click does nothing             │
│  Params = pull-on-click, no reactive binding                 │
└──────────────────────────────────────────────────────────────┘
```

**Vấn đề chính:**
- UI freeze khi Generate (sync trên main thread)
- Không có error reporting
- Feature tree không interactive
- Params dirty state không tracked

---

## 2. Target Architecture (To-Be)

```
┌─ UI Layer ───────────────────────────────────────────────────┐
│                                                              │
│  MainWindow                                                  │
│    ├── ToolbarWidget (CAM/Machine mode buttons)              │
│    ├── FeatureTreeWidget ←→ selection ←→ ViewportWidget      │
│    ├── ParamsPanel (reactive binding → dirty indicator)       │
│    ├── ViewportWidget (OCCT) ← display commands              │
│    ├── TimelineWidget / StatusBarWidget                       │
│    ├── LogWidget                                             │
│    └── MachineControlPanel (LinuxCNC)                        │
│                                                              │
├─ Controller Layer (mediator) ────────────────────────────────┤
│                                                              │
│  DocumentController                                          │
│    - Owns TubeDocument                                       │
│    - Mediates UI ↔ Core                                     │
│    - Runs pipeline on worker thread                          │
│    - Emits signals: stageComplete, error, progress           │
│    - Manages undo/redo stack                                 │
│    - Tracks dirty state                                      │
│                                                              │
├─ Core Layer (pure logic, no Qt dependency) ──────────────────┤
│                                                              │
│  TubeDocument (data container)                               │
│  PipelineRunner (stage orchestration)                        │
│  Stages: Import → Recognition → Unwrap → Toolpath →         │
│          Compensation → Ordering → Kinematics → PostProcess  │
│  LinuxCncComm (TCP communication)                            │
│                                                              │
└──────────────────────────────────────────────────────────────┘
```

---

## 3. DocumentController — Trung tâm mới

### Class Design

```cpp
class DocumentController : public QObject {
    Q_OBJECT

public:
    // --- Document access ---
    TubeDocument& doc();
    const TubeDocument& doc() const;

    // --- Pipeline commands (async) ---
    void importFile(const QString& path);      // STEP/DXF/IGS
    void generate();                            // full pipeline
    void generateFrom(PipelineStage stage);     // partial re-run
    void exportGcode(const QString& path);      // PostProcessor

    // --- Feature operations ---
    void setFeatureEnabled(int featureId, bool enabled);
    void setFeatureOrder(const std::vector<int>& order);
    void setStartPoint(int featureId, int pointIndex);

    // --- Params (with dirty tracking) ---
    void setParam(const QString& key, QVariant value);
    bool isDirty() const;                       // params changed since last Generate
    void markClean();

    // --- Undo/Redo ---
    void undo();
    void redo();
    bool canUndo() const;
    bool canRedo() const;

signals:
    // --- Pipeline feedback ---
    void importStarted();
    void importComplete(bool success, const QString& error);
    void generateStarted();
    void stageComplete(PipelineStage stage, int current, int total);
    void generateComplete(bool success, const QStringList& warnings);
    void generateFailed(const QString& error);

    // --- Data changed ---
    void documentChanged();          // anything changed in doc
    void featuresChanged();          // feature list updated
    void toolpathsChanged();         // after Generate success
    void paramsChanged();            // param value modified
    void dirtyStateChanged(bool dirty);

    // --- Selection ---
    void featureSelected(int featureId);    // from tree or viewport
    void featureDeselected();

private:
    TubeDocument doc_;
    PipelineRunner runner_;
    QThread* workerThread_;
    bool dirty_ = false;
    // Undo stack
    QUndoStack undoStack_;
};
```

### Thread Model

```
UI Thread:
  - DocumentController lives here
  - Receives signals, dispatches to widgets
  - NEVER calls pipeline directly

Worker Thread:
  - PipelineRunner::rebuildFrom() runs here
  - Emits progress via queued signals
  - On complete: emit generateComplete → UI thread updates display

Connection:
  controller.generate()
    → moveToThread(workerThread_)
    → runner_.rebuildFrom(doc_)  [on worker]
    → emit stageComplete(stage, i, total)  [queued → UI]
    → emit generateComplete(success, warnings)  [queued → UI]
    → UI: update viewer, tree, timeline
```

---

## 4. Widget ↔ Controller Binding

### MainWindow connects

```cpp
void MainWindow::setupConnections() {
    // Pipeline
    connect(generateBtn_, &QPushButton::clicked,
            controller_, &DocumentController::generate);
    connect(controller_, &DocumentController::generateStarted,
            this, &MainWindow::onPipelineStarted);
    connect(controller_, &DocumentController::stageComplete,
            this, &MainWindow::onStageProgress);
    connect(controller_, &DocumentController::generateComplete,
            this, &MainWindow::onPipelineComplete);

    // Feature tree ↔ selection
    connect(featureTree_, &FeatureTreeWidget::featureClicked,
            controller_, &DocumentController::featureSelected);
    connect(controller_, &DocumentController::featureSelected,
            viewer_, &TubeViewerWidget::highlightFeature);
    connect(controller_, &DocumentController::featureSelected,
            paramsPanel_, &ParamsPanel::showFeatureParams);

    // Params → dirty
    connect(paramsPanel_, &ParamsPanel::paramChanged,
            controller_, &DocumentController::setParam);
    connect(controller_, &DocumentController::dirtyStateChanged,
            generateBtn_, &QPushButton::setHighlighted);

    // Viewport click → selection
    connect(viewer_, &TubeViewerWidget::featureClicked,
            controller_, &DocumentController::featureSelected);
    connect(viewer_, &TubeViewerWidget::startPointMoved,
            controller_, &DocumentController::setStartPoint);
}
```

### Data flow per action

| User Action | UI Widget | Controller Method | Core Effect | UI Update Signal |
|-------------|-----------|-------------------|-------------|------------------|
| Click Generate | Toolbar btn | generate() | Pipeline runs (worker) | generateComplete → refresh viewer |
| Click feature tree | FeatureTree | featureSelected(id) | Set selection state | featureSelected → highlight viewport + show params |
| Change feedrate | ParamsPanel | setParam("feedrate", 2000) | doc_.params.cutting.feedrate = 2000 | dirtyStateChanged(true) |
| Click Export | Toolbar btn | exportGcode(path) | PostProcessor runs | Log: "exported" |
| Drag reorder | FeatureTree | setFeatureOrder(ids) | doc_.features reorder | featuresChanged → re-render sequence numbers |
| Click Start (Machine) | MachinePanel | — (via LinuxCncComm) | send open + run | statusUpdated signals |

---

## 5. Viewer Interface (đã implement, cần mở rộng)

### Hiện có

```cpp
class TubeViewerWidget {
    void displayTube(const TubeProfile&);
    void displayFeatureBoundaries(const FeatureList&);
    void displayToolpath(const ToolpathSet&, const TubeProfile&);
    void setSeamAngle(double deg);
    void updateFrame(double x, double a, bool laserOn);  // animation
    void createLaserMarker(double radius, double standoff);
    void clearAll();
};
```

### Cần thêm

```cpp
class TubeViewerWidget {
    // Selection
    void highlightFeature(int featureId);       // glow/bright selected feature
    void clearHighlight();
    void showStartPoint(int featureId, int pointIdx);  // cyan marker

    // Display toggles
    void setDisplayOption(DisplayOption opt, bool visible);
    // DisplayOption: Boundaries, Toolpath, Travel, StartPoints,
    //               Arrows, SequenceNumbers, Normals, Cone

    // Click interaction
    signal featureClicked(int featureId);        // user clicked on feature
    signal pointClicked(int featureId, int pointIdx);  // clicked on contour
    signal startPointMoved(int featureId, int newIdx); // drag start point
};
```

---

## 6. Error Propagation

### Hiện tại: errors nuốt im lặng

### Target: mỗi stage trả Result

```cpp
struct StageResult {
    bool success;
    QString errorMessage;
    QStringList warnings;
};

// PipelineRunner reports per-stage:
signal stageComplete(PipelineStage stage, StageResult result);
```

### Error display

```
Stage fails → generateFailed signal
  → UI: Log error (red)
  → UI: Show notification toast
  → UI: Highlight failed stage in progress indicator
  → UI: Keep previous valid data (don't clear viewport)
```

---

## 7. Machine Mode — Separate Data Path

```
┌─ UI ──────────────────────────────────────────────────────┐
│ MachineControlPanel → signals → LinuxCncComm (QThread)    │
│ StatusBarWidget ← statusUpdated ← LinuxCncComm            │
│ ViewportWidget ← positionUpdated ← LinuxCncComm           │
└───────────────────────────────────────────────────────────┘

Machine Mode KHÔNG chạy qua DocumentController.
LinuxCncComm là standalone — kết nối trực tiếp từ MachineControlPanel.
Viewport nhận position update để di chuyển cone marker (giống animation).
```

### Connection wiring (Machine Mode)

```cpp
void MainWindow::setupMachineConnections() {
    // Control buttons → comm
    connect(startBtn_, &QPushButton::clicked, [this](){
        linuxCnc_->loadProgram(lastExportPath_);
        linuxCnc_->runProgram();
    });
    connect(pauseBtn_, &QPushButton::clicked, linuxCnc_, &LinuxCncComm::pause);
    connect(stopBtn_, &QPushButton::clicked, linuxCnc_, &LinuxCncComm::stop);

    // Jog buttons → comm
    connect(jogXPlus_, &QPushButton::pressed, [this](){
        linuxCnc_->jog(0, jogSpeed_);
    });
    connect(jogXPlus_, &QPushButton::released, [this](){
        linuxCnc_->jogStop(0);
    });

    // Status ← comm
    connect(linuxCnc_, &LinuxCncComm::statusUpdated,
            statusBar_, &MachineStatusBar::updateStatus);
    connect(linuxCnc_, &LinuxCncComm::statusUpdated,
            viewer_, &TubeViewerWidget::updateMachinePosition);
}
```

---

## 8. File Structure (target)

```
src/
├── core/                    # Pure logic, no Qt
│   ├── TubeDocument.h
│   ├── types.h, process_params.h, cut_feature.h
│   └── tolerances.h
├── pipeline/
│   ├── PipelineRunner.h/cpp
│   └── stages: Import, Recognition, Unwrap, Toolpath,
│               Compensation, Ordering, Kinematics, PostProcess
├── geometry/                # OCCT wrapper
│   ├── api/ (interfaces)
│   └── occt/ (implementation)
├── machine/                 # LinuxCNC communication
│   ├── LinuxCncComm.h/cpp
│   └── MachineStatus.h
├── ui/                      # Qt6 widgets
│   ├── MainWindow.h/cpp     # Layout + wiring
│   ├── DocumentController.h/cpp  # ← NEW: mediator
│   ├── FeatureTreeWidget.h/cpp
│   ├── ParamsPanel.h/cpp
│   ├── TubeViewerWidget.h/cpp
│   ├── TimelineWidget.h/cpp
│   ├── MachineStatusBar.h/cpp    # ← NEW
│   ├── MachineControlPanel.h/cpp # ← NEW
│   ├── LogWidget.h/cpp           # ← NEW
│   └── AnimationController.h/cpp
└── tests/
```

---

## 9. Migration Path (từ hiện tại → target)

### Phase 1: DocumentController (minimal)
- Tạo DocumentController, wrap TubeDocument + PipelineRunner
- Move generate logic từ MainWindow::onGenerate() → controller
- Thêm signals (generateComplete, generateFailed)
- Pipeline vẫn sync trước (refactor threading sau)

### Phase 2: Feature Selection
- Wire featureTree clicked → controller → viewer highlight
- Wire viewport click → controller → tree selection
- ParamsPanel shows selected feature params

### Phase 3: Async Pipeline
- Move PipelineRunner sang QThread
- Thêm progress signals per-stage
- UI hiện progress bar trong Generate

### Phase 4: Error Propagation
- PipelineRunner trả StageResult per stage
- Controller emit warnings/errors → LogWidget

### Phase 5: Machine Mode Wiring
- Tạo LinuxCncComm class
- Tạo MachineControlPanel + MachineStatusBar
- Wire signals cho jog/start/stop/status

### Phase 6: Dirty State + Undo
- Track param changes → dirty indicator
- QUndoStack cho feature operations

---

## 10. Conventions

| Convention | Rule |
|-----------|------|
| Core layer | KHÔNG include Qt headers (ngoại trừ QtCore nếu cần QString) |
| Signal naming | past-tense verb: `generated`, `imported`, `featureSelected` |
| Thread safety | Controller methods callable từ UI thread only. Worker signals queued. |
| Error | Mọi stage failure PHẢI surface lên UI (no silent swallow) |
| Params | Write qua controller.setParam() → emit dirtyStateChanged |
| Display update | ONLY sau signal từ controller (không gọi viewer trực tiếp từ onGenerate) |

---

## 11. Cross-Platform Strategy: Develop Windows → Deploy Linux

### Deployment Model

```
┌─ Development (Windows) ──────────────────────────────────┐
│                                                           │
│  laser_asking (Qt6 + CMake + OCCT)                        │
│  - Code, debug, test pipeline (MSVC/MinGW)               │
│  - CAM mode: 100% offline, không cần LinuxCNC            │
│  - Machine mode: test với LinuxCNC sim trong VM           │
│                                                           │
└────────────────── git push (same codebase) ──────────────┘
                          │
                          ▼
┌─ Production (Linux — single machine) ────────────────────┐
│                                                           │
│  laser_asking (Qt6 native)  ← localhost:5007 →  LinuxCNC │
│  Full UI + CAM + Machine control     RT kernel + HAL     │
│                                                           │
│  OS: Debian 12 + PREEMPT_RT                              │
│  Hardware: Mesa card → Motors + Laser                     │
└───────────────────────────────────────────────────────────┘
```

### Connection theo giai đoạn

| Giai đoạn | OS | LinuxCNC | Connection |
|-----------|----|---------:|------------|
| Develop CAM | Windows | Không cần | Offline mode |
| Test comm | Windows | VM (LinuxCNC sim) | TCP → VM IP |
| Integration | Linux | Sim trên cùng PC | localhost:5007 |
| Production | Linux | Real hardware | localhost:5007 |

**Code KHÔNG thay đổi giữa giai đoạn** — chỉ đổi IP trong config.

### Cross-platform Code Rules

**PHẢI dùng:**

| Thay vì | Dùng | Lý do |
|---------|------|-------|
| `windows.h` | Qt equivalents | Cross-platform |
| `\\` hardcode paths | `/` hoặc `QDir` | Qt auto-convert |
| WinAPI `CreateProcess` | `QProcess` | Cross-platform |
| Windows registry | `QSettings` (INI format) | Portable |
| `wchar_t*` / `LPWSTR` | `QString` | Unicode cross-platform |
| MSVC pragmas | CMake compiler flags | Build system handles |
| Absolute paths | `QStandardPaths` | OS-aware config dirs |

**Config paths:**

```
Windows: C:\Users\<user>\AppData\Local\laser_asking\
Linux:   ~/.config/laser_asking/

Qt6 auto-resolve: QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)
```

### Config khác biệt (settings file only, không phải code)

```json
// Windows dev: connect VM
{
  "connection": { "ip": "192.168.56.101", "port": 5007 },
  "fileTransfer": { "method": "scp", "remotePath": "/home/cnc/programs" }
}

// Linux production: localhost
{
  "connection": { "ip": "127.0.0.1", "port": 5007 },
  "fileTransfer": { "method": "local", "localPath": "/home/cnc/programs" }
}
```

### CMake cross-platform

```cmake
cmake_minimum_required(VERSION 3.20)
project(laser_asking LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)

find_package(Qt6 REQUIRED COMPONENTS Widgets Core Network OpenGLWidgets)
find_package(OpenCASCADE REQUIRED)

# Platform-specific (minimal)
if(UNIX AND NOT APPLE)
    # Linux-specific: optional LinuxCNC dev headers nếu cần NML direct
    # find_package(LinuxCNC)  # NOT needed — dùng TCP
endif()

# Không cần #ifdef WIN32 trong source code
# Qt6 abstracts tất cả OS differences
```

### Development Workflow

```
Daily (Windows):
  1. Code + build (MSVC hoặc MinGW)
  2. Test CAM pipeline offline
  3. Test UI (all widgets)
  4. ctest (unit tests)

Weekly (Linux VM verify):
  5. git pull → cmake → make (verify cross-compile)
  6. Connect LinuxCNC sim (localhost:5007)
  7. Fix platform issues ngay (nếu có)

Pre-release (target Linux machine):
  8. Build release trên Debian 12
  9. Full integration test với hardware
  10. Package: AppImage hoặc .deb
```

### Linux Production Setup (1 lần)

```bash
# LinuxCNC machine setup
sudo apt install linuxcnc-uspace
sudo apt install qt6-base-dev libqt6opengl6-dev libocct-*-dev

# Enable linuxcncrsh trong INI
# [DISPLAY] hoặc [APPLICATIONS]:
#   linuxcncrsh -p 5007 &

# Build laser_asking
git clone <repo> /home/cnc/laser_asking
cd /home/cnc/laser_asking && mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# Auto-start (optional)
# Add to ~/.config/autostart/ hoặc systemd service
```

### File Transfer Strategy (G-code → LinuxCNC)

| Method | Khi nào | Config |
|--------|---------|--------|
| **Local** (same machine) | Production Linux | `localPath: /home/cnc/programs` |
| **SCP** (remote) | Windows dev → VM | `ssh user@ip:/path` |
| **Shared folder** (Samba/NFS) | Multi-machine setup | Mount point |

Khi chạy trên cùng machine (production): file transfer = just write to local path. Không cần network copy.
