# Plan 36 — Wave 3A: Smart Draw (`Draw part` Extrude/Cut/Tree/Re-edit) & DXF Surface Wrapping (`Add wrapping part`) (`r56`)

> **Execution Mode:** Milestone-gated execution via `tools/impl_gate.py --state docs/plans/qt-cam/WAVE3A-STATE.json` + strict TDD (`RED -> GREEN -> VERIFY`), supervised after every milestone.
> **Hard Safety Rules:** 4-axis vertical/normal cutting head ONLY (`0°` 5-axis bevel, `|normal.x| < 1e-9` everywhere). `BUILD_MACHINE_MODE=OFF`. Never use `git` commands (not installed). Never delete any file. Never edit `docs/approved/`, `StandardPartDialog.h/.cpp`, or overwrite `r51.exe`, `pc-r01.exe`, `r52.exe`, `r53.exe`, `r54.exe`, or `r55.exe`. Keep `docs/PROJECT_STATUS.md` and `docs/QT_CAPABILITY_STATUS.md` strictly `< 150` lines.
> **CMake & JSON Reminders:** (1) `g4_geometry_tests`, `persistence_ui_tests`, `layer_ui_tests`, and `import_ui_tests` in `tests/CMakeLists.txt` compile `../src/ui/*.cpp` sources directly — whenever you add a `.cpp` in `src/core/` or `src/ui/`, register it in `src/core/CMakeLists.txt` / `src/ui/CMakeLists.txt` AND any test target in `tests/CMakeLists.txt` that links `DocumentController.cpp` or `MainWindow.cpp`! (2) Always verify child widget `x + width <= parent.width()` and `y + height <= parent.height()`. (3) Write JSON files with UTF-8 **without BOM** (`encoding="utf-8"` in Python).

- **Specification Authority:** [36-wave3a-smart-draw-and-wrapping-spec.md](36-wave3a-smart-draw-and-wrapping-spec.md)
- **State Machine & Gate CLI:** `docs/plans/qt-cam/WAVE3A-STATE.json` driven by `tools/impl_gate.py --state docs/plans/qt-cam/WAVE3A-STATE.json`
- **Toolchains:**
  - Python: `C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe` (`$env:PYTHONUTF8="1"`)
  - Focused target build: `& "C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe" --build out/build/windows-cam --config Debug --target <target>`
  - Direct GTest runner: `& "out/build/windows-cam/bin/Debug/<target>.exe"`

---

## Milestone `W3A-M1` — Smart Draw Domain Schema, Feature Validation & Backward-Compatible `.ltcp` `G3/G4` Codec

**Goal:** Create core `SmartDrawFeature` types (`SmartBranchHole`, `SmartSharpVGroove`, `SmartPlaneCut`, `SmartArcEnd`) with zero OCCT leak, extend `PartDrawSpec` and `CamSourceRecipe` (`authoredInSmartDraw`, `smartFeatures`, `hasEndCutoffs`), and implement backward-compatible `.ltcp` serialization in `LtcpAuthoring.cpp` keeping 100% of existing golden `.ltcp` fixtures byte-identical.

### Files Owned
- Create: `src/core/smart_draw.h`, `src/core/smart_draw.cpp`
- Modify: `src/core/CMakeLists.txt`, `src/core/part_draw_spec.h`, `src/core/cam_part.h`, `src/io/LtcpAuthoring.cpp`
- Test: `tests/test_part_draw_spec.cpp`, `tests/test_r5_codec.cpp`

### TDD Steps
1. **RED:** Add failing unit tests in `core_tests` (`test_part_draw_spec.cpp` & `test_r5_codec.cpp`):
   - `SmartDrawValidation`:
     - Valid `SmartBranchHole` (`Circle`, `Rectangle` with `r >= 0`, `Waist`, `Ellipse`, `throughAll`, oblique `ryDeg = 35°`, `arrayEnabled` `3×2`, `isMark = true`) passes `validateSmartDrawFeature` and `PartDrawSpec::isValid()`.
     - Rejects invalid inputs: `diameterMm <= 0`, `Rectangle` `cornerRadiusMm >= 0.5 * min(width, height)`, `ryDeg = 85°` (`> 75°`), `arrayEnabled` with `axialCount = 0` or `axialPitchMm = 0` when `axialCount > 1`, total expanded instances `> 256`, `SmartSharpVGroove` with `vAngleDeg = 175°` or `bottomClearanceMm < 0`, `SmartPlaneCut` with `|nx| < 0.25` (`rzDeg = 90°` parallel to tube axis), `SmartArcEnd` with `radiusMm <= 1.0`.
   - `SmartDrawCodecRoundTrip`:
     - `CamPart` with `authoredInSmartDraw = true` and all 4 `SmartDrawFeature` variants (`hidden = true/false`, `isMark = true/false`) round-trips through `writeAuthoring` -> `readAuthoring` with exact structural equality.
     - Legacy `CamPart` (`authoredInSmartDraw = false`, `smartFeatures = {}`, `hasEndCutoffs = false`) omits all new keys in `writeAuthoring` JSON and decodes legacy JSON missing those keys without error!
