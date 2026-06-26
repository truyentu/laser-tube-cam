# UI Function — Import & Feature Recognition

Mô tả chi tiết chức năng Import file 3D/2D và hiển thị kết quả Feature Recognition.

Tham khảo: TubesT Manual §2.2 (Add Parts), §2.2.1 (Import from Existing File)

---

## 1. Supported Input Formats

| Format | Source | Lưu ý |
|--------|--------|--------|
| STEP (.step, .stp) | CAD software (SolidWorks, Fusion360, FreeCAD) | AP214/AP242, assembly hoặc single part |
| IGES (.igs, .iges) | Legacy CAD | Extrude direction phải theo X/Y/Z |
| DXF (.dxf) | 2D unwrapped contours | Đã unwrap sẵn, skip recognition |
| Project (.ltc) | laser_asking native | Lưu toàn bộ state (tube + features + params) |

### So sánh với TubesT:
- TubesT: IGS, SAT, JHB (native sketch)
- laser_asking: STEP (ưu tiên, phổ biến hơn SAT), IGES, DXF, native project

---

## 2. Import Workflow

### 2.1 Import 3D (STEP/IGES)

```
User: File → Open STEP... (Ctrl+O)
  │
  ▼
┌────────────────────────────────────────────────────┐
│ Import Dialog                                       │
├────────────────────────────────────────────────────┤
│                                                    │
│ File: [________________________] [Browse...]       │
│                                                    │
│ ── Recognition Settings ──                         │
│                                                    │
│ Tube axis:    [Auto      ▼]  (Auto/X/Y/Z)        │
│ Contour:      [Outer wall▼]  (Outer/Inner/Both)   │
│ Profile type: [Auto      ▼]  (Auto/Round/Rect/..) │
│                                                    │
│ ── Preview ──                                      │
│ ┌────────────────────────────────────────────┐    │
│ │                                            │    │
│ │   [3D preview of loaded STEP file]         │    │
│ │                                            │    │
│ │   Detected: Round tube ø60 × L200         │    │
│ │   Features found: 9                        │    │
│ │                                            │    │
│ └────────────────────────────────────────────┘    │
│                                                    │
│ ── Detected Profile ──                             │
│ Shape:     Round (⊙)                              │
│ Diameter:  60.0 mm                                │
│ Length:    200.0 mm                                │
│ Wall:      2.0 mm                                 │
│                                                    │
│            [Import]  [Cancel]                      │
└────────────────────────────────────────────────────┘
```

### 2.2 Import Pipeline (sau click Import)

```
1. OCCT Load
   - STEPControl_Reader / IGESControl_Reader
   - Parse TopoDS_Shape hierarchy
   - Validate: is it a tube-like shape?

2. Tube Profile Detection
   - Tìm cross-section: slice tại mid-length
   - Classify: Round / Rectangular / Oval / Freeform
   - Extract dimensions: diameter, width, height, corner radius, wall thickness
   - Determine tube axis (longest extrusion direction)

3. Feature Recognition
   - Identify holes, slots, cutouts, end cuts trên tube surface
   - Classify mỗi feature theo FeatureType enum
   - Extract boundary3D (3D contour trên surface)
   - Compute boundary2D (unwrapped contour)
   - Determine nesting relationships (parent/child)

4. Display
   - Render tube body (transparent)
   - Render feature boundaries (pink)
   - Populate Feature Tree (left panel)
   - Update Tube Info badge (viewport corner)
   - Log: "Imported: Round tube ø60×L200, 9 features detected"
```

### 2.3 Import DXF (2D Unwrapped)

Dùng khi user đã có 2D contours (từ phần mềm khác hoặc vẽ tay):

