# Spec 09: UI Architecture

---

## 1. Tổng quan

MVP UI = Minimal viewer + parameter panel. Đủ để:
- Xem ống 3D + toolpath overlay
- Set parameters (kerf, lead-in, cutting, machine)
- Trigger generate + export G-code
- Xem feature tree

KHÔNG có trong MVP: interactive editing trên 3D view, drag start point, simulate animation.

---

## 2. Layout

```
┌─────────────────────────────────────────────────────────────────┐
│  Menu Bar: File | Edit | View | Generate | Tools | Help         │
├───────────┬─────────────────────────────────────────┬───────────┤
│           │                                         │           │
│  Feature  │           3D Viewer                     │  Property │
│  Tree     │                                         │  Panel    │
│           │  ┌─────────────────────────────────┐    │           │
│  ○ Tube   │  │                                 │    │  Tube:    │
│  ├ Hole 1 │  │    [ống 3D + toolpath lines]    │    │  R=30mm  │
│  ├ Hole 2 │  │                                 │    │  L=1000  │
│  ├ Slot 1 │  │                                 │    │           │
│  ├ Cope 1 │  │                                 │    │  Kerf:   │
│  └ EndCut │  │                                 │    │  0.2mm   │
│           │  └─────────────────────────────────┘    │           │
│           │                                         │  Lead-in: │
│           │  Status: "Ready" | "Generating..."      │  Arc 3mm  │
│           │                                         │           │
├───────────┴─────────────────────────────────────────┴───────────┤
│  Output Log / Warnings                                          │
└─────────────────────────────────────────────────────────────────┘
```

### 2.1 Panels

| Panel | Widget | Chức năng |
|-------|--------|-----------|
| Feature Tree | QTreeView | Hiển thị features đã recognized, select highlight |
| 3D Viewer | QWidget + AIS_InteractiveContext | Tube + toolpath visualization |
| Property Panel | QScrollArea + form widgets | Parameters cho selected item |
| Output Log | QPlainTextEdit | Warnings, generation log |
| Toolbar | QToolBar | Import, Generate, Export, View controls |

---

## 3. 3D Viewer

### 3.1 Technology

Dùng OCCT AIS viewer nhưng ẩn sau pimpl pattern — UI header KHÔNG include OCCT headers:

```cpp
// ui/viewer/TubeViewer.h — OCCT-free header (pimpl hides implementation)

class TubeViewerImpl;  // forward declaration — defined in .cpp, includes OCCT

class TubeViewer : public QWidget {
    std::unique_ptr<TubeViewerImpl> impl_;  // pimpl — OCCT internals hidden
    
public:
    TubeViewer(QWidget* parent = nullptr);
    ~TubeViewer();
    
    void displayTube(const TubeProfile& profile);
    void displayFeatures(const FeatureList& features);
    void displayToolpath(const ToolpathSet& paths);
    void highlightFeature(int featureId);
    void setViewPreset(ViewPreset preset);  // Front, Top, Iso, UnwrapFlat
};

// ui/viewer/TubeViewerImpl.cpp — đây là nơi DUY NHẤT UI link OCCT
// #include <V3d_View.hxx>
// #include <AIS_InteractiveContext.hxx>
// class TubeViewerImpl { Handle(V3d_View) view_; Handle(AIS_InteractiveContext) ctx_; ... };
```

**Nguyên tắc:** `TubeViewer.h` chỉ dùng core types (Vec3, TubeProfile, FeatureList, ToolpathSet). OCCT headers chỉ xuất hiện trong `.cpp` file qua pimpl. Điều này đảm bảo toàn bộ `ui/` subtree compile mà không cần OCCT include paths (chỉ link library khi build final binary).

### 3.2 Display Objects

| Object | AIS Type | Color | Style |
|--------|----------|-------|-------|
| Tube body | AIS_Shape (transparent) | Light gray, 50% opacity | Solid |
| Feature boundary | AIS_Shape (wire) | Blue | Thick line |
| Toolpath cut | AIS_Polyline | Green | Solid line |
| Toolpath rapid | AIS_Polyline | Red dashed | Dash line |
| Lead-in/out | AIS_Polyline | Yellow | Solid thin |
| Pierce point | AIS_Point | Red dot | Point marker |
| Selected feature | highlighted | Orange | Thick |

### 3.3 View Modes

| Mode | Mô tả |
|------|--------|
| 3D Iso | Nhìn ống 3D từ góc isometric (default) |
| Front | Nhìn thẳng dọc trục ống |
| Top | Nhìn từ trên xuống |
| Unwrap Flat | Hiển thị 2D unwrapped view (tube "trải phẳng") |

Unwrap Flat view: hiện tất cả contours trong 2D space — hữu ích để check kerf offset, lead-in placement.

### 3.4 Interaction (MVP minimal)

- **Rotate/Pan/Zoom:** Mouse drag (standard OCCT viewer controls)
- **Select feature:** Click trên feature boundary → highlight trong tree + property panel
- **Toggle layers:** Show/hide toolpath, rapid moves, lead-in, feature boundaries

KHÔNG CÓ: drag points, edit contours, move features trên viewer.

---

## 4. Property Panel

### 4.1 Context-Sensitive

Hiển thị properties tùy theo selection:

| Selection | Properties shown |
|-----------|-----------------|
| Nothing (default) | Tube profile, process params tổng |
| Feature selected | Feature type, dimensions, position, per-feature override params |
| Toolpath selected | Path length, point count, estimated time |

### 4.2 Global Parameters Tab

