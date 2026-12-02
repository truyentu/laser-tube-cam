# Plan 32 — Wave 1A: 5 Closed Tube Profiles, 4-Axis Miter Ends, STEP Recognition & `.ltcp` G3/G4

> **Execution Mode:** Autonomous continuous execution in VS Code via `tools/impl_gate.py` + strict TDD (`RED -> GREEN -> VERIFY`).
> **Hard Safety Rules:** 4-axis vertical/normal cutting head ONLY (`0°` 5-axis bevel). `BUILD_MACHINE_MODE=OFF`. Never use `git` commands (not installed on this machine). Never delete any file. Never edit `docs/approved/` or overwrite `laser-tube-cam-ui-r51.exe` / `laser-tube-cam-ui-pc-r01.exe`. Keep `docs/PROJECT_STATUS.md` and `docs/QT_CAPABILITY_STATUS.md` under 150 lines.

- **Specification Authority:** [32-wave1a-closed-tubes-and-miter-ends-spec.md](32-wave1a-closed-tubes-and-miter-ends-spec.md)
- **State Machine & Gate CLI:** `docs/plans/qt-cam/WAVE1A-STATE.json` driven by `tools/impl_gate.py`
- **Toolchains:**
  - Python: `C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe`
  - Build (`windows-cam`): `powershell -ExecutionPolicy Bypass -File .\build_project.ps1 -Preset windows-cam -Configuration Debug`
  - Focused target build: `& "C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe" --build out/build/windows-cam --config Debug --target <target>`
  - CTest: `& "C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/ctest.exe" --test-dir out/build/windows-cam -C Debug --output-on-failure`

---

## Milestone `W1A-M1` — Core Profiles, 4-Axis Miter Envelope & Chart Surface Math

**Goal:** Unlock `Ellipse`, `Stadium`, rounded `Square`/`Rectangle` (`cornerRadiusMm > 0`), and 4-axis miter end-plane domain bounds across `core` + `.ltcp` codec while keeping all existing sharp-rectangle and circle contracts 100% intact.

### Files Owned
- Modify: `src/core/types.h`, `src/core/tube_profile.h`, `src/core/tube_profile.cpp`, `src/core/part_draw_spec.h`
- Modify: `src/core/cam_project.cpp`, `src/core/cam_surface.h`, `src/core/cam_surface.cpp`
- Modify: `src/core/cam_path_validation.cpp`, `src/core/cam_path_sampling.cpp`, `src/core/cam_job_consumer.cpp`
- Modify: `src/core/import_options.h`, `src/io/LtcpAuthoring.cpp` (add `int manualAxisIndex = 0` with backward-compatible default when absent in legacy `.ltcp` JSON)
- Test: `tests/test_tube_profile.cpp`, `tests/test_part_draw_spec.cpp`, `tests/test_cam_surface.cpp`, `tests/test_cam_path_sampling.cpp`, `tests/test_cam_job_consumer.cpp`, `tests/test_cam_project.cpp`

### TDD Steps
1. **RED:** Add unit tests in `tests/test_tube_profile.cpp`, `tests/test_part_draw_spec.cpp`, and `tests/test_cam_surface.cpp` covering:
   - `stockSectionKey` and `perimeter()` for `Square(80, R5, t2)`, `Rectangle(90x50, R5, t2)`, `Ellipse(40x20, t2)` (verifying perimeter against exact elliptic integral within `1e-9`), and `Stadium(80x40, t2)` (rejecting `width <= height` in `validateCamProject` / `PartDrawSpec::isValid()`).
   - `evaluateCamSurface` on rounded `Square`/`Rectangle`, `Stadium`, and `Ellipse` (`face == std::nullopt`, unit outward normal $\mathbf{n} \perp \hat{\mathbf{e}}_x$, $C^1$ continuity across flat-to-corner junctions).
   - 4-axis miter end-plane axial envelope (`beginMiterDeg = 45`, `endMiterDeg = 30`, plus rejecting self-intersecting steep miter planes on a short tube).
   - Transverse curvature subdivision count in `test_cam_path_sampling.cpp` and placement `aDeg` shift sign in `test_cam_job_consumer.cpp`.
   - Build `core_tests` and confirm the new tests fail for the expected missing features.
2. **GREEN:** Implement the exact math from Spec Sections 2–4 across `src/core/` and backward-compatible `manualAxisIndex` in `ImportOptions` / `LtcpAuthoring.cpp`.
3. **VERIFY:** Run `python tools/impl_gate.py complete --id W1A-M1 --summary "..."` (automatically builds `core_tests`, runs `core_tests.exe`, and verifies doc cleanliness).

