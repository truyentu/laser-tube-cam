# View Pseudo/Merge Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Implement a validated Result-owned manual Merge producer and wire its qualified internal cutoff metadata into View Select/Advanced Pseudo queries, strict LTCP Save/Open, and grouped export rejection while preserving existing View behavior.

**Architecture:** Merge metadata lives on `LayerResult` and the persisted `CamResult`, never on source contours or layer colors. A detached draft is prepared from one fresh Result and committed atomically against a generation/revision token; View derives Pseudo identities only from validated groups. Persistence uses the existing strict shared authoring codec and rejects malformed grouped references; existing ungrouped projects remain compatible.

**Tech Stack:** C++20, GoogleTest, Qt6 Widgets, existing LTCP nlohmann::json codec, existing `DocumentController` snapshot/context guards.

---

### Task 1: Add RED core model and producer tests

**Files:**
- Modify: `tests/test_result.cpp`
- Modify: `tests/CMakeLists.txt` only if a new test source is needed (prefer the existing `core_tests` target).

- [ ] **Step 1: Write failing tests for the required producer contract**

Add tests that construct a small `LayerProject` with two or three compatible placements and assert:

1. A contiguous, fresh, unlocked Result with closed cutoff bindings yields one merge group, ordered member placement IDs, and two qualified internal cutoff references.
2. The outer start/end cutoffs are not classified as Pseudo.
3. A noncontiguous selection, an already merged member, an angled/ambiguous source, a stale Result, and a locked Result fail atomically and leave the project byte/value state unchanged.
4. The detached prepare/commit API rejects a changed generation or content revision without mutating the project.
5. Undo/Redo can restore the exact pre-merge and post-merge snapshots through the controller history seam introduced in Task 4.

Use real project values and `EXPECT_EQ` on complete `LayerProject` snapshots; do not mock the producer.

- [ ] **Step 2: Run the focused test binary and verify RED**

Run:
```powershell
cmake --build out/build/windows-cam --config Debug --target core_tests
ctest --test-dir out/build/windows-cam -C Debug -R "Result" --output-on-failure
```
Expected: compilation/test failure because merge types and producer APIs do not yet exist.

---

### Task 2: Implement Result-owned Merge metadata and atomic producer

**Files:**
- Modify: `src/core/project_layers.h`
- Modify: `src/core/cam_result.h`
- Modify: `src/core/result_workflow.h`
- Modify: `src/core/result_workflow.cpp`
- Modify: `src/core/cam_project.cpp`

- [ ] **Step 1: Add explicit metadata types**

Define in `project_layers.h`:

```cpp
struct ResultMergeSourceStamp {
  std::string partId;
  std::uint64_t topologyEpoch = 1, craftRevision = 0;
  bool operator==(const ResultMergeSourceStamp &) const = default;
};
struct ResultMergeBoundaryRef {
  std::string placementId;
  ContourRef contour;
  bool operator==(const ResultMergeBoundaryRef &) const = default;
};
struct ResultMergeGroup {
  std::string id;
  std::vector<std::string> placementIds;
  std::vector<ResultMergeBoundaryRef> internalCutoffs;
  std::vector<ResultMergeSourceStamp> sourceStamps;
  std::uint64_t layerRevision = 0;
  bool operator==(const ResultMergeGroup &) const = default;
};
```

Add `std::vector<ResultMergeGroup> mergeGroups` to `LayerResult` and `CamResult`. Keep the source `LayerBinding::kind` as Cutoff/Hole/Mark; Pseudo is Result-only.

- [ ] **Step 2: Add detached draft/token APIs**

Add:

```cpp
struct MergeToken {
  std::uint64_t generation = 0, revision = 0;
  std::string resultId;
  bool operator==(const MergeToken &) const = default;
};
struct MergeDraft {
  MergeToken token;
  ResultMergeGroup group;
};
std::optional<MergeDraft> prepareManualMerge(
    const LayerProject &, const std::string &resultId,
    const std::vector<std::string> &placementIds,
    std::string *error = nullptr);
bool commitManualMerge(LayerProject &, const MergeDraft &, std::string *error = nullptr);
bool validateMergeGroups(const LayerProject &, const LayerResult &, std::string *error = nullptr);
```

The producer must require one current Result, not busy/locked/stale; at least two distinct placement IDs in current stock order; a contiguous range; no placement already in any group; compatible section keys and fresh placement/source identities; and exactly two closed cutoff contours per source placement, with the preceding end and following start used as the explicit internal pair. It must preserve placement gaps and contour identities, build a detached candidate, publish all metadata in one assignment only after token equality, increment `contentRevision` exactly once on success, and reject no-op/late/invalid requests without changing it.