2. **GREEN:** Implement `smart_draw.h/.cpp` (add `smart_draw.cpp` to `src/core/CMakeLists.txt`), extend `part_draw_spec.h` & `cam_part.h`, and add enum/struct/variant serialization + default omission in `LtcpAuthoring.cpp`.
3. **VERIFY:** Run `& $py tools/impl_gate.py --state docs/plans/qt-cam/WAVE3A-STATE.json complete --id W3A-M1 --summary "..."`.

---

## Milestone `W3A-M2` — OCCT Sequential Extrusion Cut / V-Groove / Pipe Cope Engine & 4-Axis Extraction

**Goal:** Upgrade `OcctPartBuilder` (`buildSmartFeatureCutter` + `buildSolidShape` + `buildInto`) and `SourceGeometry::buildParametricSource` to execute sequential OCCT boolean cuts for `SmartBranchHole` (4 shapes, 3D rotation, single-wall vs through-all, X/rotary arrays, non-penetrating `Mark`), `SmartSharpVGroove`, `SmartPlaneCut`, and `SmartArcEnd` (`Pipe cope`), handle `hidden` features, and extract valid 4-axis `CutFeature`s (`|normal.x| < 1e-9` everywhere) across closed tubes and open profile steel (`L/U/H`).

### Files Owned
- Modify: `src/geometry/occt/OcctPartBuilder.h`, `src/geometry/occt/OcctPartBuilder.cpp`, `src/geometry/occt/OcctTubeAnalyzer.cpp` (if needed for open-steel cut extraction)
- Modify: `src/pipeline/SourceGeometry.cpp`
- Modify: `src/ui/PortableProjectCapture.cpp`, `src/ui/PortableProjectRestore.cpp`
- Test: `tests/test_part_builder.cpp`, `tests/test_cam_producer_sources.cpp` (in `geometry_tests` & `g4_geometry_tests`)

### TDD Steps
1. **RED:** Add failing OCCT + 4-axis CAM tests in `geometry_tests` (`test_part_builder.cpp`) and `g4_geometry_tests` (`test_cam_producer_sources.cpp`):
   - `BranchExtrusionVariants`:
     - `Rectangle 60×40 R3 t2 L140` with: (a) single-wall `Circle D14` hole (`throughAll = false, extrusionLengthMm = 6.0` -> cuts 1 hole on top face only), (b) through-all `Waist 24×12` hole (`throughAll = true` -> cuts 2 opposing holes), (c) oblique `30°` `Ellipse 20×12` hole, and (d) `2×2` axial/rotary array of `Rectangle 12×8` holes -> `BRepCheck_Analyzer` valid, exact expected contour count!
     - Out-of-tube non-intersecting branch hole (`yMm = 500`) keeps base solid valid with 2 end cutoffs (`AP-02` observed behavior); completely severing/destroying the entire tube into empty shape returns `Result::err`.
   - `MarkAndHiddenFeatures`:
     - `SmartBranchHole` with `isMark = true` leaves the solid `tube` unpierced (volume unchanged vs plain base!) while emitting a `FeatureType::Mark` intersection contour!
     - Setting `hidden = true` suppresses the feature from solid & contours; toggling `hidden = false` restores it.
   - `SharpVGrooveAndArcPipeCope`:
     - `Rectangle 60×40 R3 t2 L160` with `SmartSharpVGroove` (`xMm = 80, vAngleDeg = 90, bottomClearanceMm = 1.0`) + `SmartArcEnd` (`rightEnd = true, radiusMm = 25, penetrationMm = 15`) -> valid solid, non-straight right end `Cutoff` + V-groove `Hole` contour, and `produceCamPaths` + `evaluateCamJob` succeed with `|normal.x| < 1e-9` at every evaluated point!
   - `OpenProfileSmartDraw`:
     - `Angle 60×40 t4 L150` and `Channel 80×40 t5 L150` with web/flange `SmartBranchHole` + `SmartPlaneCut` (`rzDeg = 30°`) -> valid open-profile `CutFeature`s and 4-axis `CamSourcePaths` (`|normal.x| < 1e-9`)!
