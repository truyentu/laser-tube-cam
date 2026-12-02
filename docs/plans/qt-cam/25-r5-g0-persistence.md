# R5 G0 Persistence/Output Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: use `executing-plans` inline with TDD; no agents, worktrees, commits, approved-package edits, or destructive cleanup.

**Goal:** establish a reviewed, machine-neutral persistence contract and then implement validated project Save/Open plus a guarded job-output boundary without enabling production output before the normal/arc producer gate is closed.

**Architecture:** keep persisted authoring state separate from transient Qt workspace state and runtime geometry caches. Use a two-kind `.ltcp` envelope (`cam-project` for editable projects, `cam-job` for read-only ordered output), a headless codec/validator layer, and an atomic Qt file adapter. Production export remains disabled until the existing G4 normal/arc/units decision and producer tests pass.

**Tech Stack:** C++20/MSVC 2022, GoogleTest, existing Qt 6.8 Widgets/Core, existing OCCT build, nlohmann/json 3.12.0 only when an offline pinned dependency is available, Pillow/GDI for scoped desktop QA.

**Authority and limits:** selected UI baselines remain the registry authority; R41 Reports is complete for its bounded scope. User has approved G0 in `docs/decisions/2026-11-13-qt-r5-g0-persistence.md`; G3/G4 remain separate. Do not write a production `.ltcp`, G-code, machine coordinates, or hardware command from a fixture-only path.

**Checkpoint 2026-11-14 02:21 +07:00:** R43 closes **G3 for supported runtime
sources** via [Plan26](26-g3-runtime-reconstruction.md) and
[R43 review](../../reviews/qt-g3-reconstruction/REVIEW.md). T01–T05/project are
GREEN in that matrix; T06 remains PARTIAL (detached review only). T07/T08 bounded
QA/checkpoint complete. Full CTest422/422, helper54/54, baseline11/11 PASS. R42 File
desktop evidence retains its original hash; R43 adds mixed-source fresh/stale
Save/restart/Open and explicit unsupported-recipe rejection. Unsupported geometry
remains unavailable; **full R5/G4 OPEN**, production output disabled. No new user
implementation acceptance.

## Latest output follow-up — Plan27 R44, 2026-11-14

The historical R43 checkpoint above is superseded for supported job output by
[G4 T11–T12 final review](../../reviews/qt-g4-job/REVIEW.md). T04 job provenance/
identity/order/producer validation and T06 actual consumer/capability/output are
now verified in the required supported matrix. Normal/arc/units producer gates
are typed per-job; the original legacy/experimental guard remains fenced.
Final R44 SHA2566E1ED6D98838CB7290AC5FB34F19553BF8E3728EF3F4E667FC571CDA0DAF9869.
Project Save remains distinct from job Export; native Cancel/overwrite Cancel,
atomic/read-back/consumer and dirty/context guards verified. User implementation
acceptance pending; unsupported sources/downstream Machine and the remaining
capability ledger gaps keep full R5/product acceptance OPEN.

## Milestones and exit gates

| Milestone | Tasks | Exit gate |
| --- | --- | --- |
| M1 Preflight/reconcile | T01 | exact source/decision/dependency inventory, no code mutation |
| M2 G0 contract | T02 | reviewable G0 decision with explicit open questions; user/technical approval recorded before codec implementation |
| M3 Authoring foundation | T03 | stable IDs, persisted project state, dirty/generation semantics with RED→GREEN core tests |
| M4 Codec/atomic persistence | T04–T05 | strict project round-trip and failure-preserving Save/Open; output still capability-guarded |
| M5 Qt/output boundary | T06–T07 | Qt File workflow and read-only job preview bound to authoritative state; production export remains disabled if G4 is open |
| M6 Final QA | T08 | final hash, tests, actual Qt capture, process cleanup, CURRENT/status update |

## T01 — Preflight and coverage reconciliation

**Files:** create `docs/reviews/qt-r5-persistence/PREFLIGHT.md` and `docs/reviews/qt-r5-persistence/G0-INPUTS.json`; modify `docs/ui-inspire/CURRENT.md`, `docs/PROJECT_STATUS.md`, and `docs/QT_CAPABILITY_STATUS.md` only for the new checkpoint.

