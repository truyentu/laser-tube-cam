# Architecture & Deep Parity Plan (`r62`) — Advanced Nesting & 3D Collision (`QT-G03`) + Dynamic 4-Axis `XYZA` Head Simulation (`QT-G04`)

- **Date:** 2026-11-28
- **Base Binary:** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r61.exe` (`14,651,904` bytes · SHA-256 `2282283CACC77C8A2D7D597FFCA9465A9FD41EA83A0A444962668581C7C80DE8` — preserved byte-for-byte)
- **Target Side-by-Side Binary:** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r62.exe`
- **Authoritative Mechanical Contract (`ADR-001`):** `BUILD_MACHINE_MODE=OFF`; strict 4-axis tube laser kinematics (`X/Y/Z + rotary chuck A`, `|normalLocal.x| < 1e-9` across all G4 `.ltcp` evaluated samples and 4-axis head trajectories; 5-axis bevel/axial-tilt locked fail-closed as `BY_DESIGN_4AXIS`).
- **Authoritative Visual Contract (`2026-11-12` + `UI-FIDELITY.md`):** `+Y_cam` screen-up 3D frame; zero text clipping or control overlap at `1366×768`; all approved baselines (`docs/approved/**`, `16/16`) and historical binaries (`r49..r61`) preserved untouched.

---

## 1. Milestone 0 Live `TubeKit.exe` (`PID 12880`) Audit vs `r61` Codebase

### 1.1 Live Computer Use Evidence Captured on `EmpowerTubekit` (`1366×768`)
Sequential single-operator Computer Use captures stored in `debug_output/boost-nest-sim-r62/`:
1. **Part Context 3D Cutting-Head Simulation (`03a-m0-sort-flyout-opened.png` → `03b-m0-part-simulate-running.png` → `03c-m0-part-simulate-flyout-active.png` → `03d-m0-part-simulate-stopped.png`):**
   - `Sort` ribbon group (`Sort` + `Simulate`) is active in **both Part context and Nest Result context**.
   - Clicking `Simulate` on an un-nested Part (`Part1#`, `Rect 80×40 R0 t2 L240`, left `Concave arc D80 depth 40` + 3 holes) renders the multi-tier red 3D laser cutting head (`BC.BM03E.1002` with dark tier rings), paints already-cut trajectory segments **bright white (`#ffffff`)** while uncut segments keep layer color (`#00ff00` / `#ffff00`), switches `Simulate` to `Stop simulation` (red square), enables speed buttons (`|<`, `<`, `>`, `>|`) and two-way progress slider scrubbing (`0%..100%`), and locks non-simulation ribbon editing until stopped.
   - Clicking `Stop simulation` removes the 3D cutting head, restores full layer contour colors and tube home rotation, and unlocks ribbon actions.
2. **Exact `Auto nesting para` (`NS-01..03`) UIA & Visual Contract (`04a-m0-nest-dialog-opened.png`):**
   - `Applied to`: `All parts` / `Part only` + Stock table (`+`, `-`, `Tube length`, `Tube count`, `Section`).
   - `Nest para`: `Parts interval [2 mm]`, `Tailing length [10 mm]`, `[ ] Utilization prior`, `[✓] Free rotate(circle)`, `[ ] Disable Z rotate`, `[ ] Disable Y rotate`.
   - `Co-edge type`:
     - `[✓] Identical`
     - `[✓] Island co-edge`
     - Indented sub-panel (`panel_IssetSamePath`, enabled when `Island co-edge` is checked):
       - `[ ] apply to same parts only`
       - `Island toolpath`: `"Island chaining cut"` | `"Island triple-cut"` | `"Single part cut"`
   - `Place in tail` (`panel_EndNesting` bottom-left):
     - Row 1: `[ ] Place in tail`, `[Short part ▾ | Long part]`, `( [0 mm] < part length < [0 mm] )`
     - Row 2: `Strategy prefer [Condition ▾ | Material save]`, `Tail interval [0 mm]`
