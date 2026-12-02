# Plan 35 Specification — Wave 2B: Geometric Sort (`Y` / `Face` / Static 4-Arrow), Advanced Auto/Manual Nest & Auto Merge (`r55`)

- **Wave ID:** `WAVE-2B` (`Plan 35`)
- **Target Side-by-Side Build:** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r55.exe`
- **Survey Authorities:** `NS-01` (`Common-line nesting`), `NS-02` (`Auto Nest Advanced: multi-stock, utilization & rotation flags`), `NS-03` (`Manual Nest multi-count & 6 placement actions`), `NS-04` (`Auto Merge & Pseudo-cutting selection`), `NS-05` (`Sort along Y axis, Sort by face & Static simulation reorder`).
- **UI Baseline Authorities:** `TK-NEST-004/B04-R02-P1`, `TK-SORT-005/B05-R02-P1`, `TK-MERGE-014/MM-R02-P2`, and `TK-MAIN-001/B07-R01-P1`.

---

## 1. Non-Negotiable Mechanical & Architectural Laws (`ADR-001`)

1. **4-Axis Vertical / Surface-Normal Cutting Head ONLY:**
   - Every emitted `SurfaceNode` and `CamEvaluatedPoint` across all `Result` placements (`offsetMm`, `rotationDeg`, `flipZ`, `coEdgeWithPrev`), `ViewPathScene`, and `.ltcp` `G4` `evaluateCamJob` MUST satisfy `|normal.x| < 1e-9` and `|normal.length() - 1.0| < 1e-6`.
   - **NEVER** introduce 5-axis bevel head tilt (`B`-axis inclination). `BUILD_MACHINE_MODE` stays `OFF`.
2. **Section Symmetry Law (`Wave 1B / r53` + `Wave 2B`):**
   - Axial rotation `rotationDeg` around longitudinal stock axis `+X`:
     - `Circle`: continuous finite rotation (`[0, 360)`), including discrete step (`90°` manual CW/CCW) and miter-matching angle optimization when `Free rotation (circle)` (`freeCircleRotation`) is enabled and `!disableYRotation`.
     - `Square`: discrete multiples of `90°` (`0°, 90°, 180°, 270°`).
     - `Rectangle`, `Ellipse`, `Stadium`, `HBeam`: discrete multiples of `180°` (`0°, 180°`).
     - `Angle`, `Channel`: strictly `0°` (`360°` period — asymmetric open cross-sections NEVER rotate onto themselves around `+X`).
   - End-for-end `180°` vertical flip `flipZ` around `Z` centered at `x = lengthMm / 2`:
     - Maps `(x, y, z) -> (lengthMm - x, -y, +z)` and `(nx, ny, nz) -> (-nx, -ny, +nz)`.
     - Permitted ONLY when the cross-section in `(y, z)` is invariant under `(y, z) -> (-y, +z)`: **`Circle`, `Square`, `Rectangle`, `Ellipse`, `Stadium`, `HBeam`**.
     - Strictly **FORBIDDEN (`flipZ == false`)** on `Angle` and `Channel` (in `cam_surface.cpp`, `Channel` web is at `y = +h/2` so `y -> -y` would invert the trough, and `Angle` legs are asymmetric).
3. **UI Shell, Baseline & Historical Binary Immutability:**
   - `docs/approved/**`, `StandardPartDialog.h/.cpp` (`B02`), and historical binaries (`r51.exe`, `pc-r01.exe`, `r52.exe`, `r53.exe`, **`r54.exe`**) are **strictly read-only**.
   - Keep `NestDialog` outer frame `820×516` (expanding vertically only when displaying `nestError`), `resultSortMenu` `250×159`, `faceSortDialog` `430×240` (`282` on error), `mergeEntryMenu` width `203`, and `camPlayback` height `43` with zero clipped or overlapping controls at `1366×768 DPR 1.0`.
   - On `ApprovedToolButton` (`RibbonToolbar`), menus attached via `QAction::setMenu` live on `button->defaultAction()->menu()`, NEVER `button->menu()`.

---

## 2. Result Placement Schema, Exact Axial Support & `.ltcp` `G3/G4` Codec (`W2B-M1`)

### 2.1 Extended `ResultPlacement` & Backward-Compatible Serialization
Extend `ResultPlacement` in `src/core/project_layers.h` with default-initialized fields so all existing aggregate initializers `{id, partId, contours, lengthMm, offsetMm, rotationDeg}` compile unchanged:
- `bool flipZ = false;` — end-for-end `180°` rotation around vertical `+Z` (`(x, y, z) -> (lengthMm - x, -y, +z)`), applied in part-local coordinates **before** `R_X(rotationDeg)` and `+ (offsetMm, 0, 0)`.
- `bool coEdgeWithPrev = false;` — `true` iff this placement (`j > 0`) shares an `Identical` common-line planar end boundary with placement `j - 1` (`0 mm` inter-part gap at join `j - 1 -> j`). Must be `false` for `j == 0`.

In `src/io/LtcpAuthoring.cpp`:
- Add `F(flipZ); F(coEdgeWithPrev)` to `FIELDS(ResultPlacement, ...)`.
- In `Reader::operator()`, include `"flipZ"` and `"coEdgeWithPrev"` in the backward-compatible default-when-absent list so 100% of existing `G0–G4` `.ltcp` files decode identically without migration errors, while present values are strictly type-checked (`bool`).
- When writing `ResultPlacement` in `Writer::operator()`, omit `flipZ` when `false` and omit `coEdgeWithPrev` when `false` (or keep canonical defaults consistent with `PortableProjectCapture` round-trip tests — verify `test_r5_codec.cpp` and `test_cam_job_codec.cpp` stay 100% green!). Note: omitting `flipZ` / `coEdgeWithPrev` when `false` guarantees byte-for-byte JSON stability with any golden `.ltcp` fixture in `tests/fixtures/ltcp/`!

### 2.2 Exact Analytic Axial Support Clearance (`src/core/cam_surface.h/.cpp` or `result_workflow.h/.cpp`)
For a `CamProfile p` with `L = axialEnvelopeMaxMm(p)` (`camEndBounds(p, y0, z0) = {shift + ly*y0 + lz*z0, p.lengthMm + shift + ry*y0 + rz*z0}`):
1. Under optional `flipZ` followed by `R_X(rotationDeg)` (`c = cos(rad), s = sin(rad)`):
   - A stock cross-section point `(y, z)` corresponds to pre-rotation `(y1, z1) = (c*y + s*z, -s*y + c*z)`.
   - If `!flipZ`: `(y0, z0) = (y1, z1)`, so at stock `(y, z)`:
     - Left end plane: $x_{\text{left}}(y, z) = \text{shift} + (l_y c - l_z s)\,y + (l_y s + l_z c)\,z$
     - Right end plane: $x_{\text{right}}(y, z) = p.\text{lengthMm} + \text{shift} + (r_y c - r_z s)\,y + (r_y s + r_z c)\,z$
   - If `flipZ`: `(y0, z0) = (-y1, z1)` and $x \mapsto L - x$, so the flipped left end comes from $p$'s original right end and the flipped right end comes from $p$'s original left end:
     - Left end plane: $x_{\text{left}}(y, z) = L - (p.\text{lengthMm} + \text{shift}) + (r_y c + r_z s)\,y + (r_y s - r_z c)\,z$
     - Right end plane: $x_{\text{right}}(y, z) = L - \text{shift} + (l_y c + l_z s)\,y + (l_y s - l_z c)\,z$
2. **Minimum Non-Overlapping Touch Offset $\Delta_{\text{touch}}(A, B)$:**
   - Given consecutive placements $A$ (profile $P_A$, `rotA`, `flipA`) and $B$ (profile $P_B$, `rotB`, `flipB`) on compatible section $S$:
     $$x_{\text{right}}(A; y, z) - x_{\text{left}}(B; y, z) = c_0 + \Delta k_y\,y + \Delta k_z\,z$$
     $$\Delta_{\text{touch}}(A, B) = c_0 + \text{camSectionSupport}(S,\ \Delta k_y,\ \Delta k_z)$$
   - Notice: on straight ends (`beginMiter = beginBevel = endMiter = endBevel = 0`), $\Delta_{\text{touch}}(A, B) \equiv L_A$! On complementary `45°` miter ends, $\Delta k_y = \Delta k_z = 0$ and $\Delta_{\text{touch}}(A, B) < L_A$, nesting the mitered tips together without 3D overlap!
3. **Coinciding End Planes (`canCoEdgeJoin(A, B)`):**
   - Adjacent placements $A$ and $B$ qualify for `coEdgeWithPrev = true` iff:
     - $|\Delta k_y| \le \text{tol::parallel}$ and $|\Delta k_z| \le \text{tol::parallel}$ (parallel coinciding end planes across the entire section), AND
     - Both $A$'s active right-end cutoff (`End` if `!flipA`, `Start` if `flipA`) and $B$'s active left-end cutoff (`Start` if `!flipB`, `End` if `flipB`) exist, are enabled, planar, unmodified by `Move`, and closed on closed profiles (or standard open cutoff on open steel).
4. **Updated Spacing Invariant in `validPlacementIdentity` (`result_workflow.cpp`) & `validateCamProject` (`cam_project.cpp`):**
   - Placement `0`: `offsetMm == 0` (`± tol::coincident`) and `!coEdgeWithPrev`.
   - Placement `j > 0`:
     - Let `effectiveGap = p.coEdgeWithPrev ? 0.0 : stock.gapMm` (requiring `canCoEdgeJoin(prev, p)` whenever `p.coEdgeWithPrev == true`!).
     - When source `CamProfile` end-plane angles are available (`CamProject` validation and `buildAutoNest` / `DocumentController`): expected step is `deltaTouch(prev, p) + effectiveGap` (and when only `LayerProject` without `CamProfile` is available in unit-only `LayerProject` tests, allow either `prev.lengthMm + effectiveGap` or validated miter step within `[0, prev.lengthMm]`, with `usedSpanMm == max_j (p_j.offsetMm + p_j.lengthMm)` `<= stock.lengthMm - stock.reservedTailMm + tol::coincident`).
5. **Consistent 3D & Kinematic Evaluation of `flipZ`:**
   - Update ALL 4 consumers so `flipZ` renders and evaluates identically:
     1. `src/core/result_scene.cpp` (`buildResultScene`, plus add `bool flipZ = false;` to `ResultScenePlacement`).
     2. `src/ui/TubeViewerWidget.cpp` (`displayResultScene`: if `placement.flipZ`, apply `180°` `gp_Trsf` rotation around `gp_Ax1(gp_Pnt(placement.profile.length / 2.0, 0, 0), gp_Dir(0, 0, 1))` to `shape` before `R_X(rotationDeg)` + `gp_Vec(offsetMm, 0, 0)`!).
     3. `src/ui/ViewPathScene.cpp` (`inspectViewPaths`).
     4. `src/core/cam_job_path_checks.cpp` (`checkPlacement`: reject `flipZ` on `Angle` / `Channel`; compute `x` bounds under `lengthMm - x` when `flipZ`) & `src/core/cam_job_consumer.cpp` (`appendContour`: transform `position = {placement.lengthMm - local.position.x, -local.position.y, local.position.z}` and `normal = {-local.normal.x, -local.normal.y, local.normal.z}` before `rotateX(..., placement.rotationDeg)` + `offsetMm`, updating `aDeg` consistently from the transformed outward normal / chart angle while maintaining `|normal.x| < 1e-9`!).

### 2.3 Unified Result History (`Undo / Redo`) in `DocumentController`
- Add a clean helper `pushUndoSnapshot(...)` in `DocumentController` (sharing the exact `HistoryEntry` stack used by `commitManualMerge` and `commitCraft`) and wire atomic `Undo / Redo` for:
  - `autoNest`
  - `createManualStock`
  - `placeManualResult`
  - `moveManualPlacement`
  - `removeManualPlacement`
  - `rotateManualPlacement` and `flipManualPlacement`
  - `sortResult` (covering `Sort along Y`, `Sort by face`, `Manual sort`, and static 4-arrow reorder)
  - `commitAutoMerge`
- **No-Op Law:** Any operation that produces zero state change (`order == beforeOrder`, `rotationDeg` unchanged, boundary move rejected, empty static-arrow selection, failed `Auto merge`) MUST NOT push an `undoHistory_` entry or increment `contentRevision`.
- Update `MainWindowManualMerge.cpp` (`manualMergeUndo_` / `manualMergeRedo_`) log messages so `Ctrl+Z` / `Ctrl+Y` / context-menu `Undo` & `Redo` work seamlessly across all Result & Part history entries with accurate status/log text.

---

## 3. Geometric Sort Engine (`W2B-M2` — `NS-05` + `B05`)

Create `src/ordering/ResultOrderOptimizer.h` and `src/ordering/ResultOrderOptimizer.cpp` (compiled into `ordering` static library, linked by `pipeline` and `ordering_tests`).

### 3.1 Input Geometry & Topological Safety Law
Given a `TubeDocument` (or `LayerProject` + source `LibraryPart` / `CamProfile` / `CutFeature` list) and a fresh, unlocked, non-empty `resultId`:
- Transform each placed contour `key = placement.id + "/" + localId` into stock coordinates `(xStockMm, yStockMm, zStockMm)` (respecting `placement.flipZ`, `placement.rotationDeg`, and `placement.offsetMm`):
  - `axialCentroidMm`: mean (or min/anchor) stock `X` of the contour.
  - `clockwiseAngleDeg` $\in [0, 360)$: clockwise angle around `+X` starting from top `+Z` (or canonical rotary angle around stock cross-section so equal-`X` ties sort deterministically clockwise per `NS-05`: *"Y tăng dần, cùng Y thì clockwise"*).
  - `dominantFace`: classified 4-axis face (`CamFace::Top`, `Right`, `Bottom`, `Left`, `Web`) from the contour's outward transverse normal `(ny, nz)` on polygonal/open profiles (`Square`, `Rectangle`, `Angle`, `Channel`, `HBeam`), or 4-quadrant angular sector on smooth curved profiles (`Circle`, `Ellipse`, `Stadium`).
- **Hard Topological Safety Invariant (NEVER violated by `Sort along Y` or `Sort by face`):**
  1. Within each placement $P_k$, any `Mark / Engrave` contour precedes `Hole` contours, any nested inner hole (`parentId >= 0`) precedes its outer hole (`parentId`), and **all non-cutoff contours (`Mark`, `Hole`) of placement $P_k$ MUST precede the cutoff contour(s) that sever placement $P_k$**!
  2. Across placements along the bar (`k = 0 .. M-1` from free end `x = 0` toward chuck at `x = stock.lengthMm`):
     - On a bar gripped at the tail/chuck end (`+X`), severing placement $P_k$'s right (`End` in stock frame) cutoff detaches $P_k$ (and everything at smaller $X$) from the bar! Therefore:
       - Placement $P_k$'s left (`Start` in stock frame, near `offsetMm`) trim cutoff and all of $P_k$'s `Mark`/`Hole` contours execute BEFORE $P_k$'s right (`End` in stock frame, severing) cutoff, AND no placement $P_{m}$ with $m < k$ may still have uncut holes after $P_k$'s severing cutoff!
     - If a `ResultMergeGroup` marks internal cutoffs as `Pseudo` (`ResultMergeBoundaryRef`), keep `Pseudo` internal cutoffs after the adjacent holes of their placement and before the group's final outer severing cutoff.

### 3.2 `Sort along Y axis` (`sortResultAlongY`)
*(Note: TubeKit names the longitudinal bar axis `Y`, which is `+X` in our `XYZA` coordinate frame.)*
- Traverses placements in ascending stock axial order (`k = 0 .. M-1`, from `x = 0` toward `usedSpanMm`):
  - Within placement $P_k$:
    1. Stock-left trim cutoff (if at free tip / trim boundary) or holes first? Keep **all `Mark` (tier 0) -> nested inner `Hole` (tier 1) -> regular `Hole` (tier 2) sorted by `(axialCentroidMm ascending, clockwiseAngleDeg ascending)`**, followed by **stock-left `Cutoff` -> stock-right severing `Cutoff`** (so the part remains rigidly attached to the bar while every hole and trim is cut, and severs last!).
- Result is a strict permutation of `result.order`.

### 3.3 `Sort by face` (`sortResultByFace(segmentLengthMm)`)
- Requires finite `segmentLengthMm > 0`.
- Partitions the bar axially into segments $b = \lfloor x_{\text{stock}} / \text{segmentLengthMm} \rfloor$:
  - To respect bar rigidity when placements span segment boundaries, group within contiguous unsevered regions or per-placement/per-segment windows before any severing cutoff at the end of that window:
    - Within each axial segment $b$:
      1. Group non-cutoff contours (`Mark` then `Hole`, preserving `inner < outer` parent-child order) by `dominantFace` in continuous rotary order around `+X` (e.g. `Top -> Right -> Bottom -> Left` on closed tubes; `Left -> Top -> Right` on `Channel`; `Left -> Bottom` on `Angle`; `Top -> Web -> Bottom` on `HBeam` — minimizing rotary `A`-axis travel!).
      2. **S-Form Axial Traversal:** Alternate axial sort direction on consecutive active faces! Face 0 sorts `axialCentroidMm` **ascending** (`+X`), Face 1 sorts `axialCentroidMm` **descending** (`-X`), Face 2 **ascending** (`+X`), etc., eliminating wasted axial rapid return strokes!
    - Place each placement's cutoffs (`stock-left` then `stock-right`) immediately after all holes of placements up to that cutoff are complete (or at the end of each placement/merged group), guaranteeing zero premature part drop!

### 3.4 Static Simulation Reorder (`stepResultContourOrder` — `NS-05` 4 Arrows)
- `enum class StaticOrderStep { MoveFirst, MoveEarlier, MoveLater, MoveLast };`
- Given `result.order` and a single selected contour key `selectedKey`:
  - If `selectedKey` is empty or not in `result.order`: return clean no-op (`changed = false`, no error modal, matching `NS-05` observed behavior!).
  - `MoveFirst` (`|<`): moves `selectedKey` to index `0`.
  - `MoveEarlier` (`<`): swaps `selectedKey` from `idx` to `idx - 1` (no-op if `idx == 0`).
  - `MoveLater` (`>`): swaps `selectedKey` from `idx` to `idx + 1` (no-op if `idx + 1 == size`).
  - `MoveLast` (`>|`): moves `selectedKey` to `size - 1`.

---

## 4. Advanced Auto Nest & Manual 6-Action Producer (`W2B-M3` — `NS-01..03` + `B04`)

### 4.1 Extended `NestRequest` (`src/core/result_workflow.h/.cpp`)
Extend `NestRequest` while keeping existing fields (`scope`, `parts`, `stockLengthMm`, `gapMm`, `reservedTailMm`) 100% compatible with all existing callers:
- `struct NestStockRow { std::string sectionKey; double lengthMm = 6000.0; int available = 999; };`
  - `std::vector<NestStockRow> stockRows;` — when non-empty, allows **multiple stock lengths & counts per `sectionKey`** (e.g. `250 mm × 1` and `200 mm × 1` for `round-50x1`, matching `NS-02`!). When `stockRows` is empty, fall back to existing `part.stockLengthMm` / `request.stockLengthMm` + `part.stockAvailable` behavior so zero existing tests change!
- `bool prioritizeUtilization = false;`
- `bool freeCircleRotation = false;`
- `bool disableZRotation = false;` (when `true`, solver does NOT try `flipZ = true`)
- `bool disableYRotation = false;` (when `true`, solver does NOT try nonzero `rotationDeg` around tube longitudinal axis)
- `bool identicalCommonLine = false;` (when `true`, adjacent placements with coinciding planar end cuts use `coEdgeWithPrev = true` and `0 mm` join gap)
- Optional `std::map<std::string, CamProfile> profilesByPart;` (populated automatically by `DocumentController::autoNest` from `doc_.library` so `buildAutoNest` knows exact `CamProfileKind` symmetry and `beginMiterDeg / endMiterDeg / beginBevelDeg / endBevelDeg` slopes!).

### 4.2 Multi-Stock, Orientation & Common-Line Solver Behavior
1. **Candidate Orientations per Part:**
   - Always include `(rotationDeg = 0, flipZ = false)`.
   - If `!disableYRotation`:
     - `Square`: `{0, 90, 180, 270}`
     - `Rectangle / Ellipse / Stadium / HBeam`: `{0, 180}`
     - `Angle / Channel`: `{0}`
     - `Circle`: `{0, 90, 180, 270}` plus if `freeCircleRotation` and the part has tilted end plane (`|beginMiter| > 0` or `|endMiter| > 0` or `|beginBevel| > 0` or `|endBevel| > 0`), include the exact analytic roll angle $\theta^*$ aligning its miter normal `(ky, kz)` to complement the previous placement's right end plane!
   - If `!disableZRotation` and `canFlipPlacementZ(profile.kind)` (`Circle, Square, Rectangle, Ellipse, Stadium, HBeam`): also include `flipZ = true` paired with the allowed `rotationDeg` set!
2. **Multi-Stock Bar Selection & Packing (`buildAutoNest`):**
   - Retain locked results first and deduct their part demand and matching stock-length `repeats` from `stockRows` (note: allow retained locked results of length $L_1$ alongside unlocked stock rows of length $L_2$ when `stockRows` provides multiple rows for that section!).
   - For each bar packed while remaining demand `> 0`:
     - Evaluate candidate available stock rows for this `sectionKey`.
     - Pack placements greedily (ordering candidate `(part, rot, flipZ)` by best marginal savings / largest length first — FFD — choosing the orientation that minimizes `deltaTouch(prev, cand) + effectiveGap`, and setting `coEdgeWithPrev = true` when `identicalCommonLine && canCoEdgeJoin(prev, cand)`!).
     - When `prioritizeUtilization == true` (or multiple stock lengths exist in `stockRows`), pick the candidate stock row whose packed pattern achieves the **highest utilization `usedSpanMm / stockLengthMm`** (tie-breaking by smallest `remnant = stockLengthMm - usedSpanMm` and largest parts placed), then compute max `repeats` bounded by remaining part demands and that stock row's remaining `available` count!
   - If total available stock across all rows in `stockRows` cannot fit remaining demand, fail atomically without mutating `project.results` (`"Insufficient stock availability. No results changed."`).

### 4.3 Manual Stock Multi-Count & 6 Placement Actions (`NS-03`)
- Extend `createManualStock` (with default `int repeats = 1` overload) so `ManualStockDialog` (`Available` / count `>= 1`) creates `ResultStock` with `repeats = count`. Existing demand check in `DocumentController::placeManualResult` (`already + result->stock->repeats > demand`) ALREADY accounts for `repeats`!
- Add `bool flipManualPlacement(LayerProject &, const std::string &resultId, const std::string &placementId, const std::map<std::string, CamProfile> &profiles, std::string *error = nullptr)` and `DocumentController::flipManualPlacement(...)`:
  - Toggles `placement.flipZ = !placement.flipZ` on supported symmetric profiles (`Circle, Square, Rectangle, Ellipse, Stadium, HBeam`), recomputing placement offsets via `rebuildManualPlacementAccounting`, and rejects `Angle / Channel` cleanly with `"End-for-end Z flip is unsupported for asymmetric open steel section"`.
- Enforce section symmetry in `DocumentController::rotateManualPlacement`:
  - Step angle helper `manualRotationStepDeg(CamProfileKind)`: `90°` for `Circle` & `Square`, `180°` for `Rectangle / Ellipse / Stadium / HBeam`, `0°` (rejected with reason) for `Angle / Channel`!

---

## 5. Auto Merge Producer (`W2B-M4` — `NS-04` + `MM-R02-P2`)

### 5.1 `AutoMergeRequest` & `applyAutoMerge` (`src/core/result_workflow.h/.cpp` & `DocumentController`)
```cpp
enum class AutoMergeScope { CurrentResult, AllResults };
struct AutoMergeRequest {
    AutoMergeScope scope = AutoMergeScope::CurrentResult;
    bool mergeInTail = true;
    double tailThresholdMm = 500.0;
    bool mergeShortParts = true;
    double minPartLengthMm = 800.0;
};
```
- Eligibility per `LayerResult` in scope (`CurrentResult` -> `workspace.resultId`; `AllResults` -> all unlocked fresh results with `>= 2` placements):
  1. Result must be fresh (`stale.empty()`), unlocked (`!locked`), with `validResultStock` and `>= 2` placements.
  2. Scan placements `0 .. M-1` for maximal contiguous runs `[a .. b]` (`b - a + 1 >= 2`) where:
     - Every placement in `[a .. b]` has supported closed, planar, straight axial cutoffs (`Start` and `End`, validated identically to `DocumentController::prepareManualMerge` — extend supported straight-cutoff profiles from `Round / Rectangular` to all closed profiles `Round / Square / Rectangular / Ellipse / Stadium` whose straight end cuts lie on `x == 0` and `x == length`!), AND
     - None of `[a .. b]` already belongs to `result.mergeGroups`, AND
     - Placement qualifies under `mergeShortParts` (`placement.lengthMm < minPartLengthMm`) OR `mergeInTail` (placement lies within the tail zone `placement.offsetMm + placement.lengthMm >= stock.usedSpanMm - tailThresholdMm - tol::coincident`).
  3. Build `ResultMergeGroup` records via the exact same boundary-ref & source-stamp logic as `prepareManualMerge` (`internalCutoffs` = interior `End` + `Start` pairs; outer cutoffs remain ordinary).
- **Re-Merge & Tail Guard (`NS-04` Section 5):**
  - If eligible tail placements already belong to an existing `ResultMergeGroup` and no new group can be formed, reject cleanly without mutating the document or dirtying history, returning `"Tail merge failed: exist merged parts in tail"` (matching `NS-04`!).
  - If zero contiguous pairs qualify (`!mergeInTail && !mergeShortParts` or all parts exceed thresholds), return false with `"No eligible contiguous placements matched Auto merge thresholds"` without mutating the document.
- **Downstream Compatibility:**
  - `View -> Select -> Select pseudo-cutting line` (`select-pseudo`) and `Advanced Selection -> Pseudo` (`VW-01/02`) automatically select the internal `ResultMergeGroup` cutoffs (`2 * (group.size - 1)` contours)!
  - Single-step `Undo / Redo` removes/restores all groups committed by `applyAutoMerge` atomically.
  - Grouped `.ltcp` `G4` export guard (`"Grouped Result export is unsupported..."`) remains 100% preserved.

---

## 6. Qt UI Wiring & Visual Layout Rules (`W2B-M5` & `W2B-M6`)

1. **`resultSortMenu` & `faceSortDialog` (`src/ui/MainWindow.cpp`):**
   - Enable `"Sort along Y axis"` in `resultSortMenu`: clicking runs `controller_->sortResultAlongY(resultId)` with atomic `Undo/Redo`, appends `"Sort along Y Axis"` to `logWidget_`, refreshes `ResultScene` serial labels (`1..N`) and `ViewPathScene` (`Show travel path`).
   - Wire `"Sort by face..."` (`faceSortDialog`, `430×240`): validate `Segment length > 0` finite (invalid stays open at height `282` showing `faceError` `"Segment length must be a positive finite number."`); valid `Confirm` runs `controller_->sortResultByFace(resultId, segmentLengthMm)`, logs `"Sort by face"`, and accepts the dialog! Update the informational caption from `"Geometric face optimization is unavailable."` to `"Groups contours by face in S-order per segment."`.
2. **Static Simulation Reorder 4 Arrows (`camPlayback` in `MainWindow.cpp`):**
   - Add 4 compact `24×22` `QPushButton`s (`reviewMoveFirst` `"|<"`, `reviewMoveEarlier` `"<"`, `reviewMoveLater` `">"`, `reviewMoveLast` `">|"`) into `animToolbar_` (`camPlayback`, `height = 43`, keeping `reviewPlay`, `reviewStop`, `reviewSpeed`, `playbackScope`, `reviewProgress`, `reviewStatus` visible and unclipped at `1366×768`!).
   - Enabled when `resultPlaybackMode_ && !resultPlaybackTimer_.isActive() && !manualSortActive_ && !manualMergeActive_ && controller_->canUseResult(resultId, ResultAction::Sort)`.
   - Clicking with `0` or `>1` selected contours in `resultContourSelection_` is a safe silent no-op (`NS-05`); clicking with `1` selected contour reorders `result.order` via `controller_->stepResultOrder(...)` with atomic `Undo/Redo` and keeps that contour selected!
3. **`NestDialog` & `PlacementMenuDialog` (`src/ui/dialogs/LayerDialogs.h/.cpp`):**
   - Keep `NestDialog` fixed size `820×516` (`556` on error) and all existing objectNames (`nestAppliedTo`, `nestPartsTable`, `nestTailPlacement`, `nestSpecificTail`, `nestParameters`, `nestGap`, `nestTail`, `nestUtilization`, `nestFreeRotation`, `nestDisableZ`, `nestDisableY`, `nestCommonLine`, `nestIdenticalCommonLine`, `nestIslandCommonLine`, `nestConfirm`, `nestCancel`, `nestError`).
   - Add `+ Stock` (`nestAddStockRow`, `{178, 29, 84, 24}`) and `- Stock` (`nestRemoveStockRow`, `{268, 29, 88, 24}`) inside `nestAppliedTo` (`!manual` mode only) to duplicate/remove stock rows for a section in `nestPartsTable` (keeping at least 1 row per section).
   - Enable `nestUtilization`, `nestFreeRotation`, `nestDisableZ`, `nestDisableY`, and `nestIdenticalCommonLine` in `Auto nest` mode (`!manual`), updating the `nestCommonLine` note to `"Identical merges matching planar ends; Island deferred."`. Keep `nestSpecificTail` and `nestIslandCommonLine` disabled with clear bounded tooltips.
   - Persist session `NestDialog` flags & stock rows in `DocumentController` across dialog reopenings when `Confirm` succeeds, while `Cancel` discards unconfirmed changes (`NS-02` Section 2 & 5!).
   - Expand `PlacementMenuDialog` (`250×276`, `320` on error) with 6 buttons: `placementEarlier`, `placementLater`, `placementRemove`, `placementRotateCw`, `placementRotateCcw`, `placementFlipZ`.
4. **`AutoMergeDialog` & `mergeEntryMenu` (`RibbonToolbar.cpp`, `MainWindowManualMerge.cpp`, `LayerDialogs` / `AutoMergeDialog`):**
   - Give `"Auto merge"` action in `RibbonToolbar::setupNestGroup()` objectName `"merge-auto"` and register in `actions_`.
   - Enable `"merge-auto"` under the exact same Result readiness condition as `"merge-manual"` (fresh, unlocked Result in `resultContext`, `!busy`, `!manualMergeActive_`, `!manualSortActive_`, `>= 2` placements — or when `>= 1` eligible multi-placement Result exists).
   - Clicking `"merge-auto"` opens modal `AutoMergeDialog` (`objectName = "autoMergeDialog"`, `408×340`):
     - Scope radios: `autoMergeCurrent` (`"Current nest"`, default checked) and `autoMergeAll` (`"All nest"`).
     - Checkboxes + `QDoubleSpinBox`es: `autoMergeTailCheck` (`"Merge part in tail"`, default checked) + `autoMergeTailLength` (`500.0 mm`); `autoMergeMinCheck` (`"Min part length"`, default checked) + `autoMergeMinLength` (`800.0 mm`).
     - Deferred note label for OEM layer-ID override / automatic micro-connection (explicitly out-of-scope per `NS-04` OPEN items).
     - Inline `autoMergeError` banner + `Confirm` (`autoMergeConfirm`) / `Cancel` (`autoMergeCancel`).
     - Note: If re-merge tail guard triggers (`"Tail merge failed: exist merged parts in tail"`), log to `MainWindow::appendLog` and show inline error / allow clean Cancel without mutating document!
