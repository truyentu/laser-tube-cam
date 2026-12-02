# Plan 35 — Wave 2B: Geometric Sort (`Y` / `Face` / Static 4-Arrow), Advanced Auto/Manual Nest & Auto Merge (`r55`)

> **Execution Mode:** Autonomous continuous execution in VS Code via `tools/impl_gate.py` + strict TDD (`RED -> GREEN -> VERIFY`).
> **Hard Safety Rules:** 4-axis vertical/normal cutting head ONLY (`0°` 5-axis bevel, `|normal.x| < 1e-9` everywhere). `BUILD_MACHINE_MODE=OFF`. Never use `git` commands (not installed on this workstation). Never delete any file. Never edit `docs/approved/`, `StandardPartDialog.h/.cpp`, or overwrite `laser-tube-cam-ui-r51.exe`, `laser-tube-cam-ui-pc-r01.exe`, `laser-tube-cam-ui-r52.exe`, `laser-tube-cam-ui-r53.exe`, or `laser-tube-cam-ui-r54.exe`. Keep `docs/PROJECT_STATUS.md` and `docs/QT_CAPABILITY_STATUS.md` under 150 lines.
> **Qt6 Menu & Clipping Reminders:** (1) On `ApprovedToolButton`, menus attached via `QAction::setMenu` live on `button->defaultAction()->menu()`, NOT `button->menu()` (`nullptr`). (2) Always verify child widget `x + width <= parent.width()` and `y + height <= parent.height()` — never place controls outside fixed-size parent containers! (3) Write JSON files with UTF-8 **without BOM** (`encoding="utf-8"` in Python, never PowerShell `Set-Content -Encoding UTF8` with BOM).

- **Specification Authority:** [35-wave2b-sort-nest-merge-spec.md](35-wave2b-sort-nest-merge-spec.md)
- **State Machine & Gate CLI:** `docs/plans/qt-cam/WAVE2B-STATE.json` driven by `tools/impl_gate.py`
- **Toolchains:**
  - Python: `C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe` (`$env:PYTHONUTF8="1"`)
  - Focused target build: `& "C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe" --build out/build/windows-cam --config Debug --target <target>`
  - Direct GTest runner (fast iteration during `M1..M5`): `& "out/build/windows-cam/bin/Debug/<target>.exe"`

---

## Milestone `W2B-M1` — Domain Schema (`flipZ`, `coEdgeWithPrev`), Axial Support Math, `.ltcp` `G3/G4` & Unified Result History

**Goal:** Extend `ResultPlacement` with backward-compatible `flipZ` and `coEdgeWithPrev`, implement exact analytic 4-axis section axial support touch distance $\Delta_{\text{touch}}(A, B)$ across all 8 profiles, update `ResultScene` / `ViewPathScene` / `TubeViewerWidget` / `cam_project` / `cam_job_path_checks` / `cam_job_consumer`, and wire unified atomic `Undo/Redo` in `DocumentController` for Result operations.

### Files Owned
- Modify: `src/core/project_layers.h`, `src/core/cam_surface.h`, `src/core/cam_surface.cpp`, `src/core/result_workflow.h`, `src/core/result_workflow.cpp`
- Modify: `src/core/result_scene.h`, `src/core/result_scene.cpp`, `src/core/cam_project.cpp`, `src/core/cam_job_path_checks.cpp`, `src/core/cam_job_consumer.cpp`
- Modify: `src/io/LtcpAuthoring.cpp`
- Modify: `src/ui/ViewPathScene.cpp`, `src/ui/TubeViewerWidget.cpp`, `src/ui/DocumentController.h`, `src/ui/DocumentController.cpp`, `src/ui/MainWindowManualMerge.cpp`
- Test: `tests/test_r5_codec.cpp`, `tests/test_cam_project.cpp`, `tests/test_cam_job_consumer.cpp`, `tests/test_cam_job_rejection.cpp`