```
User: File → Open DXF (2D)...
  │
  ▼
┌────────────────────────────────────────────────────┐
│ Import 2D Contours                                  │
├────────────────────────────────────────────────────┤
│                                                    │
│ File: [________________________] [Browse...]       │
│                                                    │
│ ── Tube Profile (manual input) ──                  │
│ Type:     [Round    ▼]                            │
│ Diameter: [60]  mm                                │
│ Length:   [200] mm                                │
│ Wall:     [2.0] mm                                │
│                                                    │
│ ── Contour Assignment ──                           │
│ [Layer mapping table]                              │
│ DXF Layer    →  Feature Type                      │
│ "holes"      →  [CircularHole ▼]                  │
│ "slots"      →  [RectSlot     ▼]                  │
│ "endcut"     →  [StraightEndCut ▼]               │
│ "engrave"    →  [Engrave       ▼]                 │
│                                                    │
│ ── Preview ──                                      │
│ ┌─────────────────────────────────────┐           │
│ │ [2D contours displayed on          │           │
│ │  unwrapped rectangle]              │           │
│ └─────────────────────────────────────┘           │
│                                                    │
│ Contours found: 12 (9 closed, 3 open)            │
│                                                    │
│            [Import]  [Cancel]                      │
└────────────────────────────────────────────────────┘
```

DXF import **skip** recognition stage — contours trực tiếp trở thành boundary2D.

---

## 3. Feature Recognition Details

### 3.1 Feature Types (phát hiện tự động)

| FeatureType | Đặc điểm nhận dạng | Ví dụ |
|-------------|---------------------|-------|
| CircularHole | Closed contour, circular, small relative to tube | ø8, ø12 |
| OvalHole | Closed, elliptical/obround | 12×6 oval |
| RectSlot | Closed, rectangular-ish | 20×10 slot |
| FreeformCutout | Closed, irregular shape | Heart, custom profile |
| CopeCut | Saddle-shape, matches another tube intersection | Cope for ø30 branch |
| MiterCut | Angled planar cut-off | 45° miter |
| StraightEndCut | Perpendicular planar cut-off | 90° straight end |
| AngledEndCut | Non-perpendicular planar cut-off | 30° angle |
| Engrave | Open contour hoặc shallow (non-through) | Text, markings |
| Mark | Point/small feature for reference | Drill point, center mark |

### 3.2 Feature Properties (tự động extract)

Mỗi feature sau recognition có:

```cpp
struct CutFeature {
    int id;                    // unique ID
    FeatureType type;          // classified type
    bool isClosed;             // closed contour?
    
    // Geometry
    Contour2D boundary2D;      // unwrapped 2D contour (UV space)
    TopoDS_Wire boundary3D;    // 3D wire on tube surface
    BBox2D bbox2D;             // bounding box in UV
    
    // Position
    double axialPosition;      // X center position
    double angularPosition;    // angular center (degrees)
    
    // Relationships
    int parentId;              // -1 if top-level, else parent feature ID
    bool isInner();            // true if nested inside another feature
    bool isEndCut();           // true if StraightEndCut/AngledEndCut/MiterCut
    
    // For pipeline (set later)
    Vec2 prevFeatureEndUV;     // thermal — set by OrderingStage
    bool hasPrevFeatureEnd;
};
```

### 3.3 Nesting Detection

```
Feature A chứa Feature B nếu:
  - B.bbox2D nằm hoàn toàn trong A.bbox2D
  - Centroid(B) nằm trong polygon A.boundary2D (point-in-polygon test)

Result:
  - B.parentId = A.id
  - A trở thành parent
  - Ordering rule: B PHẢI cắt trước A (inner before outer)
```

### 3.4 Error Handling

| Lỗi | Xử lý | User message |
|-----|--------|--------------|
| File không đọc được | Block import | "Cannot read file: [reason]" |
| Không nhận dạng được tube | Show warning, cho import thủ công | "Cannot detect tube profile. Please set manually." |
| Feature recognition fail | Import tube, 0 features | "No features detected. Import 2D contours manually?" |
| Quá nhiều features (>200) | Warning, cho tiếp | "200+ features detected. Performance may be affected." |
| Self-intersecting contour | Skip feature, warning | "Feature #N has self-intersection — skipped" |
| Open contour (non-closed) | Classify as Engrave | "Open contour → classified as Engrave" |