```
┌── Process Parameters ────────────────────┐
│                                          │
│  Kerf Width:      [0.20 ] mm             │
│  Auto Direction:  [✓]                    │
│                                          │
│  Lead-in Type:    [Arc      ▼]           │
│  Lead-in Radius:  [3.0  ] mm             │
│  Lead-in Angle:   [90   ] deg            │
│  Overcut:         [1.0  ] mm             │
│                                          │
│  ─── Cutting ───                         │
│  Feedrate:        [3000 ] mm/min         │
│  Power:           [1000 ] W              │
│  Pierce Time:     [200  ] ms             │
│  Pierce Power:    [1200 ] W              │
│                                          │
│  ─── Ordering ───                        │
│  Inside First:    [✓]                    │
│  Optimize Travel: [✓]                    │
│  End Cut Last:    [✓]                    │
│                                          │
│  ─── Machine ───                         │
│  Machine Type:    [XYA       ▼]          │
│  Max X Speed:     [20000] mm/min         │
│  Max A Speed:     [36000] deg/min        │
│  Chuck Grip:      [80   ] mm             │
│  Standoff:        [1.0  ] mm             │
│                                          │
└──────────────────────────────────────────┘
```

### 4.3 Per-Feature Override

User có thể override params cho từng feature (ví dụ: feature nhỏ cần power khác):

```cpp
struct FeatureOverride {
    std::optional<double>   feedrate;
    std::optional<double>   power;
    std::optional<LeadInOutParams> leadIn;
    std::optional<int>      priority;   // manual ordering override
};
```

---

## 5. Workflow (User Perspective)

```
1. File → Import STEP (hoặc Import DXF)
   → Dialog chọn tube profile nếu cần
   → Tube hiển thị trong viewer
   → Features auto-recognized, hiện trong tree

2. Review features trong tree
   → Click feature → highlight trong viewer
   → Check classification đúng chưa

3. Set process parameters (property panel)
   → Kerf, lead-in, feedrate, machine config

4. Generate → Generate Toolpath
   → Pipeline chạy (status bar progress)
   → Toolpath overlay hiện trong viewer (green lines)
   → Warnings hiện trong output log

5. Review toolpath
   → Toggle layer visibility
   → Switch Unwrap Flat view để check 2D
   → Adjust params → re-generate

6. File → Export G-code
   → Chọn post-processor
   → Chọn output path
   → Done
```

---

## 6. Menu Structure

```
File
  ├── Import STEP...        Ctrl+I
  ├── Import DXF...         Ctrl+D
  ├── ─────────────
  ├── Open Project...       Ctrl+O
  ├── Save Project          Ctrl+S
  ├── Save Project As...    Ctrl+Shift+S
  ├── ─────────────
  ├── Export G-code...      Ctrl+E
  └── Exit

Edit
  ├── Undo                  Ctrl+Z
  ├── Redo                  Ctrl+Y
  └── Preferences...

View
  ├── 3D Isometric          1
  ├── Front                 2
  ├── Top                   3
  ├── Unwrap Flat           4
  ├── ─────────────
  ├── Show Toolpath         T
  ├── Show Rapid Moves      R
  ├── Show Lead-in/out      L
  ├── Show Feature Bounds   B
  └── Fit All               F

Generate
  ├── Generate Toolpath     F5
  ├── Generate from Stage...
  └── Validate Only

Tools
  ├── Machine Config...
  ├── Post-Processor...
  └── Material Database...

Help
  └── About
```

---

## 7. Signal/Slot Architecture (Qt)

```cpp
// Khi user thay đổi parameter:
connect(propertyPanel, &PropertyPanel::paramChanged,
        this, &MainWindow::onParamChanged);

void MainWindow::onParamChanged(const QString& param, const QVariant& value) {
    // Update document
    document_.params().set(param, value);
    
    // Mark pipeline dirty from affected stage
    PipelineStage stage = paramToStage(param);
    document_.pipelineState().invalidateFrom(stage);
    
    // Auto-regenerate (debounced, 500ms delay)
    regenerateTimer_.start(500);
}

void MainWindow::onRegenerateTimeout() {
    // Rebuild from first dirty stage
    document_.rebuildFrom(document_.pipelineState().firstDirtyStage());
    
    // Update viewer
    viewer_->displayToolpath(document_.toolpaths());
}
```

---

## 8. Project Files

```cpp
// Supported file filters:
const QString STEP_FILTER = "STEP files (*.step *.stp)";
const QString DXF_FILTER  = "DXF files (*.dxf)";
const QString PROJECT_FILTER = "Laser Tube CAM (*.ltcam)";
const QString GCODE_FILTER = "G-code (*.nc *.gcode *.ngc)";
```

---

## 9. Error/Warning Display

| Severity | Display |
|----------|---------|
| Error (blocking) | Modal dialog + red icon in output log |
| Warning (non-blocking) | Yellow icon in output log + feature highlight |
| Info | Blue text in output log |

Warnings ví dụ:
- "Feature 3 trong chuck zone (X=15mm < grip=80mm)"
- "Feature 7 quá nhỏ cho arc lead-in, dùng line lead-in thay thế"
- "Feedrate giảm còn 1500 mm/min tại Feature 5 (axis velocity limit)"

---

## 10. Future UI (Sau MVP)

Không implement trong MVP, nhưng architecture phải không chặn:
- Interactive start point drag
- Cut order reorder bằng drag in tree
- Simulation animation (cắt theo thời gian thực)
- Mini-CAD: vẽ features trực tiếp trên tube
- Material database editor
- Multi-tube batch processing