### TDD Steps
1. **RED:** Add failing unit tests in `core_tests`:
   - Analytic axial touch offset $\Delta_{\text{touch}}(A, B)$ & `canCoEdgeJoin(A, B)`:
     - Straight `100 mm` parts: $\Delta_{\text{touch}} = 100.0\text{ mm}$, `canCoEdgeJoin == true`.
     - Complementary `45°` mitered `Square 50×50 L_nom=100` (`axialEnvelopeMaxMm = 150 mm` when both ends `45°`, or one `45°` right end `L_env = 125 mm` paired with `flipZ=true` or `rot=180°` `45°` end): $\Delta_{\text{touch}}$ reduces span by exact `50.0 mm` without overlap, and `canCoEdgeJoin == true` when cut planes are parallel!
     - `flipZ` section symmetry guard: `Circle, Square, Rectangle, Ellipse, Stadium, HBeam` allowed; `Angle` and `Channel` rejected in `cam_job_path_checks` (`UnsupportedProducer` on `/flipZ`).
   - `.ltcp` `G3` & `G4` codec round-trip: `ResultPlacement` with `flipZ = true` and `coEdgeWithPrev = true` round-trips losslessly, legacy JSON without `flipZ`/`coEdgeWithPrev` decodes with `{false, false}`, and `evaluateCamJob` on `flipZ = true` + `rotationDeg = 180°` preserves `|normal.x| < 1e-9` everywhere!
2. **GREEN:** Implement `flipZ` & `coEdgeWithPrev` schema, `LtcpAuthoring.cpp` backward-compatible codec (omitting `false` defaults in Writer if needed to keep golden fixtures byte-identical), axial support math, `ResultScene` / `ViewPathScene` / `TubeViewerWidget` / `cam_job_consumer` transforms, and `DocumentController` Result `Undo/Redo` helper.
3. **VERIFY:** Run `& $py tools/impl_gate.py complete --id W2B-M1 --summary "..."`.

---

## Milestone `W2B-M2` — Geometric Sort Engine (`Sort along Y`, `Sort by face` S-Form & Static 4-Arrow Reorder)

**Goal:** Build `ResultOrderOptimizer` (`src/ordering/`) supporting `sortResultAlongY`, `sortResultByFace(segmentLengthMm)`, and `stepResultContourOrder` across all 8 profiles (`5` closed + `L/U/H`), strictly enforcing `Mark -> Inner Hole -> Hole -> Cutoff` safety and minimizing travel / rotary `A`-axis whip.

### Files Owned
- Create: `src/ordering/ResultOrderOptimizer.h`, `src/ordering/ResultOrderOptimizer.cpp`
- Modify: `src/ordering/CMakeLists.txt`, `src/ui/DocumentController.h`, `src/ui/DocumentController.cpp`
- Test: `tests/test_ordering.cpp` (or add `tests/test_result_sort.cpp` to `ordering_tests` / `g4_geometry_tests`), `tests/CMakeLists.txt`

### TDD Steps
1. **RED:** Add failing tests in `ordering_tests` and `g4_geometry_tests`:
   - `Sort along Y axis` (`NS-05`):
     - Multi-placement nested bar (`3` placements of `Circle D50` or `Rect 60×40` with 3 holes at `x = 20, 50, 80` and holes at identical `x = 50` at 4 rotary angles): orders placements `P1 -> P2 -> P3`, within each placement orders `Mark -> Inner Hole -> Outer Hole` by `(stockX ascending, clockwiseAngle ascending)`, and keeps severing `Cutoff` AFTER all holes of that placement!
     - Respects `flipZ` and `rotationDeg` when computing stock `(x, clockwiseAngle)`!
   - `Sort by face` (`NS-05` + `B05`):
     - On `Square 60×60` / `Rectangle 80×40` / `Channel 80×40` / `HBeam 100×100` / `Angle 80×60` with multiple holes on 3–4 faces across two `100 mm` axial segments:
       - Rejects `segmentLengthMm <= 0` or `NaN/Inf` without mutating `result.order`.
       - Within each `100 mm` segment, groups holes by `CamFace` in continuous rotary sequence and alternates `+X` / `-X` (**S-form**) across consecutive faces, reducing total 3D rapid travel distance compared to naive interleaved order while keeping all `Cutoff` contours safely after holes!
   - `StaticOrderStep` (`MoveFirst`, `MoveEarlier`, `MoveLater`, `MoveLast`):
     - Empty selection -> clean no-op (`changed == false`).
     - Single selected contour moves `-1` (`9 -> 8`), `+1`, `First`, `Last` as an exact permutation of `result.order`.
