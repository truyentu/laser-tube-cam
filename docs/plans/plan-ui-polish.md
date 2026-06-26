# Plan: UI Polish — Match Mock Design

> **For agentic workers:** Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Fix UI mismatches để laser_asking khớp với mock design (TubePro-inspired).

**Specs Reference:**
- [spec-ui-mismatch.md](../spec-ui-mismatch.md) (Full mismatch analysis)
- [spec-ui-layout.md](../UI/spec-ui-layout.md) (Target layout)
- [spec-ui-layout-machine-mode.md](../UI/spec-ui-layout-machine-mode.md) (Machine panel)

**Architecture:** Refactor existing widgets to match mock. No new core logic — purely UI styling + layout changes.

---

### Task 1: Add Menu Bar

**Files:**
- Modify: `src/ui/MainWindow.h` (add setupMenuBar)
- Modify: `src/ui/MainWindow.cpp`

- [ ] **Step 1: Create setupMenuBar() with 6 menus**

```cpp
void MainWindow::setupMenuBar() {
    auto* fileMenu = menuBar()->addMenu("&File");
    fileMenu->addAction("&Open DXF", this, &MainWindow::onOpenDxf, QKeySequence::Open);
    fileMenu->addAction("Open &STEP", this, &MainWindow::onOpenStep);
    fileMenu->addSeparator();
    fileMenu->addAction("&Export G-code", this, &MainWindow::onExport, QKeySequence("Ctrl+E"));
    fileMenu->addSeparator();
    fileMenu->addAction("E&xit", this, &QWidget::close, QKeySequence::Quit);

    auto* editMenu = menuBar()->addMenu("&Edit");
    editMenu->addAction("&Preferences...", this, [this]() {
        PreferencesDialog dlg(this);
        dlg.exec();
    });

    auto* viewMenu = menuBar()->addMenu("&View");
    // Display toggles (checkable)
    viewMenu->addAction("Fit All", this, [this]() { viewer_->fitAll(); }, QKeySequence("F3"));

    auto* toolsMenu = menuBar()->addMenu("&Tools");
    toolsMenu->addAction("&PostProcessor Settings...", this, [this]() {
        PostProcessorDialog dlg(this);
        dlg.exec();
    });

    auto* machineMenu = menuBar()->addMenu("&Machine");
    machineMenu->addAction("&Connect", this, &MainWindow::onConnectMachine);
    machineMenu->addAction("Machine &Config...", this, [this]() {
        MachineConfigDialog dlg(this);
        dlg.exec();
    });
    machineMenu->addSeparator();
    machineMenu->addAction("&Home All", this, [this]() { linuxCnc_->home(-1); });

    auto* helpMenu = menuBar()->addMenu("&Help");
    helpMenu->addAction("&About", this, [this]() {
        QMessageBox::about(this, "laser_asking",
            "Laser Tube Cutting CAM + Controller\nv0.1.0");
    });
}
```

- [ ] **Step 2: Call setupMenuBar() first in setupUi()**
- [ ] **Step 3: Build + verify**

---

### Task 2: Viewport Dark Background

**Files:**
- Modify: `src/ui/TubeViewerWidget.cpp`

- [ ] **Step 1: Change background color from GRAY85 to dark**

```cpp
// In showEvent, after view creation:
impl_->view->SetBackgroundColor(Quantity_NOC_BLACK);
// Or custom: Quantity_Color(0.1, 0.1, 0.12, Quantity_TOC_sRGB)
```

- [ ] **Step 2: Build + verify**

---

### Task 3: Rework Right Panel — Machine Mode to match mock

**Files:**
- Modify: `src/ui/MachineControlPanel.h`
- Modify: `src/ui/MachineControlPanel.cpp`

- [ ] **Step 1: Add Shutter/Aiming/Laser toggle row (tab-like)**

```cpp
// Top row: 3 exclusive toggle buttons
auto* shutterBtn = new QPushButton("Shutter");
auto* aimingBtn = new QPushButton("Aiming");
auto* laserBtn = new QPushButton("Laser");
// Toggle behavior
```

- [ ] **Step 2: Add Follow/Blow/O2 toggle row**

- [ ] **Step 3: Add Feedrate slider with % label**

