# Part correction function parity Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the R01 Part correction UI-only scaffold with evidence-backed,
offline LaserTubeCam producers, one function at a time, while preserving the
PC-14 transaction boundary.

**Architecture:** TubeKit native experiments produce black-box behavior records;
focused geometry/topology research turns each record into a typed producer
contract. Producers return validated candidate documents and affected-part IDs;
`DocumentController::commitPartCorrection()` remains the only mutation boundary.
Qt dialogs consume producer diagnostics and never mutate geometry directly.

**Tech Stack:** C++20, Qt6 Widgets, existing `TubeDocument`/`CutFeature`/
`SourceCurveChain`, OpenCASCADE adapters, existing CAM pipeline, GoogleTest,
CTest, TubeKit manual and exact-app evidence workflow.

---

### Task 1: Establish the execution workspace and baseline

**Files:**
- Create: `docs/part-correction/README.md`
- Create: `docs/part-correction/ROADMAP.md`
- Create: `docs/part-correction/STATUS.md`
- Create: `docs/superpowers/plans/2026-11-15-part-correction-function-parity.md`
- Reference only: `docs/APPROVALS.md`, `docs/ui-reference/tubekit/PART-CORRECTION-R01-source/SOURCE-STUDY.md`

- [x] Record the immutable/NOT_REVIEWED status of PC-R01 and keep the prepared package separate.
- [x] Record the current 13/13 Part correction test baseline.
- [x] Create the per-function status table and phase gates.

Expected result: future work has one execution pointer and cannot silently turn
UI evidence into producer acceptance.

### Task 2: Build the native behavior matrix

**Files:**
- Create: `docs/part-correction/native-evidence/PC-01-*.md` through `PC-13-*.md`
- Create: `docs/part-correction/fixtures/*`
- Modify: `docs/part-correction/STATUS.md`

- [ ] Prepare deterministic TubeKit fixtures for irregular rotation, asymmetric mirror, narrow slot, long hole, connected curves, angle/channel/I sections, R=0 rectangular cuts, text/wrapping and collision head cases.
- [ ] Run one guarded native action per fixture, collecting before/after captures and any supported export bytes.
- [ ] Record the exact coordinate frame, units, selected scope, process/layer state and error/no-op/cancel outcome.
- [ ] Mark every claim `OBSERVED`, `MANUAL`, `INFERRED`, `PROPOSED` or `OPEN`; do not infer a successful branch from a menu label.
- [ ] Review the matrix before writing a producer contract.

Verification: every PC-01...PC-13 row has either a successful native result or
an explicit blocker and a reproducible next fixture.

### Task 3: Define the producer boundary and shared policies

**Files:**
- Create: `src/part_correction/PartCorrectionProducer.h`
- Create: `src/part_correction/PartCorrectionTypes.h`
- Create: `tests/test_part_correction_producers.cpp`
- Modify: `src/ui/PartCorrectionFlow.h`
- Modify: `src/ui/PartCorrectionFlow.cpp`
- Modify: `src/ui/CMakeLists.txt`
- Modify: `tests/CMakeLists.txt`

- [ ] Define typed operation parameters, diagnostics, candidate result and affected-part IDs.
- [ ] Require a captured `PartCorrectionContext` and reject busy/result/stale/locked contexts before producer execution.
- [ ] Define millimetre/degrees conventions, normalized tube axis, tolerance ownership, stable source identity and layer/process inheritance.
- [ ] Add failing tests for unsupported operation, invalid parameter, no-op candidate and producer diagnostic propagation.
- [ ] Keep the controller commit as the only document mutation call.

Verification: producer tests compile without widget classes; existing PC-14
tests remain green.

### Task 4: Implement the first pilot producer - PC-10 Replace as line

**Files:**
- Create: `src/part_correction/ReplaceAsLineProducer.cpp`
- Create: `tests/test_replace_as_line.cpp`
- Modify: `src/part_correction/PartCorrectionProducer.h`
- Modify: `src/ui/PartCorrectionFlow.cpp`
- Modify: `src/ui/dialogs/PartCorrectionDialogs.cpp`

- [ ] Add RED tests for qualifying narrow rectangular hole, nonqualifying width, zero matches, invalid threshold and context change.
- [ ] Implement centerline extraction with explicit tolerance and open-curve provenance.
- [ ] Preserve nonqualifying features, layer binding and process metadata.
- [ ] Return a candidate document without mutating the live document.
- [ ] Commit through `DocumentController::commitPartCorrection()` and invalidate affected CAM data.
- [ ] Run focused producer/UI tests and an offline CAM rebuild fixture.

