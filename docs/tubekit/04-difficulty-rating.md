# TubeKit Functions — Difficulty Rating & Research Requirements

**Purpose:** Phân loại từng function theo độ khó, đánh dấu cần deep research hay không
**Scale:** ⭐ Easy → ⭐⭐⭐⭐⭐ Very Hard

---

## Category 1: Graphic Process (图形工艺) — 12 functions

| # | Function | CN | Rating | Research? | Status | Notes |
|---|----------|-----|--------|-----------|--------|-------|
| 1 | Start Point | 起点 | ⭐⭐ | No | Partial | Có start point selection, cần thêm batch + overcut/gap mode |
| 2 | Lead-in/out | 引刀线 | ⭐⭐ | No | Partial | Có Line type, cần thêm Line+Arc, position options, check leads, off-board |
| 3 | Compensation | 补偿 | ⭐⭐ | No | ✅ Done | Có CompensationStage |
| 4 | Extended Comp | 补偿拓展 | ⭐⭐⭐ | Yes | ❌ | Boolean union/difference inner+outer wall contours |
| 5 | Micro-joints | 微连 | ⭐⭐ | No | Partial | Có single, cần batch (by count/distance) |
| 6 | Chop/Shred | 切碎 | ⭐⭐~⭐⭐⭐ | No | ❌ | Grid + corner + manual. Grid = 2D clip |
| 7 | Reverse | 反向 | ⭐⭐ | No | ❌ | Reverse point order, simple |
| 8 | Fly-cut Circle | 飞切圆 | ⭐⭐⭐⭐ | **Yes** | ❌ | Spiral connect nearby circles, path planning |
| 9 | Fly-cut Rect | 飞切方 | ⭐⭐⭐ | Yes | ❌ | Connect collinear segments |
| 10 | Micro-shift | 微移 | ⭐ | No | ❌ | Translate X/Y, trivial |
| 11 | Bridge | 桥接 | ⭐⭐ | No | ❌ | Connect adjacent contours |
| 12 | Clear | 清除 | ⭐ | No | ❌ | Remove process data, UI only |

---

## Category 2: Special Process (特殊工艺) — 4 functions

| # | Function | CN | Rating | Research? | Status | Notes |
|---|----------|-----|--------|-----------|--------|-------|
| 13 | Intersection Hole | 相贯孔 | ⭐⭐⭐⭐⭐ | **Yes — DEEP** | ❌ | 5-axis kinematics, vertical cut on curved surface without rotation |
| 14 | Inner Contour | 内轮廓切割 | ⭐⭐⭐ | Yes | ❌ | Offset inner wall contour from outer, normal calculation |
| 15 | Weld Compensation | 焊缝补偿 | ⭐⭐⭐⭐⭐ | **Yes — DEEP** | ❌ | Auto-bevel toolpath, 3D section geometry analysis |
| 16 | Male/Female Splice | 公母拼接 | ⭐⭐⭐⭐ | **Yes — DEEP** | ❌ | Boolean ops on rect tube walls for interlocking L-joints |

---

## Category 3: Part Correction (零件修正) — 12 tools

| # | Function | CN | Rating | Research? | Status | Notes |
|---|----------|-----|--------|-----------|--------|-------|
| 17 | R-corner Fine-tune | R角微调 | ⭐⭐⭐ | No | ❌ | Modify rect tube corner radius, recalc toolpath |
| 18 | Mirror | 镜像 | ⭐⭐ | No | ❌ | Mirror CLPoints along YOZ |
| 19 | Rotate Section | 旋转截面 | ⭐⭐ | No | ❌ | Rotate tube profile orientation |
| 20 | Draw Text | 绘制文字 | ⭐⭐ | No | ❌ | Font rendering → UV coords on tube |
| 21 | Draw Wrapping Line | 绘制包覆线 | ⭐⭐⭐ | No | ❌ | Freehand path on tube surface (có ISurfaceMapper) |
| 22 | Curve Split | 曲线分割 | ⭐⭐⭐ | No | ❌ | Split at point, maintain attributes |
| 23 | Merge Curves | 合并相连线 | ⭐⭐⭐ | No | ❌ | Join connected, preserve layers |
| 24 | Break Curves | 打散曲线 | ⭐⭐ | No | ❌ | Split at face boundaries |
| 25 | Split Long Hole | 分割长孔 | ⭐⭐ | No | ❌ | Divide into equal segments |
| 26 | Thin Slot→Line | 细长条替换 | ⭐ | No | ❌ | Width < threshold → collapse |
| 27 | One-Key Special Path | 一键特殊刀路 | ⭐⭐⭐ | Yes | ❌ | 4-knife cut for zero-R rect tube |
| 28 | Anti-Collision | 刀路防撞 | ⭐⭐⭐⭐⭐ | **Yes — DEEP** | ❌ | Head frustum vs tube surface, auto-modify vectors |

---

## Category 4: Add Parts (添加零件) — 7 methods