---

## 4. Post-Import Display

### 4.1 Viewport sau import

```
Tube body: gray transparent cylinder/box
Feature boundaries: pink lines trên tube surface
View: auto Isometric, Fit All
Tube info badge: updated (type, dimensions)
```

### 4.2 Feature Tree sau import

```
Features (9)
├── ▼ Holes (3)
│   ├── ☑ 1. CircularHole ø8 @ X=50, A=90°
│   ├── ☑ 2. CircularHole ø8 @ X=50, A=270°
│   └── ☑ 3. OvalHole 12×6 @ X=80, A=0°
├── ▼ Slots (2)
│   ├── ☑ 4. RectSlot 20×10 @ X=120, A=45°
│   └── ☑ 5. RectSlot 20×10 @ X=120, A=225°
├── ▼ Cutouts (2)
│   ├── ☑ 6. CopeCut R30 @ X=160, A=90°
│   └── ☑ 7. FreeformCutout @ X=100, A=180°
└── ▼ End Cuts (2)
    ├── ☑ 8. StraightEndCut @ X=0
    └── ☐ 9. AngledEndCut 45° @ X=200
```

### 4.3 Log output

```
14:32:01 ● Loading: model.step (2.3MB)
14:32:02 ● Detected: Round tube ø60 × L200, wall 2.0mm
14:32:02 ● Recognition: 9 features (3 holes, 2 slots, 2 cutouts, 2 end cuts)
14:32:02 ● Nesting: Feature 7 is child of Feature 6
14:32:02 ✓ Import complete
```

---

## 5. Re-import / Reload

### Update geometry (giữ technique settings)

```
User: File → Reload Model (Ctrl+R)
  │
  ▼
1. Re-read STEP file
2. Re-run recognition
3. Match features by position/type với features cũ
4. Giữ nguyên technique settings (lead-in, compensation) cho matched features
5. Features mới → default settings
6. Features biến mất → remove from tree + warning
7. Log: "Reloaded: 8/9 features matched, 1 new, 0 removed"
```

---

## 6. Project File (.ltc)

### Save Project (Ctrl+S)

Lưu toàn bộ state vào JSON-based project file:

```json
{
  "version": "1.0",
  "sourceFile": "model.step",
  "tube": {
    "type": "round",
    "outerDiameter": 60.0,
    "length": 200.0,
    "wallThickness": 2.0,
    "seamAngle": 0.0,
    "material": "steel"
  },
  "features": [
    {
      "id": 1,
      "type": "CircularHole",
      "enabled": true,
      "boundary2D": [...],
      "position": {"x": 50.0, "angle": 90.0},
      "technique": {
        "leadIn": {"type": "line", "side": "auto", "length": 3.0},
        "compensation": {"width": 0.15, "side": "auto"},
        "startPoint": {"mode": "auto"},
        "microJoint": {"enabled": false}
      }
    }
  ],
  "processParams": {
    "cutting": {"feedrate": 2000, "power": 80},
    "ordering": {"strategy": "axialBins", "thermal": true}
  },
  "generatedToolpath": null
}
```

### Open Project

```
1. Parse .ltc file
2. Check sourceFile exists → re-read geometry if needed
3. Restore all feature states + technique settings
4. Restore params
5. If toolpath was saved → restore and display
6. Log: "Opened project: model.ltc (9 features, last generated 14:32)"
```

---

## 7. Keyboard Shortcuts

| Shortcut | Action |
|----------|--------|
| Ctrl+O | Open STEP/IGES |
| Ctrl+Shift+O | Open DXF (2D) |
| Ctrl+P | Open Project (.ltc) |
| Ctrl+S | Save Project |
| Ctrl+Shift+S | Save Project As... |
| Ctrl+R | Reload model from source file |