3. **Live `Island co-edge` Nest & 4-Axis `XYZA` Rotary Chuck Simulation (`04b-m0-island-nest-result.png` → `04e..04i`):**
   - Nesting `3 × Part1# (240 mm, Left=Concave arc D80, Right=Straight)` + `1 × Part2# (100 mm, Straight)` with `Identical` + `Island co-edge` produced `L820` (`Remnant 5180`, `Utilization 13.667%`):
     - Joint 1–2 (`x=240`, `Part1#` + `Part1#` Z-flipped): `Identical` shared straight cut (`5`).
     - Joint 2–3 (`x=480`, facing Concave arcs): **`Island co-edge`** touching at tips (`gap=0`) and decomposing into shared straight side segments + enclosed lens-shaped scrap island sub-contours labeled `9_1`, `9_2`, `9_3` (yellow sub-labels) and `9` without double-cutting shared edges.
     - Joint 3–4 (`x=720`, `Part1#` Right Straight + `Part2#` Left Straight): `Identical` shared straight cut (`13`), placing `Part2# (100 mm)` at the tail (`14`).
   - **Critical 4-Axis `XYZA` Simulation Observation (`04g-m0-result-sim-scrubbed-island.png`, `04h-m0-result-sim-stop-flyout.png`):**
     - During 3D simulation, the `BC.BM03E.1002` cutting head remains vertical along screen-up (`+Y_cam = (0, 1, 0)`), translating smoothly in linear `(X, Y, Z)` (axial `X`, standoff/retract height `Y`, lateral face offset `Z`), **while the tube/stock assembly and all contours on it rotate synchronously around the longitudinal chuck axis (`X_cam`) by rotary angle `A`** so the active transverse normal `(0, ny, nz)` aligns straight up `(0, 1, 0)` under the vertical laser nozzle!
4. **`EmpowerTubekit` Clean Restoration (`05b-m0-tubekit-restored-clean.png`):**
   - Two `Ctrl+Z` (`Undo: Auto nest`, `Undo: Quick create part`) returned `EmpowerTubekit` to clean `"No parts added. Please select:"`.

### 1.2 Gap Matrix (`r61` → `r62`)

| ID | Feature / Requirement | `r61` State | `r62` Closure Target |
| :--- | :--- | :--- | :--- |
| `NS-01` | `Island common-line` (`Island co-edge`, `apply to same parts only`, `Island toolpath` 3 modes, zero double-cut decomposition) | Disabled stub checkbox `nestIslandCommonLine` | Enabled in `NestDialog` & `ManualStockDialog`; full boundary/island decomposition in `result_workflow`, `result_scene`, `SimulationTrajectory`, and G4 `cam_job_consumer` |
| `NS-02` | `Place specific parts in tail` (`Short part`/`Long part`, `min < L < max`, `Condition`/`Material save`, `Tail interval`) | Disabled stub checkbox `nestPlaceSpecificTail` | Enabled with full parameter controls in `NestDialog` and solver support in `buildAutoNest` |
| `NS-03` | True 3D Nest Non-Overlap & Collision (miter, concave saddle `SmartArcEnd`, male/female splicing `SP-04`, STEP 3D ends) | Plane-only `deltaTouch` (`beginMiterDeg`/`endMiterDeg`) | 3D perimeter-envelope + `SP-04` male/female tab interlock/standoff + OCCT solid clearance check in Auto-Nest & Manual Nest/Placement |
| `NS-04` | Complete `Nest` / `Manual stock` / `Auto merge` dialog options + atomic Undo/Redo | `AutoMergeDialog` missing `Change cutoff line layer` & `Auto micro connection` | Full `Merge parameter` group (`Change cutoff line layer`, `Enable automatic micro connection` by count/interval, count, size) + `.ltcp` G3 persistence & Undo/Redo |
| `NS-05` | Dynamic 4-Axis `XYZA` `BC.BM03E.1002` Head Simulation (`Part` & `Nest Result`, `Cut`/`Mark`/`Travel`, Speed, Scrubbing, Dynamic Collision Warning) | Result-only ordinal contour highlight; disabled in Part context; no 3D `BC.BM03E.1002` head, white trail, chuck rotation `A`, or dynamic collision | Full 30 FPS 4-axis `XYZA` simulation (`BC.BM03E.1002` stepped 3D head + rotary chuck `A` + white cut trail + lifted `Travel` air links + `PC-12..13` / `SP-01` vector tracking + live head–tube collision warning) on both `Part` and `Nest Result` |

