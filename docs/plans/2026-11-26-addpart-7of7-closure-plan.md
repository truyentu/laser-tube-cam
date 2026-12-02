# Architecture & 1:1 Parity Closure Plan — `Add part` (7/7) & `2D editing` (`r58` → `r59`)

- **Date:** `2026-11-26` (`Asia/Bangkok`)
- **Base Build (`r58`, preserved byte-for-byte):** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r58.exe` (`11,560,960` bytes · SHA-256 `C07A892B8FF1D393C65803315C2602D3DA28DE157D7CAE67B94A5906BC9E13ED`)
- **Target Side-by-Side Build (`r59`):** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r59.exe` (preserving `r49..r58` and all `16/16` frozen baselines under `docs/approved/**` byte-for-byte)
- **Reference Authority:** Live `EmpowerTubekit` (`C:\RayToolSoftWare\TubeKit\TubeKit.exe`, `PID 13132`), `docs/raytools/TubeKit.pdf` (pp. 12–33, 75), `docs/full-survey/cards/AP-01..06.md`, `docs/full-survey/cards/RS-01..02.md`, `docs/ui-inspire/UI-FIDELITY.md`, and `ADR-001` (4-axis vertical head `|normalLocal.x| < 1e-9`, `BUILD_MACHINE_MODE=OFF`).

---

## 1. Milestone 0 — Static Code vs Reference Audit (`AP-01..06` & `RS-01..02`)