2. **GREEN:** Implement `OcctPartBuilder::buildSmartFeatureCutter` & `buildSolidShape`, `Mark` intersection extraction & end/hole classification in `SourceGeometry::buildParametricSource`, and `smartFeatures` capture/restore in `PortableProjectCapture.cpp` / `PortableProjectRestore.cpp`.
3. **VERIFY:** Run `& $py tools/impl_gate.py --state docs/plans/qt-cam/WAVE3A-STATE.json complete --id W3A-M2 --summary "..."`.

---

## Milestone `W3A-M3` — DXF Surface Wrapping Producer (`Add wrapping part` — `AP-05`) & Controller Authoring APIs

**Goal:** Implement `WrappingPartSpec` + `DocumentController::createWrappingPart`, `createSmartDrawnPart`, and `updateSmartDrawnPart` (with locked-Result guard, `Mark` -> `layerId(8)` default binding, stale propagation, and atomic `Undo/Redo`), plus 3D hollow-body rendering and `.ltcp` `G3/G4` persistence for wrapped DXF parts.

### Files Owned
- Modify: `src/ui/DocumentController.h`, `src/ui/DocumentController.cpp`
- Modify: `src/ui/PortableProjectCapture.cpp`, `src/ui/PortableProjectRestore.cpp`
- Modify: `src/ui/TubeViewerWidget.cpp`, `src/core/result_scene.cpp`
- Test: `tests/test_cam_job_actual.cpp`, `tests/test_g3_reconstruction.cpp` (`g4_geometry_tests` & `persistence_ui_tests`)

### TDD Steps
1. **RED:** Add failing tests in `g4_geometry_tests` and `persistence_ui_tests`:
   - `AP05WrappingPartCreation`:
     - `Rectangle 90×50 R5 t2` + `tests/fixtures/ltcp/triangle-cut.dxf` (`10×8` bounds), `leftDistanceMm = 10`, `rightDistanceMm = 10`, `wrapStartingMm = 0`, `rotateAngleDeg = 0` -> creates part with `profile.length == 30.0` (`10 + 10 + 10`; or `28.0` when rotated `90°` so axial span is `8` -> `10 + 8 + 10 = 28.0`!), `3` contours (`Start` cutoff `1`, wrapped triangle `2`, `End` cutoff `3`), compiles 4-axis `CamSourcePaths`, nests, exports `.ltcp` `G4` with `|normal.x| < 1e-9`, and `Undo/Redo` cleanly removes/restores!
     - Missing DXF path fails cleanly with `"File does not exist."` and zero document mutation.
     - Works across all 5 closed profiles (`Circle, Square, Rectangle, Ellipse, Stadium`).
   - `SmartDrawCreateAndReEditController`:
     - `createSmartDrawnPart` with 1 `Branch` cut + 1 `Branch` `Mark` binds cut contours to `layer-1` and `Mark` contour to `layer-8`.
     - `updateSmartDrawnPart(partId, updatedSpec)` preserves `partId` and `demand`, increments `epoch` and `geometryRevision`, marks unlocked nested `Result`s as `stale` (`"GeometryChanged"`), rejects when a dependent `Result` is `locked`, and `Undo / Redo` restores both the previous geometry and fresh `Result`!
   - `G3ThreeCycleSmartDrawAndWrapping`:
     - Project containing both a `SmartDraw` part (with `Branch`, `SharpVGroove`, `ArcEnd`, `hidden` node, `Mark` node) and a `WrappingPart` survives 3 `Save -> Open` `.ltcp` cycles with identical `smartFeatures`, `hasEndCutoffs`, contours, and `authoredInSmartDraw == true`!
2. **GREEN:** Implement `measureRotatedDxfBounds`, `createWrappingPart`, `createSmartDrawnPart`, `updateSmartDrawnPart` in `DocumentController`, `hasEndCutoffs` preservation in `PortableProjectCapture` / `PortableProjectRestore`, and DXF hollow-tube body display in `TubeViewerWidget.cpp` / `result_scene.cpp`.
3. **VERIFY:** Run `& $py tools/impl_gate.py --state docs/plans/qt-cam/WAVE3A-STATE.json complete --id W3A-M3 --summary "..."`.

---

## Milestone `W3A-M4` — Qt Authoring Dialogs: `DrawPartDialog` (`Smart Draw`) & `WrappingPartDialog`

