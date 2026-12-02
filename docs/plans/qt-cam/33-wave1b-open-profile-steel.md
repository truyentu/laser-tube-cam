# Plan 33 — Wave 1B: Open Profile Steel (`Angle L`, `Channel U`, `H-Beam`), STEP `isProfileSteel`, `CF-02` Process Differentiation & `.ltcp` G3/G4

> **Execution Mode:** Autonomous continuous execution in VS Code via `tools/impl_gate.py` + strict TDD (`RED -> GREEN -> VERIFY`).
> **Hard Safety Rules:** 4-axis vertical/normal cutting head ONLY (`0°` 5-axis bevel, `|normal.x| < 1e-9` everywhere). `BUILD_MACHINE_MODE=OFF`. Never use `git` commands (not installed on this workstation). Never delete any file. Never edit `docs/approved/` or overwrite `laser-tube-cam-ui-r51.exe`, `laser-tube-cam-ui-pc-r01.exe`, or `laser-tube-cam-ui-r52.exe`. Do NOT alter `StandardPartDialog` (keep its 5 approved `B02` closed profiles untouched). Keep `docs/PROJECT_STATUS.md` and `docs/QT_CAPABILITY_STATUS.md` under 150 lines.

- **Specification Authority:** [33-wave1b-open-profile-steel-spec.md](33-wave1b-open-profile-steel-spec.md)
- **State Machine & Gate CLI:** `docs/plans/qt-cam/WAVE1B-STATE.json` driven by `tools/impl_gate.py`
- **Toolchains:**
  - Python: `C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe` (`$env:PYTHONUTF8="1"`)
  - Build (`windows-cam`): `powershell -ExecutionPolicy Bypass -File .\build_project.ps1 -Preset windows-cam -Configuration Debug`
  - Focused target build: `& "C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe" --build out/build/windows-cam --config Debug --target <target>`
  - CTest: `& "C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/ctest.exe" --test-dir out/build/windows-cam -C Debug --output-on-failure`

---

## Milestone `W1B-M1` — Core Open Profiles, Non-Periodic Chart Math, `ProcessLabelsConfig` & `.ltcp` Codec

**Goal:** Add `Angle`, `Channel`, and `HBeam` across `core` + `.ltcp` authoring/job codecs with non-periodic open-face surface evaluation (`CamFace::Web`, free-tip stock overtravel for leads, exact L-section miter envelope, `ProcessLabelsConfig`), keeping 100% of existing closed-tube `G3`/`G4` golden fixtures green.

### Files Owned
- Create: `src/core/process_labels.h`
- Modify: `src/core/types.h`, `src/core/cam_profile.h`, `src/core/cam_path.h`, `src/core/tube_profile.h`, `src/core/tube_profile.cpp`, `src/core/part_draw_spec.h`
- Modify: `src/core/cam_project.h`, `src/core/cam_project.cpp`, `src/core/cam_surface.h`, `src/core/cam_surface.cpp`
- Modify: `src/core/cam_path_validation.cpp`, `src/core/cam_path_sampling.cpp`, `src/core/cam_job_consumer.cpp`, `src/core/cam_job_path_checks.cpp`
- Modify: `src/io/LtcpAuthoring.cpp`, `src/io/LtcpReader.cpp`, `src/io/LtcpWriter.cpp`, `src/io/LtcpValidation.cpp` (only where `CamProject::processLabels` or `CamProfile::webThicknessMm` / `CamFace::Web` require wiring; keep `"webThicknessMm"` and `"processLabels"` backward-compatible optional when absent on read!)
- Test: `tests/test_tube_profile.cpp`, `tests/test_part_draw_spec.cpp`, `tests/test_cam_surface.cpp`, `tests/test_cam_path.cpp`, `tests/test_cam_project.cpp`, `tests/test_r5_codec.cpp`, `tests/test_cam_job_consumer.cpp`