---

## Milestone `W1A-M2` — OCCT Hollow Solid Builder, 4-Axis Miter Cuts & Surface Mapper

**Goal:** Construct valid `BRepCheck_Analyzer` 3D hollow OCCT solids and 2D<->3D arc-length surface mappings for all 5 closed profiles, 4-axis miter end planes, and radial through-holes.

### Files Owned
- Modify: `src/geometry/occt/OcctSurfaceMapper.h`, `src/geometry/occt/OcctSurfaceMapper.cpp`
- Modify: `src/geometry/occt/OcctPartBuilder.h`, `src/geometry/occt/OcctPartBuilder.cpp`
- Test: `tests/test_surface_mapper.cpp`, `tests/test_part_builder.cpp`

### TDD Steps
1. **RED:** Add failing tests in `tests/test_surface_mapper.cpp` and `tests/test_part_builder.cpp`:
   - `to3D(to2D(p))` round-trip `< 1e-6 mm` and unit outward `surfaceNormal` on `Square R5`, `Rectangle R5`, `Stadium 80x40`, and `Ellipse 60x30`.
   - `OcctPartBuilder::buildInto` producing `BRepCheck_Analyzer::IsValid()` solids with `minX == 0` for:
     - `Square 80x80 R5 t2 L200` with `Left Z=45°, Right Z=30°`
     - `Rectangle 80x40 R5 t2 L200` with radial round + rect through-holes
     - `Ellipse 40x20 t2 L200` with `Left Z=45°, Right Z=30°`
     - `Stadium 80x40 t2 L200` with straight and mitered ends
     - Rejecting self-intersecting miter planes (`L=20`, `Left Z=60°`, `Right Z=-60°` on `D100`).
2. **GREEN:** Implement monotone arc-length lookup + Newton refinement for `Ellipse` and `r = H/2` `Stadium` in `OcctSurfaceMapper`, and wire-prism + `gp_Pln` half-space miter trimming + `shiftMinXToOrigin` in `OcctPartBuilder`.
3. **VERIFY:** Run `python tools/impl_gate.py complete --id W1A-M2 --summary "..."` (builds & runs `geometry_tests` and `unwrap_tests`).

---

## Milestone `W1A-M3` — STEP Analyzer: Rounded/Sharp Rectangles, Stadium/Ellipse & Manual Axis

**Goal:** Fix corner-fillet misclassification on STEP hollow sections, detect verified wall thickness for closed non-circle profiles, and support deterministic `Manual` axis selection.

### Files Owned
- Modify: `src/geometry/api/ITubeAnalyzer.h`, `src/geometry/occt/OcctTubeAnalyzer.h`, `src/geometry/occt/OcctTubeAnalyzer.cpp`
- Modify: `src/import/StepImportStage.h`, `src/import/StepImportStage.cpp`
- Test: `tests/test_recognition.cpp`, `tests/test_import_options.cpp`

### TDD Steps
1. **RED:** Add OCCT-generated STEP fixtures in `tests/test_recognition.cpp` for:
   - Hollow `Rectangle 90x50 R5 t3 L200` exported via `STEPControl_Writer` -> must classify as `ProfileType::Rectangular` (`width=90, height=50, cornerRadius=5, wallThickness=3`), **NOT** `ProfileType::Round` with `R=5`!
   - Hollow `Square 80x80 R5 t2 L200` -> `ProfileType::Square`.
   - Hollow `Stadium 80x40 t2 L200` and `Ellipse 60x30 t2 L200` -> `ProfileType::Stadium` / `ProfileType::Ellipse` with verified `wallThickness=2`.
   - Rotated STEP tube imported with `ExtensionDirection::Manual` + `manualAxisIndex` cycling candidate axes cleanly.
   - Solid (non-hollow) bar or open angle-steel STEP without `isProfileSteel` -> must not invent fake wall thickness; fail closed where required.
2. **GREEN:** Update `OcctTubeAnalyzer::analyzeTube()`, `classifyFaces()`, and candidate axis enumeration (`candidateAxes()` / `setManualAxisIndex()`), wiring `StepImportStage` to pass `ImportOptions` cleanly.
3. **VERIFY:** Run `python tools/impl_gate.py complete --id W1A-M3 --summary "..."` (builds & runs `recognition_tests`, `import_tests`, `core_tests`).