- [x] Pin current R41 executable/hash, selected 11 baseline manifests, ADR-002/003, engineering spec, Plans 01/02/03/04, current `LayerProject`/`TubeDocument` seams, and existing session snapshot behavior.
- [x] Inventory `src/io`, nlohmann/json, RapidJSON, Qt `QSaveFile`, asset fixtures, CMake presets, and exact build/test paths. If nlohmann 3.12.0 is absent, record `DEPENDENCY_OPEN`; do not substitute RapidJSON or download/install in this task.
- [x] Reconcile each R5 requirement to an existing implementation, missing seam, or explicit gate: project model, dirty marker, generation fence, asset portability, stale project restore, current/checked/all job scope, atomic write, normal/arc producer, UI availability.
- [x] Run read-only baseline integrity and current test discovery; preserve counts as preflight evidence, not new implementation acceptance.

## T02 — G0 engineering contract

**Files:** create `docs/reviews/qt-r5-persistence/G0-DRAFT.md` and `docs/decisions/2026-11-13-qt-r5-g0-persistence.md`; do not edit frozen ADRs or approved packages.

- [x] Define the exact envelope: `formatVersion: "2.0"`, `kind: "cam-project" | "cam-job"`, explicit units (`mm`, `deg`, `mm/min`, `ms`, `W` only where the producer proves W), required fields, size/depth limits, and rejection of unknown required capabilities.
- [x] Define persisted authoring ownership: stable PartId/ContourRef/LayerId, profile/source recipe, demand, layer/Craft intent, result stamps, placements, repeats, locks, order, stale reasons, and embedded imported asset bytes/hash. Exclude QObject, HWND, shapeHandle, absolute-path authority, current checkbox/selection, playback, camera, G-code and machine axes.
- [x] Define job export scope (`Current`, `Checked`, `All`) and exact stale/empty/no-current/no-checked behavior. Job payload is read-only and part-local; placement offset is applied exactly once by the consumer.
- [x] Resolve the G4 blocker explicitly: current `CLPoint` is linear sampled `x/a` with no normal/arc representation. Production validation must return `RequiredCapabilityMissing` until A2/A4 representation, units/frames, arc sweep/seam preservation, and lossless tests are accepted.
- [x] Record the decision as `APPROVED` after the user explicitly accepted the contract; no codec or production export code may claim G4 closed before its separate producer gate changes.

## T03 — Core authoring foundation (TDD)

**Files:** create `src/core/cam_ids.h`, `src/core/document_state.h/.cpp`, `src/core/cam_project.h`, `tests/test_cam_project.cpp`, `tests/test_document_state.cpp`; modify core/test CMake registration only.

- [x] Added observed RED→GREEN identity/state, validated transaction and actual max-counter tests. Historical original 9 tests still have no original RED receipt; no retroactive claim is made. See `AUTHORING-CODEC-RESULTS.md`.
- [x] Completed value-only source/asset/import recipe, length/wall/end recipe, layer/Craft, stock/repeats/placements/stamps/qualified-order records and validation. Qt widgets remain untouched.
- [x] Validated atomic content replacement, no-op/stale token handling, New/Open validation and checked exhaustion; mutable project access removed.
- [x] Run focused core tests and the existing core suite; record exact counts and any dependency blocker before proceeding.

## T04 — Headless project codec (conditional on accepted G0 and pinned dependency)

**Current gate:** G0 is approved and the user-authorized dependency is now pinned
offline at `third_party/nlohmann/include/nlohmann/json.hpp` (`v3.12.0`). See
`docs/reviews/qt-r5-persistence/DEPENDENCY.md`. Do not substitute RapidJSON.
T03 is GREEN and the **editable project codec subgate is GREEN** per
`docs/reviews/qt-r5-persistence/AUTHORING-CODEC-RESULTS.md`. Focused R5 55/55,
full core 226/226 and baseline integrity 11/11 PASS. T04's experimental job
transport remains incomplete for full job provenance/validation; that part stays
OPEN for T06/G4. Project-codec GREEN permits T05 project integration; it does not
close disk persistence or authorize production output.

**Files:** create `src/io/CMakeLists.txt`, `src/io/LtcpFormat.h`, `src/io/Base64.h/.cpp`, `src/io/LtcpValidation.h/.cpp`, `src/io/LtcpWriter.h/.cpp`, `src/io/LtcpReader.h/.cpp`, `tests/test_ltcp.cpp`, and deterministic fixtures under `tests/fixtures/ltcp/`.