- [ ] **Step 3: Extend project validation**

In `validateCamProject`, validate group IDs, unique membership, contiguous order, same Result ownership, source stamps, qualified cutoff refs, no outer cutoff refs, and one-to-one internal boundary pairs. Reject duplicate/cross-Result/missing/non-cutoff/non-closed references with the existing typed `CamProjectError` categories.

- [ ] **Step 4: Run the focused RED tests and verify GREEN**

Run the same core test command from Task 1. Expected: all new producer/validation tests pass and existing Result tests remain green.

---

### Task 3: Extend strict LTCP Save/Open and grouped export boundary

**Files:**
- Modify: `src/io/LtcpAuthoring.cpp`
- Modify: `src/io/LtcpReader.cpp`
- Modify: `src/io/LtcpValidation.cpp`
- Modify: `src/io/LtcpWriter.cpp` only if the project payload needs an explicit capability marker.
- Modify: `tests/test_ltcp.cpp`
- Modify: `tests/test_job_export.cpp` or `tests/test_job_export_edges_ui.cpp` for grouped rejection.

- [ ] **Step 1: Add RED codec tests**

Add a round-trip test containing a positive merge group and assert exact equality after `encodeProject`/`decodeProject`. Add malformed fixtures for missing fields, duplicate member IDs, cross-Result refs, unresolved cutoff refs, and unsupported required Merge capability; each must throw the expected strict error and leave no partial document.

Add a grouped-result export test that expects the existing unsupported-capability error, and an ungrouped regression test that still exports/validates as before.

- [ ] **Step 2: Run codec tests to verify RED**

Run:
```powershell
cmake --build out/build/windows-cam --config Debug --target core_tests
ctest --test-dir out/build/windows-cam -C Debug -R "Ltcp|Job" --output-on-failure
```
Expected: new tests fail because Merge fields are not encoded/decoded and export does not reject grouped Results.

- [ ] **Step 3: Implement shared strict fields and validation**

Add the new structs to the shared `FIELDS` list and make Reader required-field dispatch accept the new group fields for current formatVersion 2.0. Keep old files valid by treating an absent `mergeGroups` field as an empty vector only where the existing project Result reader already supports backwards-compatible optional data; malformed present data remains a hard error. Validate every reference before returning the decoded document.

Add a pre-export guard in the machine-neutral result/job boundary: if any selected Result has non-empty `mergeGroups`, return the existing unsupported-capability error; do not emit a motion path or silently drop metadata.

- [ ] **Step 4: Run codec/export tests and verify GREEN**

Run the commands from Step 2 and inspect the full output for zero failures.

---

### Task 4: Add DocumentController atomic command and history integration

**Files:**
- Modify: `src/ui/DocumentController.h`
- Modify: `src/ui/DocumentController.cpp`
- Modify: `src/ui/PortableProjectCapture.cpp`
- Modify: `src/ui/PortableProjectRestore.cpp`
- Modify: `tests/test_view_tools_ui.cpp` or add `tests/test_view_pseudo_ui.cpp` to `tests/CMakeLists.txt`.

- [ ] **Step 1: Write RED controller tests**

Test a real two-placement Controller document: `prepareManualMerge` returns a current generation/revision token; `commitManualMerge` marks the project dirty, increments revision once, emits normal layer/document signals, and exposes the group; changing demand/source revision or locking the Result rejects without mutation; a stale draft is rejected; controller Undo/Redo restores exact merge metadata and View selection context in one operation.

- [ ] **Step 2: Run the focused UI test to verify RED**

Run:
```powershell
cmake --build out/build/windows-cam --config Debug --target layer_ui_tests
ctest --test-dir out/build/windows-cam -C Debug -R "ViewPseudo|Result" --output-on-failure
```
Expected: failure because controller APIs/history are absent.

- [ ] **Step 3: Implement the controller seam**

Expose `prepareManualMerge`, `commitManualMerge`, `undo`, and `redo` on `DocumentController`. Reuse the existing `DocumentSnapshot` value copy for one-operation history entries; never serialize a transient Qt selection or geometry cache. On successful merge, recapture affected Result inputs, invalidate dependent result/presentation caches, call `setDirty(true)`, and emit `layersChanged`/`documentChanged`. Reject when generating, playback-busy, locked, stale, or context token changed.

- [ ] **Step 4: Run focused UI tests and verify GREEN**

Run the command from Step 2 and inspect all new and existing tests.

---

