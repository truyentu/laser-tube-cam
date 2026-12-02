# Plan 34 — Wave 2A: Everyday Graphic Process, 3D Picked Tools & 4-Axis Wall-Thickness Compensation (`r54`)

> **Execution Mode:** Autonomous continuous execution in VS Code via `tools/impl_gate.py` + strict TDD (`RED -> GREEN -> VERIFY`).
> **Hard Safety Rules:** 4-axis vertical/normal cutting head ONLY (`0°` 5-axis bevel, `|normal.x| < 1e-9` everywhere). `BUILD_MACHINE_MODE=OFF`. Never use `git` commands (not installed on this workstation). Never delete any file. Never edit `docs/approved/`, `StandardPartDialog.h/.cpp`, or overwrite `laser-tube-cam-ui-r51.exe`, `laser-tube-cam-ui-pc-r01.exe`, `laser-tube-cam-ui-r52.exe`, or `laser-tube-cam-ui-r53.exe`. Keep `docs/PROJECT_STATUS.md` and `docs/QT_CAPABILITY_STATUS.md` under 150 lines.
> **Qt6 Menu Pitfall Reminder:** On `ApprovedToolButton`, menus attached via `QAction::setMenu` live on `button->defaultAction()->menu()`, NOT `button->menu()` (which returns `nullptr`). Always check pointers before dereferencing!

- **Specification Authority:** [34-wave2a-graphic-process-core-spec.md](34-wave2a-graphic-process-core-spec.md)
- **State Machine & Gate CLI:** `docs/plans/qt-cam/WAVE2A-STATE.json` driven by `tools/impl_gate.py`
- **Toolchains:**
  - Python: `C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe` (`$env:PYTHONUTF8="1"`)
  - Focused target build: `& "C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe" --build out/build/windows-cam --config Debug --target <target>`
  - CTest: `& "C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/ctest.exe" --test-dir out/build/windows-cam -C Debug --output-on-failure`

---

## Milestone `W2A-M1` — Core `CraftState` Schema, Per-Process `Clear` & Backward-Compatible `.ltcp` Codec

**Goal:** Extend `craft_intent.h/.cpp` and `LtcpAuthoring.cpp` with all Wave 2A Craft intents (`ClosureMode`, `manualPositionRatio`, `CompensationCorner`, `allowExtended` + `ExtendedCompensationMode`, `ManualMicrojoint`, `outerInnerFlip`, `outsidePlateInMm/OutMm`, `ReverseIntent`, `MoveIntent`, `CraftClearKind`), keeping 100% of existing `.ltcp` `G0–G4` golden files readable and lossless.

### Files Owned
- Modify: `src/core/craft_intent.h`, `src/core/craft_intent.cpp`
- Modify: `src/core/cam_part.h`, `src/core/cam_project.cpp`, `src/core/cam_job_path_checks.cpp` (note: allow open `CamContourPath` on closed `CamContour` when `ClosureMode::Gap` leaves an intentional tail gap!)
- Modify: `src/io/LtcpAuthoring.cpp`
- Test: `tests/test_craft_intent.cpp`, `tests/test_r5_codec.cpp`, `tests/test_r5_authoring.cpp`, `tests/test_cam_job_consumer.cpp`

### TDD Steps
1. **RED:** Add failing unit tests in `core_tests` (`test_craft_intent.cpp`, `test_r5_codec.cpp`):
   - Validation & staging for `ClosureMode::{Seal, Overcut, Gap}`, `manualPositionRatio` $\in [0, 1)$, `CompensationCorner::{Sharp90, Round}`, `allowExtended` (`distance == 0` allowed and non-noop when `allowExtended == true`!), `ManualMicrojoint` list + `batchEnabled`, `outerInnerFlip`, `outsidePlateInMm/OutMm`, `ReverseIntent` (`Toggle`, `Clockwise`, `CounterClockwise`), `MoveIntent` (incremental accumulation `(+3, 0)` then `(-1, +6)` $\rightarrow$ `(+2, +6)`), and `applyCraftClear` (`StartClosure`, `LeadIn`, `LeadOut`, `Compensation`, `Microjoint`, `Reverse`, `Move`, `All`) preserving unrelated Craft fields on the same contour and leaving unselected contours untouched.
   - No-op clear (clearing an absent process or repeating `Clear` twice) returns `changed == false` and does not advance `craftRevision` or `contentRevision`.
   - `.ltcp` `G3` & `G4` JSON round-trip for every new Craft field + backward-compatible decoding of legacy Wave 1A / Wave 1B JSON fixtures lacking Wave 2A keys.