### TDD Steps
1. **RED:** Write failing unit tests in `core_tests` covering:
   - `stockSectionKey`, `camProfilePerimeter` (open span $S$), and `PartDrawSpec::isValid()` / `validateCamProject` for `Angle(50x50, r=3, d=5)`, `Channel(80x40, r=4, d=5)`, and `HBeam(100x100, r=5, d1=8, d2=6)` — plus rejecting invalid thickness/fillet domains (`d >= W`, `2*d >= W` on `Channel`, `2*d1 >= H` on `HBeam`, negative `r`, crossing miter planes).
   - `evaluateCamSurface` & `evaluateCamStockSurface` on `Angle` (`Left`, `Bottom`), `Channel` (`Left`, `Top`, `Right`), and `HBeam` (`Top`, `Bottom`, `Web`):
     - Pure 4-axis transverse normals (`|normal.x| == 0`).
     - Non-periodic chart enforcement: `validateChartCurve` rejects wrapping across `s = 0` or `s = S`, requires explicit `face`, allows `evaluateCamStockSurface` free-tip lead overtravel up to `25 mm` on free outer flanges while clamping `HBeam` `Web` within `[2W, 2W + H - 2*d1]`.
     - Exact `Angle` L-polygon `camEndBounds` / `axialEnvelopeMaxMm` (verifying `minX == 0` on asymmetric L-section miter cuts without counting the empty `(+H/2, +W/2)` quadrant!).
   - Legacy `.ltcp` `G3` & `G4` JSON payloads lacking `"webThicknessMm"` and `"processLabels"` still decode cleanly, while new `Angle`/`Channel`/`HBeam` + `ProcessLabelsConfig` round-trip losslessly.
   - Build `core_tests` to confirm RED failure.
2. **GREEN:** Implement the exact Spec Sections 2–4.1 contracts across `src/core/` and `src/io/`. Ensure open `CamContour` (`closed == false`) is accepted for open profile `Cutoff` contours in `validateCamProject` and `cam_job_path_checks.cpp` (while closed profiles continue to require `closed == true` for cutoffs/holes!).
3. **VERIFY:** Run `python tools/impl_gate.py complete --id W1B-M1 --summary "..."`.

---

## Milestone `W1B-M2` — OCCT Open-Section Solid Builder, 4-Axis Miter Cuts & Open Surface Mapper

**Goal:** Construct valid `BRepCheck_Analyzer` 3D open-section OCCT solids (`Angle`, `Channel`, `HBeam` with sharp or filleted inner roots `r >= 0`, holes on flanges/web, and 4-axis miter end planes) and accurate 2D<->3D open-face mapping in `OcctSurfaceMapper`.

### Files Owned
- Modify: `src/geometry/occt/OcctSectionWires.h`, `src/geometry/occt/OcctSectionWires.cpp`
- Modify: `src/geometry/occt/OcctPartBuilder.cpp`
- Modify: `src/geometry/occt/OcctSurfaceMapper.h`, `src/geometry/occt/OcctSurfaceMapper.cpp`
- Test: `tests/test_part_builder.cpp`, `tests/test_surface_mapper.cpp`

### TDD Steps
1. **RED:** Add failing tests in `geometry_tests` / `unwrap_tests`:
   - `OcctPartBuilder::buildInto` building `BRepCheck_Analyzer::IsValid()` single-wire open-section solids with `minX == 0` and exact cross-sectional area $\times$ centerline length volume (verified via `BRepGProp::VolumeProperties`) for:
     - `Angle 80x60 d4 r0 L200` and hot-rolled `Angle 50x50 d5 r4 L200` with `Left Z=45°, Right Z=30°`
     - `Channel 80x40 d5 r4 L200` with `Left Z=30°, Right Z=15°` and flange/web through-hole
     - `HBeam 100x100 d1=8 d2=6 r5 L250` with straight and mitered ends (`Z=30°`) and web/flange hole.
   - `OcctSurfaceMapper` `to3D(to2D(p))` `< 1e-6 mm` round-trip and exact transverse outward normals on `Angle`, `Channel`, and `HBeam` cuttable mold faces (`Left`, `Bottom`, `Top`, `Right`, `Web`).
2. **GREEN:** Implement single-outer-wire open polygon + inner-fillet arc builder in `OcctSectionWires` (`occtOpenSectionWire` / `occtSectionFace`), extrude + 4-axis `gp_Pln` half-space miter trim + `shiftMinXToOrigin` + flat-face through-hole punch in `OcctPartBuilder`, and open-face projection/evaluation in `OcctSurfaceMapper`.
3. **VERIFY:** Run `python tools/impl_gate.py complete --id W1B-M2 --summary "..."`.

---

## Milestone `W1B-M3` — STEP Analyzer for Open Profile Steel (`isProfileSteel = true`) & Manual Axis

**Goal:** Recognize `Angle`, `Channel`, and `HBeam` STEP solids (sharp & hot-rolled filleted, rotated axes, with radial/face holes) when `ImportOptions::isProfileSteel == true`, enforce strict mode isolation when `isProfileSteel == false`, and normalize roll orientation around `+X` into the canonical frame.