Verification: the pilot has a golden before/after fixture, no-op/cancel/error
coverage and exact candidate/commit revision evidence.

### Task 5: Implement coordinate/section producers - PC-02, PC-01, PC-03

**Files:**
- Create: `src/part_correction/MirrorProducer.cpp`
- Create: `src/part_correction/RCornerProducer.cpp`
- Create: `src/part_correction/RotateSectionProducer.cpp`
- Create: matching `tests/test_pc02_mirror.cpp`, `tests/test_pc01_r_corner.cpp`, `tests/test_pc03_rotate.cpp`
- Modify: `src/ui/PartCorrectionFlow.*`, operation dialogs and CMake lists

- [ ] Add native-backed tests for asymmetric mirror and valid irregular rotation conventions.
- [ ] Implement R-corner effective processing correction without changing nominal drawing radius.
- [ ] Preserve contour orientation, source identity policy, layer/process metadata and bounds.
- [ ] Reject unsupported profile/section states with diagnostics.
- [ ] Verify each producer through PC-14 and CAM rebuild tests.

### Task 6: Implement topology/segmentation producers - PC-06, PC-08, PC-07, PC-09

**Files:**
- Create: `src/part_correction/CurveTopologyProducers.cpp`
- Create: `src/part_correction/LongHoleProducer.cpp`
- Create: matching focused tests and native evidence files
- Modify: `src/core/source_curve.h`, `src/core/cut_feature.h` only when the contract proves the current model cannot preserve identity/process ownership

- [ ] Split curves with stable fragment IDs and inherited metadata.
- [ ] Decompose supported angle/channel/I sections and reject unsupported profiles.
- [ ] Merge compatible endpoint chains while preserving path-only per-segment process.
- [ ] Segment long holes under equal/max-length and remainder tolerance rules with explicit process-loss acknowledgement.
- [ ] Verify topology continuity, orientation, layer bindings, stale Results and CAM regeneration.

### Task 7: Implement surface/text/special-path producers - PC-04, PC-05, PC-11

**Files:**
- Create: `src/part_correction/TextProducer.cpp`
- Create: `src/part_correction/WrappingLineProducer.cpp`
- Create: `src/part_correction/SpecialToolpathProducer.cpp`
- Create: focused tests and native evidence files
- Modify: `src/ui/dialogs/PartCorrectionDialogs.cpp`

- [ ] Research and pin font-outline and surface projection versions before coding.
- [ ] Map text and wrapping points through the existing surface mapper with explicit seam policy.
- [ ] Store open/closed curves and provenance without inventing unsupported geometry.
- [ ] Generate the zero-radius rectangular four-cut path only for the measured supported profile.
- [ ] Verify projected geometry, path continuity, process/layer semantics and CAM output.

### Task 8: Implement collision producers - PC-12 and PC-13

**Files:**
- Create: `src/part_correction/CollisionProducer.cpp`
- Create: `src/part_correction/ManualVectorProducer.cpp`
- Create: focused solver/interference tests and native evidence files
- Modify: `src/ui/dialogs/PartCorrectionDialogs.cpp`, `src/ui/MainWindow.cpp`

- [ ] Pin a validated cutting-head profile and coordinate frame.
- [ ] Implement offline envelope/interference checks with bounded diagnostics.
- [ ] Bind manual detection to the current draft/head/config and invalidate it when any input changes.
- [ ] Require a fresh valid detection before Confirm; never infer safety from missing data.
- [ ] Verify current/all group scope, atomic correction and no hardware command.

### Task 9: Persistence, integration and final acceptance

**Files:**
- Modify: `src/ui/DocumentController.cpp`, persistence capture/restore files and operation dialogs as required by completed contracts
- Create: `tests/test_part_correction_persistence.cpp`
- Create: `docs/part-correction/verification/PC-R01-FINAL-*.md`
- Modify: `docs/part-correction/STATUS.md`, `docs/ui-inspire/CURRENT.md`, `docs/PROJECT_STATUS.md`, `docs/QT_CAPABILITY_STATUS.md`

- [ ] Verify Save/Open and undo/redo for every completed producer.
- [ ] Verify no-op, Cancel, error, stale context, busy workspace and locked Result behavior.
- [ ] Run focused tests, serial CTest, exact executable/hash and runtime captures.
- [ ] Mark only fully evidenced functions `VERIFIED`; leave unresolved functions `OPEN`.
- [ ] Update capability/status evidence without changing approved/prepared bytes.
