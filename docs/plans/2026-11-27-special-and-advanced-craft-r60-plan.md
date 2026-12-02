# Architecture & 1:1 Parity Closure Plan — `Special Process` (`SP-01..04`) & `Advanced 4-Axis Graphic Process` (`QT-G02` Closure, `r59` → `r60`)

- **Date:** `2026-11-27` (`Asia/Bangkok`)
- **Base Build (`r59`, preserved byte-for-byte):** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r59.exe` (`12,847,616` bytes · SHA-256 `6E104262257A2D9143CA699B538CD6D1A31C7F9A36B96763EDA9481456382C39`; all historical builds `r49..r59` and `16/16` frozen baselines under `docs/approved/**` preserved byte-for-byte)
- **Target Side-by-Side Build (`r60`):** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r60.exe`
- **Reference Authority:** Live `EmpowerTubekit` (`C:\RayToolSoftWare\TubeKit\TubeKit.exe`, `PID 12880`), `docs/raytools/TubeKit.pdf` (pp. 37–51), `docs/full-survey/cards/SP-01..04.md`, `docs/graphic-process/behavior-survey/FUNCTION-MATRIX.md` (`GP-01..13`), `docs/full-survey/cards/AP-06.md`, `docs/full-survey/cards/RS-02.md`, `docs/ui-inspire/UI-FIDELITY.md` (`2026-11-12` cosmetic rule), and `ADR-001` (4-axis vertical cutting head `|normalLocal.x| < 1e-9`, `BUILD_MACHINE_MODE=OFF`).

---

## 1. Milestone 0 — Static Code vs Reference Audit & Canonical ID Mapping

> **Cross-Reference Note (`FUNCTION-MATRIX.md` vs `QT_CAPABILITY_STATUS.md`):**
> In the survey authority `docs/graphic-process/behavior-survey/FUNCTION-MATRIX.md`:
> - `GP-03` / `GP-04` = `Compensation` (Kerf) & `Compensation extended style` (`Max` / `Min`)
> - `GP-06` = `Chop` (native UI button `Cutoff ▾`: `Conner cutoff`, `Grid`, `Manual cutoff`)
> - `GP-08` = `Flycut` (`Flycut ▾`: `Arc flycut`, `Square hole flycut`)
> - `GP-10` = `Bridge` (`Bridge para`)
> - `GP-11` = `Delete placement` (nesting floating toolbar `×`)
> - `GP-12` = `Clear ▾` (11 native per-process clear actions)
> - `GP-13` = `Outer / Inner cut` (lead side flip)
> - `SP-01..04` = `Intersect hole`, `Inner contour`, `Weldseam compensation`, `Male and female splicing`
> Earlier summary rows in `QT_CAPABILITY_STATUS.md` transposed the labels `Flycut (GP-06)` / `Cutoff/Chop (GP-08)` and grouped `Weld/Kerf (GP-10..11)`. This plan and `r60` close **every** function across both numbering conventions (`SP-01..04`, `Cutoff/Chop`, `Flycut`, `Bridge`, `Weldseam compensation + avoidance`, `Kerf/Extended Compensation`, `Delete placement`, and `Clear ▾`) so `QT-G02` is closed 100% unambiguously.

| Scope / Tool | Native `TubeKit.exe` UI & Behavior | Current `r59` Codebase State | `r60` Engineering Closure |
| --- | --- | --- | --- |
| **Ribbon `"Graphic process"`** | 7 sub-columns: `(2D editing, Clear ▾)` \| large `Intersect hole ▾` \| large `Weldseam compensation ▾` \| `(Starting point ▾, Compensate, Inner contour ▾)` \| `(Lead ▾, Overcut ▾, Outer/Inner)` \| `(Reverse ▾, Microjoint ▾, Cutoff ▾)` \| `(Flycut ▾, Move, Bridge)` | 4×3 grid (`398 px`): missing `Weldseam compensation ▾` and `Cutoff ▾`; `Move` hidden inside `2D editing ▾`; `tool-inner` miswired to `flipLead(true)`; `tool-hole`, `tool-fly`, `tool-bridge` disabled (`supported = false`). | Expand `Graphic process` to 7 sub-columns (`598 px`; total Ribbon `1315 px < 1366 px`, zero horizontal scroll, zero text clipping), preserve all existing `QAction` `objectName`s for full `r54..r59` test compatibility, wire `tool-inner` to `SP-02`, move `flipLead` to dedicated `tool-outer-inner` (+ `lead-flip`), and enable all 16 actions/menus in Part context. |
| **`SP-01` — `Intersect hole`** | Large button + chevron `Common`, `Vertical`, `Horizontal` (no modal); `Clear -> Clear intersecting hole`; `RS-02` `Pipe face process = Intersect hole / Max cutting`. | Disabled stub (`tool-hole`). | Implement `IntersectHoleIntent` (`Common`, `Vertical`, `Horizontal`): 4-axis fixed-chuck eligibility check (`Vertical` $\pm Y_{\text{cam}}$, `Horizontal` $\pm Z_{\text{cam}}$, `Common` graphic-plane transverse normal), outer-wall anti-pinch clearance union envelope on `[0, P] × [0, L]`, parallel cyan normal-vector display override in `CamPathScene`, `Clear intersecting hole`, `Undo/Redo`, and `RS-02` pipe-face wiring. |
| **`SP-02` — `Inner contour`** | Direct apply on `Inner contour` body; chevron `Clear inner contour` (selected) & `Clear all inner contour` (current part even with empty selection). | `tool-inner` called `flipLead` instead of `Inner contour`. | Implement `InnerContourIntent`: switches slanted `Hole` (`innerWallProjection` / radial bore projection) and tilted `Cutoff` (`camEndBounds` / fitted end-plane inner wall) to inner-wall trajectory projected onto `[0, P] × [0, L]`, with white raw reference, `Clear inner contour`, `Clear all inner contour`, and `Undo/Redo`. |
| **`SP-03` — `Weldseam compensation`** | `Weldseam compensation ▾ -> Compensate all section` (trims inner-wall miter overhang $\Delta x = t\tan|\beta|$, e.g. `80×80 R5 t2 L200 Left Z45° -> 198 mm`, `t4 -> 196 mm`); longitudinal weldseam avoidance (`AP-06 Enable weldseam`, `RS-02 Cutting line process`). | Absent on Ribbon; `AP-06` `enableWeldseam` and `RS-02` `cuttingLineProcess` parsed in UI but unwired in `DocumentController`. | Implement `WeldseamCompensationIntent` supporting both (a) `SectionAntiInterference` (`Compensate all section` + `RS-02` cutting-line process, updating displayed effective part length `200 -> 198 mm` on part card & viewport overlay while keeping G3/G4 profile invariants lossless) and (b) `LongitudinalSeamAvoidance` (`WeldseamAvoidanceDialog`: seam angle, width, offset/relief depth + `AP-06 Enable weldseam`), plus `Clear weldseam compensation` & `Undo/Redo`. |
| **`SP-04` — `Male and female splicing`** | `Weldseam compensation ▾ -> Male and female splicing` (`629×579`, title `Weldseam compensation`, 4 radios `Male`, `Female`, `Half weld half male`, `Half weld half female`, `Offset cut = 1 mm`, L-joint schematic). | Absent. | Build `MaleFemaleSplicingDialog` (`629×579`) with crisp vector L-joint schematic, 4 splicing modes, `Offset cut` validation, rectangular angled-cutoff eligibility guard (fail-closed on round/non-angled targets), 4-axis cheek tenon/mortise + corner overcut relief on `[0, P] × [0, L]` preserving outer tip length (`200 mm`), `Clear`, and `Undo/Redo`. |
| **`GP-06` — `Cutoff` (`Chop`)** | `Cutoff ▾`: `Conner cutoff` (`540×432`), `Grid` (`526×385`), `Manual cutoff` (2-point interactive chord pick); cyan pre-cut scrap-chopping lines before hole perimeter; `Clear cutoff`. | Absent. | Build `GridCutoffDialog`, `CornerCutoffDialog` (fail-closed on round tubes / non-corner holes), and interactive `CraftPickMode::ManualCutoffPick` (per-line atomic `Undo`, `Esc` / right-click cancel). Prepend cyan chop segments + beam-off `MicrojointGap` rapid links before hole cut path while preserving `Lead`/`Microjoint`/`Compensation`. |
| **`GP-08` — `Flycut`** | `Flycut ▾`: `Arc flycut` (`392×308`: accuracy `0.001`, max interval `50`, `X`/`Y`, `Flycut by segment` `200`, `Flycut by surface`) & `Square hole flycut` (`380×298`: deviation `1`, `X`/`Y`, segment, surface); cyan paths & connectors; `Clear arc flycut` / `Clear square hole flycut`. | Disabled stub (`tool-fly`). | Build `ArcFlycutDialog` & `SquareFlycutDialog` (rejecting chamfered rectangles per manual), cluster & serpentine-order eligible circular/sharp-rectangular holes, rotate tangent entries, render cyan strokes + dashed cyan flycut links, keep group members contiguous in `ResultOrderOptimizer`, and support selective `Clear arc flycut` / `Clear square hole flycut` + `Undo/Redo`. |
| **`GP-10` — `Bridge`** | `Bridge` -> `Bridge para` (`410×288`: `Max bridge distance between 2 curves = 10 mm`, `Bridge width = 1 mm`) -> 2-point crossing pick mode (+ direct 2-contour pair apply) + right-click `Cancel bridge`; `Clear bridge`. | Disabled stub (`tool-bridge`). | Build `BridgeDialog` + interactive `CraftPickMode::BridgePick` (and direct 2-selected-contour bridge when 2 eligible contours are within `maxDistanceMm`). Decompose bridged pair into exact complementary keyhole `Cut` paths leaving an uncut material strip of width $w_b$, preserving all `part.contours` identities, `Clear bridge`, and per-bridge atomic `Undo/Redo`. |
| **`GP-03/04/11/12` Compatibility** | `Compensation` (`Sharp 90°`/`Round`, `Max`/`Min`), `Starting point`, `Lead`, `Microjoint`, `Overcut`/`Gap`/`Seal`, `Reverse`, `Move`, `Delete placement`, and 11-item `Clear ▾`. | Implemented in `r54..r55` (8-item `Clear ▾`). | Expand `Clear ▾` to all 11 native items + existing `Start/closure`, `Inner contour`, `Reverse`, `Clear all`; guarantee commutative/non-destructive coexistence and selective `Clear` across all old and new craft intents (`0` regressions on `r54..r59`). |

---

## 2. Backward-Compatible G3 & G4 `.ltcp` Schema (`src/core/craft_intent.h` & `src/io/LtcpAuthoring.cpp`)

All new recipes live inside `ContourCraftIntent` (stored in `CraftState::contours` on `LibraryPart` / `CamPart` / `JobSourceProvenance`) and serialize via `OPT(member, std::nullopt)` in `LtcpAuthoring.cpp` so legacy contours emit **zero** extra JSON keys:

1. **`IntersectHoleIntent` (`SP-01`):**
   - `IntersectHoleMode mode` (`Common`, `Vertical`, `Horizontal`).
2. **`InnerContourIntent` (`SP-02`):**
   - `bool enabled = true`.
3. **`WeldseamCompensationIntent` (`SP-03`):**
   - `WeldseamMode mode` (`SectionAntiInterference`, `SeamAvoidance`).
   - `double seamAngleDeg = 0.0`, `double seamWidthMm = 2.0`, `double offsetDepthMm = 1.0`.
4. **`MaleFemaleSplicingIntent` (`SP-04`):**
   - `SplicingKind kind` (`Male`, `Female`, `HalfWeldHalfMale`, `HalfWeldHalfFemale`).
   - `double offsetCutMm = 1.0`.
5. **`CutoffChopIntent` (`GP-06`):**
   - `CutoffChopMode mode` (`Grid`, `Corner`, `Manual`).
   - `bool offsetStart = false`, `double startOffsetMm = 0.0`.
   - `int gridCountX = 1`, `int gridCountY = 1`.
   - `bool cornerDouble = false`, `double cornerDistanceMm = 0.0`.
   - `std::vector<std::pair<Vec2, Vec2>> manualLines` (chart-space chords `(a, b)` for `Manual cutoff`).
6. **`FlycutContourIntent` (`GP-08`):**
   - `FlycutKind kind` (`Arc`, `SquareHole`).
   - `std::string groupId` (stable per-operation group tag, e.g. `"fly-1"`).
   - `int sequenceIndex = 0`, `int groupSize = 1`.
   - `bool sortAlongY = false`, `bool bySegment = false`, `double segmentLengthMm = 200.0`, `bool bySurface = false`.
   - `double fittingAccuracyMm = 0.001`, `double maxIntervalMm = 50.0`, `double allowableDeviationMm = 1.0`.
   - `double entryAngleDeg = 0.0`.
7. **`BridgeLinkSpec` & `BridgeContourIntent` (`GP-10`):**
   - `std::string bridgeId`, `std::string partnerLocalId`, `bool isPrimary = true`.
   - `Vec2 pickStart`, `Vec2 pickEnd`, `double maxDistanceMm = 10.0`, `double widthMm = 1.0`.
   - `BridgeContourIntent { std::vector<BridgeLinkSpec> links; }`.

Also in `CompiledAuthoringPart` (`src/core/railing_authoring.h`):
- Add `CraftState initialCraft;` (populated when `AP-06` `enableWeldseam == true` or `RS-02` `cuttingLineProcess > 0` / `pipeFaceProcess > 0`) and apply it atomically inside `DocumentController::createCompiledAuthoringParts` with `craftRevision = 1` when non-empty.

---

## 3. Exact 4-Axis Geometric Composition Pipeline (`CamCraftProducer` & `[0, P] × [0, L]`)

### 3.1 Deterministic Per-Contour & Multi-Contour Composition Order
Inside `applyCamCraft(const CamPart &part, const CamSourcePaths &raw)`:
1. **Stage 1 — Contour Shape & Wall Envelope (`Move` → `InnerContour` → `IntersectHole` → `Weldseam` → `Splicing` → `Compensation`):**
   - `MoveIntent` (`dxMm`, `dyMm` on closed `Hole`).
   - `InnerContourIntent` (`SP-02`): maps `Hole` to `innerWallProjection` (or radial inner-bore projection) and tilted `Cutoff` to inner-wall end intersection `(x_inner(s), s)`.
   - `IntersectHoleIntent` (`SP-01`): validates fixed transverse axis $\mathbf{u} = (0, u_y, u_z)$ (`Vertical`: $(0, \pm 1, 0)$; `Horizontal`: $(0, 0, \pm 1)$; `Common`: normalized $(0, \bar{n}_y, \bar{n}_z)$ with axial tilt check), projects inner-wall bore points along $+\mathbf{u}$ onto outer tube surface, and computes the 2D boolean union envelope with the outer loop on `[0, P] × [0, L]` so vertical/fixed-chuck insertion has zero inner-wall pinch.
   - `WeldseamCompensationIntent` (`SP-03`):
     - `SectionAntiInterference`: for tilted/saddled `Cutoff`, computes inner-wall axial coordinate $x_{\text{in}}(s)$ via `camEndBounds` (or 3D cutoff plane/local slope when `authoredInSmartDraw`/STEP) and trims overhanging lip $x_{\text{safe}}(s) = -\text{scrap} \cdot \max(-\text{scrap}\cdot x_{\text{out}}, -\text{scrap}\cdot x_{\text{in}})$ (`200 -> 198 mm` on `80×80 R5 t2 Z45°`).
     - `SeamAvoidance`: inserts a 4-axis relief step/notch of width `seamWidthMm` and axial/transverse relief `offsetDepthMm` across longitudinal seam coordinate $s_{\text{seam}}$.
   - `MaleFemaleSplicingIntent` (`SP-04`): on angled rectangular `Cutoff`, identifies cheek faces ($\left|\frac{dx}{ds}\right| > 0.05$) vs tip/heel flanges and constructs 4-axis stepped tenon (`Male`), mortise (`Female`), or hybrid (`HalfWeldHalfMale`/`Female`) profile with corner overcut relief `offsetCutMm`, preserving outer tip axial length.
   - `CompensationIntent` (`GP-03`/`GP-04` Kerf & Extended `Max`/`Min`).
2. **Stage 2 — Multi-Contour Keyhole Bridging (`GP-10` `Bridge`):**
   - For each `BridgeLinkSpec` between primary contour $A$ and partner contour $B$: finds closest/intersected points $\mathbf{q}_A \in A$, $\mathbf{q}_B \in B$ along segment `pickStart -> pickEnd` ($\|\mathbf{q}_B - \mathbf{q}_A\| \le \text{maxDistanceMm}$), opens a gap of width `widthMm` on both contours ($\mathbf{q}_A^-, \mathbf{q}_A^+$ and $\mathbf{q}_B^-, \mathbf{q}_B^+$), and appends `Cut` bridge wall 1 ($\mathbf{q}_A^- \to \mathbf{q}_B^-$) to $A$ and `Cut` bridge wall 2 ($\mathbf{q}_B^+ \to \mathbf{q}_A^+$) to $B$ (`closed = false`), forming an exact closed keyhole union while keeping both contour IDs valid and continuous.
3. **Stage 3 — Winding, Start, Closure, Microjoints, Leads & Flycut/Cutoff Pre-Cuts:**
   - If `FlycutContourIntent` (`GP-08`) is present (and not bridged): aligns winding & start point to `entryAngleDeg` / scan side, applies `Closure`/`Microjoint`, and prepends tangential/collinear beam-off `MicrojointGap` approach connector from the preceding group member's exit point (`sequenceIndex > 0`, `sourceKey` tagged `":flycut_link:"`, strokes tagged `":flycut_cut:"`).
   - Otherwise: applies `Reverse` → `Start` → `Closure` (`Seal`/`Overcut`/`Gap`) → `Microjoint` → `Lead` (`Straight`/`Arc`, `Outer/Inner`, `Outside plate`).
   - If `CutoffChopIntent` (`GP-06`) is present on a `Hole`: clips `Grid` / `Corner` / `Manual` chords strictly inside the hole polygon, retreats chord starts by `startOffsetMm` when `offsetStart` is active, and prepends the chop `Cut` segments (`sourceKey` tagged `":cutoff_chop:"`) + `MicrojointGap` rapid links (`":cutoff_link:"`) ending at the hole's entry point.
4. **4-Axis Invariant Guarantee (`ADR-001`):**
   - Every emitted primitive is constructed through `camdetail::splitPrimitive(part.profile, ...)` on `[0, P] × [0, L]`, splitting cleanly across sharp rectangular face boundaries and assigning `evaluateCamSurface(profile, chart, face).normal`, guaranteeing `|pt.normalLocal.x| < 1e-9` and `validateChartCurve == Ok` on 100% of G4 output points.

### 3.2 Viewport Presentation, Effective Length & Sorting Integration
- **`CamPathScene` (`src/core/cam_path_scene.{h,cpp}`) & `TubeViewerWidget.cpp`:**
  - `compensationReferences`: includes contours modified by `innerContour`, `intersectHole`, `weldseam`, `splicing`, `compensation`, or `move` so white raw reference wires appear alongside green crafted wires.
  - `cyanHighlight`: segments from `Cutoff` chop (`":cutoff_chop:"`, solid cyan `#00e5ff`) and `Flycut` (`":flycut_cut:"` solid cyan `#00e5ff`; `":flycut_link:"` dashed cyan `#00e5ff`), matching `TubeKit.exe` `20-X-applied.png` & `38-square-X-result.png`.
  - `displayNormalOverrides`: maps `SP-01` contours to fixed unit vector `(0, u_y, u_z)` so `Display -> Normal vector` draws parallel cyan vectors matching `SP-01/20-vertical.png`.
  - Effective crafted axial span helper `effectiveCraftedLengthMm(part, cache)`: updates viewport header & part card length readout (e.g. `200 -> 198 mm` under `SP-03` `Compensate all section`, returning to `200 mm` on `Clear` / `Undo`).
- **`ResultOrderOptimizer.cpp` (`Sort`):**
  - Preserves `Mark -> Inner Hole -> Hole -> Cutoff` tiers while keeping contours sharing a `FlycutContourIntent::groupId` adjacent in `sequenceIndex` order on every placement.

---

## 4. Qt UI Layout Specification at `1366×768` (`DPR 1.0`, Zero Clipping)

1. **`RibbonToolbar` (`Graphic process` = `598 × 102 px`, total Ribbon `1315 px`):**
   - Sub-col 1 (`74 px`): `2D editing` (`tool-edit`), `Clear ▾` (`tool-clear`)
   - Sub-col 2 (`70 px`, large `67 px` height): `Intersect\nhole` (`tool-hole`, caret `Common` / `Vertical` / `Horizontal`)
   - Sub-col 3 (`88 px`, large `67 px` height): `Weldseam\ncompensation` (`tool-weldseam`, caret `Compensate all section` / `Male and female splicing` / `Weldseam avoidance...`)
   - Sub-col 4 (`102 px`): `Starting point`, `Compensation`, `Inner contour ▾` (`tool-inner`, direct apply + caret `Clear inner contour` / `Clear all inner contour`)
   - Sub-col 5 (`78 px`): `Lead ▾`, `Overcut ▾`, `Outer/Inner` (`tool-outer-inner`)
   - Sub-col 6 (`92 px`): `Reverse ▾`, `Microjoints ▾`, `Cutoff ▾` (`tool-cutoff`: `Conner cutoff`, `Grid`, `Manual cutoff`)
   - Sub-col 7 (`74 px`): `Flycut ▾` (`tool-fly`: `Arc flycut`, `Square hole flycut`), `Move` (`tool-move`), `Bridge` (`tool-bridge`)
2. **Dialogs (all centered & clamped inside `QScreen::availableGeometry()` at `1366×768`):**
   - `MaleFemaleSplicingDialog` (`629 × 579`, title `"Weldseam compensation"`): left 2D L-joint schematic + right `Compensation type` (`Male`, `Female`, `Half weld half male`, `Half weld half female`) + `Offset cut` (`1 mm`) + inline error + `Confirm`/`Cancel`.
   - `WeldseamAvoidanceDialog` (`420 × 310`, title `"Weldseam avoidance"`): `Seam angle (°)`, `Seam width (mm)`, `Relief / offset depth (mm)`, `Scope`, `Confirm`/`Cancel`.
   - `GridCutoffDialog` (`526 × 385`, title `"Grid"`): `Start of cutoff line` (`Coincide hole` / `Offset hole` `0 mm`) + `Non-cross surface hole cutting` (`X cutoff line count` `1`, `Y cutoff line count` `1`) + right 2D schematics + `Confirm`/`Cancel`.
   - `CornerCutoffDialog` (`540 × 432`, title `"Conner cutoff"`): `Start of cutoff line` + `Cross-surface hole cutting` (`Single`/`Double`, `Distance between cutoff line and chamfer` `0 mm`) + right 3D corner schematic + `Confirm`/`Cancel`.
   - `ArcFlycutDialog` (`392 × 308`, title `"Arc flycut"`): `Fitting circle accuracy` (`0.001 mm`), `Max interval between two circles` (`50 mm`), `Sort direction` (`X direction`/`Y direction`), `Flycut by segment` (`200 mm`), `Flycut by surface`, `Confirm`/`Cancel`.
   - `SquareFlycutDialog` (`380 × 298`, title `"Square hole flycut"`): `Allowable distance deviation:` (`1 mm`), `Sort direction` (`X`/`Y`), `Flycut by segment` (`200 mm`), `Flycut by surface`, `Confirm`/`Cancel`.
   - `BridgeDialog` (`410 × 288`, title `"Bridge para"`): `Max bridge distance between 2 curves` (`10 mm`), `Bridge width` (`1 mm`), `Bridge selected` (enabled when $\ge 2$ contours selected) + `Confirm` (enters 2-point pick mode or commits) / `Cancel`.
   - Interactive viewport pick banner (`Manual cutoff` & `Bridge`): prompt label + `Finish` / `Cancel` button + `Esc` & right-click `Cancel cutoff` / `Cancel bridge`.

---

## 5. CTest & Live 1:1 Verification Plan

1. **New Comprehensive Suite `tests/test_special_craft_closure_ui.cpp` (registered in `layer_ui_tests`):**
   - `SP01_IntersectHole_CommonVerticalHorizontal_4AxisEnvelope_NormalDisplay_ClearAndUndo`: tests `Vertical`/`Horizontal`/`Common` eligibility & fail-closed rejection on oblique/orthogonal round & rectangular holes, anti-pinch chart widening, parallel display normals, `Clear intersecting hole`, and `Undo/Redo`.
   - `SP02_InnerContour_ObliqueHoleAndMiterCutoff_ClearSelected_ClearAllNoSelection_AndUndo`: tests `Inner contour` shift on slanted wall hole (`innerWallProjection`) & angled cutoff, `Clear inner contour` on selection, `Clear all inner contour` with empty selection, and `Undo/Redo`.
   - `SP03_SP04_WeldseamCompensateAll_Length198_SeamAvoidance_QuickAndStairHooks_AndMaleFemaleSplicing`: verifies `80×80 R5 t2 L200 Left Z45° -> 198 mm` (`t4 -> 196 mm`), `AP-06 Enable weldseam` & `RS-02` process hooks, all 4 `MaleFemaleSplicingDialog` modes (`629×579`), fail-closed round-tube guard, `Clear weldseam compensation`, and `Undo/Redo`.
   - `GP06_GP08_GP10_CutoffGridCornerManual_FlycutArcSquare_BridgeKeyhole_AndCoexistenceWithWave2A`: verifies `Grid` (`1×1`, `Offset 5`), `Conner cutoff` (`Single`/`Double`, round-tube rejection), `Manual cutoff` 2-point pick + per-line `Undo`, `Arc flycut` (`X`/`Y`/`Segment`) & `Square hole flycut` (deviation + chamfered-rect rejection), `Bridge` (`width 1` & `2`, `maxDistance` guard, `Clear bridge`), and coexistence with `Kerf/Compensation`, `Lead`, `Microjoint`, `Overcut`, `Reverse`, and all 11+ `Clear ▾` commands.
   - `UI_Bounds_1366x768_RibbonAndAllNewDialogs_ZeroTextClipping`: verifies `1366×768` Ribbon fits without horizontal scrollbar and every label/button/checkbox/radio across all new dialogs has zero text clipping or overlap.
   - `E2E_ThreeCycleLtcpG3_AutoNest_Sort_And_G4NormalLaw_AllSpecialAndAdvancedCraft`: builds a multi-part project exercising **all** `SP-01..04` + `Cutoff` + `Flycut` + `Bridge` + `Compensation` + `Lead` + `Microjoint`, runs **3-cycle `.ltcp` G3 Save/Open byte-identity**, **Auto-Nest**, **Sort** (`Along Y` & `By face`), and **G4 `.ltcp` Export + `evaluateCamJob`**, asserting `|pt.normal.x| < 1e-9` on **every single evaluated point**!
2. **Full Repository CTest Gate:** 100% PASS across all existing `877` tests + new `SpecialCraftClosureR60.*` tests (`0` failures).
3. **Side-by-Side Build & Computer Use Lockstep 1:1 Audit:** Build `laser-tube-cam-ui-r60.exe` (preserving `r49..r59` byte-for-byte), run sequential Computer Use at `1366×768` comparing `TubeKit.exe` vs `r60.exe` on identical datasets under `debug_output/boost-special-craft-r60/`, remediate any `REAL_MISMATCH`, write `docs/reviews/qt-wave5/BOOST-SPECIAL-CRAFT-1TO1-AUDIT.md`, close `QT-G02`, leave `0` `laser-tube-cam*` processes running, keep `TubeKit.exe` clean, verify `inspire.mjs verify` `16/16 PASS`, and release desktop control.