### Files Owned
- Create: `src/geometry/occt/OcctOpenProfileRecognition.h`, `src/geometry/occt/OcctOpenProfileRecognition.cpp`
- Modify: `src/geometry/occt/CMakeLists.txt`, `src/geometry/api/ITubeAnalyzer.h`, `src/geometry/occt/OcctTubeAnalyzer.h`, `src/geometry/occt/OcctTubeAnalyzer.cpp`
- Modify: `src/import/StepImportStage.cpp`
- Test: `tests/test_recognition.cpp`, `tests/test_import_options.cpp`

### TDD Steps
1. **RED:** Add OCCT-generated STEP + real fixture (`debug_output/tubekit-b02/fixtures/pc08-L80x60-t4-L200.step`, `pc08-U80x40-t4-L200.step` if present, plus synthetic rotated `Angle`, `Channel`, `HBeam` with `r=0` and `r=5` and web/flange holes) tests in `tests/test_recognition.cpp`:
   - `isProfileSteel == false` rejects `Angle / Channel / HBeam` STEP cleanly; `isProfileSteel == true` rejects closed hollow `Square / Circle` STEP and solid rectangular bar cleanly!
   - `isProfileSteel == true` accurately recovers `(type, width, height, wallThickness, webThickness, cornerRadius, length)` and normalizes cross-sectional roll around `+X` so:
     - `Angle` outer legs lie on `z = -W/2` and `y = -H/2`
     - `Channel` outer web lies on `y = +H/2` and wings on `z = ±W/2`
     - `HBeam` outer flanges lie on `y = ±H/2` and web on `z = ±d2/2`
   - Rotated `HBeam` / `Angle` STEP works with both `Auto` and `Manual` (`manualAxisIndex` cycle).
2. **GREEN:** Implement multi-station (`{0.47, 0.23, 0.79} * L`) 2D section slice analysis + roll canonicalization in `OcctOpenProfileRecognition.cpp`, wire `setProfileSteelMode(bool)` / `ImportOptions::isProfileSteel` through `OcctTubeAnalyzer` and `StepImportStage`.
3. **VERIFY:** Run `python tools/impl_gate.py complete --id W1B-M3 --summary "..."`.

---

## Milestone `W1B-M4` — Open-Chain CAM Producer, Craft Pipeline & `CF-02` Process Differentiation Engine

**Goal:** Produce verified raw & crafted `CamSourcePaths` for `Angle`, `Channel`, and `HBeam` (parametric + STEP, straight + 4-axis miter ends, face holes) and implement the exact `CF-02` `Process differentiation` contour-splitting engine.

### Files Owned
- Create: `src/core/process_differentiation.h`, `src/core/process_differentiation.cpp` (or under `src/pipeline/` / `src/toolpath/` linked to CAM targets)
- Modify: `src/pipeline/SourceGeometry.cpp`
- Modify: `src/toolpath/CamChartPrimitives.cpp`, `src/toolpath/CamEdgeProjection.cpp`, `src/toolpath/CamPathProducer.cpp`
- Modify: `src/compensation/CamCraftLeads.cpp`, `src/compensation/CamCraftOffset.cpp`, `src/compensation/CamCraftLeadValidation.cpp`, `src/compensation/CamCraftJoints.cpp`, `src/compensation/CamCraftProducer.cpp`
- Modify: `src/core/result_scene.cpp`, `src/ui/ViewPathScene.cpp`
- Test: `tests/test_cam_producer_sources.cpp`, `tests/test_cam_craft_sources.cpp`, `tests/test_cam_path_producer.cpp`

### TDD Steps
1. **RED:** Add failing tests in `g4_geometry_tests` (`test_cam_producer_sources.cpp`, `test_cam_craft_sources.cpp`):
   - Raw `produceCamPaths` on `Angle 80x60 d4` (`2` open end chains `Left->Bottom`), `Channel 80x40 d5 r4` (`2` open end chains `Left->Top->Right`), and `HBeam 100x100 d1=8 d2=6 r5` (`6` open end contours: `Top`, `Bottom`, `Web` at both ends + closed web hole), both straight and 4-axis mitered (`Z=30°/45°`), plus STEP `Angle` & `HBeam` with `isProfileSteel=true`.
   - Open-chain Basic Craft (`Start`, `Compensation` toward scrap side, free-tip/scrap `LeadIn`/`LeadOut`, interior `Microjoint` gaps) passes `validateCamJob` and `evaluateCamJob` with `|normal.x| < 1e-9`!
   - `CF-02` `applyProcessDifferentiation`:
     - `Angle` (`angleBoundaryMm = 5`): splits each end cutoff into `3` sub-contours (`Layer 1`, `Layer 2` corner `5+5 mm`, `Layer 1`).
     - `Channel` (`r=0` uses `uBoundaryMm/uWingMm`; `r>0` uses `hotRolledUBoundaryMm/hotRolledUWingMm`): splits each end cutoff into `5` sub-contours (`L1, L2, L1, L2, L1`).
     - `HBeam`: `Recommendation` (`2*d2` when `r >= 0.5*d2`, `d2 + r` when `r < 0.5*d2`) vs `Custom` (`d2 + N*r + 2*x`) splits `Top` & `Bottom` flange cutoffs into `3` sub-contours (`L1, L2, L1`) while keeping `Web` on `L1`.
     - Re-applying with updated `ProcessLabelsConfig` re-splits cleanly from canonical end geometry (idempotent, never double-chops!).