---

## 2. Backward-Compatible `.ltcp` G3 & G4 Schema Design

All new fields use `OPT(member, defaultValue)` in `src/io/LtcpAuthoring.cpp` (and omit default values in `Writer` where needed) so existing `.ltcp` G3/G4 fixtures remain 100% byte-compatible while round-tripping all `r62` states losslessly across 3 Save/Open cycles.

### 2.1 Core Types (`src/core/project_layers.h` & `src/core/result_workflow.h`)
```cpp
enum class IslandToolpathMode { ChainingCut, TripleCut, SinglePartCut };
enum class TailPartPreference { ShortPart, LongPart };
enum class TailStrategyPrefer { Condition, MaterialSave };

struct TailPlacementPolicy {
  bool enabled = false;
  TailPartPreference preference = TailPartPreference::ShortPart;
  double minLengthMm = 0.0;
  double maxLengthMm = 0.0;
  TailStrategyPrefer strategyPrefer = TailStrategyPrefer::Condition;
  double tailIntervalMm = 0.0;
  bool operator==(const TailPlacementPolicy &) const = default;
};
```

- **`ResultStock` optional additions (`OPT`):**
  - `bool allowIdenticalCoEdge = false;`
  - `bool allowIslandCoEdge = false;`
  - `bool islandSamePartsOnly = false;`
  - `IslandToolpathMode islandToolpath = IslandToolpathMode::ChainingCut;`
  - `TailPlacementPolicy tailPolicy{};`
- **`ResultPlacement` optional additions (`OPT`):**
  - `bool islandCoEdgeWithPrev = false;`
  - `IslandToolpathMode islandToolpath = IslandToolpathMode::ChainingCut;`
  - `bool placedInTail = false;`
- **`ResultMergeGroup` optional additions (`OPT`):**
  - `bool changeCutoffLayer = false;`
  - `std::string cutoffLayerId;`
  - `bool autoMicrojoint = false;`
  - `bool microjointByInterval = false;`
  - `int microjointCount = 4;`
  - `double microjointIntervalMm = 50.0;`
  - `double microjointSizeMm = 1.0;`

---

## 3. Algorithms for `QT-G03` (Advanced Nesting & 3D Collision)

### 3.1 True 3D Placement Axial Envelope & Non-Overlap (`deltaTouch3D` + OCCT Clearance)
For any placement `(part, rotationDeg, flipZ)`:
1. Sample perimeter coordinate `s` densely around the cross-section (`N = 144` angular/perimeter bins + exact feature vertices) from:
   - Analytic end-plane slopes `camPlacementEndPlanes(profile, rotationDeg, flipZ)` AND
   - Actual 3D end-cutoff contours (`CutoffEnd::Start`, `CutoffEnd::End` from `SmartArcEnd` concave/convex saddle, `SmartPlaneCut`, `SmartSlotEnd`, STEP imported 3D end loops) AND
   - `MaleFemaleSplicingIntent` (`SP-04`) axial tab protrusions/recesses on each face:
     - Complementary `Male` facing `Female` on matching face intervals interlocks cleanly up to `max(offsetCutMm)` clearance!
     - Clashing `Male` facing `Male` (or `Male` facing flat straight cut) stands off by full tab height `tabHeightMm` so tabs never interpenetrate in 3D!
2. Compute exact minimum collision-free axial step:
   $$\Delta x_{\text{touch,3D}}(A, B) = \max_{b \in [0, N)} \big( x_{\max, A}(\theta_b) - x_{\min, B}(\theta_b) \big)$$
   Notice how this naturally interlocks:
   - Complementary mitered ends (`45°` + `45°` flipped → saves `H \tan 45°`),
   - Concave saddle + convex/concave ends or rotated saddle horns (`04b` / `NS-01` `23-island-result.png`: concave arc + straight interlocks when rotated 90° on square/circle or touches at horn tips with enclosed island when unrotated),
   - `SP-04` `Male` + `Female` mộng ghép!