| Menu Index / Scope | Spec Card & Manual | Current `r58` State | Gaps / Bugs Identified for `r59` Closure |
| --- | --- | --- | --- |
| **1. `Add from file(U)`** | `AP-04` (PDF 12–13, 75) | `ImportDialog` (`1034×708`) supports `Auto/X/Y/Z/Manual < >` and `Profile / section steel` on 5 closed + open steel profiles; `onlyOuterWall`, `nestedHoleRecognition`, and `identifyMarkingLayer` are disabled in UI and rejected in `DocumentController::importStep`. | 1. Enable `Only recognize outer wall`, `Nested hole recognition`, and `Identify marking layer` in `ImportDialog` + `DocumentController::importStep`.<br>2. Implement outer-wall-only single-skin/nominal `1.0 mm` wall mode in `OcctTubeAnalyzer` (preserving `G3Step.ProfileMismatchAndUnsupportedOptionPreserveLiveDocumentAndSelection` when tampered onto a `2.0 mm` 2-wall recipe while passing genuine 3-cycle G3 round-trip).<br>3. Implement 2D unwrapped chart nested-hole containment ordering (`parentId`) and blind/shallow pocket `Mark` (`Layer 8`) classification in `RecognitionStage` / `DocumentController`.<br>4. Support project-codec `.modelpart`/`.eedf` import in `ImportDialog` while keeping explicit fail-closed errors for proprietary OEM binary `.eedf` and arbitrary freeform STEP. |
| **2. `Add standard part(V)`** | `AP-03` (PDF 13) | `StandardPartDialog` (`511×348`) implements all 5 closed profiles (`Circle`, `Square`, `Rectangle`, `Ellipse`, `Stadium`), `Left/Right end surface` `X/Z` radios, and `Stadium` `w > h` + `R = h/2` sync. | Audit 1:1 defaults (`Tube length = 200 mm` default alignment vs existing `100 mm` tests: preserve test-checked defaults while ensuring full `(-90°, 90°)` `X/Z` miter/bevel end cuts, immediate `R = h/2` update, and 0 text clipping across all 5 shapes). |
| **3. `Add wrapping part(W)`** | `AP-05` (PDF 14) | `WrappingPartDialog` (`511×369`) implements 5 closed profiles, `Rotate angle`, `Wrap starting`, `Left/Right section distance`, and `Nested hole recognition`. | 1. **Bug fix (`DxfWrapStage.cpp:284`):** When `hasEndCutoffs == true`, prepending `makeEndCutoff(1, ...)` increments `f.id` by `+1` without updating `f.parentId` from `nestedHoleRecognition`. Fix `f.parentId` remapping.<br>2. **Tiny DXF contour filtering (`AP-05`):** Filter degenerate/micro DXF debris contours (`span < 0.1 mm` and `perimeter < 0.1 mm`) during wrapping when valid primary contours exist, while still rejecting all-micro/zero-span files cleanly. |
| **4. `Draw part (X)`** | `AP-01..02` (PDF 14–18) | Closed 1:1 in `r58` (`BOOST-DRAWPART-1TO1-AUDIT.md`, `RM-01..RM-09`). | Preserve 100% (`0` regressions across all `SmartDrawUi` & `PartBuilderSmartDraw` tests). |
| **5. `Add railing part`** | `RS-01` (PDF 18–23) | Opens placeholder `authoringScopeNotice`. | Build full `AddRailingPartDialog` (`943×624`) + parametric 4-axis OCCT generator (`buildRailingPartSpec`) + `✎` re-edit integration + single-step `Undo`. |
| **6. `Quick create part` & `2D editing`** | `AP-06` (PDF 23–25) | `Quick create part` opens `authoringScopeNotice`; `Ribbon -> 2D editing` opens `MoveGraphicDialog` instead of unfolded 2D editor. | 1. Build full `QuickCreatePartDialog` (`1350×700`, multi-tab, 5 end cuts, 4 spacing modes, 4 hole shapes, Single/Reverse/Through, Mark, vector `Text label`, collapsible 3D/2D `Preview`, batch `Confirm`/`Undo`).<br>2. Build full `TwoDEditingDialog` (`1188×700`, unfolded `[0, P] × [0, L]` 2D CAD canvas + live 3D `TubeViewerWidget`, `Line`/`Rectangle`/`Circle`/`pline`/`Size`/`Array`/`Geometric Transformation`/`Move`, `L1..L8` layer assignment, internal `Undo/Redo`, `Complete -> Save/Cancel`), keeping `Move graphic` accessible on `"tool-edit"` submenu (`directProcess = true`). |
| **7. `Dismantling of stair railings`** | `RS-02` (PDF 25–33) | Opens placeholder `authoringScopeNotice`. | Build full 4-page `StairRailingDialog` (`1131×700`) + exact 3D assembly decomposition (`Face tube`, `Column`, `Horizontal rail`, `Vertical post` with `Mark` vs `Insert` tenon depths & BOM table) + atomic batch `Generate part` with 1-step `Undo`. |

---

## 2. Exact Mathematical & Geometric Specifications

### 2.1 `AP-06` — `Quick create part` Formulas
- **Hole Distribution Modes** (on tube length $L_{\text{basic}}$, hole axial span $w_h$, hole count $N \ge 1$):
  1. `Equal spacing`: $g = \frac{L_{\text{basic}} - N \cdot w_h}{N + 1}$, `interval = head = tail = g`.
  2. `Middle fixed and both ends equal spacing`: user specifies `interval` $g_m$; `head = tail` $= \frac{L_{\text{basic}} - N \cdot w_h - (N - 1) g_m}{2}$ ($N \ge 2$; for $N = 1$, `head = tail` $= \frac{L_{\text{basic}} - w_h}{2}$).
  3. `Both ends fixed and middle equal spacing`: user specifies `head` $g_1$ and `tail` $g_2$; for $N \ge 2$, `interval` $= \frac{L_{\text{basic}} - N \cdot w_h - g_1 - g_2}{N - 1}$ (for $N = 1$, `tail` $= L_{\text{basic}} - w_h - g_1$, `interval = 0`).
  4. `Unequal multi-hole spacing`: user specifies `head` $g_1$ and custom gap list $g_{m,1}, \dots, g_{m,N-1}$ (defaulting to equal gaps when single scalar entered); `tail` $= L_{\text{basic}} - N \cdot w_h - g_1 - \sum_{k=1}^{N-1} g_{m,k}$.
  - Guard: fail closed inline if $N < 0$, or if $N \ge 1$ and any computed `head < 0`, `tail < 0`, or hole center falls outside $(0, L_{\text{total}})$.