2. **GREEN:** Implement open-chain extraction in `SourceGeometry.cpp`, open-face projection/splitting in `CamChartPrimitives.cpp` & `CamEdgeProjection.cpp`, open-chain kerf/lead/joint handling in `src/compensation/`, and `CF-02` `Process differentiation` splitting.
3. **VERIFY:** Run `python tools/impl_gate.py complete --id W1B-M4 --summary "..."`.

---

## Milestone `W1B-M5` — `.ltcp` G3/G4 Persistence & Qt UI (`ProfileSteelDialog`, `ImportDialog`, `ManageProcessLabelsDialog`)

**Goal:** Wire `ProfileSteelDialog` (`Add profile steel...`), `ImportDialog` (`Profile / section steel` checkbox), `ManageProcessLabelsDialog` + Ribbon `Process differentiation` action/Undo, `TubeViewerWidget` 3D open-section rendering, and 3-cycle `G3` Save/Open + `G4` Export/Consumer end-to-end.

### Files Owned
- Create: `src/ui/dialogs/ProfileSteelDialog.h`, `src/ui/dialogs/ProfileSteelDialog.cpp`
- Create: `src/ui/dialogs/ManageProcessLabelsDialog.h`, `src/ui/dialogs/ManageProcessLabelsDialog.cpp`
- Modify: `src/ui/CMakeLists.txt`, `src/ui/DocumentController.h`, `src/ui/DocumentController.cpp`
- Modify: `src/ui/MainWindow.h`, `src/ui/MainWindow.cpp`, `src/ui/RibbonToolbar.cpp`
- Modify: `src/ui/dialogs/ImportDialog.cpp`, `src/ui/PartsListWidget.cpp`, `src/ui/TubeViewerWidget.cpp`
- Modify: `src/ui/PortableProjectCapture.cpp`, `src/ui/PortableProjectRestore.cpp`
- Test: `tests/test_g3_reconstruction.cpp`, `tests/test_import_ui.cpp`, `tests/test_layer_ui.cpp`, `tests/test_workflow_ui.cpp`

### TDD Steps
1. **RED:** Add failing UI & persistence tests in `persistence_ui_tests`, `import_ui_tests`, and `layer_ui_tests`:
   - `ProfileSteelDialog`: creating `Angle`, `Channel`, and `HBeam` (`d1 != d2`, `r >= 0`, `Left/Right` 4-axis miter angles), rejecting invalid thickness/fillet inputs without mutating library, atomic `Cancel`, and single-step `Undo` returning workspace to clean empty state. Confirm `StandardPartDialog` still has ONLY the 5 closed profiles (`Circle..Stadium`).
   - `ImportDialog`: `Profile / section steel` checkbox is enabled; toggling it ON previews & imports `Angle` / `Channel` / `HBeam` STEP cleanly (including `Manual` `<` / `>`), while toggling it OFF rejects open-section STEP cleanly.
   - `ManageProcessLabelsDialog` & Ribbon `Process differentiation`: staging `Custom` then `Cancel` mutates nothing; `Confirm` updates `ProcessLabelsConfig`; clicking `Process differentiation` splits current `Angle` / `Channel` / `HBeam` contours into `Layer 1` + `Layer 2` corner/root zones, marks existing Results `Stale`, and `Undo` restores original unsplit contours & layers cleanly (`CF-02`).
   - `G3` + `G4` 3-cycle disk round-trip: project with `Angle` (differentiated `CF-02` + Craft), `Channel` (mitered + Craft), `HBeam` (`Custom` `CF-02` + hole), and STEP `Angle` (`isProfileSteel=true`) -> `Nest` -> `Save .ltcp` -> `Open .ltcp` x3 (exact `CamProject` semantic equality, including preserved `ProcessLabelsConfig`, split `Layer 2` sub-contours, and authored `lengthMm`) -> `Export G4 .ltcp` -> `readCamJobFile` + `evaluateCamJob` PASS with `normalXMax == 0`!
