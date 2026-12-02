# View Mismatch Closure R51 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans (or superpowers:subagent-driven-development when independent ownership is explicitly requested) to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Close the remaining Select / Display / View / Measure mismatches against the approved TubeKit references within the supported Qt scope, then freeze View before moving to the next function cluster.

**Architecture:** Keep the approved ribbon/panel shell and existing `MainWindowView`, `ViewTools`, `ViewPathScene`, `TubeViewerWidget`, and `DocumentController` boundaries. R51 adds a traceable mismatch ledger and only changes UI/workflow behavior, controlled fixture presentation, or supported producers that have a real contract and fixture. Manual Merge remains the producer for validated Pseudo references; OEM/native/Machine/hardware gaps remain explicit gates.

**Tech Stack:** C++20, Qt6 Widgets, OpenCascade (when `USE_OCCT=ON`), GoogleTest/CTest, PowerShell, Node.js review helpers, and the authorized Pillow/GDI TubeKit fallback.

---

## Task 1: Freeze R51 authority and create the mismatch ledger

**Files:**
- Create: `docs/reviews/qt-view/R51-MISMATCH-LEDGER.md`
- Create: `docs/reviews/qt-view/R51-SOURCE-MAP.json`
- Create: `debug_output/view-r51-intake/README.md`
- Reference: `docs/superpowers/specs/2026-11-15-view-mismatch-closure-design.md`
- Reference: `docs/reviews/qt-view/FUNCTION-MATRIX-R02.md`
- Reference: `docs/reviews/qt-manual-merge/R50-EVIDENCE.json`

- [ ] **Step 1: Record the immutable authority and current hashes**

  Copy the approved IDs, A13 binary hash, selected baseline hash, R50 evidence links, client size `1366x768`, DPR1, and the explicit exclusions into `R51-SOURCE-MAP.json`. Do not edit approved PNGs or R50 JSON.

- [ ] **Step 2: Classify every open item**

  Add stable IDs using the categories `UI`, `STATE`, `SCENE`, `PRODUCER`, `EXPORT`, and `NATIVE`. Each row must contain `source`, `manual_page`, `observed`, `expected`, `Qt_delta`, `acceptance_test`, and one status from `OBSERVED`, `MANUAL`, `INFERRED`, `APPROVED`, `OPEN`, `DEFERRED`, or `EXCLUDED`.

- [ ] **Step 3: Verify the ledger has no unowned mismatch**

  Run:

  ```powershell
  Get-ChildItem docs/reviews/qt-view/R51-MISMATCH-LEDGER.md,docs/reviews/qt-view/R51-SOURCE-MAP.json | Select-String -Pattern '^\s*(TODO|TBD|FIXME)\b'
  ```

  Expected: no matches. Every row must name either an implementation task or an explicit gate.

- [ ] **Step 4: Commit the docs-only checkpoint when Git is available**

  ```powershell
  git add docs/reviews/qt-view/R51-MISMATCH-LEDGER.md docs/reviews/qt-view/R51-SOURCE-MAP.json debug_output/view-r51-intake/README.md
  git commit -m "docs: define R51 View mismatch ledger"
  ```

  If Git is unavailable in the execution environment, preserve the same files and record the missing Git CLI in the checkpoint.

## Task 2: Collect manual and TubeKit evidence for each mismatch

**Files:**
- Create: `docs/ui-reference/tubekit/VIEW-R51-source/SOURCE-STUDY.md`
- Create: `docs/ui-reference/tubekit/VIEW-R51-source/OBSERVATIONS.json`
- Create: `debug_output/view-r51-tubekit/` PNGs and sidecars
- Modify: `docs/reviews/qt-view/R51-MISMATCH-LEDGER.md`
- Use: `tools/tubekit_desktop.py`, `tools/qt_desktop.py`, `tools/qa-view-r49-review.mjs`

- [ ] **Step 1: Inventory the exact TubeKit process/window**

  Run:

  ```powershell
  & 'C:\Users\admin\.agents\skills\inspire\.runtime\python\python.exe' tools/tubekit_desktop.py list
  ```

  Record the exact executable, PID, title, bounds, foreground owner, visibility and DPI in `OBSERVATIONS.json`. Reuse the user-owned TubeKit instance; do not launch a duplicate.