| # | Function | CN | Rating | Research? | Status | Notes |
|---|----------|-----|--------|-----------|--------|-------|
| 29 | Add from File | 从文件添加 | ⭐⭐ | No | ✅ Done | STEP import + recognition |
| 30 | Standard Part | 添加标准零件 | ⭐⭐⭐ | No | ❌ | Parametric UI + geometry generation |
| 31 | Wrapping Part | 绘制包覆零件 | ⭐⭐⭐ | Yes | ❌ | 2D→3D UV mapping (có ISurfaceMapper) |
| 32 | Draw Part (Smart Draw) | 绘制零件 | ⭐⭐⭐⭐ | **Yes — DEEP** | ❌ | Constraint-based sketch + 15 tube profiles + V-groove + arrays |
| 33 | Railing Part | 添加栏杆零件 | ⭐⭐⭐ | No | ❌ | Parametric single member + holes |
| 34 | Quick Create | 快速创建零件 | ⭐⭐⭐ | No | ❌ | Hole array generator, many modes |
| 35 | Stair Railing Dismantling | 楼梯栏杆拆单 | ⭐⭐⭐⭐ | Yes | ❌ | Full assembly auto-decomposition |

---

## Category 5: Nesting (排样) — 4 modes

| # | Function | CN | Rating | Research? | Status | Notes |
|---|----------|-----|--------|-----------|--------|-------|
| 36 | Auto Nesting | 自动排样 | ⭐⭐⭐⭐ | **Yes — DEEP** | ❌ | 1D bin packing, OR-Tools, rotation, tail optimization |
| 37 | Manual Nesting | 手动排样 | ⭐⭐ | No | ❌ | Drag-drop UI, Y offset calculation |
| 38 | Shared-Edge (Congruent) | 全等共边 | ⭐⭐⭐⭐ | Yes | ❌ | Detect matching edges, merge paths |
| 39 | Shared-Edge (Island) | 孤岛共边 | ⭐⭐⭐⭐ | **Yes — DEEP** | ❌ | Waste island detection, 3 cutting strategies |
| 40 | Combine Parts | 合并零件 | ⭐⭐⭐ | No | ❌ | Merge short parts + auto micro-joints |

---

## Category 6: Sorting (排序) — 3 methods

| # | Function | CN | Rating | Research? | Status | Notes |
|---|----------|-----|--------|-----------|--------|-------|
| 41 | Sort by Y | 按Y排序 | ⭐⭐ | No | ✅ Done | OrderingStage axial binning |
| 42 | Sort by Face | 按面排序 | ⭐⭐⭐ | No | ❌ | Group by face, S-form path, subsection |
| 43 | Manual Sort | 手动排序 | ⭐⭐ | No | ❌ | Click-to-order UI |

---

## Category 7: Export & Report (导出/报告) — 5 items

| # | Function | CN | Rating | Research? | Status | Notes |
|---|----------|-----|--------|-----------|--------|-------|
| 44 | Export G-code | 导出.ngc | ⭐⭐ | No | ✅ Done | PostProcessor exists |
| 45 | Export Task Package | 导出加工任务包 | ⭐⭐ | No | ❌ | Bundle multiple nesting results |
| 46 | Export Part (.eedf) | 导出零件图纸 | ⭐⭐ | No | ❌ | Save part geometry for re-import |
| 47 | Simple Report | 简易排样报告 | ⭐ | No | ❌ | HTML/PDF from stats |
| 48 | Detailed Report + Pricing | 详细报告+报价 | ⭐⭐ | No | ❌ | BOM + cost calculation |

---

## Category 8: Simulation (模拟) — 3 modes

| # | Function | CN | Rating | Research? | Status | Notes |
|---|----------|-----|--------|-----------|--------|-------|
| 49 | Dynamic Simulation | 动态模拟 | ⭐⭐ | No | ✅ Done | AnimationController exists |
| 50 | Static Simulation | 静态模拟 | ⭐⭐ | No | ❌ | Slider step-through (no animation) |
| 51 | Collision Detection | 干涉检测 | ⭐⭐⭐⭐⭐ | **Yes — DEEP** | ❌ | Head geometry vs tube real-time |

---

## Category 9: G-Code Enhancement (not in manual UI but in config)

| # | Function | CN | Rating | Research? | Status | Notes |
|---|----------|-----|--------|-----------|--------|-------|
| 52 | Arc Fitting (G02/G03) | 圆弧拟合 | ⭐⭐⭐ | Yes | ❌ | Least-squares circle fit, tolerance-based |
| 53 | Subroutine Structure | 子程序结构 | ⭐⭐ | No | ❌ | Wrap output in O-word calls |
| 54 | G64 Path Blending | 路径混合 | ⭐ | No | ❌ | Single line in header |
| 55 | Layer→Process Mapping | 图层工艺映射 | ⭐⭐⭐ | No | ❌ | Per-layer power/speed/gas |

---

## DEEP RESEARCH Required — Complete List