2. **GREEN:** Implement `ResultOrderOptimizer` and `DocumentController::sortResultAlongY`, `sortResultByFace`, `stepResultOrder` (each pushing atomic `Undo/Redo` iff `order` actually changed).
3. **VERIFY:** Run `& $py tools/impl_gate.py complete --id W2B-M2 --summary "..."`.

---

## Milestone `W2B-M3` — Advanced Auto Nest (`NS-01..02`) & Manual 6-Action Producer (`NS-03`)

**Goal:** Upgrade `buildAutoNest` to support multi-stock rows per `sectionKey`, `Prioritize utilization`, discrete symmetry rotations + `flipZ` (`Free rotation (circle)`, `Disable Z`, `Disable Y`) for complementary miter pairing, `Identical common-line` (`0 mm` co-edge gap), `ManualStock` `repeats >= 1`, and symmetry-guarded `rotateManualPlacement` + `flipManualPlacement`.

### Files Owned
- Modify: `src/core/result_workflow.h`, `src/core/result_workflow.cpp`
- Modify: `src/ui/DocumentController.h`, `src/ui/DocumentController.cpp`
- Test: `tests/test_cam_project.cpp`, `tests/test_cam_job_actual.cpp` (or dedicated `tests/test_wave2b_nest.cpp` in `core_tests` & `g4_geometry_tests`), `tests/CMakeLists.txt`

### TDD Steps
1. **RED:** Add failing tests in `core_tests` and `g4_geometry_tests`:
   - `NS-01` Fixture A (`Identical common-line`): `Rectangle 50×50 R1.5 t1 L100`, `demand = 3`, `stock = 6000`, `gap = 2`:
     - With `identicalCommonLine = false`: `usedSpanMm == 304.0`, `remnant == 5696.0`.
     - With `identicalCommonLine = true`: `usedSpanMm == 300.0`, `remnant == 5700.0`, `utilization == 5.0%`, `placementItems[1].coEdgeWithPrev == true`, `placementItems[2].coEdgeWithPrev == true`!
   - Complementary miter nesting + rotation flags (`NS-02`):
     - Two `Square 50×50 t2` or `Rectangle 60×40 t2` parts with `endMiterDeg = 45°` (`L_nom = 100`, `L_env = 125`):
       - With `disableYRotation = true, disableZRotation = true`: cannot rotate/flip, requires full `125 + gap + 125`.
       - With rotations enabled: flips/rotates second part `180°` so complementary `45°` miter faces nest together, saving `~50 mm` (fitting into a `210 mm` stock that otherwise rejects!).
     - Symmetry enforcement: `Angle 60×40` and `Channel 80×40` NEVER rotate (`rotationDeg == 0`, `flipZ == false`) even when flags are enabled!
   - `NS-02` Multi-stock inventory:
     - `Circle D50 t1 L123.468`, `demand = 3`, two stock rows `250 × 1` and `200 × 1`, `gap = 2`, `tail = 10`: produces 2 results (`250 mm` bar holds `2` parts, `200 mm` bar holds `1` part, total placed = `3/3`), and insufficient stock fails atomically with zero mutation!
   - `NS-03` Manual multi-count & 6 placement operations:
     - `createManualStock(..., repeats = 2)` on `demand = 3` consumes `2` demand on first `placeManualResult` (`1` remaining, second `placeManualResult` rejected as exceeding demand!).
     - `rotateManualPlacement` steps `90°` on `Square`/`Circle`, `180°` on `Rectangle`/`HBeam`, rejects `Angle`/`Channel`; `flipManualPlacement` toggles `flipZ` on `Circle/Square/Rect/Ellipse/Stadium/HBeam` and rejects `Angle/Channel`; `Undo/Redo` restores every step cleanly!
