# Spec: CAM Mode UI Restructure — TubeKit-Inspired

**Date:** 2026-06-29
**Reference:** docs/tubekit/01-ui-structure.md, docs/tubekit/mockup-cam-ui.html
**Goal:** Refactor CAM mode layout để match TubeKit style 100%

---

## 1. Current State vs Target

### Current laser_asking CAM mode:
```
┌──────────────────────────────────────────────────┐
│ [Flat toolbar: Open|Generate|Export|Tube|Bounds|Laser] │
├─────────────┬────────────────────────┬───────────┤
│ FeatureTree │   3D Viewport          │ Params    │
│ (dock left) │                        │ Panel     │
│             │                        │ (dock rt) │
├─────────────┴────────────────────────┴───────────┤
│ [Log Widget — 4 tabs: Log|Alarm|G-code|Console]  │
├──────────────────────────────────────────────────┤
│ [Status bar]                                      │
└──────────────────────────────────────────────────┘
```

### Target (TubeKit-inspired):
```
┌──────────────────────────────────────────────────────────┐
│ [Ribbon Toolbar — grouped: View|Part Correction|         │
│  Graphic Process|Special|Nest|Sort|File]                 │
├───────────┬──────────────────────────────────┬───────────┤
│ Parts     │   3D Viewport (dark)             │ Layer     │
│ List      │   - green cut paths              │ Panel     │
│ (260px)   │   - cyan lead-in                 │ (32px)    │
│           │   - feature numbers              │ [colors]  │
├───────────┴──────────────────────────────────┴───────────┤
│ [Nesting Results table | Log | G-code] — tabbed          │
├──────────────────────────────────────────────────────────┤
│ [Status: Select▼ | Sort▼ | □Hide | stats]               │
└──────────────────────────────────────────────────────────┘
```

---

## 2. Changes Required

### 2.1 Toolbar — Flat → Ribbon Grouped

**Remove:** Current QToolBar with 7 icon+text buttons

**Replace with:** New QToolBar (ribbon style) with grouped QToolButton sections:

| Group | Buttons (large 32×32) | Buttons (small text) |
|-------|-----------------------|----------------------|
| View | Select, Display, View, Measure | — |
| Part Correction | Section▼, Curve▼, Anti-collision▼, 2D edit | — |
| Graphic Process | — | 3 rows: StartPt/Lead/Reverse/Flycut/Merge + Comp/Inner-Outer/Micro/Move + InnerCont/Overcut/Cutoff/Bridge/⚙Settings |
| Special | Intersect▼, Weld Comp, Clear▼ | — |
| Nest | Nest (large) | — |
| Sort | — | Sort▼, Simulate |
| File | Export (large), Generate | Report▼ |

**Implementation:** QToolBar + custom QWidget per group (QVBoxLayout: buttons top + label bottom, separated by QFrame lines)

### 2.1.1 Amendment: Feature Selection Model

**Parts List (left panel)** = select which PART to display in viewport (multi-part workflow)
**Individual features** = click directly in 3D viewport (existing featureClicked signal)

Workflow:
1. Parts List: double-click Part-2 → viewport switches to show Part-2
2. Viewport: click a hole → feature highlights → can set lead-in, start point, layer for THAT feature
3. Ribbon operations (Lead, Comp, Micro-joint) apply to SELECTED features in viewport

### 2.1.2 Amendment: Process Settings Location

**ParamsPanel không xóa hoàn toàn** — nội dung được phân tán:

| Parameter | New location |
|-----------|-------------|
| Tube profile (type, ø, length, wall) | Import dialog (auto-detected) |
| Kerf width | Process Settings dialog (⚙ button in Graphic Process group) |
| Feedrate | Process Settings dialog OR per-layer (Layer editor) |
| Lead-in length/type | Lead-in dialog (Lead ▼ button) |
| Power/speed/gas | Layer editor (double-click layer swatch) |

**Process Settings dialog** (⚙ button):
```
┌─────────────────────────────────────┐
│ Process Settings                     │
├─────────────────────────────────────┤
│ ── Tube Profile (read-only) ──       │
│ Type: Round ø60 × L500, Wall 3.0mm  │
│                                      │
│ ── Global Parameters ──              │
│ Kerf width:    [0.15] mm            │
│ Default speed: [3000] mm/min        │
│ Overcut:       [2.0] mm             │
│ Pierce time:   [100] ms             │
│                                      │
│ ── Auto-generate ──                  │
│ ☑ Auto-generate on import           │
│ ☑ Auto lead-in (3mm line)           │
│                                      │
│              [Cancel] [Apply]        │
└─────────────────────────────────────┘
```

### 2.2 Left Panel — FeatureTree → PartsListWidget

**Remove:** FeatureTreeWidget (dock left)

**Replace with:** New `PartsListWidget` (QDockWidget, 260px width):

**State A (empty):** 7 add-method buttons (full-width, icon+text)
**State B (has parts):** Thumbnail list + quantity + 3 quick-add buttons at bottom

