# Part correction R01 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [x]`) syntax for tracking.

**Goal:** Add the TubeKit-matched Part correction menus, destination surfaces and a shared PC-14 transaction boundary to LaserTubeCam while keeping unavailable geometry/collision producers explicitly gated.

**Architecture:** `PartCorrectionFlow` owns the active operation, staged fields and a captured `LayerToken` context. `DocumentController` remains the only atomic commit boundary and accepts a producer-prepared `TubeDocument` candidate; the current build registers no geometry/collision producer, so unsupported Confirm actions remain disabled with reasons. `RibbonToolbar` exposes exact Section/Curve/Collision action maps and `MainWindow` wires destination dialogs and selection modes.

**Tech Stack:** C++20, Qt6 Widgets, GoogleTest, existing `DocumentController`, `LayerProject`, `TubeViewerWidget`, CMake/CTest, Windows Debug build `out/build/windows-cam`.

---

### Task 1: Define Part correction flow and PC-14 commit boundary

**Files:**
- Create: `src/ui/PartCorrectionFlow.h`
- Create: `src/ui/PartCorrectionFlow.cpp`
- Modify: `src/ui/DocumentController.h` (public context/candidate commit API)
- Modify: `src/ui/DocumentController.cpp` (atomic candidate commit)
- Modify: `src/ui/CMakeLists.txt`
- Test: `tests/test_part_correction_flow.cpp`
- Modify: `tests/CMakeLists.txt`

- [x] **Step 1: Write the failing transaction tests**

Add tests with these exact behaviors:

```cpp
TEST(PartCorrectionFlow, CapturesPartContextAndReportsUnavailableProducer) {
  DocumentController controller; QString error;
  ASSERT_TRUE(controller.createCircle(50, 200, 2, &error));
  PartCorrectionFlow flow(controller);
  ASSERT_TRUE(flow.begin(PartCorrectionOperation::DrawText, &error));
  EXPECT_EQ(flow.context().partId, controller.layerWorkspace().partId);
  EXPECT_FALSE(flow.availability().enabled);
  EXPECT_NE(flow.availability().reason.indexOf("surface"), -1);
  EXPECT_FALSE(flow.commit(&error));
  EXPECT_NE(error.indexOf("unavailable"), -1);
}

TEST(PartCorrectionCommit, RejectsStaleContextWithoutMutation) {
  DocumentController controller; QString error;
  ASSERT_TRUE(controller.createCircle(50, 200, 2, &error));
  const auto context = controller.capturePartCorrectionContext();
  auto candidate = controller.doc();
  candidate.layerProject.contentRevision = context.revision;
  controller.markDirty();
  const auto before = controller.captureProject().project;
  EXPECT_FALSE(controller.commitPartCorrection(context, std::move(candidate), {context.partId}, &error));
  EXPECT_NE(error.indexOf("Context changed"), -1);
  EXPECT_EQ(controller.captureProject().project, before);
}

TEST(PartCorrectionCommit, ChangedCandidateInvalidatesAffectedResultsOnce) {
  DocumentController controller; QString error;
  ASSERT_TRUE(controller.createCircle(50, 200, 2, &error));
  ASSERT_TRUE(controller.autoNest(NestScope::All, {}, 6000, 2, 0, &error));
  const auto context = controller.capturePartCorrectionContext();
  auto candidate = controller.doc();
  candidate.features.features.front().enabled = !candidate.features.features.front().enabled;
  EXPECT_TRUE(controller.commitPartCorrection(context, std::move(candidate), {context.partId}, &error));
  EXPECT_EQ(controller.layerProject().contentRevision, context.revision + 1);
  EXPECT_TRUE(controller.layerProject().results.front().stale.contains("PartCorrectionChanged"));
  EXPECT_TRUE(controller.layerPreviewBlocked());
}
```

- [x] **Step 2: Run the new tests and verify the expected RED state**

Run:

```powershell
cmake --build out/build/windows-cam --config Debug --target layer_ui_tests
ctest --test-dir out/build/windows-cam -C Debug -R "PartCorrection" --output-on-failure
```

Expected: compile/test failure because the flow/context/commit APIs do not yet exist.

- [x] **Step 3: Add typed operation/context/result declarations**

Define in `PartCorrectionFlow.h`:

```cpp
enum class PartCorrectionOperation { RCornerAdjust, Mirror, RotateSection, ReRotate,
  DrawText, WrappingLine, CurveSegment, MergeConnectingLine, BreakCurve,
  SplitLongHole, ReplaceAsLine, QuickSpecialToolpath, AutoAntiCollision,
  ManualContourVector };
struct PartCorrectionContext { LayerToken token; std::uint64_t generation=0, revision=0,
  epoch=0; std::string partId; bool resultContext=false; };
struct PartCorrectionAvailability { bool enabled=false; QString reason; };
```

