# Spec: Laser Tube Cutting CAM — Overview

Date: 2026-06-08
Status: Design spec

---

## 1. Mục tiêu

Phần mềm CAM sinh toolpath + G-code cho máy cắt ống laser.

**MVP delivers:**
- Load STEP 3D → nhận diện cut features → sinh toolpath
- Import DXF 2D → wrap lên bề mặt ống → sinh toolpath
- Kerf compensation, lead-in/out, cut ordering
- Output G-code qua pluggable post-processor
- 3D viewer preview toolpath
- Profile ống: tròn, vuông, chữ nhật (có corner radius)
- Chiều dài ống: tối đa 6m

**Sau MVP:** mini-CAD editor, 5-axis bevel, pattern recognition nâng cao.

---

## 2. Tech Stack

| Layer | Technology |
|-------|-----------|
| Language | C++20 |
| UI Framework | Qt 6 |
| Geometry Kernel | OpenCascade 8.x |
| Build | CMake 3.25+ |
| Target OS | Windows (primary), Linux (secondary) |

---

## 3. Architecture Decisions

| Decision | Choice | Lý do |
|----------|--------|-------|
| Data architecture | Document-centric | Proven pattern từ solidworks project, hỗ trợ save/load, undo/redo, phù hợp khi thêm mini-CAD |
| OCCT isolation | Interface-based | Không lộ OCCT types ra ngoài geometry engine module |
| Post-processor | Pluggable (IPostProcessor) | MVP ship 1 custom format, mở rộng LinuxCNC/Fanuc sau |
| UI scope MVP | Viewer + params panel | Validate toolpath visually, không interactive editing |
| Pipeline rebuild | Incremental (từ stage bị ảnh hưởng) | Thay đổi kerf không cần re-import |

---

## 4. Module Map

```
laser-tube-cam/
├── src/
│   ├── core/               → TubeDocument, data types, project save/load
│   ├── geometry/
│   │   ├── api/            → Interfaces (OCCT-free)
│   │   └── occt/           → OCCT implementation
│   ├── import/             → STEP reader, DXF parser
│   ├── recognition/        → Feature recognition (from 3D STEP)
│   ├── unwrap/             → Surface unwrap (3D↔2D mapping)
│   ├── wrapping/           → DXF wrap lên ống (2D→3D)
│   ├── toolpath/           → Discretization, direction, start point
│   ├── compensation/       → Kerf offset, lead-in/out
│   ├── ordering/           → Cut ordering optimization
│   ├── postprocessor/
│   │   ├── api/            → IPostProcessor interface
│   │   └── custom/         → Custom controller format
│   ├── machine/            → Machine kinematics (XA, XYA, XYZA)
│   └── ui/
│       ├── viewer/         → 3D viewer (AIS hoặc VTK)
│       ├── params/         → Parameter panels
│       └── tree/           → Feature/toolpath tree view
├── tests/
├── docs/
└── CMakeLists.txt
```

---

## 5. Processing Pipeline

```
          ┌─────────┐
          │  Import  │  Stage 0: STEP/DXF → clean geometry
          └────┬────┘
               │
     ┌─────────┴─────────┐
     │                    │
┌────▼────┐         ┌────▼────┐
│  Recog  │         │  Wrap   │  Stage 1a/1b: Feature Recognition / DXF Wrapping
└────┬────┘         └────┬────┘
     │                    │
     └─────────┬──────────┘
               │
          ┌────▼────┐
          │ Unwrap  │  Stage 2: 3D curves → 2D unwrapped space
          └────┬────┘
               │
          ┌────▼────┐
          │Toolpath │  Stage 3: Discretize → CL points
          └────┬────┘
               │
          ┌────▼────┐
          │ Compen  │  Stage 4: Kerf + Lead-in/out
          └────┬────┘
               │
          ┌────▼────┐
          │  Order  │  Stage 5: Cut ordering optimization
          └────┬────┘
               │
          ┌────▼────┐
          │Kinemat  │  Stage 6: Surface coords → Machine axes
          └────┬────┘
               │
          ┌────▼────┐
          │  Post   │  Stage 7: Machine axes → G-code
          └─────────┘
```

Mỗi stage đọc/ghi vào TubeDocument. Rebuild bắt đầu từ stage có thay đổi.

---

## 6. Dependency Flow (Build Order)

```
core (zero deps — math_types, contour, types, Result<>)
  │
  └── geometry/api (depends: core)
  │     │
  │     └── geometry/occt (depends: geometry/api, OCCT libs)
  │
  ├── import (depends: core, geometry/api)
  │     NOTE: uses IStepReader, IDxfReader interfaces
  │     does NOT include OCCT headers directly
  │
  ├── recognition (depends: core, geometry/api)
  │     uses ITubeAnalyzer — outputs boundary3D only
  │
  ├── wrapping (depends: core, geometry/api)
  │     DXF wrap: uses ISurfaceMapper to create boundary3D
  │
  ├── unwrap (depends: core, geometry/api)
  │     uses ISurfaceMapper: boundary3D → boundary2D, nesting confirm
  │
  ├── toolpath (depends: core)
  │     discretization, direction, start point
  │
  ├── compensation (depends: core, geometry/api)
  │     uses ICurveOperations for offset, lead-in geometry
  │
  ├── ordering (depends: core)
  │     cut order optimization (separate module from compensation)
  │
  ├── machine (depends: core, geometry/api)
  │     kinematics: uses ISurfaceMapper for rect tube head height
  │
  └── postprocessor/
        ├── api (depends: core)
        └── custom (depends: postprocessor/api)
```

**UI dependencies:**
- ui/ headers depend on: core (types only)
- ui/viewer/ implementation (.cpp) links OCCT via pimpl pattern
- ui/ does NOT include geometry/api or OCCT in headers

**Dependency injection:** `TubeDocument::rebuildFrom()` (spec-01 §12) creates geometry engine instances via `GeometryFactory` and passes them to stages that need them. Stages do NOT create their own geometry objects.

---

## 7. Spec Files Index

| File | Nội dung |
|------|---------|
| [spec-00-overview.md](docs/spec-00-overview.md) | Tổng quan (file này) |
| [spec-01-data-model.md](docs/spec-01-data-model.md) | TubeDocument, data types, serialization |
| [spec-02-geometry-engine.md](docs/spec-02-geometry-engine.md) | OCCT isolation interfaces |
| [spec-03-import.md](docs/spec-03-import.md) | STEP + DXF import pipeline |
| [spec-04-recognition.md](docs/spec-04-recognition.md) | Feature recognition từ 3D |
| [spec-05-unwrap-wrap.md](docs/spec-05-unwrap-wrap.md) | Surface unwrap + DXF wrapping |
| [spec-06-toolpath.md](docs/spec-06-toolpath.md) | Toolpath generation |
| [spec-07-compensation.md](docs/spec-07-compensation.md) | Kerf, lead-in/out, ordering |
| [spec-08-machine-post.md](docs/spec-08-machine-post.md) | Kinematics + Post-processor |
| [spec-09-ui.md](docs/spec-09-ui.md) | UI architecture |