**Structure:**
```cpp
class PartsListWidget : public QDockWidget {
    // Top toolbar: [+][-][⬡][📋][🗑][🎨]
    // Content: QListWidget or custom QScrollArea
    //   - Each item: thumbnail + name + description + qty spinbox
    // Bottom: 3 quick-add buttons (Add from file, Draw, Quick create)
    // OR: 7 full-width buttons when empty
};
```

### 2.3 Right Panel — ParamsPanel → LayerPanelWidget

**Remove:** ParamsPanel (dock right, wide)

**Replace with:** New `LayerPanelWidget` (QDockWidget, 32px width):

**Structure:**
```cpp
class LayerPanelWidget : public QDockWidget {
    // Close button (×)
    // 10 color swatches (QToolButton, 18×18, colored background)
    // Settings button (⚙) at bottom
    // Double-click swatch → LayerEditorDialog
};
```

**ParamsPanel không xóa** — chuyển thành dialog hoặc tab trong bottom panel khi cần edit params.

### 2.4 Bottom Panel — LogWidget → NestingResultsWidget (tabbed)

**Modify:** Keep LogWidget nhưng restructure thành tabbed:

**Tab 1: Nesting Results** (default active)
- QTableWidget: ☐ | Name | Count | Parts | Total Length | Remnant | Utilization% | Lock

**Tab 2: Log** (existing log content)

**Tab 3: G-code Preview** (existing G-code tab)

### 2.5 Status Bar — Enhance

**Current:** Simple QLabel status text

**Target:** QStatusBar with:
- Select mode dropdown
- Sort mode dropdown  
- "Hide nested parts" checkbox
- Right-aligned: Parts count | Total qty | Tubes needed

---

## 3. File Changes

### New Files:
| File | Purpose |
|------|---------|
| `src/ui/PartsListWidget.h/.cpp` | Left panel — parts thumbnail list |
| `src/ui/LayerPanelWidget.h/.cpp` | Right panel — 10 color layer swatches |
| `src/ui/NestingResultsWidget.h/.cpp` | Bottom table for nesting results |
| `src/ui/RibbonToolbar.h/.cpp` | Grouped ribbon-style toolbar builder |

### Modified Files:
| File | Changes |
|------|---------|
| `src/ui/MainWindow.h` | Replace dock pointers, add new widgets |
| `src/ui/MainWindow.cpp` | Restructure setupUi(), new toolbar, new docks |
| `src/ui/LogWidget.h/.cpp` | Move into tab of bottom panel (minor) |

### Keep (no change):
| File | Reason |
|------|--------|
| `src/ui/TubeViewerWidget.h/.cpp` | 3D viewport stays center |
| `src/ui/DocumentController.h/.cpp` | Logic unchanged |
| `src/ui/LinuxCncComm.h/.cpp` | Machine mode unchanged |
| `src/ui/MachineControlPanel.h/.cpp` | Machine mode unchanged |
| `src/ui/AnimationController.h/.cpp` | Simulation stays |

### Remove (deprecated):
| File | Reason |
|------|--------|
| `src/ui/FeatureTreeWidget.h/.cpp` | Replaced by PartsListWidget |
| `src/ui/ParamsPanel.h/.cpp` | Replaced by LayerPanelWidget + dialog |

---

## 4. Detailed Widget Specs

### 4.1 RibbonToolbar

```cpp
// Not a real MS Ribbon — simulated with QToolBar + grouped widgets
class RibbonToolbar {
    QToolBar* toolbar;  // single toolbar, not movable
    
    // Each group = QWidget with:
    //   QVBoxLayout {
    //     QHBoxLayout (buttons)  ← large icons or rows of small buttons
    //     QLabel (group name)    ← centered, small font, border-top
    //   }
    // Groups separated by vertical QFrame(VLine)
    
    QWidget* createLargeGroup(QString label, QList<QAction*> actions);
    QWidget* createSmallRowsGroup(QString label, QList<QList<QAction*>> rows);
};
```

**Button styles:**
- Large: 52×68px, icon 28px top + text 10px bottom
- Small: auto×22px, icon 13px + text 11px + ▼ arrow if dropdown

### 4.2 PartsListWidget

```cpp
class PartsListWidget : public QWidget {
    Q_OBJECT
public:
    void setDocument(const TubeDocument& doc);
    void clearParts();
    
signals:
    void partSelected(int partIndex);
    void partQuantityChanged(int partIndex, int qty);
    void addFromFileRequested();
    void drawPartRequested();
    void quickCreateRequested();
    
private:
    QToolBar* miniToolbar_;     // [+][-][⬡][📋][🗑][🎨]
    QScrollArea* scrollArea_;   // part items
    QWidget* emptyState_;       // 7 buttons (shown when no parts)
    QWidget* addSection_;       // 3 buttons at bottom (shown when has parts)
    
    struct PartItem {
        QWidget* widget;
        QLabel* thumbnail;
        QLabel* name;
        QLabel* description;
        QSpinBox* quantity;
    };
    QVector<PartItem> items_;
};
```