2. **GREEN:** Implement multi-stock + orientation + co-edge `buildAutoNest`, manual `repeats`, `flipManualPlacement`, and symmetry-checked `rotateManualPlacement`.
3. **VERIFY:** Run `& $py tools/impl_gate.py complete --id W2B-M3 --summary "..."`.

---

## Milestone `W2B-M4` — Auto Merge Producer & Qualified Pseudo-Cutting Integration (`NS-04`)

**Goal:** Implement `applyAutoMerge` (`CurrentResult` / `AllResults`, `mergeInTail` threshold + `minPartLengthMm` threshold) producing validated `ResultMergeGroup`s, duplicate tail-merge guard (`"Tail merge failed: exist merged parts in tail"`), atomic `Undo/Redo`, `Select pseudo-cutting line` integration, and 3-cycle `.ltcp` `G3` persistence.

### Files Owned
- Modify: `src/core/result_workflow.h`, `src/core/result_workflow.cpp`
- Modify: `src/ui/DocumentController.h`, `src/ui/DocumentController.cpp`
- Test: `tests/test_merge.cpp`, `tests/test_view_pseudo.cpp`

### TDD Steps
1. **RED:** Add failing tests in `core_tests` (`test_merge.cpp`) and `layer_ui_tests` (`test_view_pseudo.cpp`):
   - `NS-04` Core Auto Merge: `3` contiguous `Circle D50 L120` placements on `500 mm` stock (`tailThresholdMm = 500`, `minPartLengthMm = 800`) -> `applyAutoMerge(CurrentResult)` creates `1` `ResultMergeGroup` spanning all `3` placements with `4` internal `Pseudo` boundary refs (`p1/end, p2/start, p2/end, p3/start`), leaving outer ends (`p1/start, p3/end`) ordinary!
   - Re-running `applyAutoMerge` a second time on the already-merged tail returns `false` with `"Tail merge failed: exist merged parts in tail"`, leaving `contentRevision`, `mergeGroups`, and `undoHistory_` untouched!
   - Mixed lengths on a bar (`[900 mm, 150 mm, 150 mm, 900 mm]` with `mergeInTail = false, mergeShortParts = true, minPartLengthMm = 800`): merges ONLY the contiguous short pair `[P2, P3]` while leaving `P1` and `P4` unmerged!
   - `AllResults` scope merges eligible unlocked fresh results while skipping `locked` or `stale` results cleanly (or rejecting if `CurrentResult` is locked/stale).
   - `Select pseudo-cutting line` (`queryViewSelection` with `pseudo = true`) returns exact internal `Pseudo` refs, `Undo` clears the group, `Redo` restores it, and `G4` grouped export remains blocked with clear message.
2. **GREEN:** Implement `applyAutoMerge` in `result_workflow.cpp` and `DocumentController::applyAutoMerge` (supporting closed planar straight axial cutoffs across closed tube profiles).
3. **VERIFY:** Run `& $py tools/impl_gate.py complete --id W2B-M4 --summary "..."`.

---

## Milestone `W2B-M5` — Qt UI Dialogs/Menus (`B04` / `B05` / `MM`) & 3-Cycle `.ltcp` `G3/G4` Persistence

**Goal:** Wire all Wave 2B Qt UI surfaces (`resultSortMenu` `"Sort along Y axis"`, `faceSortDialog` `"Sort by face..."`, `camPlayback` 4 static reorder buttons, `NestDialog` multi-stock `+`/`-` + rotation/utilization/identical-coedge checkboxes + session persistence, `PlacementMenuDialog` 6 buttons, `merge-auto` + `AutoMergeDialog`) and verify 3-cycle `.ltcp` `G3` Save/Open + `G4` Job Export across all 8 profiles.