- **5 End Surface Types** (`Left end surface`, `Right end surface`):
  1. `Straight cut`: flat plane rotated by `Bevel angle` ($X_{\text{tk}}$) / `Bevel angle Z` ($Z_{\text{tk}}$) via `SmartPlaneCut`; end depth $d_{\text{end}} = D_{\text{span}} \tan|\beta|$.
  2. `Concave arc`: cylindrical saddle cope (`SmartArcEnd`, `crownCutMode = false`, `reverseAxis = true`) parameterized by mating cylinder `Dia` ($D_{\text{arc}} \ge H_{\text{span}}$, default $50.10\text{ mm}$) with optional `[x] Bevel angle` / `[ ] Bevel angle Z` toggles and exact sagitta depth $d_{\text{end}} = R_{\text{arc}} - \sqrt{R_{\text{arc}}^2 - (H_{\text{span}}/2)^2}$ (`Dia = 50.10 mm` on `Circle D50` $\Rightarrow d_{\text{end}} = \mathbf{23.468\text{ mm}}$, `Total length = 123.468 mm`).
  3. `Convex arc`: rounded convex crown (`SmartArcEnd`, `crownCutMode = true`) parameterized by `Dia` ($D_{\text{arc}} \ge H_{\text{span}}$) with exact sagitta depth $d_{\text{end}} = R_{\text{arc}} - \sqrt{R_{\text{arc}}^2 - (H_{\text{span}}/2)^2}$.
  4. `Concave rhombus`: inward V-notch chevron (`SmartArcEnd`, `endProfileKind = ConcaveRhombus`) with axial depth $d_{\text{end}}$.
  5. `Convex rhombus`: outward V-point chevron (`SmartArcEnd`, `endProfileKind = ConvexRhombus`) with axial depth $d_{\text{end}}$.
  - Coupled lengths: `Basic` / `Single side` match straight-side length $L_{\text{basic}}$ when one end is straight and the other is `Concave/Convex arc` (`100 mm` / `100 mm` / `123.468 mm` per `AP-06/07a`); `Total length` $= L_{\text{basic}} + d_{\text{left}} + d_{\text{right}}$.

### 2.2 `RS-01` — `Add railing part` Formulas (`943×624`)
- **Angle Config**:
  - `Angle(θ)` mode: $\theta \in [15^\circ, 165^\circ]$ (default $80^\circ$, miter tilt off perpendicular $\beta = 90^\circ - \theta = 10^\circ$).
  - `Ratio` mode (`Railing W`, `Railing H`): $\theta = 90^\circ - \arctan2(H, W) \cdot \frac{180^\circ}{\pi}$.
- **End Cuts**:
  - `End surface tube = Rectangle`: parallel flat miter cuts at angle $\beta = 90^\circ - \theta$ on both ends (`Measure length = 500 mm`, `Circle D50`, $\theta = 80^\circ \Rightarrow L_{\text{actual}} = 500 + 50 \tan 10^\circ = \mathbf{508.816\text{ mm}}$, matching `RS-01/19-after-refresh.png` to `0.001 mm`).
  - `End surface tube = Circle` (`Dia = D_end`): inclined cylindrical saddle copes (`SmartArcEnd` with `radiusMm = D_end / 2`, `tiltDeg = β`).
