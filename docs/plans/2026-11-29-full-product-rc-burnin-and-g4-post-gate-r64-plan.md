# Architecture & Release Candidate Acceptance Plan (`r64`) — Full-Product Cross-Subsystem Burn-In, 4-Axis G4/Post-Processor Pre-Hardware Gate & Large-Batch Stress Audit

- **Date:** `2026-11-29` (`Asia/Bangkok`)
- **Base Binary (`r63`, preserved byte-for-byte):** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r63.exe` (`16,292,352` bytes · SHA-256 `B982F856FC7F1A5CA5D1C743F0F2AB19C5BE6C40AC42C29154A3527BA5F8EA6C` · `913/913` CTest PASS)
- **Target Release Candidate Side-by-Side Binary (`r64`):** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r64.exe`
- **Historical & Baseline Preservation:** All `r49..r63` binaries and all `16/16` frozen packages under `docs/approved/**` preserved 100% byte-for-byte; `TubeKit.exe` (`PID 13592`) kept untouched at `"No parts added. Please select:"`.
- **Authoritative Project Boundaries:**
  1. **Cosmetic & Layout Boundary (`2026-11-12` + `UI-FIDELITY.md`):** Zero clipped text, zero occluded controls, exact parameter order at `1366×768` (`availableGeometry()`), `+Y_cam` screen-up 3D viewport frame, and 100% standards-compliant `.xlsx` / `.pdf` / `.ltcp` / `.ngc` exports.
  2. **4-Axis Mechanical Law (`ADR-001`):** `BUILD_MACHINE_MODE=OFF`, `|normalLocal.x| < 1e-9` across 100% of `.ltcp` G4 evaluated samples, 4-axis `XYZA` simulation poses, and 4-axis NC/G-code output (pure `X/Y/Z/A` coordinates; 5-axis `B`/`C` head-tilt emission strictly prohibited fail-closed).

---

## 1. Milestone 0 — Cross-Subsystem Seam Audit (`CF-01` × `AP-01..06`/`RS-01..02` × `SP-01..04`/Craft × `PC-01..13` × `NS-01..05` × `CF-03` × `.ltcp` G3/G4 & `CustomPostProcessor`)

Static cross-subsystem inspection of the `r63` codebase across all 20 closed function packages and all 12+1 tube/profile sections (`Circle`, `Square`, `Rectangle`, `Stadium`/`Obround`, `Ellipse`, `Angle L`, `Hot-rolled Angle`, `Channel U`, `Hot-rolled U`, `H-beam`, `C steel`, `T steel`, `Flat steel`) identified **9 concrete integration seams** requiring hardening before hardware trial cuts:

| ID | Cross-Subsystem Intersection | `r63` Seam / Bottleneck Identified | `r64` Architectural Remediation |
| --- | --- | --- | --- |
| **`RC-01`** | `CF-01` (`Imperial`/`Radius`) × `AP-02`/`AP-04` (`ProfileSteelDialog`, `WrappingPartDialog`) | `StandardPartDialog` converted `Imperial` (`inch`) and `Circle expression = Radius`, but `ProfileSteelDialog` (`Angle`, `Channel`, `H-beam`) and `WrappingPartDialog` (`Circle`, `Square`, `Rect`, `Ellipse`, `Stadium`) remained hardcoded to `"mm"` and `"Diameter:"`. | Wire `SystemConfig` (`systemUnit`, `circleExpression`) into `ProfileSteelDialog` and `WrappingPartDialog` (`mmToSystemUnit` display defaults + unit suffixes + `systemUnitToMm` & `Radius * 2 -> Diameter` canonical conversion), keeping `Metric + Diameter` 100% unchanged for existing regression suites. |
| **`RC-02`** | `CF-01` (`Part thickness differentiation = OFF/ON`) × `NS-01..04` × `.ltcp` G3 | Toggling `Part thickness differentiation` `OFF -> ON` on a mixed-thickness bar inserted `"SectionRuleChanged"` into `res.stale`, but toggling back `ON -> OFF` left `"SectionRuleChanged"` stuck even when all placed parts matched `anchorIt->sectionKey` again. | Make `syncSectionKeysAndStaleResultsForConfig` reversible: clear `"SectionRuleChanged"` when all placements on a bar match `anchorIt->sectionKey` again while preserving any independent stale reasons (`"GeometryChanged"`, `"TopologyChanged"`, etc.). |
| **`RC-03`** | `CF-01` (`Algorithm accuracy`) × `AP-01..02` (`buildParametricSource` + `.ltcp` G3) | Co-edge tolerances were wired in `r63`, while `nonLineSegmentPoints` and `curvePointAngleDeg` were validated/persisted without scaling cutoff curve discretization when non-default values are configured before re-adding parts. | Propagate optional `const AlgorithmAccuracyConfig *` into `buildParametricSource` (`DocumentController` + `PortableProjectRestore`), preserving exact legacy segment counts at default `(100, 2.0°)` while honoring user-selected curve density when modified. |
| **`RC-04`** | `NS-01` (`Identical`/`Island` co-edge) × Disjoint Open Profiles (`H-beam`, `T steel`) × G4/Sim | `HBeam` (`3` disjoint mold-face cutoffs/end) and `TSteel` (`2` disjoint mold-face cutoffs/end) failed `count_if == 1` in `canCoEdgeJoin`/`canIslandCoEdgeJoin`, and `result_scene.cpp` / `cam_job_consumer.cpp` only matched the first cutoff per end. | Generalize `expectedEndCutoffCount(kind)` (`3` for `HBeam`, `2` for `TSteel`, `1` otherwise) in `cam_surface.cpp`, and suppress/decompose **all** facing start cutoff chains against the union of preceding end cutoff polylines in `result_scene.cpp` and `cam_job_consumer.cpp`. |
| **`RC-05`** | `PC-12..13` (Custom Cutting Head Anti-Collision Vectors) × Open Profiles × `.ltcp` G4 (`evaluateCamJob`) | `SimulationTrajectory.cpp` handled open-profile `contourVectors` cleanly (`HBeam` web tilt vs flange normal preservation), whereas `cam_job_consumer.cpp` interpolated `closed = true` across periodic `[0..360°]` on open profiles. | Unify `cam_job_consumer.cpp` (`appendContour`) with `SimulationTrajectory`'s open-profile normal evaluation so G4 evaluated normals match 4-axis simulation and obey `|pt.normal.x| < 1e-9` without flange normal wrap distortion. |
| **`RC-06`** | `AP-01` (`Draw part` Nested Holes) & `AP-06` (`2D editing`) × `NS-05` (`Sort` `Mark -> Inner Hole -> Hole -> Cutoff`) | `RecognitionStage` and `DxfWrapStage` populated `CutFeature::parentId`, but `OcctPartBuilder::buildAndExtractSmartDraw` and `SourceGeometry::appendTwoDEditsToFeatures` left `parentId = -1` on nested holes; `ResultOrderOptimizer` also checked `ContourKind::Mark` without checking `LayerIntent::Engrave` (`L8`). | Compute 2D unwrapped polygon containment to populate `CutFeature::parentId` in `buildAndExtractSmartDraw` (closed & open profiles) and `appendTwoDEditsToFeatures` without altering `CutFeature::id` numbering, and classify `LayerIntent::Engrave` (`L8`) as `tier 0` (`Mark`) in `ResultOrderOptimizer`. |
| **`RC-07`** | `.ltcp` G4 (`CamJob`) × `CustomPostProcessor` & `KinematicsStage` (4-Axis `XYZA` Pre-Hardware Gate) | `KinematicsStage::unwrapAngles` adjusted `±360°` only once per step and reset between contours; `CustomPostProcessor` omitted transverse `Z`, lacked `std::isfinite` / 4-axis `ADR-001` guards, and had no compiler from G4 `CamJob` (`Layer 1..8`, `Identical`/`Island` co-edge, `repeats`, `MicrojointGap`). | Fix `KinematicsStage::unwrapAngles` with `std::remainder` continuous unwrapping across paths; emit finite `Z` in `CustomPostProcessor`; and implement `CustomPostProcessor::generateFromCamJob(const CamJob &, const PostProcessorOptions &)` producing pure 4-axis `X/Y/Z/A` G-code with continuous `A` (`|ΔA| <= 180°`), exact `Layer 1..8` feed/power/pierce/engrave semantics, co-edge deduplication, and `ADR-001` fail-closed verification. |
| **`RC-08`** | `PostProcessorDialog` × `DocumentController::exportGcode` × `MainWindow` | `PostProcessorDialog` exposed 5-axis `"B"`/`"C"`/`"W"` axis combos, lacked a transverse axis setting, and was disconnected from `CustomPostProcessor`; `DocumentController::exportGcode` only wrote legacy single-part `doc_.gcode`. | Harden `PostProcessorDialog` to pure 4-axis `X/Y/Z/A` mapping (`loadOptions`/`saveOptions`, duplicate/5-axis fail-closed guard, live G4 G-code preview + export button, `1366×768` work-area clamping); bridge `DocumentController::exportGcode` + `compileG4Gcode` to G4 `CamJob` when fresh Nest results exist while keeping frozen `ResultExportDialog` (`TK-FILES-006`) and legacy fallback 100% intact. |
| **`RC-09`** | Large-Batch Workshop Stress (`>= 100` Parts, `repeats > 1`, Multi-Currency `.xlsx`/`.pdf`, 3-Cycle G3) | `PartsListWidget::setDocument` ran an $O(N^2 \cdot R)$ nested clone-demand scan, `QuotationConfigDialog` repainted thumbnails per row, and `DocumentController::undoHistory_` grew unboundedly ($O(N^2)$ deep snapshots). | Precompute `placedByPartId` in $O(N + R)$ + batch widget updates in `PartsListWidget`; cache thumbnails in `QuotationConfigDialog`; bound `undoHistory_` to a 64-step `std::deque` window; and add `DocumentController::createStandardPartsBatch` for bulk workshop order intake. |

