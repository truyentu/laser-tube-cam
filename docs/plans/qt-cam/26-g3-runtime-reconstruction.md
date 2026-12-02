# G3 runtime reconstruction — continuation of Plan25

> Execute inline with executing-plans and TDD. No agents, worktrees, commits,
> deletion, approved-package edits or production output. User authorized finishing
> the remaining G3 tasks on 2026-11-14.

**Goal:** every supported editable Qt project saved successfully must reconstruct
from its embedded authoring sources after restart, without changing intent,
identity, captured result provenance or stale state.

**Closure 2026-11-14 02:21 +07:00:** M1?M5 complete for supported runtime sources.
[Final R43 review](../../reviews/qt-g3-reconstruction/REVIEW.md) and
[evidence](../../reviews/qt-g3-reconstruction/EVIDENCE.json) pin builds,422/422
CTest,54/54 helper,11/11 baseline, mixed-source fresh/stale restart and expected
unsupported Open. Full R5/G4 and unsupported geometry remain OPEN.

**Architecture:** reuse real geometry producers; rebuild an isolated candidate
before live replacement. Verify reconstructability before acknowledging Save.
The headless codec remains independent of Qt/geometry. G4 remains fail-closed.

**Tech stack:** existing C++20/Qt6/OCCT7.9/MSVC/GoogleTest, pinned JSON3.12.0.

## Coverage contract / M1

The vocabulary of the project codec is deliberately wider than the engine.
G3 does not silently implement the advanced-authoring product track.

| Branch | Required disposition in this continuation |
| --- | --- |
| Straight Circle | Preserve R42 behavior and contour IDs1/2 |
| Square/Rectangle parametric | Reuse existing OCCT builder, verify dimensions/frame and source contours; no new wizard controls |
| Parametric through holes | Reuse real builder/recognition, retain hole recipe and stable contour inventory |
| STEP | Derive wall thickness from concentric surfaces or consistent opposing planar walls, propagate to profile; reconstruct embedded bytes with accepted import options and identity checks |
| STEP Auto/X/Y/Z, preview flag | Preserve existing accepted import semantics, including axis hint after reader transfer |
| DXF | Preserve imported bytes/semantics and Round/Square/Rectangle profile; replay scale, rotation, offsets, seam and axial tiling with bounded geometry |
| Unsupported authoring | Ellipse/Stadium, angled-end planes, marking holes, rounded parametric solid corners, nonzero rectangular angular seam and options without an existing adapter remain explicit engine gaps. Open rejects atomically; Save must not claim success for unreconstructable runtime intent. These are not newly accepted producers. |

The closure report must distinguish **supported-runtime G3** from the broader
geometry/advanced-authoring vocabulary. If any required supported branch fails,
leave G3 OPEN. No approval or producer acceptance is inferred from JSON transport.

## M2 — Reusable parametric source reconstruction

- [x] Add failing persistence tests for Square/Rectangle and real through holes,
  including recipe/contour/layer/Craft identity and 3D coordinates after disk Open.
- [x] Implement shared source producer under `src/pipeline/SourceGeometry.*`;
  call it from `DocumentController::createCircle` and portable reconstruction.
  Validate geometry first, preserve Circle rings1/2, use recognition for holes.
- [x] Reject unrealized corner/marking/unknown profile recipes explicitly.
- [x] Build `persistence_ui_tests`; run the new G3 tests and affected existing tests.

## M3 — STEP source and thickness

- [x] Add real OCCT hollow/solid/axis fixtures in tests before implementation.
- [x] Extend `TubeInfo`/`OcctTubeAnalyzer` and `StepImportStage` to propagate verified
  thickness without inventing it. Reapply axis hint after reader transfer.
- [x] Replay embedded STEP through the same import/recognition adapter; compare
  regenerated profile and contour inventory before accepting the candidate.
- [x] Test original-path independence, options, corrupted/replaced assets,
  thickness/profile mismatches and live-project preservation.

## M4 — DXF recipe replay and Save guarantee

- [x] Test nonidentity transform + seam + repeated copies with numeric expected
  geometry, unique IDs, resource limits and transport equality.
- [x] Extend `DxfWrapStage` for rotation/tiling with deterministic ordering and
  bounded generated point counts; replay the stored recipe on Open.
- [x] Add Save preflight reconstruction so unsupported/mismatched runtime intent
  cannot overwrite a previous file or clear dirty. Preserve late-token fences.
- [x] Run relevant failure/atomic/controller tests; no repeated R42 File smoke.

## M5 — Mixed-project restart / final QA

- [x] Build side-by-side R43, preserve R42 bytes/hash, Machine mode OFF.
- [x] Save mixed real sources with layers/Craft/demand/results/order/repeats,
  close process, Open in a separate process and compare semantic project state.
- [x] Inspect final-binary populated/source/result and failure/stale captures;
  reuse selected baseline mapping, fonts/icons accepted cosmetic, record any
  full-workspace context mismatch. No cosmetic iteration.
- [x] Run full relevant regression once after final changes, official baseline
  integrity and helper tests where changed; pin binary/evidence hashes.
- [x] Close agent-created processes, verify final inventory; update Plan25,
  CURRENT/PROJECT_STATUS/QT_CAPABILITY_STATUS and new G3 review/evidence.

Build tool: `C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe`.
Build: `--build out/build/windows-cam --config Debug --target persistence_ui_tests`.
Focused tests: `out/build/windows-cam/bin/Debug/persistence_ui_tests.exe --gtest_filter=G3*.*`.
Full regression: sibling `ctest.exe --test-dir out/build/windows-cam -C Debug --output-on-failure`.
All logs/evidence use new paths under `debug_output/g3-r43-*`.