- [ ] **Step 2: Capture the native/manual states**

  For Select, Display, View, Measure, Similar, Section, Travel, Manual Merge and Export, capture a fresh baseline and one guarded after-frame per state. Use the documented GDI command:

  ```powershell
  & 'C:\Users\admin\.agents\skills\inspire\.runtime\python\python.exe' tools/tubekit_desktop.py capture --title "EmpowerTubekit" --out debug_output/view-r51-tubekit/<state>.png
  ```

  Open each returned PNG before using coordinates. Record whether the result is native observed, manual-only, context-only, or unavailable.

- [ ] **Step 3: Map evidence to contracts**

  Update `SOURCE-STUDY.md` and the ledger with the control label, trigger, input/unit, condition, result, cancel/error behavior, data effect and source page. Do not promote an inferred OEM algorithm to an approved requirement.

- [ ] **Step 4: Run the evidence policy checks**

  ```powershell
  & 'C:\Users\admin\.agents\skills\inspire\.runtime\python\python.exe' -m unittest discover -s tools/tests -p 'test_qt_desktop.py' -v
  ```

  Expected: all policy tests PASS; any native capture failure is recorded as `UNVERIFIED` and does not trigger retries beyond the recovery ladder.

## Task 3: Correct UI and workflow mismatches

**Files:**
- Modify: `src/ui/MainWindowView.cpp`
- Modify: `src/ui/MainWindowManualMerge.cpp`
- Modify: `src/ui/RibbonToolbar.cpp`
- Modify: `src/ui/RibbonToolbar.h`
- Modify: `src/ui/TubeViewerWidget.cpp`
- Modify: `src/ui/TubeViewerWidget.h`
- Test: `tests/test_view_tools_ui.cpp`
- Test: `tests/test_cam_viewer_ui.cpp`
- Test: `tests/test_manual_merge_ui.cpp`

- [ ] **Step 1: Add failing assertions for each confirmed UI delta**

  Extend the existing ordered-control tests rather than creating a parallel menu model. Use stable object names and explicit state checks, for example:

  ```cpp
  TEST(ViewToolsUi, R51ConfirmedStateUsesApprovedControlOrder) {
      MainWindow window;
      auto* ribbon = window.findChild<RibbonToolbar*>();
      ASSERT_NE(ribbon, nullptr);
      const auto actions = ribbon->displayAction()->menu()->actions();
      ASSERT_EQ(actions.size(), 14);
      EXPECT_EQ(actions.front()->objectName(), "display-rendering");
      EXPECT_EQ(actions.back()->objectName(), "display-language");
  }
  ```

  Replace the example IDs with the exact IDs recorded in the R51 ledger; do not assert cosmetic font metrics.

- [ ] **Step 2: Run the focused tests and confirm the new assertion fails before editing code**

  ```powershell
  ctest --test-dir out/build/windows-cam -C Debug --output-on-failure -R "ViewToolsUi|CamViewerUi|MergeUi"
  ```

  Expected: the new R51 test fails only for the recorded mismatch.

- [ ] **Step 3: Implement the smallest UI/workflow delta**

  Keep the existing `setupViewTools()`, `refreshViewTools()`, `setupManualMerge()`, `updateManualMerge()`, `setViewOverlay()`, and `setViewPreset()` ownership. Fix only the recorded label/order/visibility/guard or clipping delta. Use the existing context token and `manualMergeActive_` checks so stale, busy, locked, Cancel and no-op paths remain atomic.

- [ ] **Step 4: Run focused tests to green**

  ```powershell
  cmake --build out/build/windows-cam --config Debug --parallel 4
  ctest --test-dir out/build/windows-cam -C Debug --output-on-failure -R "ViewToolsUi|ViewCompletionUi|ViewPseudo|CamViewerUi|MergeUi"
  ```

  Expected: all selected tests PASS and no unrelated test is disabled.

- [ ] **Step 5: Re-capture the affected Qt states**

  Use the existing Qt workspace capture route at client `1366x768`, DPR1. Save new files under `debug_output/view-r51-qt/<state>/` and record executable hash, state, fixture and capture hash in `R51-EVIDENCE.json`.