2. **GREEN:** Implement the schema, domain helpers (`applyCraftClear`, `applyCraftMove`, `applyCraftReverse`, `applyCraftClosure`, `applyManualStart`, `applyManualMicrojoint`, `applyOuterInnerFlip`), and `LtcpAuthoring.cpp` codec rules.
3. **VERIFY:** Run `& $py tools/impl_gate.py complete --id W2A-M1 --summary "..."`.

---

## Milestone `W2A-M2` — 4-Axis Compensation Engine (`Round/Sharp` + `GP-04` Wall-Thickness `Max/Min`) & Hole `Move`

**Goal:** Implement Stage 1 (`Move` `±X / ±Y` on surface holes with boundary guards & white `rawReference` display) and Stage 2 (`Round` tangent arc corner joins + `GP-04` 4-axis wall-thickness `Extended style: Max / Min` on mitered tube ends & oblique STEP holes) with `|normalLocal.x| < 1e-9` everywhere.

### Files Owned
- Modify: `src/geometry/api/ITubeAnalyzer.h`, `src/geometry/occt/OcctTubeAnalyzer.h`, `src/geometry/occt/OcctTubeAnalyzer.cpp`, `src/recognition/RecognitionStage.cpp`, `src/core/cut_feature.h`, `src/pipeline/SourceGeometry.h`, `src/pipeline/SourceGeometry.cpp` (extract paired inner-wall bore loop / projected chart polygon for oblique STEP through-holes so `GP-04` `Max/Min` has exact inner-wall geometry!)
- Modify: `src/compensation/CamCraftGeometry.h`, `src/compensation/CamCraftGeometry.cpp`, `src/compensation/CamCraftOffset.cpp`, `src/compensation/CamCraftProducer.cpp`
- Modify: `src/core/cam_path_scene.cpp` (include `Move` and `allowExtended` contours in `compensationReferences` so white original outline renders alongside green shifted/compensated path!)
- Test: `tests/test_cam_craft_geometry.cpp`, `tests/test_cam_craft_sources.cpp`, `tests/test_compensation.cpp`

### TDD Steps
1. **RED:** Add failing geometry tests in `g4_geometry_tests` and `compensation_tests`:
   - `Move` (`GP-09`): flat-face `12×20 mm` rectangular hole on `Rect 80×80×t2 L200` shifted `(+3, 0)` then `(0, +6)` then `(-3, -6)` preserves exact `12×20 mm` dimensions and diagonal `23.3238 mm`; curved `Circle D80` hole shifted `(+10, 0)` stays on cylindrical surface with `|normal.x| < 1e-9`; out-of-bounds hole move beyond tube end `[0, L]` or open-flange edge fails cleanly with `CamPathIssue::InvalidGeometry`.
   - `GP-03` `Round` vs `Sharp90`: outward `2 mm` offset on a `12×20 mm` sharp hole produces `16×24 mm` with 4 tangent `ChartArc` corners of radius `2.0 mm` (`Round`) vs 4 sharp intersections (`Sharp90`).
   - `GP-04` 4-axis `Extended style: Max / Min`:
     - Construct an OCCT STEP solid matching the surveyed `GP-04` fixture (`Rect 80×80 R0 t6 L200` cut by a `R10` cylinder tilted `45°` axially through one flat wall, outer ellipse axial span `28.2843 mm`, inner ellipse shifted `6.0 mm` axially):
       - `allowExtended = false, distance = 0` $\rightarrow$ axial span `28.2843 mm` ($\pm 0.02\text{ mm}$).
       - `allowExtended = true, MaxCutting, distance = 0` $\rightarrow$ axial span `34.2843 mm` ($\pm 0.05\text{ mm}$, clearing the entire tilted bore for a vertical 4-axis beam!).
       - `allowExtended = true, MinCutting, distance = 0` $\rightarrow$ axial span `22.2843 mm` ($\pm 0.05\text{ mm}$, lens intersection!).
     - Mitered `45°` cutoff on `Square 60×60 t4 L200`: `MaxCutting` shifts the heel wall inward by `4 mm` so a 4-axis vertical cut clears the `45°` miter plane, while straight `0°` cutoff is unchanged at `distance = 0`.
2. **GREEN:** Implement inner-loop projection for oblique holes, 2D chart union/intersection envelope + miter inner-wall envelope, `Round` arc corner builder, and `Move` chart translation + `compensationReferences`.
3. **VERIFY:** Run `& $py tools/impl_gate.py complete --id W2A-M2 --summary "..."`.