2. **GREEN:** Implement `ProfileSteelDialog`, `ManageProcessLabelsDialog`, `RibbonToolbar` `Process differentiation` direct click + caret menu (`Apply process differentiation`, `Manage process labels...`, `Assign layer...`), `ImportDialog` `isProfileSteel` enablement, `TubeViewerWidget` open-solid/remnant rendering, and `PortableProjectCapture`/`Restore` reconstruction of `ProcessLabelsConfig` + differentiated open-profile parts.
3. **VERIFY:** Run `python tools/impl_gate.py complete --id W1B-M5 --summary "..."`.

---

## Milestone `W1B-M6` — Side-by-Side Build (`r53`), Full CTest Regression, `15/15` Baselines & Desktop QA Closure

**Goal:** Register `'r53'` in `tools/qt_desktop.py` + `tools/tests/test_qt_desktop.py`, build side-by-side executable `laser-tube-cam-ui-r53.exe` (keeping `r51`, `pc-r01`, and `r52` byte-identical), pass 100% of `windows-cam` + `windows-core` CTests + Python unittests + `15/15` UI baselines, capture & visually inspect real `r53` desktop PNGs, clean up all QA processes, and record verified closure evidence.

### Files Owned
- Modify: `tools/qt_desktop.py`, `tools/tests/test_qt_desktop.py` (add `'r53'` isolated build selector + unit test)
- Modify: `src/ui/Wave1ADiagnostics.h`, `src/ui/Wave1ADiagnostics.cpp`, `src/ui/LayoutDiagnostics.cpp`, `src/ui/main.cpp` (or add `Wave1BDiagnostics.h/.cpp` scoped strictly to `LTC_UI_REVIEW_STATE=wave1b-*` under `debug_output/wave1b-r53/`)
- Create: `docs/reviews/qt-wave1b/R53-VERIFICATION.md`, `docs/reviews/qt-wave1b/R53-EVIDENCE.json`
- Captures: `debug_output/wave1b-r53/`
- Update compact summaries (< 150 lines): `docs/QT_CAPABILITY_STATUS.md`, `docs/PROJECT_STATUS.md`, `docs/ui-inspire/CURRENT.md`

### Verification Steps
1. Add `'r53'` to `tools/qt_desktop.py` + `tools/tests/test_qt_desktop.py`.
2. Configure & build side-by-side UI binary without touching `r51`, `pc-r01`, or `r52`:
   - `& "C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe" -S . -B out/build/windows-cam -DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r53`
   - `powershell -ExecutionPolicy Bypass -File .\build_project.ps1 -Preset windows-cam -Configuration Debug`
   - `powershell -ExecutionPolicy Bypass -File .\build_project.ps1 -Preset windows-core -Configuration Debug`
3. Run full test suites (`$env:PYTHONUTF8="1"`):
   - `powershell -ExecutionPolicy Bypass -File .\run_tests.ps1 -BuildDir out\build\windows-cam -Configuration Debug`
   - `powershell -ExecutionPolicy Bypass -File .\run_tests.ps1 -BuildDir out\build\windows-core -Configuration Debug`
   - `& "C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe" -m unittest discover -s tools/tests -p "test_*.py" -v`
   - `& "C:/Program Files/nodejs/node.exe" docs/skills/inspire/scripts/inspire.mjs verify --project .` (`15/15 PASS`)
4. Capture and visually inspect real `laser-tube-cam-ui-r53.exe` states into `debug_output/wave1b-r53/` (opening every PNG alongside approved references):
   - `ProfileSteelDialog` (`Angle`, `Channel`, `HBeam` + invalid guard)
   - Created 3D `Angle`, `Channel`, `HBeam` parts
   - `ImportDialog` with `Profile / section steel` checked + `Manual` `< / >` cycle
   - `ManageProcessLabelsDialog` (`Recommendation` & `Custom`) + `Apply process differentiation` showing `Layer 2` yellow corner/root zones on 3D part
   - End-to-end `L + U + H` `Craft -> Nest -> G3 Save/Open -> G4 Export` chain confirming `normalXMax == 0`.
   - Close all launched `r53` instances cleanly and confirm `0` leftover agent processes (user `TubeKit.exe` untouched).
5. Write `docs/reviews/qt-wave1b/R53-VERIFICATION.md` and `docs/reviews/qt-wave1b/R53-EVIDENCE.json`, update `docs/QT_CAPABILITY_STATUS.md`, `docs/PROJECT_STATUS.md`, and `docs/ui-inspire/CURRENT.md`, and run `python tools/impl_gate.py complete --id W1B-M6 --summary "..."`.