Functions marked **"Yes — DEEP"** need substantial research before implementation:

| # | Function | Research Topics |
|---|----------|----------------|
| 13 | **相贯孔 (Intersection Hole)** | 5-axis tube cutting kinematics; cutting perpendicular to curved surface without A-rotation; normal vector calculation on tube; how does G-code represent this (fixed U-axis while X/Y/Z move)? |
| 15 | **焊缝补偿 (Weld Compensation)** | Bevel angle calculation from 3D section geometry; how inner/outer wall shift creates weld prep; relationship between wall thickness, angle, and toolpath offset; reference: ISO 9692 weld prep standards |
| 16 | **公母拼接 (Male/Female Splice)** | Boolean operations on rect tube wall geometry; tab/slot interlocking geometry calculation; half-weld-half-splice hybrid; how overcut prevents wall interference |
| 28 | **刀路防撞 (Anti-Collision)** | Cutting head physical geometry model (stacked frustums); real-time distance calculation head↔tube surface along entire path; how to auto-modify cutting angle (tilt A-axis) to avoid collision; when is collision unavoidable? |
| 32 | **绘制零件 Smart Draw** | Constraint-based parametric sketch engine; 2D constraint solver (geometric + dimensional); projection onto 3D tube surface; feature tree/history management; undo/redo for parametric ops |
| 36 | **自动排样 (Auto Nesting)** | 1D bin packing algorithms; tube-specific constraints (rotation, shared-edge, tail waste); OR-Tools CP-SAT or MIP solver integration; nesting with different tube profiles |
| 39 | **孤岛共边 (Island Shared-Edge)** | Waste island detection between adjacent part contours; 3 cutting strategies (continuous/3-knife/single-part); toolpath merging at shared boundaries; how to handle different wall thicknesses |
| 51 | **干涉检测 (Collision Detection)** | Same as #28 but runtime during simulation; optimized spatial data structures for real-time check; visual feedback |

---

## LIGHT RESEARCH Required

| # | Function | Research Topics |
|---|----------|----------------|
| 4 | **补偿拓展 (Extended Comp)** | OCCT boolean operations on 2D contours (BRepAlgoAPI_Fuse / BRepAlgoAPI_Cut) |
| 8 | **飞切圆 (Circle Fly-cut)** | Spiral toolpath generation connecting nearby circles; tangent entry/exit calculation |
| 9 | **飞切方 (Rect Fly-cut)** | Collinear segment detection and merging with deviation tolerance |
| 14 | **内轮廓 (Inner Contour)** | Tube wall offset along surface normal; relationship to outer contour |
| 31 | **包覆零件 (Wrapping)** | 2D pattern → UV coordinates → 3D (ISurfaceMapper đã có, chỉ cần UI) |
| 38 | **全等共边 (Congruent)** | Edge matching algorithms with tolerance; path merge logic |
| 52 | **Arc Fitting** | Least-squares circle fitting; Ramer-Douglas-Peucker + arc detection |

---

## NO RESEARCH Required — Pure implementation

| Rating | Functions |
|--------|-----------|
| ⭐ | Clear, Delete, Thin slot→line, G64 header, Simple report |
| ⭐⭐ | Start point batch, Lead-in enhance, Micro-joint batch, Reverse, Mirror, Rotate section, Micro-shift, Bridge, Overcut, Manual nesting, Manual sort, Break curves, Split long hole, Export formats, Subroutine hooks |
| ⭐⭐⭐ | Sort by face, Grid/corner chop, R-corner tune, Draw text, Standard part, Quick create, Railing part, Combine parts, Layer mapping, Merge/split curves |

---

## Summary Statistics

| Category | Total | Done | Easy (⭐-⭐⭐) | Medium (⭐⭐⭐) | Hard (⭐⭐⭐⭐+) | Need Research |
|----------|-------|------|--------------|----------------|----------------|---------------|
| Graphic Process | 12 | 2 | 6 | 2 | 2 | 3 |
| Special Process | 4 | 0 | 0 | 1 | 3 | 4 |
| Part Correction | 12 | 0 | 6 | 4 | 2 | 2 |
| Add Parts | 7 | 1 | 1 | 3 | 2 | 3 |
| Nesting | 5 | 0 | 1 | 1 | 3 | 3 |
| Sorting | 3 | 1 | 1 | 1 | 0 | 0 |
| Export/Report | 5 | 1 | 4 | 0 | 0 | 0 |
| Simulation | 3 | 1 | 1 | 0 | 1 | 1 |
| G-Code | 4 | 0 | 2 | 1 | 0 | 1 |
| **TOTAL** | **55** | **6** | **22** | **13** | **13** | **17** |

**Already done:** 6/55 (11%)
**Easy to add:** 22 functions (no research, 1-2 days each)
**Medium:** 13 functions (light research, 2-5 days each)
**Hard:** 13 functions (deep research, 1-4 weeks each)
**Need any research:** 17/55 (31%)
**Need DEEP research:** 8/55 (15%)