### Files Owned
- Modify: `src/ui/RibbonToolbar.cpp`, `src/ui/MainWindow.h`, `src/ui/MainWindow.cpp`, `src/ui/MainWindowManualMerge.cpp`
- Modify: `src/ui/dialogs/LayerDialogs.h`, `src/ui/dialogs/LayerDialogs.cpp` (or add `src/ui/dialogs/AutoMergeDialog.h/.cpp` registered in `src/ui/CMakeLists.txt` and `tests/CMakeLists.txt` `layer_ui_tests` + `persistence_ui_tests`!)
- Test: `tests/test_workflow_ui.cpp`, `tests/test_layer_ui.cpp`, `tests/test_manual_merge_ui.cpp`, `tests/test_g3_reconstruction.cpp`

### TDD Steps
1. **RED:** Add/update UI & 3-cycle persistence tests in `layer_ui_tests` and `persistence_ui_tests`:
   - `Sort` UI (`test_workflow_ui.cpp`):
     - `"Sort along Y axis"` is enabled in `resultSortMenu`, clicking commits geometric `Y` order, logs `"Sort along Y Axis"`, updates `Undo/Redo`, and `Cancel` / invalid `0` in `faceSortDialog` preserves `before` while valid `"100"` commits S-form face order and closes `faceSortDialog`!
     - 4 static reorder buttons (`reviewMoveFirst`, `reviewMoveEarlier`, `reviewMoveLater`, `reviewMoveLast`) on `camPlayback`: all 4 fit strictly inside `camPlayback` (`x >= 0, x + width <= camPlayback.width()`), no-op when `resultContourSelection_` is empty, reorder when 1 contour is selected while stopped, disabled while playing, and support `Undo/Redo`!
   - `NestDialog` & `PlacementMenuDialog` (`test_layer_ui.cpp`):
     - Multi-stock `+`/`-` (`nestAddStockRow`, `nestRemoveStockRow`) adds `250×1` + `200×1` rows for one section, `Confirm` packs across both stock lengths, reopening `NestDialog` recalls confirmed session settings while `Cancel` discards unconfirmed edits!
     - `PlacementMenuDialog` (`250×276`) exposes all 6 buttons (`placementEarlier`, `placementLater`, `placementRemove`, `placementRotateCw`, `placementRotateCcw`, `placementFlipZ`), all strictly inside dialog bounds (`x + w <= 250, y + h <= 276`), enabling/disabling `CW/CCW/FlipZ` accurately by section symmetry!
   - `AutoMergeDialog` (`test_manual_merge_ui.cpp`):
     - `merge-auto` in `mergeEntryMenu` opens `autoMergeDialog`, commits `ResultMergeGroup`, enables `select-pseudo` to pick exact internal cutoffs, rejects duplicate tail re-merge cleanly without mutating revision, and `Undo/Redo` round-trips!
   - 3-cycle `.ltcp` `G3` + `G4` (`test_g3_reconstruction.cpp`):
     - Multi-stock nested project with `flipZ = true`, `rotationDeg = 180°`, `coEdgeWithPrev = true`, `Sort by face` custom order, and a second `Result` with `Auto Merge` groups survives 3 `Save -> Open` disk cycles byte-identically, and exporting unmerged `Result`s to `.ltcp` `G4` `evaluateCamJob` preserves exact sorted order, `flipZ`, `coEdgeWithPrev` offsets, and `|normal.x| < 1e-9` everywhere!
2. **GREEN:** Implement all UI dialogs/menus/buttons (verifying widget bounds so zero child widgets clip!) and update `tests/CMakeLists.txt` if any new dialog `.cpp` is added.
3. **VERIFY:** Run `& $py tools/impl_gate.py complete --id W2B-M5 --summary "..."`.

---

## Milestone `W2B-M6` — Side-by-Side Build (`r55`), Full CTest Regression, `15/15` Baselines & Visual QA Closure