---

## Milestone `W1A-M4` — Parametric Source Producer, CAM Path Projection & Craft Pipeline

**Goal:** Connect `SourceGeometry`, `CamChartPrimitives`, `CamEdgeProjection`, `CamPathProducer`, and `CamCraft` so all 5 closed profiles (parametric + STEP + DXF where applicable) and 4-axis miter end contours compile into verified `CamSourcePaths` (`raw` + `crafted`).

### Files Owned
- Modify: `src/pipeline/SourceGeometry.cpp`
- Modify: `src/toolpath/CamPathBuilder.h`, `src/toolpath/CamChartPrimitives.cpp`, `src/toolpath/CamEdgeProjection.cpp`, `src/toolpath/CamPathProducer.cpp`
- Modify: `src/ui/ViewPathScene.cpp`, `src/core/result_scene.cpp` (ensure `Ellipse`/`Stadium`/miter axial envelope & `aDeg` sign work seamlessly)
- Test: `tests/test_cam_path_producer.cpp`, `tests/test_cam_producer_edges.cpp`, `tests/test_cam_producer_sources.cpp`, `tests/test_cam_craft_sources.cpp`

### TDD Steps
1. **RED:** Add tests in `g4_geometry_tests` (`test_cam_producer_sources.cpp`, `test_cam_craft_sources.cpp`) verifying:
   - `buildParametricSource` + `generateCam` on `Square 80x80 R5` (`Z=45°/30°`), `Rectangle 80x40 R5` + through-hole, `Ellipse 40x20` (`Z=45°/30°`), `Stadium 80x40`, and `Circle D100` (`Z=45°/30°`).
   - `produceCamPaths` on STEP-imported rounded `Rectangle 90x50 R5 t2` with radial hole (`CamSourceKind::Step`).
   - Applying Basic Craft (`Start`, `Lead`, `Compensation`, `Microjoint`) to closed holes and mitered end cutoffs produces valid `g4-craft-chart-v1` paths whose `evaluateCamJob` 3D samples lie on the outer tube surface with pure 4-axis transverse outward normals (`|n.x| < 1e-9`).
2. **GREEN:** Update `SourceGeometry.cpp` (extracting exact mitered/curved end loops from the normalized OCCT solid / mapper), `CamChartPrimitives.cpp` (`perimeter`, `faceAt`, `splitFractions`), `CamEdgeProjection.cpp` (`chartPoint` & `projectionBound` for all 5 profiles), and lift the `Circle`-only STEP check in `CamPathProducer.cpp` for verified closed profiles while keeping open profile steel blocked.
3. **VERIFY:** Run `python tools/impl_gate.py complete --id W1A-M4 --summary "..."` (builds & runs `g4_geometry_tests`).

---

## Milestone `W1A-M5` — `.ltcp` Save/Open (`G3`), Job Export (`G4`) & Qt UI Wiring

**Goal:** Wire `StandardPartDialog`, `ImportDialog` (`Manual` axis `<` / `>`), `DocumentController`, `TubeViewerWidget`, `PartsListWidget`, and `PortableProjectCapture`/`Restore` end-to-end.

### Files Owned
- Modify: `src/ui/DocumentController.h`, `src/ui/DocumentController.cpp`
- Modify: `src/ui/PortableProjectCapture.cpp`, `src/ui/PortableProjectRestore.cpp`
- Modify: `src/ui/dialogs/StandardPartDialog.h`, `src/ui/dialogs/StandardPartDialog.cpp`
- Modify: `src/ui/dialogs/ImportDialog.h`, `src/ui/dialogs/ImportDialog.cpp`
- Modify: `src/ui/TubeViewerWidget.cpp`, `src/ui/PartsListWidget.cpp`
- Test: `tests/test_g3_reconstruction.cpp`, `tests/test_import_ui.cpp`, `tests/test_workflow_ui.cpp`, `tests/test_job_export_ui.cpp`