## Task 4: Establish controlled scene/fixture parity

**Files:**
- Create: `tests/fixtures/view-r51/README.md`
- Create: `tests/fixtures/view-r51/SHA256.json`
- Modify: `tests/test_view_tools_ui.cpp`
- Modify: `tests/test_cam_viewer_ui.cpp`
- Modify: `src/ui/DocumentController.cpp` only if the recorded fixture load path lacks a supported API
- Modify: `src/ui/TubeViewerWidget.cpp` only if the recorded camera/units mismatch is a real Qt bug

- [ ] **Step 1: Identify whether the TubeKit fixture is reproducible**

  Compare the native source metadata and the Qt fixture: geometry source, units, axis convention, seam angle, camera preset, zoom, client rectangle and DPR. Record a reproducible source file under `tests/fixtures/view-r51/` only when it is legally and technically available in the project fixture set.

- [ ] **Step 2: Add a fixture identity regression**

  Add a test that asserts the fixture ID, normalized axis, expected profile dimensions and camera preset before rendering. A missing or stale cache must produce an unavailable scene with no partial overlay.

- [ ] **Step 3: Fix only measured transform/camera errors**

  Reuse `inspectViewPaths()`, `ViewPathScene::token`, `TubeViewerWidget::setViewPreset()`, `setViewOverlayData()` and `fitAll()`. Apply each transform once; do not change source geometry or selection state from a display toggle.

- [ ] **Step 4: Verify context classification**

  If the exact TubeKit geometry cannot be reproduced, mark the pair `CONTEXT_MISMATCH` in `R51-PAIRS.json` and keep regional control/workflow results separate from scene parity. Do not lower image tolerances or mask the scene.

## Task 5: Close supported producer and export gaps without inventing OEM behavior

**Files:**
- Modify: `src/ui/ViewTools.cpp`
- Modify: `src/ui/ViewTools.h`
- Modify: `src/ui/ViewPathScene.cpp`
- Modify: `src/ui/ViewPathScene.h`
- Modify: `src/ui/MainWindowManualMerge.cpp` only for confirmed export presentation deltas
- Test: `tests/test_view_tools_ui.cpp`
- Test: `tests/test_view_pseudo.cpp`
- Test: `tests/test_manual_merge_ui.cpp`
- Test: `tests/test_job_export_edges_ui.cpp`

- [ ] **Step 1: Add contract tests for supported producer behavior**

  Cover Similar seed cardinality, Section profile dimensions, Travel links from current committed entries, stale cache invalidation, and grouped-Result export rejection. Use actual `DocumentController` fixtures and `ViewInventory`, not injected selection colors or adjacent placements.

- [ ] **Step 2: Run producer tests before implementation changes**

  ```powershell
  ctest --test-dir out/build/windows-cam -C Debug --output-on-failure -R "ViewCompletion|ViewPathScene|ViewPseudo|JobExportUi"
  ```

  Expected: only the R51 ledger cases fail; existing R50 Manual Merge tests remain green.

- [ ] **Step 3: Implement the minimal supported producer delta**

  Preserve these boundaries:

  ```cpp
  std::set<std::string> querySimilarViewSelection(const ViewInventory&);
  EdgeChain3D viewSectionBoundary(const ViewInventory&);
  ViewPathScene inspectViewPaths(const DocumentController&, const ViewInventory&, std::size_t);
  ```

  Return an unavailable/empty result with an explicit reason for unsupported OEM geometry, stale tokens, missing path cache, or nonfinite data. Do not add a guessed TubeKit algorithm.

- [ ] **Step 4: Verify the grouped export boundary**

  Keep the current grouped-Result inline warning and no-write behavior unless a separate approved writer/consumer contract is added. Verify `ResultExportDialog` still opens for supported non-grouped scopes and never mutates the project on rejection.

- [ ] **Step 5: Run the focused producer/export suite**

  ```powershell
  cmake --build out/build/windows-cam --config Debug --parallel 4
  ctest --test-dir out/build/windows-cam -C Debug --output-on-failure -R "ViewCompletion|ViewPathScene|ViewPseudo|MergeUi|JobExportUi"
  ```

  Expected: all focused tests PASS with explicit reasons for excluded/OEM cases.