3. When OCCT 3D solids are present (`LTC_HAS_OCCT` + `PartDrawSpec` / STEP shapes in `DocumentController`), verify zero 3D solid overlap via axial clearance / `BRepAlgoAPI_Common` volume check (`< 1e-3 mm³`) when `gapMm > 0` or non-co-edge!

### 3.2 `Island common-line` (`NS-01`) Qualification & Zero-Double-Cut Decomposition
1. **Qualification (`canIslandCoEdgeJoin`):**
   - Requires `j > 0`, valid section symmetry rotations/flips, `!prev` and `!curr` cutoff disabled/moved, and if `applyToSamePartsOnly` is true, `prev.partId == curr.partId` (or matching `originPartId`).
   - Facing cutoffs (`prevEnd` on `prev` at `prev.offsetMm`, `currStart` on `curr` at `curr.offsetMm` with `gap = 0`, `curr.offsetMm = prev.offsetMm + deltaTouch3D(prev, curr)`) qualify for **Identical co-edge** (`coEdgeWithPrev = true`) when their transformed 3D cutoff curves coincide everywhere (`max_s |x_prev(s) - x_curr(s)| <= tol::gapClose`).
   - Otherwise, they qualify for **Island co-edge** (`islandCoEdgeWithPrev = true`) when:
     - Either they share at least one coincident face/arc span (`|x_prev(s) - x_curr(s)| <= tol::gapClose` over length `>= 1.0 mm`, e.g., two facing concave arcs on a rectangular tube sharing both side walls while enclosing a top/bottom lens scrap island as in `04b-m0-island-nest-result.png`), **OR**
     - At least one facing end is non-straight (concave arc / miter / notched cutoff) touching at `gap = 0` (`min_s (x_curr(s) - x_prev(s)) <= tol::gapClose`) enclosing bounded scrap island pocket(s) `x_curr(s) > x_prev(s)`!
2. **Decomposition without Double-Cutting (`decomposeIslandJoint`):**
   - Partition `curr`'s facing cutoff polyline/segments against `prev`'s facing cutoff in stock `(x, y, z)` / `(x, s)` space into:
     - **Coincident shared spans** (`dist3D(pt, prevCutoff) <= tol::gapClose`): cut **ONCE** by `prev`'s facing cutoff; **suppressed** on `curr`'s facing cutoff (`0` duplicate cut segments!).
     - **Residual scrap island arcs/spans** (`dist3D > tol::gapClose`): emitted according to `IslandToolpathMode`:
       - `ChainingCut`: continuous chained pass ordering residual spans end-to-end with `prev`'s cutoff.
       - `TripleCut`: splits enclosed bi-lobe / lens island into 3 distinct sub-passes (`N_1`, `N_2`, `N_3` sub-labels in `ResultScene`, matching `EmpowerTubekit` `04b`!) before final severing.
       - `SinglePartCut`: `prev` cuts its full end contour first; `curr` cuts ONLY the non-coincident residual island segments (`N_1`, `N_2`, ...) with zero overlap on `prev`'s already-cut spans.
   - Propagates identically to:
     - `ResultScene` (3D viewport & `N_1..N_k` yellow sub-labels),
     - `SimulationTrajectory` (dynamic 3D `BC.BM03E.1002` head traces `prev` + non-overlapping `N_1..N_k` residual spans without re-cutting shared segments),
     - `cam_job_consumer.cpp` (`countCamJobSamples` & `evaluateCamJob` skip coincident segments on `coEdgeWithPrev` and `islandCoEdgeWithPrev`, guaranteeing **zero double-cutting** and `|pt.normal.x| < 1e-9` on every G4 sample!).

### 3.3 `Place specific parts in tail` (`NS-02`)
When `request.tailPolicy.enabled == true`:
1. Filter qualifying tail parts:
   - Length window: `(minLengthMm <= 0 || L > minLengthMm) && (maxLengthMm <= 0 || L < maxLengthMm)`.
   - Ordering within tail candidates:
     - `ShortPart`: ascending `lengthMm` (shortest qualifying parts prioritized for tail).
     - `LongPart`: descending `lengthMm` (longest qualifying parts prioritized for tail).
