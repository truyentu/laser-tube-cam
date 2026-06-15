# Phase 9b: 3D Viewer — OCCT AIS Viewer + Toolpath Overlay

> **Goal:** Thêm 3D viewer hiển thị tube geometry + toolpath overlay để verify trực quan trước khi xuất G-code.

**Reference:** `E:\DEV_CONTEXT_PROJECTs\solidworks\src\viewport\occt\OcctViewportWidget.cpp`

**Dependencies:** Qt6 Widgets + OpenGL, OCCT V3d/AIS, existing pipeline

---

## Architecture

```
src/ui/
├── TubeViewerWidget.h      ← QWidget + OCCT V3d (pimpl)
├── TubeViewerWidget.cpp    ← init, display, mouse interaction
└── MainWindow.cpp          ← thêm viewer vào layout
```

**Pimpl pattern** — OCCT headers chỉ trong .cpp (per CODING_STANDARDS).

---

## Task 1: TubeViewerWidget — Core 3D Viewer

**Files:** Create `src/ui/TubeViewerWidget.h`, `src/ui/TubeViewerWidget.cpp`

### Step 1: TubeViewerWidget.h

```cpp
#pragma once

#include <QWidget>
#include <core/tube_profile.h>
#include <core/toolpath.h>
#include <core/cut_feature.h>

namespace ltc {

class TubeViewerWidget : public QWidget {
    Q_OBJECT

public:
    explicit TubeViewerWidget(QWidget* parent = nullptr);
    ~TubeViewerWidget() override;

    // Display tube geometry (from STEP shape or generated cylinder)
    void displayTube(const TubeProfile& profile);

    // Overlay toolpath on tube
    void displayToolpath(const ToolpathSet& toolpaths, const TubeProfile& profile);

    // Clear all displayed objects
    void clearAll();

    // Fit view to content
    void fitAll();

protected:
    void showEvent(QShowEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    QPaintEngine* paintEngine() const override;

private:
    class Impl;
    Impl* impl_;
};

} // namespace ltc
```

### Step 2: TubeViewerWidget.cpp

Key implementation points:

```cpp
// Init (in showEvent):
- Aspect_DisplayConnection
- OpenGl_GraphicDriver
- V3d_Viewer (SetDefaultLights, SetLightOn)
- AIS_InteractiveContext
- V3d_View + WNT_Window (bind to Qt widget)
- Background: gray, triedron display

// displayTube():
- Round: BRepPrimAPI_MakeCylinder(radius, length)
- Rect: BRepPrimAPI_MakeBox(width, height, length) with fillet
- Display as AIS_Shape (shaded, semi-transparent)

// displayToolpath():
- Convert CLPoints → Vec3 on tube surface (via ISurfaceMapper)
- Build BRep_Builder wire from points
- Display as AIS_Shape (wireframe, colored by type)
  - Cut: red
  - LeadIn/Out: yellow
  - Rapid: gray dashed
  - Pierce: green dot

// Mouse:
- Left drag: orbit (view->StartRotation / view->Rotation)
- Middle drag: pan (view->Pan)
- Wheel: zoom (view->Zoom)
- Right click: fit all
```

### Step 3: Additional OCCT libs to link

```cmake
# Thêm vào geometry_occt hoặc ui CMakeLists:
TKOpenGl
TKV3d
TKService
TKPrim          # BRepPrimAPI_MakeCylinder
```

---

## Task 2: Integrate into MainWindow

### Step 1: Update MainWindow layout

```
┌─────────────────────────────────────────────────┐
│ [Open DXF] [Open STEP] [Generate] [Export]      │
├───────────────┬─────────────────────────────────┤
│ Feature List  │  ┌─────────────────────────┐    │
│ (QTreeWidget) │  │    3D Tube Viewer       │    │
│               │  │    (TubeViewerWidget)    │    │
│               │  ├─────────────────────────┤    │
│               │  │ G-code │ Log  (tabs)    │    │
├───────────────┤  └─────────────────────────┘    │
│ Params Panel  │                                 │
└───────────────┴─────────────────────────────────┘
```

- Center: QSplitter vertical → TubeViewerWidget (top, 70%) + QTabWidget (bottom, 30%)
- After "Generate": call `viewer->displayTube()` + `viewer->displayToolpath()`

### Step 2: Wire up signals

```cpp
void MainWindow::onGenerate() {
    // ... existing pipeline code ...

    // Display results in 3D viewer
    viewer_->displayTube(doc_.profile);
    viewer_->displayToolpath(doc_.toolpaths, doc_.profile);
    viewer_->fitAll();
}

void MainWindow::onOpenStep() {
    // ... existing import code ...

    // Show tube shape immediately after import
    viewer_->displayTube(doc_.profile);
}
```

---

## Task 3: Toolpath Visualization Details

### Color coding:

| Point Type | Color | Style |
|-----------|-------|-------|
| Rapid | Gray | Dashed line |
| Pierce | Green | Dot marker |
| LeadIn | Yellow | Solid |
| Cut | Red | Solid, thick |
| LeadOut | Orange | Solid |
| Engrave | Cyan | Solid, thin |

### Build wire from CLPoints:

```cpp
// Convert CLPoint (x, a°) → Vec3 on tube surface
Vec2 uv{clPoint.x, clPoint.a / 360.0 * profile.perimeter()};
Vec3 p3d = mapper->to3D(uv);

// Build BRep wire
BRepBuilderAPI_MakeWire wireBuilder;
for (size_t i = 1; i < points.size(); i++) {
    gp_Pnt p1(pts[i-1].x, pts[i-1].y, pts[i-1].z);
    gp_Pnt p2(pts[i].x, pts[i].y, pts[i].z);
    TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(p1, p2);
    wireBuilder.Add(edge);
}

// Display colored wire
Handle(AIS_Shape) aisWire = new AIS_Shape(wireBuilder.Wire());
aisWire->SetColor(Quantity_NOC_RED);
aisWire->SetWidth(2.0);
context->Display(aisWire, AIS_WireFrame, -1, false);
```

---

## Task 4: CMake Updates

```cmake
# src/ui/CMakeLists.txt — thêm TubeViewerWidget.cpp
add_executable(laser-tube-cam-ui
    main.cpp
    MainWindow.cpp
    TubeViewerWidget.cpp
)

# Thêm OCCT visualization libs
if(USE_OCCT)
    target_link_libraries(laser-tube-cam-ui PRIVATE
        TKOpenGl TKV3d TKService TKPrim
    )
    target_include_directories(laser-tube-cam-ui PRIVATE
        ${OpenCASCADE_INCLUDE_DIR}
    )
endif()
```

---

## Verification

1. Build UI → mở exe
2. Open STEP file → tube hiện 3D (orbit/pan/zoom)
3. Click Generate → toolpath overlay hiện trên tube (red lines)
4. Verify: toolpath nằm trên bề mặt tube, không xuyên vào trong
5. Verify: lead-in/out hiện vàng, rapid hiện xám
6. Open DXF → Generate → toolpath hiện trên generated cylinder

---

## Notes

- OCCT headers CHỈ trong `TubeViewerWidget.cpp` (pimpl)
- Mouse interaction copied từ solidworks reference
- Không cần selection/highlight lúc này — chỉ cần display
- Performance: với <100 features, render tức thì
- Nếu STEP: hiện shape thật từ file. Nếu DXF: generate cylinder/box từ profile params.