### TDD Steps
1. **RED:** Add failing tests in `persistence_ui_tests`, `import_ui_tests`, and `layer_ui_tests`:
   - `StandardPartDialog`: creating `Circle` (`Left Z=30°`), `Square 80 R5` (`Left Z=45°, Right Z=30°`), `Rectangle 90x50 R5`, `Ellipse 40x20` (`Z=45°/30°`), `Stadium 80x40`; verifying `Stadium width=80, height=80` or `height=100` is rejected (`width > height` strictly per `AP-03`); verifying linked `R = height/2` updates cleanly and `Cancel` mutates nothing; verifying `Undo` restores clean workspace.
   - `ImportDialog`: selecting a rounded-rect STEP and toggling `Manual` axis + `<` / `>` buttons updates preview & imports cleanly; `Profile / section steel` remains disabled for Wave 1B.
   - `G3` + `G4` round-trip: Save `.ltcp` project containing mixed `Square R5 + miter`, `Ellipse + miter`, `Stadium`, and rounded-rect `STEP` + Craft + Auto/Manual Nest -> Open in fresh `DocumentController` -> semantic & contour equality -> Export `G4` `.ltcp` job -> `readJobFile` + `evaluateCamJob` PASS!
2. **GREEN:** Implement `DocumentController::createStandardPart`, dialog handlers, viewer cross-section/miter mesh rendering, and `PortableProjectCapture`/`Restore` support for all 5 closed profiles + 4-axis miter angles + `manualAxisIndex`. Ensure zero layout regressions on approved dialogs (`StandardPartDialog`, `ImportDialog`, `MainWindow`).
3. **VERIFY:** Run `python tools/impl_gate.py complete --id W1A-M5 --summary "..."` (builds & runs `persistence_ui_tests`, `import_ui_tests`, and `layer_ui_tests`).

---

## Milestone `W1A-M6` — Side-by-Side Build (`r52`), Full Regression, Baselines & QA Closure

**Goal:** Register exact review-build selector `'r52'` in `tools/qt_desktop.py` + `tools/tests/test_qt_desktop.py`, build side-by-side executable `laser-tube-cam-ui-r52.exe`, pass 100% of `windows-cam` + `windows-core` CTests and `15/15` UI baselines, run live Qt desktop smoke with screenshot verification, clean up processes, and record verified evidence.

### Files Owned
- Modify: `tools/qt_desktop.py`, `tools/tests/test_qt_desktop.py` (add `'r52'` isolated build selector + unit test)
- Create: `docs/reviews/qt-wave1a/R52-VERIFICATION.md`, `docs/reviews/qt-wave1a/R52-EVIDENCE.json`
- Captures: `debug_output/wave1a-r52/`
- Update compact summaries (< 150 lines): `docs/QT_CAPABILITY_STATUS.md`, `docs/PROJECT_STATUS.md`, `docs/ui-inspire/CURRENT.md`

### Verification Steps
1. Add `'r52'` to `tools/qt_desktop.py` (`select_build` + `--review-build` choices) and add isolation test in `tools/tests/test_qt_desktop.py`.
2. Configure & build side-by-side UI binary without overwriting `r51` or `pc-r01`:
   - `& "C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe" -S . -B out/build/windows-cam -DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r52`
   - `powershell -ExecutionPolicy Bypass -File .\build_project.ps1 -Preset windows-cam -Configuration Debug`
   - `powershell -ExecutionPolicy Bypass -File .\build_project.ps1 -Preset windows-core -Configuration Debug`
3. Run full test suites:
   - `powershell -ExecutionPolicy Bypass -File .\run_tests.ps1 -BuildDir out\build\windows-cam -Configuration Debug`
   - `powershell -ExecutionPolicy Bypass -File .\run_tests.ps1 -BuildDir out\build\windows-core -Configuration Debug`
   - `& "C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe" -m unittest discover -s tools/tests -p "test_*.py" -v`
   - `& "C:/Program Files/nodejs/node.exe" docs/skills/inspire/scripts/inspire.mjs verify --project .` (`15/15 PASS`)
4. Launch `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r52.exe`, capture and visually inspect (`python tools/qt_desktop.py --review-build r52 capture ...` into `debug_output/wave1a-r52/`) standard part creation (`Square R5 + Z45/30`, `Ellipse`, `Stadium` error + valid), STEP rounded-rect import, Nest + `.ltcp` Save/Open + `G4` Export; close the launched Qt process and verify `0` leftover agent processes.
5. Write `docs/reviews/qt-wave1a/R52-VERIFICATION.md` and `docs/reviews/qt-wave1a/R52-EVIDENCE.json` (recording exact binary SHA-256, test counts, capture SHA-256s, and remaining `Wave 1B` open items), update `docs/QT_CAPABILITY_STATUS.md`, `docs/PROJECT_STATUS.md`, and `docs/ui-inspire/CURRENT.md` cleanly, and run `python tools/impl_gate.py complete --id W1A-M6 --summary "..."`.