---

## 2. Detailed Design by Milestone

### 2.1 Milestone 1 — Cross-Feature Integration Hardening Across All 12+1 Sections
1. **Units & Circle Radius Parity (`ProfileSteelDialog`, `WrappingPartDialog`):**
   - `ProfileSteelDialog`: Read `controller_.systemConfig().systemUnit`, display `"mm"` or `"inch"` on all linear dimension labels (`Width`, `Height`, `Root radius`, `Thickness / d1`, `Web thickness / d2`, `Part length`), convert preset defaults via `mmToSystemUnit`, and convert user inputs back to canonical `mm` via `systemUnitToMm` inside `recipe()`.
   - `WrappingPartDialog`: Read `systemUnit` and `circleExpression`; show `"Circle radius:"` (default `30` mm or `inch` equivalent) when `Radius` mode is active and `"Diameter:"` otherwise; update all unit labels and `Dxf size:` readout to active unit; convert all section and wrap linear offsets (`wrapStartingMm`, `leftDistanceMm`, `rightDistanceMm`, `wallThickness`) via `systemUnitToMm` into canonical `mm`.
2. **Reversible `Part thickness differentiation` & Disjoint Open-Profile Co-Edge:**
   - Update `syncSectionKeysAndStaleResultsForConfig` in `DocumentController.cpp` so `"SectionRuleChanged"` is inserted when any placed part disagrees with `anchorIt->sectionKey` and removed when all placed parts agree again.
   - Update `canCoEdgeJoin` & `canIslandCoEdgeJoin` (`src/core/cam_surface.cpp`), `buildResultScene` (`src/core/result_scene.cpp`), and `evaluateCamJob` (`src/core/cam_job_consumer.cpp`) to support multi-chain open-profile ends (`HBeam` = 3 chains, `TSteel` = 2 chains) as well as single-chain open/closed sections.