---

## Milestone `W2A-M3` — `Reverse`, `Overcut / Gap / Seal`, `Outer / Inner` Lead Flip, `Outside Plate` & `Check Lead`

**Goal:** Implement Stages 3, 4, 5, and 6 in `src/compensation/`: `Reverse` (`Toggle / CW / CCW`), `ClosureMode` (`Seal / Overcut / Gap`), manual + batch `Microjoint` partitioning, `Outer/Inner` lead side flip, `Lead outside plate` on open steel (`L/U/H`), and `checkPartLeads` + `autoAdjustPartLeads`.

### Files Owned
- Create or Modify: `src/compensation/CamCraftCheckLead.h` (or declare in `CamCraftProducer.h`), `src/compensation/CamCraftStart.cpp`, `src/compensation/CamCraftJoints.cpp`, `src/compensation/CamCraftLeads.cpp`, `src/compensation/CamCraftLeadValidation.cpp`, `src/compensation/CamCraftProducer.cpp`
- Test: `tests/test_cam_craft_start.cpp`, `tests/test_cam_craft_edges.cpp`, `tests/test_cam_craft_sources.cpp`

### TDD Steps
1. **RED:** Add failing tests in `g4_geometry_tests`:
   - `GP-07` `Reverse`: `Toggle` twice restores original winding; `Clockwise` on mixed `CW + CCW` holes flips only the `CCW` hole; open-profile `Angle` cutoff `Reverse` swaps start/end while migrating `LeadIn` / `LeadOut` to the new start/end!
   - `GP-01` `Overcut / Gap / Seal`: on a `64 mm` perimeter hole (`12×20 mm`), `Gap(5.0)` produces total cut length `59.0 mm` (`closed = false`) with a `5.0 mm` uncut tail; `Overcut(5.0)` produces total cut length `69.0 mm` overlapping the first `5.0 mm`; `Seal` restores exact `64.0 mm` closed loop while retaining the chosen starting point.
   - `GP-13` `Outer / Inner cut`: flips `Straight` (`90°`, `45°`) and `Arc` (`Line+Arc 90° r3`, `45° r3`) `LeadIn` and `LeadOut` across the contour (`inside -> outside -> inside`) at the identical attachment point.
   - `GP-02` `Lead outside plate` & `Check lead`:
     - `Angle 80×60 t4` and `Channel 80×40 t4` open end cutoffs with `outsidePlateInMm = 3.0, outsidePlateOutMm = 3.0` extend `3.0 mm` into the exterior stock continuation zone with `|normal.x| < 1e-9`.
     - `checkPartLeads` detects a `20 mm` lead crossing a `12×20 mm` hole while leaving a valid `3 mm` control hole untouched; `autoAdjustPartLeads` shortens only the interfering lead so re-running `checkPartLeads` passes with `0` issues!
2. **GREEN:** Implement `Reverse`, `Gap / Overcut / Seal`, manual+batch `joints`, `outerInnerFlip`, `outsidePlateInMm/OutMm`, and `checkPartLeads` / `autoAdjustPartLeads`.
3. **VERIFY:** Run `& $py tools/impl_gate.py complete --id W2A-M3 --summary "..."`.

---

## Milestone `W2A-M4` — 3D Contour-Point Solver & Interactive Viewport Picking (`Place on contour`)

**Goal:** Build the exact 3D-point-to-contour-arclength projection solver and wire interactive 3D `Place on contour` picking on `TubeViewerWidget` + `MainWindow` for both `Starting point` (`GP-01`) and `Microjoint` (`GP-05`).

### Files Owned
- Create: `src/toolpath/CamContourPointPicker.h`, `src/toolpath/CamContourPointPicker.cpp` (linked into `toolpath` / `pipeline`)
- Modify: `src/toolpath/CMakeLists.txt`, `src/ui/DocumentController.h`, `src/ui/CamGenerationFlow.cpp`
- Modify: `src/ui/TubeViewerWidget.h`, `src/ui/TubeViewerWidget.cpp`, `src/ui/MainWindow.h`, `src/ui/MainWindow.cpp`, `src/ui/dialogs/BasicCraftDialogs.h`, `src/ui/dialogs/BasicCraftDialogs.cpp`
- Test: `tests/test_cam_viewport_ui.cpp`, `tests/test_cam_viewer_ui.cpp`