2. Strategy execution on each stock bar:
   - `Condition`: reserves at least 1 qualifying tail part (if remaining demand > 0) for the final tail zone of the bar, separated from body placements (or between tail placements) by `effectiveTailGap = tailIntervalMm > 0 ? tailIntervalMm : gapMm`, packing non-tail body parts first and appending qualifying tail part(s) at the end (`placedInTail = true`).
   - `MaterialSave`: evaluates full-bar utilization across candidate combinations first to maximize `usedSpanMm / stockLengthMm`, then orders placements on the winning bar so qualifying tail parts occupy the tail end (`placedInTail = true`) with `tailIntervalMm` spacing when specified.

### 3.4 `AutoMergeDialog` Full Options (`NS-04`)
Extend `AutoMergeRequest` & `AutoMergeDialog` (`src/ui/dialogs/LayerDialogs.{h,cpp}`) with:
- `Merge parameter` group:
  - `changeCutoffLayer` (`QCheckBox` `"mergeChangeCutoffLayer"`) + `cutoffLayerCombo` (`QComboBox` `"mergeCutoffLayerCombo"`, `Layer 1..8`, default `Layer 2`). When checked, updates assigned `layerId` on internal cutoff bindings of merged placements (or records `cutoffLayerId` on `ResultMergeGroup` + `LayerPart` if shared safely) atomically.
  - `autoMicrojoint` (`QCheckBox` `"mergeAutoMicrojoint"`, `"Enable automatic micro connection"`):
    - Mode combo `"mergeMicrojointMode"`: `"Microjoint by count"` / `"Microjoint by interval"`
    - Count/Interval spin/edit `"mergeMicrojointValue"` (default `4` / `50 mm`)
    - Size edit `"mergeMicrojointSize"` (default `1 mm`)
    - Persisted losslessly on `ResultMergeGroup` across `.ltcp` G3 Save/Open and Undo/Redo, while preserving the existing `MP-R01` G4 grouped-result export guard (`"Grouped Result export is unsupported..."`) expected by `test_merge.cpp` and `test_manual_merge_ui.cpp`.

---

## 4. Architecture for `QT-G04` (Dynamic 4-Axis `XYZA` Head Simulation)

### 4.1 `SimulationTrajectory` Engine (`src/ui/SimulationTrajectory.{h,cpp}`)
Builds a unified, deterministic `SimTrajectory4Axis` from **either**:
- **Part Context:** `CamPathScene` / `CamSourcePaths` + `CamProfile` + `CraftState` + `ContourVectorProfile` (`PC-12..13`), filtered by `workspace.selected` if non-empty (or all enabled contours in part order if empty).
- **Nest Result Context:** `ResultScene` + `LayerResult::order` (honoring `Sort along Y`, `Sort by face` S-form, `Manual sort`, static `|< < > >|` reorder, `Island` decomposed contours, `Flycut`, `Bridge`, `Cutoff`, `Split long hole`, and `resultContourSelection_` if non-empty).

Each `SimSample4Axis` contains:
- `double cumulativeDistMm`, `double progressPct` (`0.0 .. 100.0`)
- `Vec3 localPos` (point on tube/stock in local `(x, y, z)`)
- `Vec3 localNormal` `(0, ny, nz)` strictly satisfying `|localNormal.x| < 1e-9` (`ADR-001`), honoring:
  1. `SP-01` segment fixed normals (`:pcinorm_v+`, `:pcinorm_v-`, `:pcinorm_h+`, `:pcinorm_h-`, `:pcinorm_a=...`),
  2. `PC-12..13` `ContourVectorProfile` interpolated transverse vector angle,
  3. Analytic `evaluateCamSurface` / section outward normal `(0, ny, nz)`.