- [x] Project coverage is GREEN for version/kind, duplicate keys/IDs, strict numeric/boolean types, SAX collection/depth/aggregate limits, dangling references, stale retention, asset hash and kind separation. New observed RED receipts are listed in the results; original bootstrap history is preserved.
- [x] Add the vendored nlohmann 3.12.0 target with configure-time digest and compile-time version checks. Production output remains disabled.
- [x] Editable project parse/validate/read/write is GREEN, core headers remain JSON-free, extensions are retained, unknown required capabilities are rejected. Minimal approved G0 empty envelope and neutral resume fallback are covered.
- [x] Project authoring round-trips five profiles / four Craft operations / STEP-DXF assets / placements-stamps-order; runtime handles and machine outputs are absent. `cam-job` remains explicitly experimental, not production acceptance.
- [x] Complete job provenance/identity/order/producer validation together with T06. Do not treat the existing flat linear fixture record as a complete accepted job format.

## T05 — Atomic store and controller transaction

**Files:** create `src/io/IAtomicFileStore.h`, `tests/test_atomic_store.cpp`; modify `src/ui/DocumentController.*`, `src/ui/ProjectSessionFlow.*`, and UI CMake/tests after the T04 **project** codec is green (now met). Full job validation remains separately gated in T06/G4.

- [x] Observed RED→GREEN tests for atomic short write/commit failure, headless invalid/missing-asset read, Save failure, snapshot mismatch and late generation/revision completion. Atomic store 7/7 and project-file transaction 7/7 PASS; see `T05-STORE-RESULTS.md`.
- [x] Implemented injected atomic store and isolated Qt `QSaveFile` adapter with direct-write fallback disabled; headless Save acknowledges its exact generation/revision only after complete write and commit.
- [x] Connect controller authoring/source/stamp ownership to this transaction; application-boundary Cancel/pending-destination and failure-preserving Save/Open tests pass. LayerProject remains the single runtime clock and exact-token disk acknowledgment is bound to it.
- [x] Open validates/reconstructs the full supported candidate before replacement; failed or canceled Open preserves live data. Failed/Cancel Save explicitly cancels the pending destination as approved; it cannot execute later.
- [x] Keep session `.review.json` behavior separate from real `.ltcp`; retention cannot acknowledge disk Save.
- [x] Extend reconstruction to verified sharp Square/Rectangle, real through holes, embedded hollow Round STEP/options/thickness and transformed/tiled DXF. R43 real Save/restart/Open plus failure/stale evidence closes supported-runtime G3. Unsupported geometry remains explicit; see Plan26 matrix, not codec vocabulary.

## T06 — Job preview and guarded output boundary

**Files:** modify `src/ui/dialogs/ResultExportDialog.*`, `src/ui/MainWindow.*`, `src/core/result_workflow.*`; create `tests/test_job_export.cpp`.

- [x] RED→GREEN Current/Checked/All independence, empty/stale/missing provenance rejection, detached placement/order/repeats and no mutation/dirty reset: JobExport6/6 PASS.
- [x] Complete actual path-consumer offset-once accounting; metadata retention is not consumer acceptance.
- [x] Bind the approved export-preview controls to a detached review DTO; keep the G4 missing-capability notice, no production writer.
- [x] Add explicit capability status for normal/arc/units/producer availability. A green codec fixture test is not production output acceptance.

Current status is a permanent `RequiredCapabilityMissing` production fence and
review notice. Accepted individual producers/full cam-job transport remain OPEN;
see [T06 results](../../reviews/qt-r5-persistence/T06-RESULTS.md).

## T07 — Visual/workflow verification

**Files:** `tools/capture-qt-workspace.py`, `tools/qt_desktop.py`, `docs/reviews/qt-r5-persistence/`.

- [x] Exact R42, client1366×768/DPR1, real Circle/manual/length-Nest;12pairs opened against exact B06/Reports references and B07 shell authority. Regional controls/layout verified within declared G0 deltas; full-workspace CONTEXT_MISMATCH and fonts/icons ACCEPTED_COSMETIC remain separate.
- [x] Exact-app Pillow/GDI:24actualPNGs inspected; live Save/Open/Cancel and pending-New cancellation. Agent PIDs15420/23912 closed and exit verified; user TubeKit19852 untouched. Native capture UNVERIFIED after bounded recovery.

## T08 — Final checkpoint

- [x] Focused tests, full CTest408/408, helper53/53, baseline11/11, exact executable hash and inspected actual/reference pairs recorded in R42 review/evidence.
- [x] CURRENT/status/capability and R5 review updated with behavior/baseline/regional visual/engine/native boundaries separated.
- [x] G0/dependency resolved; G3 supported-runtime closure is evidenced by R43. Unsupported geometry and G4 producer/consumer gaps remain explicit; production output disabled, full R5 OPEN.