**Thumbnail generation:** Render mini 44×44 preview from tube profile type:
- Round → circle outline (green)
- Rect → rectangle outline (blue)
- Custom → simplified silhouette

### 4.3 LayerPanelWidget

```cpp
class LayerPanelWidget : public QWidget {
    Q_OBJECT
public:
    int activeLayer() const;
    
signals:
    void layerSelected(int layerIndex);
    void layerDoubleClicked(int layerIndex);  // → open editor
    
private:
    static constexpr int NUM_LAYERS = 10;
    QToolButton* swatches_[NUM_LAYERS];
    int activeLayer_ = 0;
    
    // Colors (match TubeKit order):
    // DkBlue, Blue, LtBlue, Cyan, Green, Yellow, Orange, Red, Pink, Magenta
};
```

**Layer data model** (new struct):
```cpp
struct ProcessLayer {
    QString name;          // "Default Cut"
    QColor color;          // display color
    double power = 100;    // %
    double speed = 3000;   // mm/min
    double frequency = 1000; // Hz
    double duty = 60;      // %
    QString gasType = "N2";
    double gasPressure = 12; // bar
    double piercePower = 80;
    int pierceTime = 100;  // ms
};
```

### 4.4 NestingResultsWidget

```cpp
class NestingResultsWidget : public QWidget {
    Q_OBJECT
public:
    void addResult(const NestingResult& result);
    void clearResults();
    
signals:
    void resultSelected(int index);
    void resultLockToggled(int index, bool locked);
    
private:
    QTabWidget* tabs_;        // Nesting Results | Log | G-code
    QTableWidget* table_;     // nesting results table
    LogWidget* logWidget_;    // existing log (moved here)
    QTextEdit* gcodeView_;    // G-code preview
};
```

---

## 5. Mode Switching (CAM ↔ Machine)

### CAM mode (default):
- Ribbon toolbar visible
- PartsListWidget (left dock)
- LayerPanelWidget (right dock)
- NestingResultsWidget (bottom)

### Machine mode (connected):
- Ribbon toolbar **hidden** (or minimal: just Open/Generate/Export)
- PartsListWidget **stays** (can still load/view parts)
- LayerPanelWidget **hidden**
- MachineControlPanel (right dock) — **replaces** layer panel
- MachineStatusBar (bottom) — **replaces** nesting results
- AlarmBar visible

### Toggle logic:
```cpp
void MainWindow::toggleMachineMode() {
    machineMode_ = !machineMode_;
    
    // CAM widgets
    ribbonToolbar_->setVisible(!machineMode_);
    layerPanel_->setVisible(!machineMode_);
    nestingResults_->setVisible(!machineMode_);
    
    // Machine widgets
    machinePanel_->setVisible(machineMode_);
    machineStatusBar_->setVisible(machineMode_);
    alarmBar_->setVisible(machineMode_);
    
    // Shared
    partsListWidget_->setVisible(true);  // always visible
    viewer_->setVisible(true);           // always visible
}
```

---

## 6. Signal Wiring (existing functions → new locations)

| Current trigger | New location on ribbon |
|-----------------|----------------------|
| openAction (Open STEP) | PartsListWidget → "Add from file" button |
| generateAction (Generate) | Graphic Process → implicit (auto-generate on import) |
| exportAction (Export) | File group → "Export" button |
| Shutter/Aiming/Blow/O2 | Machine mode only (MachineControlPanel) |
| Jog buttons | Machine mode only |
| Connect | File group or separate machine toolbar |

### New actions (stubs for Phase B):
```cpp
// Graphic Process group — wired but show "Not implemented" for now
QAction* startPointAction_;    // → future batch start point
QAction* leadAction_;          // → existing lead-in (enhance later)
QAction* reverseAction_;       // → future reverse
QAction* flycutAction_;        // → future fly-cut
QAction* compensateAction_;    // → existing compensation
QAction* microjointAction_;    // → existing micro-joint (enhance later)
QAction* moveAction_;          // → future micro-shift
QAction* bridgeAction_;        // → future bridge
QAction* cutoffAction_;        // → future chop
QAction* clearAction_;         // → future clear

// Special group
QAction* intersectAction_;     // → future
QAction* weldCompAction_;      // → future

// Nest/Sort
QAction* nestAction_;          // → future
QAction* sortAction_;          // → future sort dialog
QAction* simulateAction_;      // → existing animation
```

---

## 7. Verification

- [ ] Build thành công
- [ ] CAM mode: ribbon toolbar hiện đúng groups + buttons
- [ ] CAM mode: left panel hiện Parts List (empty state → 7 buttons)
- [ ] CAM mode: right panel hiện 10 layer colors
- [ ] CAM mode: bottom panel hiện Nesting Results table + Log + G-code tabs
- [ ] Import STEP → part xuất hiện trong Parts List + auto-generate + 3D view
- [ ] Machine mode: switch → ribbon ẩn, machine panel hiện, controls vẫn work
- [ ] Jog/Shutter/Blow vẫn hoạt động trong Machine mode
- [ ] Existing functions (generate, export) vẫn hoạt động từ vị trí mới