**Goal:** Build `WrappingPartDialog` (`520×396`, 3-step wizard with live DXF bounds & section preview) and `DrawPartDialog` (`1180×700`, ribbon, `Resource tree` with `Copy/Delete/Hide`, dynamic `Para` editors, 2D schematic diagram, editor-local `Undo/Redo`, and live 3D OCCT translucent green pending cutter preview on `TubeViewerWidget`).

### Files Owned
- Create: `src/ui/dialogs/WrappingPartDialog.h`, `src/ui/dialogs/WrappingPartDialog.cpp`
- Create: `src/ui/dialogs/DrawPartDialog.h`, `src/ui/dialogs/DrawPartDialog.cpp`
- Modify: `src/ui/TubeViewerWidget.h`, `src/ui/TubeViewerWidget.cpp`
- Modify: `src/ui/CMakeLists.txt`, `tests/CMakeLists.txt` (register new dialog `.cpp` files in `laser-tube-cam-ui` and `layer_ui_tests`!)
- Create/Modify Test: `tests/test_smart_draw_ui.cpp` (registered in `layer_ui_tests`)

### TDD Steps
1. **RED:** Add comprehensive widget/workflow tests in `tests/test_smart_draw_ui.cpp` (`layer_ui_tests`):
   - `DrawPartDialogStateAndPreviewIsolation`:
     - Fresh `DrawPartDialog`: `drawBranchBtn`, `drawVGrooveBtn`, `drawCutBtn`, `drawConfirmBtn` are disabled; selecting `Main tube -> Rectangle` updates pending preview without enabling `Confirm`; clicking `drawApplyBtn` adds `Extrusion base--Rectangle` to `drawResourceTree` and enables feature tools + `Confirm`!
     - Editor `Undo` removes base, disables `Confirm`, and switching to `H steel` + `Apply` cleanly builds `H steel` without stale `Circle/Rectangle` cache mismatch (`AP-01` regression guard!).
     - Selecting `Branch -> Circle hole`, editing `X/Y/Rx`, `Apply`, then opening `Arc tube top` WITHOUT clicking `Apply` and clicking `Confirm`: commits ONLY base + branch hole (ignoring unapplied `Arc` preview, matching `AP-02`!).
     - Tree context actions (`treeCopyFeature`, `treeToggleHideFeature`, `treeDeleteFeature`) mutate `drawResourceTree` + 3D preview and support editor `Undo/Redo`.
     - Every control inside `DrawPartDialog` (`1180×700`) has valid non-clipped geometry (`x >= 0, x + w <= parent.w`).
   - `WrappingPartDialogValidationAndCreation`:
     - 3-step navigation `Rectangle -> 90×50 R5 -> Blank DXF Confirm` shows `"File does not exist."` in `wrapError` and stays open; loading `triangle-cut.dxf` updates `wrapDxfSizeLabel` to `"DXF size: 10 × 8 mm"`, `Confirm` creates the wrapped part, and `Cancel` leaves workspace untouched; all controls strictly inside `520×396`.
2. **GREEN:** Implement `TubeViewerWidget::displaySmartDrawPreview`, `WrappingPartDialog`, and `DrawPartDialog`, ensuring clean Qt6 layout geometry and zero clipped labels/inputs.
3. **VERIFY:** Run `& $py tools/impl_gate.py --state docs/plans/qt-cam/WAVE3A-STATE.json complete --id W3A-M4 --summary "..."`.

---

## Milestone `W3A-M5` — `MainWindow` Authoring Menu, Part Card Pen `Edit` Re-Entry & End-to-End CAM Integration

**Goal:** Wire `Add wrapping part...` and `Draw part...` into `MainWindow::onAddPart()` and `PartsListWidget`, render the pen `Edit` button (`editDrawnPart-<id>`) on Smart-Draw part cards, connect re-entry editing (`Cancel` safe, `Confirm` updates in-place + `Undo/Redo`), and verify full end-to-end flow (`Draw/Wrap -> Craft -> Nest -> Sort -> 3-cycle G3 Save/Open -> G4 Export`).

### Files Owned
- Modify: `src/ui/PartsListWidget.h`, `src/ui/PartsListWidget.cpp`
- Modify: `src/ui/MainWindow.h`, `src/ui/MainWindow.cpp`
- Test: `tests/test_smart_draw_ui.cpp`, `tests/test_workflow_ui.cpp`, `tests/test_g3_reconstruction.cpp`