- **Tube Surface Holes** (enabled when `Select part == Horizontal rail` and `Tube surface hole` checked):
  - Horizontal clear span $L_h = L_{\text{measure}} \sin\theta$; horizontal post span $A$.
  - `Distributed` end gap:
    - `Hole count = N`: $g_h = \frac{L_h - N \cdot A}{N + 1}$.
    - `Max interval = M`: $N = \max\left(1, \left\lceil \frac{L_h - M}{A + M} \right\rceil\right)$, $g_h = \frac{L_h - N \cdot A}{N + 1}$.
  - `Custom` end gap $e_h$:
    - `Hole count = N`: for $N \ge 2$, $g_h = \frac{L_h - N \cdot A - 2 e_h}{N - 1}$; for $N = 1$, $e_h = \frac{L_h - A}{2}$.
    - `Max interval = M`: $N = \max\left(2, 1 + \left\lceil \frac{L_h - 2 e_h - A}{A + M} \right\rceil\right)$, $g_h = \frac{L_h - N \cdot A - 2 e_h}{N - 1}$.
  - Along-rail hole position $k \in \{0, \dots, N-1\}$: $x_k = x_{\text{startOffset}} + \frac{e_{h,\text{eff}} + A/2 + k(A + g_h)}{\sin\theta}$, inclined by $\beta = 90^\circ - \theta$, `One side` (`Single`) vs `Two-side` (`Through`), `Mark` (`L8`) vs `Insert` (`L1`).

### 2.3 `RS-02` — `Dismantling of stair railings` Exact Assembly Model (`1131×700`)
- **Slope Angle $\alpha$**: `guardrail` $\Rightarrow \alpha = 0^\circ$; `handrail` $\Rightarrow \alpha = \text{Angle}$ (default $30^\circ$) or $\arctan2(\text{Step H}, \text{Step W})$ (`500, 250` $\Rightarrow \mathbf{26.565^\circ}$).
- **Clear Section Span along Face Tube** (for $N_{\text{sec}} \in \{1,2,3\}$, $N_{\text{col}} = N_{\text{sec}} + 1 + (N_{\text{sec}} - 1) \cdot \mathbb{I}_{\text{doubleMid}}$):
  $$\text{SectionLength} = \frac{L_{\text{face}} - \frac{L_{\text{left}} + L_{\text{right}} + N_{\text{col}} W_{\text{col}} + (N_{\text{sec}} - 1) G_{\text{mid}}}{\cos\alpha}}{N_{\text{sec}}}$$
  Matches `1688.231 mm` ($1\text{ sec}, 30^\circ$), `829.682 mm` ($2\text{ sec}, 30^\circ$), `835.09 mm` ($2\text{ sec}, 26.565^\circ$), and `772.761 mm` (manual `800` + double column `50`).
- **BOM Reference & Actual 3D Solid Lengths**:
  1. `Face tube`: $L_{\text{face}} + 2 \cdot E_{\text{face}}$ (`2000 mm`), with column connection `Mark` (`L8`) or `Insert` (`L1`) holes.
  2. `Column`:
     - `Location A = Mark`: BOM ref $= L_{\text{col}} + E_{\text{col}} + \frac{W_{\text{col}}}{2}\tan\alpha + \frac{H_{\text{face}}}{2\cos\alpha}$ (`523.02 mm`), top cut = saddle cope (`Circle`) or miter (`Rect`); rail side `Mark`/`Insert` holes per column role (`Left`, `Middle`, `Right`).
     - `Location A = Insert` (tenon depth $d_A$): BOM ref $= L_{\text{col}} + E_{\text{col}} + W_{\text{col}}\tan\alpha + d_A$ (`514.5 mm`), top cut = sloped tenon plane.
  3. `Horizontal rail`: BOM ref $= \text{SectionLength} + \frac{W_{\text{col}}}{\cos\alpha}$ (`863.04 mm`); actual part = clear span (+ $2 d_B$ if `Location B = Insert`) with end saddle/miter cuts and vertical-post `Mark`/`Insert` contours (bottom face on upper bar, top face on lower bar).
  4. `Vertical post`: BOM ref $H_{\text{cc}} = L_{\text{col}} + W_{\text{col}}\tan\alpha - S_{\text{upper}} - S_{\text{lower}} - \frac{H_{\text{rail}}}{\cos\alpha}$ (`392.38 mm`); actual 3D OCCT saddle-cut length $= H_{\text{cc}} - 2\sqrt{R_{\text{rail}}^2 - r_{\text{post}}^2}$ (`382.425 mm` when `Location C = Mark`, or $+ 2 d_C$ when `Location C = Insert`).