- `double rotaryChuckAngleDeg` (`thetaDeg = atan2(-nz, ny) * 180 / pi`, unwrapped continuously across samples for smooth rotary chuck motion without `±180°` snaps!)
- `Vec3 worldNozzleTip` (`R_x(theta) * localPos + (0, standoffMm + liftMm, 0)`)
- `SimMotionRole role`: `Cut`, `Mark`, `Lead`, `Travel`, `MicrojointGap`
  - Between consecutive contours (and across `MicrojointGap` / `Flycut` beam-off links): inserts lifted `Travel` air transition (`parabolic/trapezoidal lift` up to `retractLiftMm = 18.0 mm` for inter-contour rapids, `2.0 mm` low skim for `Flycut` links) while simultaneously interpolating rotary chuck `A`!
- `int contourIndex`, `std::string contourKey`
- `bool headCollision` + `std::string collisionDetail`:
  - Evaluates the 3D stepped envelope of **`BC.BM03E.1002`** (nozzle tip cone `Ø3→Ø16` over `0..16 mm`, lower collar `Ø22` over `16..31 mm`, middle cone `Ø22→Ø40` over `31..76 mm`, upper body `Ø72` over `76..160 mm`) oriented along `localNormal` at `localPos + localNormal * (followHeightMm + liftMm)` against cross-section walls/flanges (`HBeam`, `Channel`, `Angle`, `CSteel`, `TSteel`, concave pockets) with `allowanceMm` clearance!
  - Notably: on `H-beam` web cutting with raw vertical vector (`0°`), `BC.BM03E.1002` collides with the upper flange (`headCollision = true`); after running `PC-12 Auto anti-collision`, tilted transverse vectors clear the flange (`headCollision = false`)!

### 4.2 3D Viewport Rendering in `TubeViewerWidget` (`BC.BM03E.1002` + Chuck `A` + White Trail + Collision Alert)
1. **Authentic `BC.BM03E.1002` Multi-Tier 3D OCCT Head (`createCuttingHeadShape`):**
   - Constructed along `+Y_cam` (`gp_Ax2(gp_Pnt(0,0,0), gp_Dir(0,1,0))`) using OCCT `BRepPrimAPI_MakeCone` + `BRepPrimAPI_MakeCylinder` compound with visible tier edges (`SetFaceBoundaryDraw(Standard_True)`), matching `EmpowerTubekit`'s red stepped cutting head (`03b-m0-part-simulate-running.png`) 1:1:
     - Focal laser beam tip (`0 .. standoff`),
     - Tier 1 slender nozzle cone (`r = 1.5 → 8 mm`, `h = 16 mm`),
     - Tier 2 nozzle collar cylinder (`r = 11 mm`, `h = 15 mm`),
     - Tier 3 tapered middle cone (`r = 11 → 20 mm`, `h = 45 mm`),
     - Tier 4 neck cone (`r = 20 → 36 mm`, `h = 24 mm`),
     - Tier 5 upper head body cylinder (`r = 36 mm`, `h = 95 mm`).
   - Color & beam state feedback:
     - `Cut` / `Lead`: bright TubeKit red (`#e60000`) + glowing core tip.
     - `Mark`: amber/gold (`#ff9900`) engraving state.
     - `Travel` / `MicrojointGap`: cool steel/orange-dimmed lifted head (`beam OFF`) + dashed yellow rapid link overlay.
     - `headCollision == true`: flashing bright magenta/crimson warning (`#ff1744`) + red 3D interference ring at collision point + non-occluding top-right HUD banner `"⚠ Head collision (BC.BM03E.1002)"`!
2. **Real-Time `O(1)` 4-Axis `XYZA` Frame Update (`applySimulationState`):**
   - Rotates tube body, placement bodies, and contour wires around `gp_Ax1(gp_Pnt(0,0,0), gp_Dir(1,0,0))` by `thetaRad` via `context->SetLocation(...)` (`O(1)` GPU transform, zero remeshing!).
   - Translates `BC.BM03E.1002` head to `worldNozzleTip` via `context->SetLocation(...)`.
   - Renders completed cut/mark segments up to `progressPct` as a thick **bright white (`#ffffff`, width `3.2`)** trail `AIS_Shape` (also rotated by `thetaRad`), matching `03c` and `04g` 1:1!