**Goal:** Build `laser-tube-cam-ui-r55.exe` side-by-side, register `'r55'` in `tools/qt_desktop.py`, capture deterministic review states (`debug_output/wave2b-r55/`), pass 100% of `windows-cam` CTests, `windows-core` CTests, Python tool tests, and `15/15` `inspire.mjs verify` UI baselines, update status tables (`< 150` lines), and verify `0` leftover processes.

### Files Owned
- Create: `src/ui/Wave2BDiagnostics.h`, `src/ui/Wave2BDiagnostics.cpp`
- Modify: `src/ui/CMakeLists.txt`, `src/ui/LayoutDiagnostics.cpp`, `src/ui/main.cpp`
- Modify: `tools/qt_desktop.py`, `tools/tests/test_qt_desktop.py`
- Create: `docs/reviews/qt-wave2b/R55-VERIFICATION.md`, `docs/reviews/qt-wave2b/R55-EVIDENCE.json`
- Modify: `docs/PROJECT_STATUS.md`, `docs/QT_CAPABILITY_STATUS.md` (keep both strictly `< 150` lines!)

### Execution & Verification Steps
1. Register `'r55'` in `tools/qt_desktop.py` (`select_build` + error string `through r55`) and update `tools/tests/test_qt_desktop.py`.
2. Add `Wave2BDiagnostics` (`wave2b-*` review states under `debug_output/wave2b-r55/`, whitelisted in `LayoutDiagnostics.cpp`) covering at least 8 real production-driven states at `1366×768 DPR 1.0`:
   - `wave2b-nest-multistock-dialog` (`NestDialog` `820×516` showing multi-stock rows `250×1` + `200×1` & enabled `Utilization / Rotation / Identical common-line` controls)
   - `wave2b-commonline-result` (`Result` viewport + table showing `NS-01` `3×100 mm` `Identical` common-line `usedSpan = 300 mm` & miter-paired rotated placement)
   - `wave2b-placement-6actions` (`PlacementMenuDialog` `250×276` open over manual stock `500×2` showing all 6 actions)
   - `wave2b-automerge-dialog` (`AutoMergeDialog` open over nested bar)
   - `wave2b-automerge-pseudo` (`Result` after `Auto merge` + `Select pseudo-cutting line` highlighting internal pseudo cutoffs + `1 Merge group` badge)
   - `wave2b-sort-menu` (`resultSortMenu` showing enabled `Sort along Y axis`, `Sort by face...`, `Manual sort`)
   - `wave2b-face-sort-travel` (`faceSortDialog` / `Result` on multi-face `Square` or `Channel` after `Sort by face` with `Show travel path` + serial numbers `1..N` + 4 static reorder arrows on `camPlayback`)
   - `wave2b-static-reorder` (`Result` after static `<` / `>|` contour reorder showing updated serial ordinal & `camPlayback` bar).
3. Configure side-by-side output `-DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r55` on `out/build/windows-cam`, build `ALL_BUILD` (`laser-tube-cam-ui-r55.exe`), capture all `wave2b-*` states with that exact final `r55.exe` hash + 1 guarded desktop capture via `tools/qt_desktop.py --review-build r55`, **open and visually inspect every captured PNG** to confirm zero clipped controls/text, and close all launched `r55` processes cleanly (`TubeKit.exe` untouched!).
4. Reset `LTC_UI_OUTPUT_NAME=""` ONLY IF you do NOT rebuild `laser-tube-cam-ui` over unpinned files — better yet, leave `LTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r55` or verify all pinned binaries (`r51`, `pc-r01`, `r52`, `r53`, `r54`) remain 100% byte-identical!
5. Write UTF-8 **no-BOM** `docs/reviews/qt-wave2b/R55-EVIDENCE.json` (recording exact `bytes` and `sha256` of `r55.exe` and every captured PNG/JSON) and `docs/reviews/qt-wave2b/R55-VERIFICATION.md`, update `docs/PROJECT_STATUS.md` and `docs/QT_CAPABILITY_STATUS.md` (`< 150` lines each), and run:
   `& $py tools/impl_gate.py complete --id W2B-M6 --summary "..."`.