### TDD Steps
1. **RED:** Add failing tests in `g4_geometry_tests` (`test_cam_viewport_ui.cpp`) and `layer_ui_tests` (`test_cam_viewer_ui.cpp`):
   - `projectPointToCamContours`: exact 3D projection onto `ChartLine` and `ChartArc` segments on `Circle`, `Rectangle` (including corner fillets), and `Angle` open steel; prefers the OCCT-detected `ContourRef` when provided and rejects points farther than tolerance or on `Mark` contours.
   - UI flow: clicking `"Place on contour"` (`craftDirect`) in `BasicCraftMenu(Start)` enters `StartPick` mode (shows `craftPickStrip`, does NOT show an `"Unavailable"` error!), clicking opposite edge of a `12×20 mm` hole moves `camPathStart-*` by `12.0 mm` immediately, second click moves it again, `Escape` / right-click exits mode and retains placed start, and `Undo` steps back one pick at a time!
   - Same for `BasicCraftMenu(Microjoint)` (`MicrojointPick` with `craftPickJointWidth = "4"`): two picks create two `4.0 mm` `MicrojointGap` wires on the contour, `Escape` retains both, `Undo` removes pick 2 then pick 1, `Redo` restores them!
2. **GREEN:** Implement `CamContourPointPicker`, `DocumentController` single-pick atomic commit methods, `TubeViewerWidget` craft-pick mode + `craftPickStrip` + `Escape`/right-click/context-switch exit guards.
3. **VERIFY:** Run `& $py tools/impl_gate.py complete --id W2A-M4 --summary "..."`.

---

## Milestone `W2A-M5` — Qt Dialogs/Menus, Atomic Craft `Undo/Redo` & 3-Cycle `.ltcp` `G3/G4` Persistence

**Goal:** Wire all Wave 2A Ribbon buttons/menus/dialogs (`Compensation` `Round` & `Extended style`, `Overcut ▾`, `Lead ▾` caret menu + `Check lead` + `Outside plate` + `Outer/Inner`, `Reverse ▾`, `Clear ▾`, `Move` via `tool-edit` & context menu), full atomic `Undo/Redo` across all Craft operations, and 3-cycle `.ltcp` `G3` Save/Open + `G4` Job Export verification.

### Files Owned
- Create or Modify: `src/ui/dialogs/GraphicProcessDialogs.h`, `src/ui/dialogs/GraphicProcessDialogs.cpp` (compact dialogs for `Overcut/Gap`, `Move graphic`, `Lead outside plate`, `Check lead` prompt), `src/ui/CMakeLists.txt`
- Modify: `src/ui/dialogs/BasicCraftDialogs.h`, `src/ui/dialogs/BasicCraftDialogs.cpp`
- Modify: `src/ui/RibbonToolbar.cpp`, `src/ui/MainWindow.h`, `src/ui/MainWindow.cpp`, `src/ui/DocumentController.h`, `src/ui/DocumentController.cpp`, `src/ui/CamGenerationFlow.cpp`
- Modify: `src/ui/PortableProjectCapture.cpp`, `src/ui/PortableProjectRestore.cpp` (if any runtime `CutFeature` inner-loop cache needs reconstruction from embedded STEP on G3 Open!)
- Test: `tests/test_craft_ui.cpp`, `tests/test_layer_ui.cpp`, `tests/test_g3_reconstruction.cpp`, `tests/test_cam_job_actual.cpp`, `tests/CMakeLists.txt`

### TDD Steps
1. **RED:** Add failing UI & persistence tests across `layer_ui_tests`, `persistence_ui_tests`, and `g4_geometry_tests`:
   - `BasicCraftDialog(Compensation)` (`620×444` preserved!): `craftCorner` (`90°` / `Round`), `craftExtended` checkbox toggling `craftExtendedMode` (`Max cutting` / `Min cutting`), `Cancel` discards staged edits, `Apply` commits + `Undo/Redo` restores!
   - Ribbon menus & actions (`Overcut ▾`, `Lead ▾` direct vs caret menu using `defaultAction()->menu()`, `Reverse ▾`, `Clear ▾`, `tool-edit` `Move graphic`):
     - Multi-layer independence: apply `Compensation(2mm, Round)` + `Lead(Line 90° 4mm)` + `Manual Microjoint(2mm)` + `Move(+3, +5)` on one hole $\rightarrow$ `Clear compensation` removes only inset while keeping Lead, Microjoint, and Move $\rightarrow$ `Undo` restores Compensation $\rightarrow$ immediate repeated `Clear compensation` is a no-op that adds NO extra `Undo` unit!
   - 3-cycle `.ltcp` `G3` `Save -> Open -> Save -> Open` + `G4` Job Export (`evaluateCamJob`) preserving picked starts, `Overcut/Gap`, `Round` + `Extended Max/Min` (including STEP oblique hole!), picked microjoints, `Reverse`, `Outer/Inner`, `Outside plate` on `Angle` steel, and `Move`, with `normalXMax == 0` across all exported `CamJob` toolpaths!