```cpp
// Horizontal slider 10-200%, label shows current value
```

- [ ] **Step 4: Rework Jog pad to 3×3 grid with rotation icons**

```cpp
// 3×3 grid:
//   ↺  ▲  ↻
//   ◄ LOW  ►
//   ↺  ▼  ↻
// Center = speed toggle LOW/HIGH
```

- [ ] **Step 5: Add Focus spinbox + Step checkbox**

- [ ] **Step 6: Rework Actions to 3×3 grid**

```
Frame    | DryRun*  | ReturnZero
PtLOC    | Back     | Forward
ReturnMid| ManCenter| AutoCenter
```

- [ ] **Step 7: Rework Process to 2×2 + SampleCut**

```
▶ Start*  | ‖ Pause
▷ Continue | ■ Stop
□ SampleCut
```

- [ ] **Step 8: Build + verify**

---

### Task 4: Rework MachineStatusBar to 5-group layout

**Files:**
- Modify: `src/ui/MachineStatusBar.h`
- Modify: `src/ui/MachineStatusBar.cpp`

- [ ] **Step 1: Expand to 5 groups matching mock**

```
Current Position | Real-Time Speed | Laser | Schedule | Common Axis
X/Y/Z/B values  | Trace/X/Y/B     | Power/Ratio/Freq/Focus | Progress/Total/Done/Work | Post info
```

- [ ] **Step 2: Use monospace font, fixed column widths**
- [ ] **Step 3: Multi-row per group (4 rows × 5 columns)**
- [ ] **Step 4: Build + verify**

---

### Task 5: Add Alarm Bar

**Files:**
- Create: `src/ui/AlarmBar.h`
- Create: `src/ui/AlarmBar.cpp`
- Modify: `src/ui/MainWindow.cpp`

- [ ] **Step 1: Create AlarmBar widget**

```cpp
class AlarmBar : public QWidget {
    // Yellow background, full-width, text centered
    // Show/hide based on alarm state
    // Blinking animation (QTimer toggle visibility)
};
```

- [ ] **Step 2: Add to MainWindow above viewport**
- [ ] **Step 3: Wire machine alarms → AlarmBar::showAlarm()**
- [ ] **Step 4: Build + verify**

---

### Task 6: Toolbar Icon+Label Style + Mode Badge

**Files:**
- Modify: `src/ui/MainWindow.cpp` (toolbar styling)

- [ ] **Step 1: Set toolbar icon size + text under icon**

```cpp
toolbar->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
toolbar->setIconSize(QSize(32, 32));
```

- [ ] **Step 2: Add placeholder icons (can use QStyle standard icons)**

- [ ] **Step 3: Add Mode Badge as styled QPushButton in toolbar**

```cpp
auto* modeBadge = new QPushButton("● CAM");
modeBadge->setStyleSheet("QPushButton { background: #2196F3; color: white; "
    "border-radius: 8px; padding: 4px 12px; font-weight: bold; }");
// Click → toggle mode
```

- [ ] **Step 4: Add Tube Info Badge below toolbar**

```cpp
tubeInfoLabel_ = new QLabel("● Round ⌀60 × L200");
```

- [ ] **Step 5: Build + verify**

---

## Verification

- [ ] Menu bar visible with 6 menus
- [ ] Viewport has dark background
- [ ] Machine Mode right panel matches mock layout
- [ ] Status bar shows 5 groups with multi-row data
- [ ] Alarm bar appears yellow when alarm set
- [ ] Toolbar has icon+label style
- [ ] Mode badge colored, clickable

## Files Changed Summary

| File | Action |
|------|--------|
| `src/ui/MainWindow.h` | MODIFY (menu, badge, alarm) |
| `src/ui/MainWindow.cpp` | MODIFY (menu, toolbar style, alarm wire) |
| `src/ui/MachineControlPanel.h/cpp` | MODIFY (full rework) |
| `src/ui/MachineStatusBar.h/cpp` | MODIFY (5-group layout) |
| `src/ui/TubeViewerWidget.cpp` | MODIFY (dark BG) |
| `src/ui/AlarmBar.h/cpp` | CREATE |
| `src/ui/CMakeLists.txt` | MODIFY |