3. **Open-Profile G4 Vector Normals & Nested-Hole Hierarchy (`parentId`):**
   - Align `cam_job_consumer.cpp` `appendContour` vector-angle evaluation on `camIsOpenProfile(profile)` with `SimulationTrajectory.cpp` (`HBeam` web tilt with preserved flange normals, zero `|normal.x|` component).
   - Add 2D unwrapped polygon point-in-polygon hierarchy assignment (`assignNestedHoleParents2D`) in `OcctPartBuilder::buildAndExtractSmartDraw` and `SourceGeometry::appendTwoDEditsToFeatures`, plus `LayerIntent::Engrave` tier-0 promotion in `ResultOrderOptimizer.cpp`.

### 2.2 Milestone 2 — G4 `.ltcp` & 4-Axis G-Code Post-Processor Pre-Hardware Gate
1. **`PostProcessorOptions` (`src/postprocessor/custom/CustomPostProcessor.h`):**
   ```cpp
   struct PostProcessorOptions {
       std::string axialAxis = "X";
       std::string verticalAxis = "Y";
       std::string transverseAxis = "Z";
       std::string rotaryAxis = "A";
       std::string laserOnCode = "M62 P0";
       std::string laserOffCode = "M63 P0";
       std::string gasCutOnCode = "M62 P1";
       std::string gasMarkOnCode = "M62 P2";
       std::string gasOffCode = "M63 P1";
       std::string programEndCode = "M2";
       int decimals = 3;
       bool includeComments = true;
       bool includeLineNumbers = false;
       double cuttingHeightMm = 1.0;
       double pierceHeightMm = 5.0;
       double safeHeightMm = 20.0;
   };
   ```
   - `validatePostProcessorOptions` enforces:
     - Axis names must be non-empty, distinct, and strictly drawn from `{"X", "Y", "Z", "A"}` — **any 5-axis tilt letter (`B`, `C`, `U`, `V`, `W`) is rejected fail-closed (`ADR-001`)**.
     - `decimals in [1, 6]`, finite positive heights `0 < cuttingHeightMm <= pierceHeightMm <= safeHeightMm`.
2. **`CustomPostProcessor::generateFromCamJob(const CamJob &job, const PostProcessorOptions &opts)`:**
   - Runs `validateCamJob(job)` and `validatePostProcessorOptions(opts)` first (fail-closed on stale/invalid jobs).
   - Iterates `job.results` -> `repeat = 0 .. stock->repeats - 1` -> `r.order`:
     - Suppresses `Identical` shared start cutoffs (`pl.coEdgeWithPrev`) and decomposes `Island` shared start cutoffs (`pl.islandCoEdgeWithPrev`, `ChainingCut` / `TripleCut` / `SinglePartCut`) identically to `evaluateCamJob`, guaranteeing zero overcutting into neighboring parts.
     - Classifies each contour (`MARK`, `INNER_HOLE`, `HOLE`, `OUTER_CUTOFF`) via `ContourKind`, `LayerIntent`, and 2D chart polygon containment.
     - Resolves assigned `CamLayer` (`Layer 1..8`): `feedMmMin`, `powerW`, `pierceMs`, `intent` (`Engrave` vs `Cut`).
     - Evaluates every segment (`LeadIn`, `Cut`, `Engrave`, `MicrojointGap`, `LeadOut`), checking `std::isfinite` and `|normal.x| < 1e-9` at **100% of samples**.
     - Computes continuous unwrapped chuck angle `A` via `prevA + std::remainder(rawA - prevA, 360.0)` (`|ΔA| <= 180.0°` at every cutting/rapid interpolation step — zero seam jump across `±180°` or `0..360°`!).
     - Rotates stock surface point by `R_x(A)` to obtain `(X_rot, Y_rot, Z_rot)`, emitting rapid lift to `Y_rot + safeHeightMm`, rapid move `(X, Y_safe, Z, A)`, pierce at `Y_rot + pierceHeightMm` (for `Cut`) or direct low-power `Engrave` gate (for `Mark`/`L8`), coordinated `G1` moves at `Y_rot + cuttingHeightMm` with `F<feed>`, `MicrojointGap` gate-off/gate-on bridges without re-pierce, and safe retract at contour/bar end.
