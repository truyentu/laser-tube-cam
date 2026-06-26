# UI Layout — 3D Viewport (Chi tiết)

Mô tả chi tiết zone ④ — 3D Viewport sử dụng OCCT (OpenCASCADE) renderer.

---

## 1. Viewport Layout

```
┌─────────────────────────────────────────────────────────────────┐
│ [Tube info badge]                              [Display toggles] │
│  ⊙ R30 × L200                                  ⚙ ☰             │
│                                                                  │
│                                                                  │
│                                                                  │
│              ┌─ Tube 3D ──────────────────────┐                 │
│              │                                 │                 │
│              │    .1═══════.2══╗═══.3          │                 │
│              │    ├────────┤ (♡)╠───┤          │                 │
│              │    └════════╝═══╝═══┘          │                 │
│              │                                 │                 │
│              └─────────────────────────────────┘                 │
│                                                                  │
│                                                                  │
│                                                                  │
│                                [View cube / Axis indicator]      │
├──────────────────────────────────────────────────────────────────┤
│ Status: Select 3 features │ Total: 892mm │ Est: 01:24           │
└──────────────────────────────────────────────────────────────────┘
```

---

## 2. Hiển thị 3D Objects

### Layers hiển thị (rendering order)

| Layer | Object | Style | Visibility |
|-------|--------|-------|------------|
| 0 | Tube body | Gray, 40% transparent, surface shading | Always |
| 1 | Feature boundaries (boundary3D) | Pink, solid line, width 1.5 | Toggle |
| 2 | Toolpath — Cut | Red, solid line, width 2.0 | After Generate |
| 3 | Toolpath — Lead-in | Green, solid line, width 2.0 | After Generate |
| 4 | Toolpath — Lead-out | Orange, solid line, width 2.0 | After Generate |
| 5 | Toolpath — Rapid/Travel | Gray, dashed line, width 1.0 | Toggle |
| 6 | Start points | Cyan sphere, radius 0.5mm | Toggle |
| 7 | Direction arrows | Yellow triangles along path | Toggle |
| 8 | Sequence numbers | White 3D text, billboard | Toggle |
| 9 | Laser cone marker | Red/Green cone, animated | During simulation |
| 10 | Micro-joint markers | Purple gap in path | When MJ enabled |
| 11 | Cooling point markers | Blue snowflake icon | When CP enabled |

### Tube body rendering

```cpp
// Cylinder tạo bằng OCCT
// Axis: X direction (tube length along X)
// Cross-section: YZ plane
// gp_Ax2 với XDirection = (0,1,0) → match cylinderTo3D convention
// Transparency: 0.6 (60% transparent)
// Color: Quantity_NOC_GRAY50
// Material: Graphic3d_NOM_SATIN
```

### Toolpath colors — CLPoint.pointType mapping

| PointType | Color | Line style |
|-----------|-------|------------|
| CLPoint::Rapid | Gray #888 | Dashed (── ── ──) |
| CLPoint::Pierce | Green bright | Dot (· · ·) |
| CLPoint::LeadIn | Green | Solid |
| CLPoint::Cut | Red | Solid, thick |
| CLPoint::LeadOut | Orange | Solid |
| CLPoint::Engrave | Magenta | Solid, thin |

---

## 3. Interaction (CAM Mode)

### Mouse controls

| Action | Kết quả |
|--------|---------|
| Left click | Select feature (highlight) |
| Left click + drag | Rubber-band selection (multi-select) |
| Middle button drag | Rotate view (orbit around tube center) |
| Middle button + Ctrl | Pan view |
| Scroll wheel | Zoom in/out |
| Shift + middle drag | Rotate around tube axis only (B-axis view) |
| Right click | Context menu |
| Double-click feature | Zoom-to-fit selected feature |
| Double-click empty | Fit all (F3) |

### Context menu (right-click on feature)

```
┌─────────────────────────┐
│ Set Start Point Here    │ ← click vị trí trên contour
│ ─────────────────────── │
│ Set Lead-in: Line       │
│ Set Lead-in: Arc        │
│ Remove Lead-in          │
│ ─────────────────────── │
│ Toggle Inner/Outer      │
│ Reverse Direction       │
│ ─────────────────────── │
│ Add Micro-joint         │
│ Add Cooling Point       │
│ ─────────────────────── │
│ Move Up (cut earlier)   │
│ Move Down (cut later)   │
│ ─────────────────────── │
│ Properties...           │
│ Delete Feature          │
└─────────────────────────┘
```

### Context menu (right-click on empty/tube)

```
┌─────────────────────────┐
│ Fit All (F3)            │
│ Reset View (F4)         │
│ ─────────────────────── │
│ View: Top               │
│ View: Front             │
│ View: Right             │
│ View: Isometric         │
│ ─────────────────────── │
│ Display Settings...     │
└─────────────────────────┘
```

### Selection highlight

```
Feature không selected:  boundary Pink, toolpath Red
Feature selected:        boundary White (bright), toolpath brighter
                         + bounding box wireframe (thin white)
Feature disabled (☐):   boundary Gray dim, no toolpath
```

---

## 4. Interaction (Machine Mode)

### Mouse controls (simplified)

| Action | Kết quả |
|--------|---------|
| Middle drag | Rotate view |
| Middle + Ctrl | Pan |
| Scroll | Zoom |
| Left click | NOTHING (no selection) |
| Right click | View context menu only |