2. **GREEN:** Implement `GraphicProcessDialogs`, update `BasicCraftDialogs`, `RibbonToolbar`, `MainWindow`, atomic `undoHistory_` in `CamGenerationFlow.cpp` / `DocumentController`, and STEP inner-loop restore on `.ltcp` Open.
3. **VERIFY:** Run `& $py tools/impl_gate.py complete --id W2A-M5 --summary "..."`.

---

## Milestone `W2A-M6` — Side-by-Side Build (`r54`), Full Regression, `15/15` Baselines & Visual QA Closure

**Goal:** Build `laser-tube-cam-ui-r54.exe` side-by-side, register `'r54'` in `tools/qt_desktop.py`, capture deterministic review states (`debug_output/wave2a-r54/`), pass 100% of `windows-cam` CTests, `windows-core` CTests, Python tool tests, and `15/15` `inspire.mjs verify` UI baselines, update status tables (`<= 150` lines), and verify `0` leftover processes.

### Files Owned
- Create: `src/ui/Wave2ADiagnostics.h`, `src/ui/Wave2ADiagnostics.cpp`
- Modify: `src/ui/CMakeLists.txt`, `src/ui/LayoutDiagnostics.cpp`, `src/ui/main.cpp`
- Modify: `tools/qt_desktop.py`, `tools/tests/test_qt_desktop.py`
- Create: `docs/reviews/qt-wave2a/R54-VERIFICATION.md`, `docs/reviews/qt-wave2a/R54-EVIDENCE.json`
- Modify: `docs/PROJECT_STATUS.md`, `docs/QT_CAPABILITY_STATUS.md` (keep both strictly `<= 150` lines!)

### Execution & Verification Steps
1. Register `'r54'` in `tools/qt_desktop.py` (`select_build` + error string `through r54`) and update `tools/tests/test_qt_desktop.py`.
2. Add `Wave2ADiagnostics` (`wave2a-*` review states under `debug_output/wave2a-r54/`, whitelisted in `LayoutDiagnostics.cpp`) covering:
   - `wave2a-comp-extended-dialog` (`Cutting seam compensation` `620×444` with `Corner processing` & `Allow extended style`)
   - `wave2a-oblique-max` & `wave2a-oblique-min` (3D viewport showing `GP-04` `Max` vs `Min` green path + white reference on `t=6 mm` `45°` oblique hole)
   - `wave2a-picked-start-overcut` & `wave2a-picked-microjoint` (`craftPickStrip` + white start / orange microjoint gaps)
   - `wave2a-lead-menu` (`Lead ▾` menu showing `Set lead...`, `Lead outside plate...`, `Outer / Inner cut`, `Check lead`), `wave2a-clear-menu` (`Clear ▾`), `wave2a-move-dialog` (`Move graphic` + shifted hole), and `wave2a-angle-outside-lead` (`Angle` steel with exterior plate leads).
3. Configure side-by-side output `-DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r54` on `out/build/windows-cam`, build `ALL_BUILD` (`laser-tube-cam-ui-r54.exe`), capture all `wave2a-*` states + at least 1 guarded desktop capture via `tools/qt_desktop.py --review-build r54`, visually inspect every captured PNG against `B03`/`B07`, and close all launched `r54` processes cleanly (`TubeKit.exe` untouched!).
4. Reset `LTC_UI_OUTPUT_NAME=""` in `CMakeCache.txt` if needed or ensure test targets + `r54.exe` remain intact without touching `r51.exe`, `pc-r01.exe`, `r52.exe`, `r53.exe`.
5. Record SHA-256 hashes of `laser-tube-cam-ui-r54.exe`, all captured PNGs/JSONs, and G3/G4 receipts in `docs/reviews/qt-wave2a/R54-EVIDENCE.json` and `docs/reviews/qt-wave2a/R54-VERIFICATION.md`, update `docs/PROJECT_STATUS.md` and `docs/QT_CAPABILITY_STATUS.md` (`< 150` lines each), and run:
   `& $py tools/impl_gate.py complete --id W2A-M6 --summary "..."`.