3. **`PostProcessorDialog` & `DocumentController::exportGcode`:**
   - `PostProcessorDialog` restricts axis selectors to pure 4-axis `{"X", "Y", "Z", "A"}`, validates distinct axes on `Ok`, persists to `QSettings("laser_asking", "postprocessor")`, and provides an optional controller-backed G4 preview + `Export G-Code…` button when opened from `MainWindow`.
   - `DocumentController::compileG4Gcode` & `DocumentController::exportGcode`: when fresh Nest results exist (`Current` if in result context, else `All` fresh unmerged results), compiles G4 `CamJob` -> `CustomPostProcessor::generateFromCamJob` and writes atomic UTF-8 NC output; otherwise preserves legacy `doc_.gcode` / `layerPreviewBlocked_` behavior.

### 2.3 Milestone 3 — Large-Batch Workshop Order Stress & 3-Cycle G3 Lossless Gate
1. **Performance & Memory Hardening:**
   - `DocumentController`: Replace `std::vector<UndoEntry> undoHistory_` linear growth with bounded cap (`kMaxUndoHistory = 64`), and add `createStandardPartsBatch(const std::vector<PartDrawSpec> &, QString *error = nullptr)`.
   - `PartsListWidget::setDocument`: Pre-aggregate `placedDemand` across all `results` in a single $O(R + N)$ pass and guard row rebuilds with `setUpdatesEnabled(false)` / `setUpdatesEnabled(true)`.
   - `QuotationConfigDialog`: Cache section `QPixmap` thumbnails by `(ProfileType, hasCornerR)` and suspend table repaints during bulk population.
2. **Automated Large-Batch Burn-In Benchmark (`>= 108` Parts Across All 12 Sections):**
   - Construct a mixed workshop order with `>= 108` total parts (`9+` distinct part types across closed & open sections with `demand` summing to `>= 120` pieces AND `>= 100` distinct `LibraryPart` entries stress-tested), multi-bar `repeats > 1`, multi-currency quotation (`USD` -> `EUR` custom currency), `.xlsx` OpenXML + multi-page `.pdf` export, and 3 consecutive `.ltcp` G3 save/open cycles verifying 100% lossless equality and bounded execution time.

### 2.4 Milestones 4 & 5 — Side-by-Side `r64.exe`, Full CTest 100%, Live `1366×768` E2E Lockstep Smoke & Hardware Handoff
1. Build `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r64.exe` via `LTC_UI_OUTPUT_NAME="laser-tube-cam-ui-r64"` (`BUILD_MACHINE_MODE=OFF`), keeping `r49..r63` byte-identical.
2. Add comprehensive RC acceptance suite `tests/test_full_product_rc_burnin_r64.cpp` to `layer_ui_tests` and run full `ctest` (`100% PASS`, `0` failures).
3. Execute single-operator sequential Computer Use E2E smoke on `r64.exe` at `1366×768`, saving all screenshots and exported `.ltcp` G3/G4, `.xlsx`, `.pdf`, and `.ngc` artifacts under `debug_output/boost-rc-burnin-r64/`.
4. Author `docs/reviews/qt-wave9/BOOST-FULL-PRODUCT-RC-AUDIT-R64.md` (including CNC 4-axis hardware trial-cut checklist), synchronize `docs/PROJECT_STATUS.md`, `docs/QT_CAPABILITY_STATUS.md`, and `docs/ui-inspire/CURRENT.md`, close all `laser-tube-cam*` processes (`0` remaining), verify `TubeKit.exe` untouched, run `inspire.mjs verify` (`16/16 PASS`), and call `ControlStatus(release=true)`.