3. **Timer & Control Invariants (`MainWindow`):**
   - Preserves `resultPlaybackTimer_` at `160 ms` advancing integer `reviewProgress` by `2 * speedMultiplier` (preserving `WorkflowUi.ReviewTimerUsesSpeedAndCompletionRestartAndPauseRetainPosition` `firstProgress == 8` at `4×`!), while a companion `33 ms` (~30 FPS) `simRenderTimer_` interpolates continuous `double simExactPct_` smoothly between ticks!
   - Dragging or setting `reviewProgress` (`0..100`) scrubs `simExactPct_` two-way in real time (both while playing and while paused/idle when > 0!).
   - Clicking `|<`, `<`, `>`, `>|` while **simulating** adjusts speed / jumps to start/end (`|<` → `0%`, `<` → slower speed step, `>` → faster speed step, `>|` → `100%` or max speed), while when **stopped** with 1 contour selected in Result context preserves static contour reorder (`test_workflow_ui.cpp` compatible!).
   - Ribbon `Sort` menu gains `"Simulate"` (`tool-simulate`) enabled in both Part context and Result context so clicking Ribbon `Sort -> Simulate` triggers `playBtn_->click()` directly (compiling `CamPaths` first if needed in Part context)!

---

## 5. `1366×768` Zero-Clipping UI Bounds & Full CTest Matrix

- **`NestDialog` (`LayerDialogs.cpp`):** Sized at `780 × 548` (`<= 1366×768` with wide margin), cleanly housing `Applied to`, stock table (`nestPartsTable` keeping exact 2 persistent line edits per row for `StockPersistentInputsStartIdleAfterDialogShows`), `Place in tail` (`nestTailPlacement` with `nestPlaceSpecificTail`, `nestTailPartType`, `nestTailMinLength`, `nestTailMaxLength`, `nestTailStrategyPrefer`, `nestTailInterval`), `Nest para` (`nestParameters`), and `Co-edge type` (`nestCommonLine` with `nestIdenticalCommonLine`, `nestIslandCommonLine`, `nestIslandSamePartsOnly`, `nestIslandToolpath`).
- **`ManualStockDialog` (`LayerDialogs.cpp`):** Exposes co-edge policy (`Identical` + `Island co-edge` + `Island toolpath`) cleanly within `520 × 360`.
- **`AutoMergeDialog` (`LayerDialogs.cpp`):** Sized at `500 × 450`, housing `Applied to`, `Merge condition`, and `Merge parameter` (`mergeChangeCutoffLayer`, `mergeCutoffLayerCombo`, `mergeAutoMicrojoint`, `mergeMicrojointMode`, `mergeMicrojointValue`, `mergeMicrojointSize`) with zero text clipping.
- **New E2E Test Suite:** `tests/test_advanced_nest_and_sim_closure_ui.cpp` (linked into `layer_ui_tests`) covering:
  1. `Island common-line` (`ChainingCut`, `TripleCut`, `SinglePartCut`, `applyToSamePartsOnly`, zero double-cut sample count proof, concave-arc interlocking span savings).
  2. `Place specific parts in tail` (`ShortPart` vs `LongPart`, `min < L < max`, `Condition` vs `MaterialSave`, `Tail interval`).
  3. 3D Nest collision prevention (`45°` miter, concave saddle `SmartArcEnd`, `SP-04` Male+Female interlock vs Male+Male standoff, Auto-Nest & Manual Placement rotate/flip, atomic Undo/Redo).
  4. `AutoMergeDialog` full options + Undo/Redo.
  5. Dynamic 4-axis `XYZA` `BC.BM03E.1002` simulation on **both `Part context` and `Nest Result context`** (`Play`/`Pause`/`Stop`/`Speed`/two-way `0..100%` scrubbing, `|localNormal.x| < 1e-9`, rotary chuck `A`, white cut trail, lifted `Travel`, `SP-01` & `PC-12..13` vector tracking, and `H-beam` flange collision detection before vs after `PC-12` auto anti-collision).
  6. `1366×768` widget geometry & zero-clipping verification across `NestDialog`, `ManualStockDialog`, `AutoMergeDialog`, and `camPlayback`.
  7. 3-cycle `.ltcp` G3 lossless Save/Open round-trip + `.ltcp` G4 export proving `|pt.normal.x| < 1e-9` across 100% of evaluated points.