### TDD Steps
1. **RED:** Extend `layer_ui_tests` and `persistence_ui_tests`:
   - `AddPartDialog` (`250×276`) exposes all 6 unclipped buttons (`addPartChoice0..5`), opening `StandardPartDialog`, `ImportDialog`, `WrappingPartDialog`, `DrawPartDialog`, `ProfileSteelDialog`, and `authoringScopeNotice`.
   - `PartsListWidget` shows `editDrawnPart-<id>` ONLY on `authoredInSmartDraw` parts (not on `B02` standard or STEP parts), strictly within `partRow` bounds; clicking `editDrawnPart-<id>` opens `DrawPartDialog` preloaded with the part's exact `Resource tree`; `Cancel` causes zero revision change; adding a `Sharp V-groove` + `Confirm` updates the part in-place, marks any unlocked `Result` stale, and main `Undo` / `Redo` rolls back and reapplies the edit!
   - End-to-end workflow: create a `SmartDraw` part + a `Wrapping` part on the same `Rectangle 60×40 R3 t2` section -> apply `Craft` (`Lead` + `Compensation`) -> `Auto Nest` onto a shared bar with `Identical common-line` -> `Sort by face` -> 3-cycle `.ltcp` `G3` `Save/Open` (verifying `editDrawnPart-<id>` STILL works after disk reload!) -> `.ltcp` `G4` `evaluateCamJob` (`|normal.x| < 1e-9` everywhere!).
2. **GREEN:** Wire `PartsListWidget` and `MainWindow` signals/dialogs/pen button and verify all existing `B02/B07` UI tests remain 100% green.
3. **VERIFY:** Run `& $py tools/impl_gate.py --state docs/plans/qt-cam/WAVE3A-STATE.json complete --id W3A-M5 --summary "..."`.

---

## Milestone `W3A-M6` — Side-by-Side Build (`r56`), Full CTest Regression, `15/15` Baselines & Visual QA Closure

**Goal:** Build `laser-tube-cam-ui-r56.exe` side-by-side, register `'r56'` in `tools/qt_desktop.py`, capture 8 deterministic `wave3a-*` production review states (`debug_output/wave3a-r56/`) + 1 desktop capture, visually inspect every PNG, pass 100% of `windows-cam` CTests, `windows-core` CTests, Python tool tests, and `15/15` `inspire.mjs verify` baselines, update status docs (`< 150` lines), and verify `0` leftover QA processes.

### Files Owned
- Create: `src/ui/Wave3ADiagnostics.h`, `src/ui/Wave3ADiagnostics.cpp`
- Modify: `src/ui/CMakeLists.txt`, `src/ui/LayoutDiagnostics.cpp`, `src/ui/main.cpp`
- Modify: `tools/qt_desktop.py`, `tools/tests/test_qt_desktop.py`
- Create: `docs/reviews/qt-wave3a/R56-VERIFICATION.md`, `docs/reviews/qt-wave3a/R56-EVIDENCE.json`
- Modify: `docs/PROJECT_STATUS.md`, `docs/QT_CAPABILITY_STATUS.md` (strictly `< 150` lines each)

### Execution & Verification Steps
1. Register `'r56'` in `tools/qt_desktop.py` (`select_build`, CLI choices, error string `through r56`) and update `tools/tests/test_qt_desktop.py`.
2. Implement `Wave3ADiagnostics` (`wave3a-*` states under `debug_output/wave3a-r56/`, whitelisted in `LayoutDiagnostics.cpp`) covering all 8 required states at `1366×768 DPR 1.0`:
   - `wave3a-add-menu`
   - `wave3a-draw-base-branch-preview`
   - `wave3a-draw-vgroove-preview`
   - `wave3a-draw-arc-end-preview`
   - `wave3a-draw-confirmed-workspace`
   - `wave3a-draw-reedit-tree`
   - `wave3a-wrap-dialog-loaded`
   - `wave3a-wrap-confirmed-workspace`
3. Configure `-DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r56` on `out/build/windows-cam` (ensuring `r51`, `pc-r01`, `r52`, `r53`, `r54`, and `r55` stay 100% byte-identical!), build `ALL_BUILD`, capture all 8 states with the final `r56.exe` + 1 guarded desktop capture, **open and inspect every PNG** for layout/clipping/3D rendering quality, and close all QA processes (`0` leftover processes; `TubeKit.exe` untouched).
4. Write UTF-8 **no-BOM** `docs/reviews/qt-wave3a/R56-EVIDENCE.json` and `docs/reviews/qt-wave3a/R56-VERIFICATION.md`, update `docs/PROJECT_STATUS.md` and `docs/QT_CAPABILITY_STATUS.md` (`< 150` lines each), and run:
   `& $py tools/impl_gate.py --state docs/plans/qt-cam/WAVE3A-STATE.json complete --id W3A-M6 --summary "..."`.
