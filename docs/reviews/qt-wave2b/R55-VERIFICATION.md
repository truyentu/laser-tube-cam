# Wave 2B (`r55`) Verification Report

## 1. Build & Binary Provenance

- **Executable:** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r55.exe` (side-by-side `Debug`, `-DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r55`)
- **Bytes / SHA-256:** `10,204,160` bytes · `598986D2543EA4C7272A4A3C4FF242381724F755182EDE0C063A1023FE1C01F6`
- **Machine & Symmetry Laws:** `BUILD_MACHINE_MODE=OFF`, 4-axis vertical cutting head (`XYZA`, `|normal.x| < 1e-9` across all emitted `SurfaceNode`s and `CamEvaluatedPoint`s, zero 5-axis bevel head tilt). Section symmetry strictly enforced: `Angle / Channel` lock `rotationDeg == 0, flipZ == false`; `Rectangle / Ellipse / Stadium / HBeam` allow `rotationDeg in {0, 180}` + `flipZ`; `Square` allows `rotationDeg in {0, 90, 180, 270}` + `flipZ`; `Circle` allows finite `rotationDeg` + `flipZ`.
- **Immutable Historical Binaries (`PASS`):** `laser-tube-cam-ui-r51.exe`, `laser-tube-cam-ui-pc-r01.exe`, `laser-tube-cam-ui-r52.exe`, `laser-tube-cam-ui-r53.exe`, `laser-tube-cam-ui-r54.exe`, and `StandardPartDialog.h/.cpp` (`B02`) remain 100% byte-identical.

## 2. Scope Delivered (`Plan 35` — `W2B-M1` → `W2B-M6`)

1. **`W2B-M1` — Domain Schema, Axial Support Math & Unified History:** Backward-compatible `ResultPlacement::{flipZ, coEdgeWithPrev}`, exact closed-form 4-axis `deltaTouch` and `canCoEdgeJoin` across all 8 tube/steel profiles, `flipZ` transforms across `ResultScene`, `TubeViewerWidget`, `ViewPathScene`, `cam_job_path_checks`, and `cam_job_consumer`, legacy-safe `.ltcp` omission when `false`, and atomic `Undo/Redo` in `DocumentController`.
2. **`W2B-M2` — Geometric Sort Engine (`NS-05` + `B05`):** `src/ordering/ResultOrderOptimizer.h/.cpp` delivering `sortResultAlongY` (ascending stock `+X`, clockwise rotary tie-break, `Mark → Inner Hole → Hole → Cutoff`), `sortResultByFace(segmentLengthMm)` (continuous rotary `CamFace` order + active-face alternating **S-form** axial traversal), and `stepResultContourOrder` (`MoveFirst`, `MoveEarlier`, `MoveLater`, `MoveLast`).
3. **`W2B-M3` — Advanced Auto Nest & Manual 6-Action Producer (`NS-01..03` + `B04`):** Multi-stock inventory (`NestStockRow` per `sectionKey`), `Prioritize utilization`, symmetry-legal rotations + `flipZ` (including exact analytic `Circle` miter-matching roll angle, `Disable Z rotation`, `Disable Y rotation`), `Identical common-line` (`0 mm` co-edge gap on coinciding planar ends), `ManualStockDialog` `repeats` (`1..999`), and symmetry-guarded `rotateManualPlacement` / `flipManualPlacement`.
4. **`W2B-M4` — Auto Merge Producer (`NS-04` + `MM-R02-P2`):** `applyAutoMerge` (`CurrentResult` / `AllResults`, `tailThresholdMm` + `minPartLengthMm`), `flipZ`-aware internal `Pseudo` boundary refs across all 5 closed profiles (`Round, Square, Rectangular, Ellipse, Stadium`), duplicate tail re-merge guard (`"Tail merge failed: exist merged parts in tail"`), `Select pseudo-cutting line` integration, atomic `Undo/Redo`, and preserved `G4` grouped-export guard.
5. **`W2B-M5` — Qt UI Wiring & 3-Cycle `.ltcp` `G3/G4` Persistence:** Enabled `"Sort along Y axis"` and `"Sort by face..."` (`faceSortDialog`), added 4 unclipped `30×24` static reorder buttons (`|<`, `<`, `>`, `>|`) on `camPlayback`, upgraded `NestDialog` (`820×516`, per-section `+ Stock` / `- Stock`, enabled rotation/utilization/identical-common-line checkboxes, session persistence), upgraded `PlacementMenuDialog` (`250×276`, 6 actions), enabled `"merge-auto"` + `AutoMergeDialog`, and verified 3-cycle `.ltcp` `G3` + `G4` persistence (`G3Wave2B`).

## 3. Visual QA & Regression Summary

- **8 Production Diagnostic States (`1366×768` at `DPR 1.0`, SHA-256 `598986D2...`):**
  - `nest-09` (`wave2b-nest-multistock-dialog`): `NestDialog` `820×516` with `+ Stock` / `- Stock`, multi-stock rows `250×1` + `200×1`, enabled flags, and unclipped `Identical merges planar ends; Island deferred.` caption — **PASS**.
  - `common-07` (`wave2b-commonline-result`): `3 placements × 1 repeats · Stock 304 mm · Used 300 mm · Remnant 4 mm` (`98.684%` utilization via `Identical common-line`) and crisp `[|<] [<] [>] [>|]` controls — **PASS**.
  - `placement-10` (`wave2b-placement-6actions`): `PlacementMenuDialog` `250×276` showing all 6 actions inside bounds — **PASS**.
  - `automerge-09` (`wave2b-automerge-dialog`): `AutoMergeDialog` `360×260` over nested bar — **PASS**.
  - `pseudo-07` (`wave2b-automerge-pseudo`): `applyAutoMerge` + `select-pseudo` highlighting 4 internal `Pseudo` cutoffs (`Selected 4 / 6`) — **PASS**.
  - `sort-07` (`wave2b-sort-menu`): `resultSortMenu` with all 3 actions enabled — **PASS**.
  - `face-07` (`wave2b-face-sort-travel`): `sortResultByFace` + `faceSortDialog` `430×240` — **PASS**.
  - `static-07` (`wave2b-static-reorder`): `stepResultOrder` committing `Order: 2 → 1 → 3 → 4 → 5 → 6` with enabled unclipped `[|<] [<] [>] [>|]` buttons — **PASS**.
- **Desktop Capture (`brand-windows-desktop` MCP):** `debug_output/wave2b-r55/desktop-03.png` (`PID 6372`, foreground verified via `WaitFor(active_window=laser_asking)`, closed cleanly via `WM_CLOSE`; user `TubeKit.exe` `PID 13132` untouched; `0` QA processes remaining). Font/raster/icon differences remain `ACCEPTED_COSMETIC` per 2026-11-12 decision.
- **Automated Suites:** Windows CAM CTest **`842/842 PASS`**, Windows Core CTest **`472/472 PASS`**, Python tool tests **`113/113 PASS`**, `inspire.mjs verify` **`15/15 PASS`**. Full SHA-256 inventory: [R55-EVIDENCE.json](R55-EVIDENCE.json).