---

## 3. G3 `.ltcp` Schema & 4-Axis G4 Invariants

1. **Backward-Compatible Optional Extensions in `LtcpAuthoring.cpp` (`OPT(...)`):**
   - `SmartArcEnd`: `OPT(tiltDeg, 0.0)`, `OPT(endProfileKind, EndCutProfileKind::Arc)`.
   - `CamTwoDContour` / `CamSourceRecipe`: `OPT(twoDEdits, std::vector<CamTwoDContour>{})` storing exact unwrapped `(xMm, sMm)` primitives (`ChartLine` / `ChartArc`), `closed`, and `layerId` (`L1..L8`).
   - `TubeDocument` / `DocumentController`: `appendSourcesBatch(std::vector<LibraryPart>)` pushes **one** `HistoryEntry` so `Quick create part` (multi-tab) and `Dismantling of stair railings` (multi-part BOM) roll back cleanly in a single `Undo` step and restore in `Redo`.
2. **4-Axis Mechanical Law (`ADR-001`):**
   - `BUILD_MACHINE_MODE=OFF`.
   - Every contour emitted by `AP-03..06` and `RS-01..02` projects onto the 4-axis stock chart via `OcctPartBuilder` / `ISurfaceMapper` / `CamPathProducer`, satisfying `|pt.normalLocal.x| < 1e-9` across all G4 `.ltcp` exports.
   - Any 5-axis bevel option (`Offset cut`, `F/M joint`, or out-of-domain freeform STEP / proprietary OEM binary `.eedf`) fails closed inline with an explicit diagnostic message.

---

## 4. UI Layout Plan at `1366×768` (`DPR 1.0`)

- `ImportDialog` (`1034×708`): existing B02 layout preserved; `nestedHoleCheck_`, `onlyOuterWallCheck_`, `markingLayerCheck_` enabled in `#importOptions`; `.eedf`/`.modelpart` added to file filter.
- `StandardPartDialog` (`511×348`) & `WrappingPartDialog` (`511×369`): existing B01 / AD-R01-P1 layouts preserved 1:1.
- `QuickCreatePartDialog` (`1340×696`, centered inside `1366×768` work area):
  - Top `Tube para` group (`Section`, `R-angle radius`, `Height`, `Width`/`Dia`, `Tube length`, `Thickness`, `Interference between hole and cutoff lines`, `Marking layer`).
  - Middle `Part para` tab bar (`Part1#`, `+`, `×`, `Copy part`), length/count/end-cut rows, `Hole para` 13-column table, and `Text label` 9-column table inside a clean vertical scroll area, plus toggleable right `Preview` drawer (`◀`/`▶`).
  - Bottom footer: inline validation error banner + `Confirm` / `Cancel`.
- `TwoDEditingDialog` (`1188×696`, centered inside `1366×768`):
  - Title bar with QAT (`Import DXF`, `Undo`, `Redo`), top Ribbon (`View`: `Display`, `Measure`; `graphic drawing`: `Line`, `Rectangle`, `Circle`, `pline`, `Size`, `Array`, `Geometric Transformation`, `Position settings`, `Adsorption setting`, `Process Settings`; `Sort`: `Manual sort`; `Complete ▾` -> `Save` / `Cancel`).
  - Left `220px` live 3D `TubeViewerWidget` (`Display`/`View` combos), center dark `#26292e` unfolded 2D CAD canvas `[0, P] × [0, L]` with rulers, bend lines, start markers & direction arrows, right `28px` 8-layer color strip (`✓`/`×` + `L1..L8`).
  - Bottom interactive command log + `Move [10 mm]` directional step bar.
