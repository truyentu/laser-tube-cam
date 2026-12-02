# Plan 34 Specification — Wave 2A: Everyday Graphic Process, 3D Contour Picking & 4-Axis Wall-Thickness Compensation (`r54`)

- **Wave ID:** `WAVE-2A` (`Plan 34`)
- **Target Side-by-Side Build:** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r54.exe`
- **Survey Authorities:** `GP-01` (`Starting point / Overcut / Gap / Seal`), `GP-02` (`Lead outside plate / Check lead`), `GP-03` (`Sharp 90° vs Round corner compensation`), `GP-04` (`Extended style Max / Min 4-axis wall-thickness compensation`), `GP-05` (`Picked 3D Microjoint & Clear`), `GP-07` (`Reverse Toggle / CW / CCW`), `GP-09` (`Move ±X / ±Y hole micro-shift`), `GP-12` (`Per-process Clear`), `GP-13` (`Outer / Inner cut lead flip`).
- **UI Baseline Authorities:** `TK-MAIN-001/B07-R01-P1` (`12-button Graphic process Ribbon shell`) and `TK-CRAFT-003/B03-R01-P1` (`BasicCraftMenu` & `BasicCraftDialog` frames).

---

## 1. Non-Negotiable Mechanical & Architectural Laws (`ADR-001`)

1. **4-Axis Vertical / Surface-Normal Cutting Head ONLY:**
   - Every emitted `SurfaceNode` across raw paths, moved holes, kerf/extended offsets, closure segments, microjoint partitions, and leads MUST satisfy `|normalLocal.x| < 1e-9` and `|normalLocal.length() - 1.0| < 1e-6`.
   - **NEVER** implement 5-axis bevel head tilt (`B`-axis head inclination). `GP-04` (`Extended style: Max / Min`) compensates for wall thickness $t$ purely by shifting the **2D/3D cutting trajectory on the outer stock surface** so a strictly vertical/radial 4-axis laser beam achieves either full insertion clearance (`Max`) or secondary-finishing allowance (`Min`).
2. **UI Shell & Baseline Immutability:**
   - `docs/approved/**`, `StandardPartDialog.h/.cpp` (`B02`), and historical binaries (`r51.exe`, `pc-r01.exe`, `r52.exe`, `r53.exe`) are **strictly read-only**.
   - Do **NOT** change the geometry, button count (`12`), column widths (`100, 112, 100, 75`), or captions of `RibbonToolbar::setupGraphicProcessGroup()` (`398×102`).
   - Do **NOT** change the outer dimensions (`576×606`, `390×638`, `620×444`, `800×464`, `240×120`) or existing widget objectNames (`craftDistance`, `craftScope`, `craftCutoff`, `craftHole`, `craftSide`, `craftApply`, `craftCancel`, `craftError`, `craftDirect`, `craftBatch`, etc.) of `BasicCraftDialog` / `BasicCraftMenu`.

---

## 2. Authoring Data Model & `.ltcp` `G3/G4` Schema (`src/core/craft_intent.h`, `LtcpAuthoring.cpp`)

### 2.1 Extended Craft Types
Extend `src/core/craft_intent.h` while preserving 100% default-constructed compatibility with existing callers:

- **Closure & Picked Start (`GP-01`):**
  - `enum class ClosureMode { Seal, Overcut, Gap };`
  - Extend `StartIntent`:
    - `std::optional<double> manualPositionRatio;` — normalized arc-length ratio $u \in [0, 1)$ along the contour (`std::nullopt` when using batch `Angle` / `Priority`). Storing normalized ratio $u \in [0, 1)$ keeps picked starts deterministic across kerf offsets while remaining exact ($s = u \cdot L$) on uncompensated contours.
    - `ClosureMode closureMode = ClosureMode::Seal;`
    - `double closureLengthMm = 0.0;` (`0` when `Seal`; strictly finite `> 0` when `Overcut` or `Gap`).
- **Compensation Corner & Extended 4-Axis Style (`GP-03`, `GP-04`):**
  - `enum class CompensationCorner { Sharp90, Round };`
  - `enum class ExtendedCompensationMode { MaxCutting, MinCutting };`
  - Extend `CompensationIntent`:
    - `CompensationCorner corner = CompensationCorner::Sharp90;`
    - `bool allowExtended = false;`
    - `ExtendedCompensationMode extendedMode = ExtendedCompensationMode::MaxCutting;`
    - Validation: `distance >= 0` finite. Note: when `allowExtended == true`, `distance == 0` is **active and meaningful** (pure 4-axis wall-thickness envelope `Max/Min` with zero additional kerf offset, matching native `GP-04` `W16`!).
- **Picked Microjoints (`GP-05`):**
  - `struct ManualMicrojoint { double positionRatio = 0.0; double widthMm = 2.0; bool moveStart = false; bool operator==(const ManualMicrojoint &) const = default; };`
  - Extend `MicrojointIntent` (or `ContourCraftIntent`):
    - Allow `bool batchEnabled = true;` (so a contour can hold only `manualJoints`, only batch joints, or cleared joints) and `std::vector<ManualMicrojoint> manualJoints;` (`0 < widthMm`, `0 <= positionRatio < 1`).
- **Lead Extensions (`GP-02`, `GP-13`):**
  - Extend `LeadIntent`:
    - `bool outerInnerFlip = false;` (`GP-13`: flips waste normal sign `-n` for both `LeadIn` and `LeadOut` at the attachment point).
    - `double outsidePlateInMm = 0.0;` and `double outsidePlateOutMm = 0.0;` (`GP-02`: `>= 0` finite exterior extension from free flange edge on open profile steel `Angle / Channel / HBeam`).
- **Reverse & Move Intents (`GP-07`, `GP-09`):**
  - `enum class WindingTarget { Toggle, Clockwise, CounterClockwise };`
  - `struct ReverseIntent { bool reversed = false; std::optional<WindingTarget> explicitWinding; bool operator==(const ReverseIntent &) const = default; };`
  - `struct MoveIntent { double dxMm = 0.0; double dyMm = 0.0; bool operator==(const MoveIntent &) const = default; };` (`dxMm` = axial `X` shift, `dyMm` = transverse chart `s` shift; accumulated incrementally on repeated `Move` commits; cleared to `{0,0}`/`std::nullopt` by `Clear move`).
- **`ContourCraftIntent` & `Clear` (`GP-12`):**
  - Add `std::optional<ReverseIntent> reverse;` and `std::optional<MoveIntent> move;` to `ContourCraftIntent`.
  - Add `enum class CraftClearKind { StartClosure, LeadIn, LeadOut, Compensation, Microjoint, Reverse, Move, All };`
  - Empty `ContourCraftIntent` (`!start && !lead && !compensation && !microjoint && !reverse && !move`) MUST be erased from `CraftState::contours` so canonical `.ltcp` state after `Clear` matches a clean untouched contour!

### 2.2 Backward-Compatible `.ltcp` `G3/G4` Serialization
- In `src/io/LtcpAuthoring.cpp`:
  - Register all new enums (`ClosureMode`, `CompensationCorner`, `ExtendedCompensationMode`, `WindingTarget`, etc.) and fields.
  - **Backward-compatibility law:** In `Reader::operator()`, any newly added Wave 2A field (`manualPositionRatio`, `closureMode`, `closureLengthMm`, `corner`, `allowExtended`, `extendedMode`, `batchEnabled`, `manualJoints`, `outerInnerFlip`, `outsidePlateInMm`, `outsidePlateOutMm`, `reverse`, `move`, and optional oblique inner-wall curve data) MUST gracefully retain its neutral C++ default when absent from older `.ltcp` `G0–G4` files, while still validating types/ranges strictly when present!
  - Writer omits neutral/empty optional Wave 2A fields where needed or writes them canonically so 3-cycle `Save -> Open -> Save` is byte/JSON deterministic and all existing golden `.ltcp` tests in `core_tests` and `persistence_ui_tests` stay 100% green.

---

## 3. Deterministic 7-Stage Composition Pipeline (`src/compensation/`)

`CamCraftProducer::compose` executes in strict order per cut contour (`Mark` contours continue to reject cut Craft):

### Stage 1 — `move` (`GP-09`: Surface Hole Relative Micro-Shift)
- Eligible on closed `ContourKind::Hole` contours (`Cutoff` contours reject nonzero `dxMm` or lock `X` in UI, matching surveyed native `R33/R77`).
- Translates every `ChartCurve` of the hole by `(move.dxMm, move.dyMm)`:
  - On **open profile steel** (`camIsOpenProfile`), `sMm + dyMm` MUST remain strictly inside the hole's `camOpenFaceInterval(profile, face)` (reject with `CamPathIssue::InvalidGeometry` if a shifted hole crosses a free flange tip or fillet root).
  - On **closed tubes**, `xMm + dxMm` MUST stay within `[tol::coincident, axialEnvelopeMaxMm(profile) - tol::coincident]`; across sharp rectangular corners, rebuild/split segments via `evaluateCamSurface` so face assignments and 4-axis normals stay exact.
- Whenever `move` (or nonzero/extended `compensation`) modifies a contour, include its unshifted/uncompensated curve in `CamPathScene::compensationReferences` (`rawReference = true`, white `1px` wire) beside the green crafted cut wire!

### Stage 2 — `offset` (`GP-03` Corner Style + `GP-04` 4-Axis Wall-Thickness Extended Style)
1. **4-Axis Wall-Thickness Extended Envelope (`GP-04`: `allowExtended == true`, `MaxCutting` vs `MinCutting`):**
   - Physical model: A 4-axis head cuts along the local outer surface normal $-\hat{n}(s)$ through wall thickness $t = \text{profile.wallMm}$.
   - **Case A — Mitered / Tilted End Cutoffs (`ContourKind::Cutoff`):**
     - At each chart sample $(x_{\text{out}}(s), s)$ with outer 3D point $(x_{\text{out}}, y_{\text{out}}, z_{\text{out}})$ and outward normal $(0, n_y, n_z)$, the inner-wall point has transverse coordinates $(y_{\text{in}}, z_{\text{in}}) = (y_{\text{out}} - t n_y, z_{\text{out}} - t n_z)$ and hits the theoretical end plane at $x_{\text{in}}(s) = \text{camEndBounds}(\text{profile}, y_{\text{in}}, z_{\text{in}}).\text{first/second}$.
     - With `scrap = cutoffScrapSign(part, path)` (`-1` at start end, `+1` at far end):
       - `MaxCutting` (cuts away the inner-wall heel so the tube seats flush against a mating plane without inner-edge interference): $x_{\text{ext}}(s) = -\text{scrap} \cdot \max(-\text{scrap}\cdot x_{\text{out}}(s), -\text{scrap}\cdot x_{\text{in}}(s))$ (moves toward part interior where inner wall would protrude into scrap).
       - `MinCutting` (preserves outer mold length / leaves bevel stock): $x_{\text{ext}}(s) = -\text{scrap} \cdot \min(-\text{scrap}\cdot x_{\text{out}}(s), -\text{scrap}\cdot x_{\text{in}}(s))$.
       - On straight $0^\circ$ cutoffs, $x_{\text{in}}(s) \equiv x_{\text{out}}(s)$, so `Max/Min` at `distance = 0` leaves geometry unchanged.
   - **Case B — Oblique / Off-Center Through-Holes (`ContourKind::Hole`):**
     - During STEP / CAD hole recognition (`OcctTubeAnalyzer` + `RecognitionStage` + `SourceGeometry`), extract the inner-wall bore loop $\Gamma_{\text{in}}$ of through-holes (when present on the inner tube face of the same hole wall) and project each inner-wall point $(x, y_{\text{in}}, z_{\text{in}})$ along the local outward normal $+\hat{n}$ onto the outer stock chart $(x, s)$! Also handle off-center radial holes on curved walls of radius $R$ and thickness $t$ where a vertical cut along $(0, y/R, z/R)$ vs hole axis shifts transverse chord width.
     - When $\Gamma_{\text{in}}$ differs from $\Gamma_{\text{out}}$ on the `(x, s)` chart (e.g., `GP-04` fixture: `Rect 80×80×t6`, `R10` cylinder tilted `45°` axially $\rightarrow$ $\Gamma_{\text{out}}$ axial span `28.284 mm`, $\Gamma_{\text{in}}$ shifted axially by `-6.0 mm`):
       - `MaxCutting` = **outer boundary of 2D point-set union $\Gamma_{\text{out}} \cup \Gamma_{\text{in}}$** on the chart (producing the exact `34.284 mm` clearance envelope so the `R10` tilted branch inserts cleanly through the `6 mm` wall!).
       - `MinCutting` = **boundary of 2D point-set intersection $\Gamma_{\text{out}} \cap \Gamma_{\text{in}}$** on the chart (producing the exact `22.284 mm` lens-shaped contour leaving stock for secondary beveling; if $\Gamma_{\text{out}} \cap \Gamma_{\text{in}} = \emptyset$, return `CamPathError(CamPathIssue::InvalidGeometry, ...)`).
2. **Kerf Offset & Corner Join (`GP-03`: `Sharp90` vs `Round`):**
   - Apply signed kerf offset `intent.distance` (`Automatic` = inward for `Hole`, outward toward scrap for `Cutoff`; `Inward` = shrink; `Outward` = expand).
   - At each vertex between consecutive offset primitives `curves[i]` and `curves[j]` around original vertex $V$:
     - Concave (shrinking / self-trimming) corners ALWAYS trim at their local intersection `join(curves[i], curves[j], V)`.
     - Convex (expanding, where offset normals diverge around $V$):
       - `CompensationCorner::Sharp90`: extend primitives to their intersection `join(curves[i], curves[j], V)`.
       - `CompensationCorner::Round`: connect `point(curves[i], 1)` to `point(curves[j], 0)` with an exact tangent `SourceArc2D` centered at $V$ of radius $r = |d|$ (`sweepDeg` matching the turn angle $\in (0^\circ, 180^\circ)$), split across faces via `rebuild(...)`!

### Stage 3 — `reverse` (`GP-07`: Path Orientation)
- On **closed contractible contours** (`Hole`):
  - Define local chart orientation via signed area $A = \text{area}(path)$: by convention on the outward-normal chart $(x, s)$ (right-handed with outward $\hat{n} = \hat{e}_x \times \hat{e}_s$), $A < 0$ is `Clockwise (CW)` when viewed from outside along $-\hat{n}$, and $A > 0$ is `CounterClockwise (CCW)`.
  - `Toggle` (`reversed == true` without `explicitWinding`): reverses segment order and swaps `(start, end)` / negates `sweepDeg`.
  - `Clockwise` / `CounterClockwise`: reverses iff current winding does not match target.
- On **closed periodic cutoffs** and **open contours**:
  - `Toggle` reverses traversal order and swaps segment endpoints; for `CW` / `CCW` on periodic cutoffs, map sign of $\Delta s = \text{closureDelta}(path).y$ (`> 0` vs `< 0`) consistently.

### Stage 4 — `selectStart` & `closure` (`GP-01`: Picked Start + `Overcut / Gap / Seal`)
- **Start Selection:**
  - If `start->manualPositionRatio` is set: rotate closed contour start to `arclength = (*manualPositionRatio) * length(path)` (clamped to `[0, total)`). On open contours, if `*manualPositionRatio > 0.5`, reverse open contour so start is the nearer endpoint (or start at picked endpoint).
  - Otherwise run existing batch `Angle` / `Priority` (`Near`, `Far`, `LongSide`, `MaxZ`) + `avoidCorner` / `avoidVertex` candidate ranking.
- **Closure Mode (`Seal` / `Overcut` / `Gap` on `path.closed == true`):**
  - `ClosureMode::Seal`: exact closed loop (`closureLengthMm == 0`), start equals end.
  - `ClosureMode::Gap`: requires `0 < closureLengthMm < total - tol::coincident`. Trims `closureLengthMm` from the **tail** of `path.segments` (leaving the gap uncut right before returning to start) and marks `path.closed = false` for trajectory endpoints while preserving `ContourKind`!
  - `ClosureMode::Overcut`: requires `0 < closureLengthMm < total - tol::coincident`. Appends sliced copy of the initial `closureLengthMm` arc-length from the front of `path.segments` onto the tail of `path.segments` (translated by `closureDelta(path)` if periodic!), so the beam overlaps past the start point along the exact cut curve!

### Stage 5 — `joints` (`GP-05`: Batch + Picked 3D Microjoints)
- Collect cut intervals `[center - width/2, center + width/2]` along `path`:
  - From batch `Count` / `Interval` when `batchEnabled` and `matches(m, rawLength)`.
  - Plus from `manualJoints` (`center = ratio * total`, `width = mj.widthMm`).
- Sort intervals, reject overlapping/degenerate intervals (`CamPathIssue::InvalidGeometry`), partition segments into `Cut` and `CamPathRole::MicrojointGap`, and apply `moveStart` if requested (note: if `ClosureMode != Seal` and `moveStart` would conflict, reject or keep explicit start).

### Stage 6 — `leads` & `checkLead` (`GP-02` + `GP-13`)
1. **`Outer / Inner cut` (`GP-13`):**
   - When `lead.outerInnerFlip == true`, negate the waste normal `ni = -ni` and `no = -no` in `CamCraftLeads.cpp`, flipping both `Straight` and `Arc` (`Line+Arc`) Lead-in and Lead-out across the contour tangent at the exact same junction!
   - In `CamCraftLeadValidation.cpp`, when `outerInnerFlip == true`, allow the flipped side (do NOT reject the intentionally flipped lead for lying on the opposite side of the contour, while STILL checking self-obstruction against contour walls if `Check lead` is run!).
2. **`Lead outside plate` (`GP-02`):**
   - On open profile steel (`camIsOpenProfile(part.profile)` and `!path.closed`), when `lead.outsidePlateInMm > 0` (and start lies on a free flange tip $s \approx 0$ or $s \approx S$) or `lead.outsidePlateOutMm > 0` (and end lies on a free flange tip):
     - Construct a straight collinear / outward-transverse lead segment extending into the `kOpenTipExtensionLimitMm` (`25 mm`) stock continuation zone (`evaluateCamStockSurface`) outside the free plate edge!
3. **`Check lead` (`GP-02`):**
   - Provide `struct LeadCheckItem { ContourRef contour; bool invalidIn = false; bool invalidOut = false; double suggestedInLengthMm = 0; double suggestedOutLengthMm = 0; std::string reason; };`
   - `checkPartLeads(const CamPart &, const CamSourcePaths &raw)` inspects all contours with active leads on the current part (including leads whose `outerInnerFlip` or excessive `length` causes `obstruction(...)` intersection with opposite hole/tube edges, e.g. a `20 mm` lead inside a `12×20 mm` hole!).
   - Note on `applyCamCraft` vs `Check lead`: If a user commits a `20 mm` lead in `BasicCraftDialog(Lead)`, wait — check existing `test_cam_craft_edges.cpp` / `test_craft_ui.cpp`! Existing `validateLeads` in `CamCraftLeadValidation.cpp` ALREADY rejects crossing leads during `applyCamCraft`! Keep existing `validateLeads` behavior intact so zero existing tests break, AND make `checkPartLeads` + `autoAdjustPartLeads` inspect stageable/existing leads (including proximity clearance `< 0.5 mm` to opposite walls, `outerInnerFlip` interior leads, and candidate lead drafts) and compute safe shortened lengths (`0.6 * clearanceDistance`, clamped `>= 0.5 mm`) with 1-step `Undo/Redo`!

---

## 4. Interactive 3D Contour Picking & UI Integration (`src/ui/`)

### 4.1 Exact 3D Contour-Point Solver (`src/ui/` / `src/toolpath/`)
- Given a 3D world point `Vec3 picked` from `TubeViewerWidget::pickViewPoint(pixel)` and the active part's `CamSourcePaths` (`crafted` or `raw`):
  - Project `picked` onto every pickable cut `CamContourPath` (`ContourKind != Mark`): sample/evaluate exact closest point on each `ChartLine` / `ChartArc` segment in 3D (`evaluateCamSurface`), finding `(bestContourRef, bestArclengthMm, bestNormalizedRatio, minDistance3DMm)`.
  - Accept hit iff `minDistance3DMm <= pickToleranceMm` (e.g. `max(5.0, cameraScale * 0.03)` or detected `AIS_Shape` contour match + closest arclength projection on that contour!). Using the OCCT-detected `ContourRef` (when `contourForShape` hits a pickable `CamWire`) and projecting `picked` onto that exact contour's segments guarantees 100% contour accuracy even when contours are close together!

### 4.2 Interactive Picking Modes on `TubeViewerWidget` (`GP-01` & `GP-05`)
- Replace the `"Unavailable..."` stub in `BasicCraftMenu` (`craftDirect` button) for both `CraftOperation::Start` and `CraftOperation::Microjoint`:
  - Clicking `"Place on contour"` closes `BasicCraftMenu` and enters `CraftPickMode` (`StartPick` or `MicrojointPick`) on `MainWindow` / `TubeViewerWidget`:
    - Cursor changes to `Qt::CrossCursor`.
    - Non-intrusive top overlay bar (`craftPickStrip`, child of `TubeViewerWidget`, styled like `PartCorrectionSelectionStrip`):
      - For `StartPick`: `"Place starting point: click contour · Esc / Right-click finishes"` + `[Finish]` button.
      - For `MicrojointPick`: `"Place microjoint: click contour"` + `Width` `QLineEdit` (`craftPickJointWidth`, default `"2"`, `mm`) + `QCheckBox` `"Auto move start"` (`craftPickMoveStart`, default unchecked) + `[Finish]` button.
    - Each valid left-click on a cut contour immediately commits **one atomic `Undo` unit** on `DocumentController` (`placeContourStart` / `placeContourMicrojoint`), updates the 3D `CamPathScene` (white start marker / orange microjoint gap updates live!), and **remains in picking mode** for additional clicks!
    - Pressing `Escape`, right-clicking in the viewport, clicking `[Finish]`, or switching part/Result context exits picking mode cleanly while **retaining all previously committed picks**.

### 4.3 Ribbon Menus, Dialogs & Atomic `Undo/Redo`
1. **Ribbon Availability (`RibbonToolbar::setPartAvailable` & `MainWindow::refreshLayerBindings`):**
   - Enable `tool-clear`, `tool-overcut`, `tool-reverse`, and `tool-edit` alongside `tool-start`, `tool-lead`, `tool-comp`, `tool-micro` whenever `controller_->canUseBasicCraft()` is true (disabled when no part, in `Result` context, or `workspace.busy`).
2. **Menus & Dialogs (preserving `B03` & `B07` geometry):**
   - **`tool-comp` (`BasicCraftDialog(Compensation)`, `620×444`):**
     - Inside the `620×444` dialog, expand/arrange the lower `Style` area (`y = 282..390`, replacing the deferred static text) to host:
       - `QComboBox` `craftCorner` (`"90°"`, `"Round"`)
       - `QCheckBox` `craftExtended` (`"Allow extended style"`)
       - `QComboBox` (or radio pair) `craftExtendedMode` (`"Max cutting"`, `"Min cutting"`, enabled iff `craftExtended->isChecked()`).
   - **`tool-overcut` (`Overcut ▾`):** Popup menu `overcutMenu` with `"Overcut..."` (`overcut-set`), `"Gap..."` (`gap-set`), `"Seal"` (`seal-apply`). `"Overcut..."` and `"Gap..."` open a compact frameless modal `ClosureSizeDialog` (`360×210`, `closureLengthEdit`, `Confirm / Cancel`); `"Seal"` commits immediately.
   - **`tool-lead` (`Lead ▾`):** Set `directProcess = true` on `tool-lead` (using `defaultAction()->menu()`, NEVER `button->menu()`!). Clicking button body opens `BasicCraftDialog(Lead)` (`390×638`); clicking caret `▾` opens `leadMenu`:
     - `"Set lead..."` (`lead-dialog`)
     - `"Lead outside plate..."` (`lead-outside-plate` — compact dialog with `In length (mm)` & `Out length (mm)` for open profile steel)
     - `"Outer / Inner cut"` (`lead-outer-inner` — immediate toggle on selected contours)
     - `"Check lead"` (`lead-check` — runs `checkPartLeads`; shows `"All lead checks passed!"` or prompts `"Invalid lead. Auto-adjust length?"` with `Confirm / Cancel`).
   - **`tool-reverse` (`Reverse ▾`):** Set `directProcess = true`; clicking body runs `"Reverse direction"` (`reverse-toggle`); clicking caret `▾` opens `reverseMenu` (`"Reverse direction"`, `"Batch CW"`, `"Batch CCW"`).
   - **`tool-clear` (`Clear ▾`):** Popup menu `clearCraftMenu` with `"Clear starting / closure"` (`clear-start`), `"Clear lead-in"` (`clear-lead-in`), `"Clear lead-out"` (`clear-lead-out`), `"Clear compensation"` (`clear-comp`), `"Clear microjoint"` (`clear-micro`), `"Clear reverse"` (`clear-reverse`), `"Clear move"` (`clear-move`), `"Clear all craft"` (`clear-all`).
   - **`tool-edit` (`2D editing`) + Viewport Right-Click Context Menu:** Opens `MoveGraphicDialog` (`380×230`, `moveXEdit` `"0"`, `moveYEdit` `"0"`, `Confirm / Cancel`; disables `moveXEdit` when any selected contour is a `Cutoff`; resets fields to `0 / 0` on reopen while accumulating signed `dxMm, dyMm` on commit!).
3. **Atomic `Undo / Redo` & No-Op Law (`DocumentController`):**
   - Every state-changing Craft commit (`commitCraft`, picked start/microjoint, closure, reverse, outer/inner, outside-plate, check-lead auto-adjust, move, clear) MUST push `{beforeSnapshot, beforeWorkspace, generation, contentRevision}` onto `undoHistory_` and clear `redoHistory_`!
   - **No-Op Law:** If a command produces zero effective change to `CraftState` (e.g., `Clear microjoint` when selected contours have no microjoint, empty selection, or `Batch CCW` when selected holes are already `CCW`), it MUST NOT increment `contentRevision` or push a dummy `undoHistory_` entry!