Expose on `DocumentController`:

```cpp
PartCorrectionContext capturePartCorrectionContext() const;
bool commitPartCorrection(const PartCorrectionContext&, TubeDocument candidate,
                          const std::set<std::string>& affectedParts,
                          QString* error=nullptr);
```

- [x] **Step 4: Implement the minimal PC-14 guard and commit**

`capturePartCorrectionContext()` captures the current `LayerToken`, generation,
revision, source part id/epoch and result-context flag. `commitPartCorrection`
must reject busy/result context, missing source, token/generation/revision/epoch
mismatch, revision exhaustion and any locked Result whose `partIds` intersects
`affectedParts`. For a changed candidate it sets one new content revision,
marks affected Results with `PartCorrectionChanged`, erases affected `camCache`
entries, invalidates from `PipelineStage::Toolpath`, calls `setDirty(true)` and
emits `featuresChanged`, `layersChanged`, `documentChanged` and
`camPresentationChanged`. A candidate with no effective change returns true and
does not mutate revisions or caches.

`PartCorrectionFlow::begin()` captures context and reports capability reasons:
surface mapper for text/wrapping, topology producer for curve operations,
long-hole producer, special-toolpath producer, head-envelope solver for
collision operations, and the currently unavailable radius/mirror/rotation
producer. `commit()` returns the capability reason without mutating the document.

- [x] **Step 5: Run the focused tests and verify GREEN**

Run the same build and `ctest -R "PartCorrection"`; all new tests must pass and
the existing layer UI test binary must still link.

- [x] **Step 6: Refactor only after green**

Keep the flow independent from widget classes and keep the controller mutation
in one method. Do not add producer stubs that claim geometry/collision success.

### Task 2: Add exact Ribbon menu/action maps

**Files:**
- Modify: `src/ui/RibbonToolbar.cpp`
- Modify: `src/ui/RibbonToolbar.h` only if a menu accessor is required
- Test: `tests/test_part_correction_ui.cpp`
- Modify: `tests/CMakeLists.txt`

- [x] **Step 1: Write the failing action-map test**

```cpp
TEST(PartCorrectionUi, MenusExposeTubeKitEntriesAndUnavailableTooltips) {
  MainWindow window; window.resize(1366, 768); window.show(); QApplication::processEvents();
  auto *ribbon = window.findChild<RibbonToolbar*>(); ASSERT_NE(ribbon, nullptr);
  const QStringList section{"R corner adjust.", "Mirror", "Rotate section", "Re-rotate"};
  const QStringList curve{"Quick set special toolpath", "Draw text", "Drawing wrapping line",
      "Curve segment", "Merge connecting line", "Break up the curve", "Split long hole", "Replace as line"};
  const QStringList collision{"Auto anti-collision", "Manual modify contour vector"};
  for (const auto &id : {QStringLiteral("tool-section"), QStringLiteral("tool-curve"), QStringLiteral("tool-collision")})
    ASSERT_NE(ribbon->action(id)->menu(), nullptr);
  auto names = [](QMenu *menu) { QStringList out; for (auto *a : menu->actions()) out << a->text(); return out; };
  EXPECT_EQ(names(ribbon->action("tool-section")->menu()), section);
  EXPECT_EQ(names(ribbon->action("tool-curve")->menu()), curve);
  EXPECT_EQ(names(ribbon->action("tool-collision")->menu()), collision);
  EXPECT_FALSE(ribbon->action("pc-draw-text")->isEnabled());
  EXPECT_NE(ribbon->action("pc-draw-text")->toolTip().indexOf("surface"), -1);
}
```

- [x] **Step 2: Run the test to confirm RED**

Run `cmake --build out/build/windows-cam --config Debug --target layer_ui_tests`.
Expected: failure because the three actions have no menus and no `pc-*` entries.

- [x] **Step 3: Implement the three `QMenu` trees**

Replace `setupPartCorrectionGroup()` with menus anchored to the existing three
buttons. Insert action ids `pc-r-corner`, `pc-mirror`, `pc-rotate`,
`pc-rerotate`, the eight `pc-*` curve ids and the two collision ids. Keep exact
TubeKit labels/order, use `setToolTip()` for capability reasons, and leave the
top-level buttons disabled until a source Part is available.

- [x] **Step 4: Wire action triggers to MainWindow flow starters**

Connect each action to a single `MainWindow::beginPartCorrection(operation)`
entry point; do not mutate the document from a QAction lambda.

- [x] **Step 5: Run the action-map test and focused UI tests**

Run `ctest --test-dir out/build/windows-cam -C Debug -R "PartCorrection|CamViewerUi" --output-on-failure`.

### Task 3: Implement destination dialogs, rotate palette and selection strip