## Task 6: Build the R51 review package and perform visual QA

**Files:**
- Create: `docs/reviews/qt-view/R51-EVIDENCE.json`
- Create: `docs/reviews/qt-view/R51-PAIRS.json`
- Create: `docs/reviews/qt-view/R51-VERIFICATION.md`
- Create: `docs/reviews/qt-view/R51-REVIEW.html`
- Create: `tools/qa-view-r51-review.mjs`
- Create: `debug_output/view-r51-qa/`
- Reference: `docs/approved/TK-MERGE-014/MM-R02-P2/BASELINE.json`

- [ ] **Step 1: Build the final candidate and record its hash**

  ```powershell
  cmake -S . -B out/build/windows-cam -DBUILD_UI=ON -DBUILD_TESTS=ON -DUSE_OCCT=ON -DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r51
  cmake --build out/build/windows-cam --config Debug --parallel 4
  Get-FileHash -Algorithm SHA256 out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r51.exe
  ```

  Copy the exact R51 hash into every R51 evidence file. Do not associate new captures with A13 after source changes.

- [ ] **Step 2: Run the complete verification suite**

  ```powershell
  ctest --test-dir out/build/windows-cam -C Debug --output-on-failure
  node tools/qa-view-r51-review.mjs
  ```

  Expected: all CTest tests pass; the review helper reports zero link/state/hash errors. The helper must validate every R51 pair, all 35 top-level entries, MM-01…06 references, and explicit OPEN/CONTEXT_MISMATCH classifications.

- [ ] **Step 3: Open representative actual/target images**

  Open the exact selected baseline PNG beside each affected Qt PNG at native size. Inspect shell, control placement, state meaning, clipping, camera/fixture context and warning text. Record findings in `R51-VERIFICATION.md`; visual inspection is required even when hashes and tests pass.

- [ ] **Step 4: Run the authorized desktop workflow**

  Reuse the exact TubeKit PID for source evidence and launch only the agent-created R51 Qt executable when needed. Verify one real supported path for View/Pseudo/Measure plus the affected mismatch states using fresh GDI captures. Close the agent-created Qt process normally and verify it is absent; retain the user TubeKit process.

## Task 7: Freeze View and update project checkpoints

**Files:**
- Modify: `docs/ui-inspire/CURRENT.md`
- Modify: `docs/PROJECT_STATUS.md`
- Modify: `docs/QT_CAPABILITY_STATUS.md`
- Modify: `docs/reviews/qt-view/R51-VERIFICATION.md`

- [ ] **Step 1: Apply the closure gate**

  Mark View supported scope `PASS` only when UI/workflow, behavior, baseline integrity, controlled fixture evidence and supported producer tests all pass. Keep native/OEM/Machine/hardware, Auto Merge, optional layer override and Part correction as explicit `OPEN` or `EXCLUDED` items.

- [ ] **Step 2: Synchronize status and cursor**

  Record final executable/hash, build and CTest counts, pair count, viewport/DPR, process cleanup, GDI/native transport status, remaining OPEN items and the next function cluster. State whether the update included a new app/test run or documentation only.

- [ ] **Step 3: Verify status consistency**

  ```powershell
  rg -n -i "R51|View mismatch|CONTEXT_MISMATCH|OPEN|EXCLUDED|Part correction" docs/ui-inspire/CURRENT.md docs/PROJECT_STATUS.md docs/QT_CAPABILITY_STATUS.md docs/reviews/qt-view/R51-VERIFICATION.md
  ```

  Expected: the newest R51 checkpoint is authoritative, prior R49/R50 sections remain historical, and no current section says that the same supported scope is both verified and pending.

## Final verification checklist

- [ ] R51 source map and mismatch ledger are complete and placeholder-free.
- [ ] Manual/TubeKit evidence was opened and recorded with exact process/window context.
- [ ] UI/workflow deltas have focused tests and final-binary captures.
- [ ] Scene pairs use the same fixture/context or explicitly remain `CONTEXT_MISMATCH`.
- [ ] Supported producer/export tests pass with explicit unsupported reasons.
- [ ] All-target build, serial CTest, review helper, baseline hashes and process cleanup pass.
- [ ] CURRENT/status/capability files agree before the next function cluster starts.