### Realtime updates

```
Mỗi 100ms (10Hz):
1. Nhận position từ grblHAL status report
2. Update cone marker position (X, B → 3D point)
3. Update completed path highlight:
   - Đoạn đã cắt: color brighter / full opacity
   - Đoạn chưa cắt: dimmed 50%
4. Update current feature highlight (glow effect)
```

### Breakpoint marker

Khi Pause:
```
- Cone marker đổi sang màu Yellow
- Thêm ring indicator quanh vị trí dừng
- Text label: "HOLD — Line 342"
```

---

## 5. Display Toggles (⚙ menu)

Nút ⚙ ở góc trên-phải viewport, dropdown:

```
┌─────────────────────────────┐
│ ☑ Tube body                 │
│ ☑ Feature boundaries        │
│ ☑ Toolpath                  │
│ ☑ Lead-in/out               │
│ ☐ Travel path (rapid)       │  ← off by default (clutters)
│ ☑ Start points              │
│ ☐ Direction arrows           │
│ ☐ Sequence numbers           │
│ ☐ Normal vectors             │
│ ☑ Laser cone (simulation)   │
│ ☐ Micro-joint markers        │
│ ☐ Cooling point markers      │
│ ─────────────────────────── │
│ ☑ Surface rendering         │  ← solid vs wireframe tube
│ ☐ Wireframe mode             │
│ ☑ Anti-aliasing              │
│ ─────────────────────────── │
│ Cutting head model: [Cone▼] │  ← Cone / Nozzle / None
└─────────────────────────────┘
```

---

## 6. Tube Info Badge (góc trên-trái)

Hiển thị thông tin ống hiện tại, luôn visible:

```
┌───────────────────┐
│ ⊙  Round Tube     │  ← icon theo tube type
│ ø60 × L200       │  ← dimensions
│ t=2.0  Steel     │  ← wall thickness, material
└───────────────────┘
```

Cho rectangular:
```
┌───────────────────┐
│ ▭  Rect Tube      │
│ 50×30 × L200     │
│ t=2.0  R3  Steel │  ← corner radius
└───────────────────┘
```

---

## 7. View Cube / Axis Indicator (góc dưới-phải)

Hiển thị hướng nhìn hiện tại:

```
      X (red)  → tube axis / axial
      Y (green) → vertical
      Z (blue)  → toward viewer

Hoặc mini-cube (giống CAD software):
  ┌─────┐
  │ TOP │
  │     │  click face → snap to that view
  └─────┘
```

### Preset views

| View | Camera direction | Use case |
|------|-----------------|----------|
| Top (XY) | -Z looking down | Overview, nesting layout |
| Front (XZ) | -Y looking at tube face | Cross-section check |
| Right (YZ) | -X looking along tube | End view |
| Isometric | (1,1,1) normalized | Default 3D overview |
| Along tube | +X looking along axis | Check features on circumference |

---

## 8. Status Bar (dưới viewport)

Hiển thị context-sensitive info:

**Không select:**
```
Features: 9 │ Generated: ✓ │ Total: 892mm │ Est: 01:24
```

**Select 1 feature:**
```
Feature #3: Oval 12×6 │ Length: 42mm │ Start: (85, 120°) │ Lead-in: Line 3mm
```

**Select nhiều:**
```
Selected: 4 features │ Combined length: 180mm │ [Apply technique to selection]
```

**Machine Mode — Running:**
```
Cutting feature 2/9 "Oval hole" │ Feed: 2000mm/min │ Progress: 47% │ ETA: 0:42
```

---

## 9. Animation (Simulation Mode)

### Cone marker behavior

```
Position: CLPoint (x, a) → 3D cylinder surface point
Orientation: Cone tip points toward tube surface (radial inward)
Size: Fixed screen-space (không scale theo zoom)

Color logic:
  if (currentPoint.pointType == Rapid)     → Green cone
  if (currentPoint.pointType == Pierce)    → Yellow cone (pulsing)
  if (currentPoint.pointType == LeadIn)    → Green-to-Red transition
  if (currentPoint.pointType == Cut)       → Red cone
  if (currentPoint.pointType == LeadOut)   → Red-to-Orange transition
```

### Trail effect (optional)

Đoạn vừa cắt xong có thể hiển thị "hot" effect:
- Last 10mm of trail: bright red → gradually fade to normal red
- Simulates cooling/heat dissipation

---

## 10. Performance Considerations

| Scenario | Target FPS | Strategy |
|----------|-----------|----------|
| Static view (no animation) | 60 fps | OCCT standard rendering |
| Animation playing | 30 fps | Update cone per frame, batch path updates |
| Machine realtime (10Hz position) | 30 fps | Interpolate between position reports |
| Large tube (>100 features) | 30 fps | LOD — simplify distant features |
| Rotate/Pan/Zoom | 60 fps | Reduce transparency during interaction |

### Optimization techniques

- Toolpath: pre-build AIS_Shape polyline per feature (not per point)
- Travel paths: single AIS_Shape for all rapids (batch)
- Sequence numbers: QLabel overlay (2D) instead of 3D text
- Cone marker: single AIS_Shape, update transform only
- Feature selection: BVH acceleration structure for hit-testing