**Files:**
- Create: `src/ui/dialogs/PartCorrectionDialogs.h`
- Create: `src/ui/dialogs/PartCorrectionDialogs.cpp`
- Modify: `src/ui/MainWindow.h`
- Modify: `src/ui/MainWindow.cpp`
- Modify: `src/ui/CMakeLists.txt`
- Modify: `tests/test_part_correction_ui.cpp`

- [x] **Step 1: Write failing destination-state tests**

Test object names and behavior: Draw text contains `pcFont`, `pcText`,
`pcHeight`, `pcLayer`, `pcRotate90`, `pcDisrupt`, `pcConfirm`, `pcCancel`;
Split long hole contains `pcScope`, `pcSelection`, `pcEqualParts`,
`pcMaxLength`, `pcSegmentLength`, `pcTolerance`, `pcProcessLossWarning`;
Manual vector contains `pcDetection`, `pcRestoreDefault`, `pcConfirm`,
`pcCancel`, and editing any field makes detection stale and disables Confirm.
Selection modes expose `pcFinish` and `pcCancelSelection`; Escape closes them.

- [x] **Step 2: Verify RED**

Run the focused `PartCorrectionUi` tests and confirm the expected missing-widget
failure.

- [x] **Step 3: Implement the smallest destination surfaces**

Use a single `PartCorrectionDialog` with operation-specific pages and explicit
object names. Use `QDoubleSpinBox`/`QComboBox`/`QCheckBox` for values and a
read-only capability reason label. Use a `PartCorrectionPalette` for the
rotate controls and a small `PartCorrectionSelectionStrip` overlay on the
viewport for Finish/Cancel modes. All forms call `PartCorrectionFlow::setField`
and keep Confirm disabled while the producer capability is unavailable.

- [x] **Step 4: Wire Cancel/close/Escape/right-click and stale refresh**

Connect dialog rejection and selection-strip cancellation to `flow.cancel()`.
Listen to controller `documentChanged`, `layersChanged`, `currentPartChanged`
and `selectionChanged`; when the captured token no longer matches, close the
surface and show `Context changed â€” reopen Part correction` without mutating.

- [x] **Step 5: Run UI tests and verify GREEN**

Run the focused Part correction tests plus existing View/Merge UI tests.

### Task 4: Availability binding and visual verification

**Files:**
- Modify: `src/ui/MainWindow.cpp`
- Modify: `src/ui/RibbonToolbar.cpp`
- Modify: `docs/QT_CAPABILITY_STATUS.md`
- Modify: `docs/PROJECT_STATUS.md`
- Modify: `docs/ui-inspire/CURRENT.md`

- [x] **Step 1: Add failing availability-state tests**

Verify no source part disables all three top-level actions, an imported/source
Part enables menus, Result context disables them with a Result reason, and busy
state disables destinations without changing the project.

- [x] **Step 2: Implement one `refreshPartCorrectionAvailability()` path**

Call it from current-part, document, layers, selection and generation signals.
Keep reasons deterministic and visible in action tooltips/disabled labels.

- [x] **Step 3: Build and run verification**

Run:

```powershell
cmake --build out/build/windows-cam --config Debug --target laser-tube-cam-ui layer_ui_tests
ctest --test-dir out/build/windows-cam -C Debug -R "PartCorrection|CamViewerUi|View|Merge" --output-on-failure
ctest --test-dir out/build/windows-cam -C Debug --output-on-failure
```

Record executable path/hash, test counts, viewport/DPR and process inventory.

- [x] **Step 4: Capture actual Qt and compare against PC-R01 baseline**

Launch only the newly built executable if no suitable agent-owned instance is
running, capture menu/form/selection states at 1366x768/DPR1, open the PNGs,
and compare them to the selected PC-R01 baseline. Record cosmetic font/icon
differences separately from layout/control/state failures. Do not update the
approved/prepared package.

- [x] **Step 5: Synchronize project status**

Update CURRENT, PROJECT_STATUS and QT_CAPABILITY_STATUS with implementation
status, tests, executable SHA256, evidence paths, remaining producer gaps and
exact process cleanup. Keep geometry/collision/hardware claims OPEN.


## Execution record — 2026-11-15

Tasks 1–4 completed with initial RED, GREEN implementation, focused 126/126 PASS, serial 739/739 PASS and side-by-side R01 runtime evidence. See [implementation verification](../../reviews/qt-part-correction/R01-IMPLEMENTATION-VERIFICATION-20261115.md). Visual evidence is scoped to controls/menu/destination states; maximized outer capture is 1382×744 (CLIENT_CONTEXT_MISMATCH versus 1366×768/DPR1), and native CUA remains UNVERIFIED. Producer and hardware gates remain OPEN.