- `AddRailingPartDialog` (`943×624`):
  - Header (`Add railing part` / `Enter para to create single part`), `Select part` 4-radio bar, left column (`Part para`, `Angle config`, `End surface para`), middle `Tube surface hole` group, right dark `#22252a` assembly highlight + live 3D preview toggle, bottom `Confirm` / `Cancel`.
- `StairRailingDialog` (`1131×696`):
  - Top left 4 step tabs (`appearance style`, `Armrest param`, `Relative position`, `Processing List`), bottom left `Previous step` / `Next` / `Generate part`, right interactive stair assembly canvas with top header (`Angle: XX.XXX°`, `Annotation`, `Initial position`, green `Generate part`).

---

## 5. CTest Verification Plan (Target: 100% PASS, 0 Failures)

1. **`test_import_ui.cpp` & `test_recognition.cpp` (`M1`):**
   - `AP-04` `onlyOuterWall`, `nestedHoleRecognition`, `identifyMarkingLayer` (`L8`), `.modelpart`/`.eedf` project codec import, and OEM binary `.eedf` fail-closed guard (while keeping `G3Step.ProfileMismatchAndUnsupportedOptionPreserveLiveDocumentAndSelection` untouched and passing).
2. **`test_dxf_wrap.cpp` & `test_smart_draw_ui.cpp` (`M1`):**
   - `AP-03` 5 closed sections + `X/Z` end angles; `AP-05` 5 closed sections + seam crossing + `Rotate angle` + `Nested hole recognition` with `hasEndCutoffs == true` (`parentId` fix) + micro-contour debris filtering.
3. **`test_addpart_7of7_ui.cpp` & `test_g4_addpart_7of7.cpp` (`M2–M4`):**
   - `QuickCreatePartDialog`: multi-tab `+`/`×`/`Copy part`, `Rectangle` & `Circle`, all 5 end cuts, all 4 hole distribution formulas (`24.925 mm` & `12.571 mm` exact checks), 4 hole shapes, `Single`/`Reverse`/`Through`, `Mark` + `Text label` (`L8`), batch `Undo`.
   - `TwoDEditingDialog`: empty-workspace guard, unfolded canvas geometry, `Line`/`Rectangle`/`Circle`/`pline`, `Size`, `Array`, `Transform`/`Move`, `L1`/`L8` layer assignment, internal `Undo/Redo`, `Complete -> Cancel` zero-mutation, `Complete -> Save` + reopen retention + CAM `Undo`.
   - `AddRailingPartDialog` (`RS-01`): `943×624` bounds, 4 components, `Angle(80°)` (`508.816 mm` exact check) & `Ratio(200/100)`, `Circle`/`Rectangle` end cuts, `Max interval` (`74.48 mm`) & `Hole count` (`44.63 mm`), `One-side`/`Two-side`, `Mark` (`L8`) vs `Insert` (`L1`), `✎` re-edit, `Undo`.
   - `StairRailingDialog` (`RS-02`): 4 pages, `handrail`/`guardrail`, `1/2/3` sections, single/double bars & middle columns, `Step W-H` (`26.565°`, `835.09 mm`), BOM formulas (`2000`, `523.02` -> `514.5`, `863.04`, `392.38` & actual `382.425 mm`), empty-BOM no-op, 18-piece batch `Generate part` + 1-step `Undo`.
   - **Full E2E Pipeline Gate:** 3-cycle G3 `.ltcp` Save/Open byte-identity + Auto-Nest + Sort + G4 `.ltcp` export verifying `|pt.normal.x| < 1e-9` across all new producers (`AP-04`, `AP-05`, `AP-06` Quick + 2D Edit, `RS-01`, `RS-02`).