### Task 5: Wire Select/Advanced Pseudo consumers from validated groups

**Files:**
- Modify: `src/ui/ViewTools.h`
- Modify: `src/ui/ViewTools.cpp`
- Modify: `src/ui/MainWindowView.cpp`
- Modify: `tests/test_view_tools_ui.cpp`

- [ ] **Step 1: Write RED consumer tests**

Add tests covering: Result context with a valid two-member group exposes exactly the two qualified internal cutoff keys as `pseudo=true`; outer Cutoff remains ordinary; Select Pseudo replaces selection with exactly those keys and a valid empty result clears selection; Advanced Type OR accepts Pseudo together with Cutoff/Hole, Layer OR, range filters, Keep union, Clear replacement, and Cancel/context-stale preservation; source/Part context exposes no Pseudo keys; malformed/stale group metadata makes View unavailable or preserves the previous selection and never creates a group or changes project bytes/revisions.

- [ ] **Step 2: Run the focused UI test to verify RED**

Run:
```powershell
cmake --build out/build/windows-cam --config Debug --target layer_ui_tests
ctest --test-dir out/build/windows-cam -C Debug -R "ViewToolsUi|ViewCompletionUi" --output-on-failure
```
Expected: failure because ViewInventory has no Pseudo identity/filter path and the toolbar action is disabled.

- [ ] **Step 3: Implement consumer-only classification**

Extend `ViewContour` with `bool pseudo` and use a dedicated pseudo filter flag in `ViewFilter`; keep `ContourKind` unchanged for source bindings. In Result context, derive pseudo entries only from `validateMergeGroups` output and the referenced placement/contour geometry. Keep ordinary Cutoff and Pseudo disjoint for Type filters; All includes both. Update `MainWindowView.cpp` so Select Pseudo is enabled only when the current Result has validated pseudo refs, and update `AdvancedSelectionDialog` so its Pseudo checkbox participates in preview and commit.

- [ ] **Step 4: Run focused UI tests and verify GREEN**

Run the command from Step 2 and inspect the full output.

---

### Task 6: Prepare the Manual Merge UI review boundary without changing the approved shell

**Files:**
- Create: `docs/reviews/qt-view/MANUAL-MERGE-R01-source-study.md`
- Create: `docs/reviews/qt-view/MANUAL-MERGE-R01-review.md`
- Create: `docs/reviews/qt-view/MANUAL-MERGE-R01-review.html`
- Do not modify approved packages under `docs/approved/`.

- [ ] **Step 1: Record source/manual facts**

Use the existing TubeKit source study/manual pages 66–71 and the observed native Auto Merge help. Record OBSERVED, MANUAL, INFERRED, PROPOSED, APPROVED, and OPEN separately. Define the narrow target as a contiguous Manual Merge authoring entry for the current Result; explicitly exclude Auto Merge strategies, hardware, and machine output.

- [ ] **Step 2: Produce a reviewable target**

Reuse the selected View shell, result context, button groups, placement order, dialog state rules, and existing error/Cancel conventions. Include normal, invalid, stale, locked, and no-op states. Do not insert the new dialog into Qt until this package is reviewed under UI-FIDELITY.

---

### Task 7: Full verification and checkpoint

**Files:**
- Modify: `docs/PROJECT_STATUS.md`
- Modify: `docs/QT_CAPABILITY_STATUS.md`
- Modify: `docs/ui-inspire/CURRENT.md`
- Modify: `docs/plans/qt-cam/30-view-completeness.md`
- Create: `docs/reviews/qt-view/R49-EVIDENCE.json`
- Create: `docs/reviews/qt-view/R49-REVIEW.md`

- [ ] **Step 1: Run the full build and serial test suite**

Run:
```powershell
cmake --build out/build/windows-cam --config Debug --target ALL_BUILD
ctest --test-dir out/build/windows-cam -C Debug --output-on-failure -j1
```
Record exact exit code, test count, and failures.

- [ ] **Step 2: Run exact executable/live checks**

Run the newly built executable with the authorized exact-app GDI fallback only if needed. Reuse user-owned TubeKit PID 19852 and do not touch it. Capture the final Qt binary hash, viewport/DPR, state fixture, screenshots, and selection/Advanced evidence. Do not claim native Computer Use parity after the known @oai/sky failure.

- [ ] **Step 3: Update status and report remaining boundaries**

Mark only verified producer/consumer/persistence/export items as complete. Keep Manual Merge UI implementation, Auto Merge, downstream machine semantics, native transport, OEM/full-workspace parity, and Part Correction explicitly OPEN/deferred until their own evidence exists.
