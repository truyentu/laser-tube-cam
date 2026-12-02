# Manual Merge Qt implementation plan

User approval 2026-11-15: “ok,duyệt và triển khai Qt”. Exact MM-R02-P2,
20 states and MM-01…06; MP producer and VW shell remain authoritative.
Execute inline with executing-plans, TDD and verification-before-completion;
no delegation. Keep the existing workspace/build because the reviewed source and
uncommitted project context live here; do not create a divergent checkout.

**Goal:** ordinary Nest → Merge → body/chip first/last → Merge → View Pseudo.
**Architecture:** MainWindowManualMerge owns detached range/session and UI locks;
TubeViewerWidget only picks/highlights occurrences. DocumentController alone
prepares/commits groups and owns history. No grouping algorithm in widgets.
**Stack:** Qt6 Widgets, existing OCCT Result scene, C++20, GTest, MSVC Debug.

- [x] T01 Freeze exact decision; verify all selected baseline hashes.
- [x] T02 Add failing UI workflow tests to tests/test_manual_merge_ui.cpp and
  tests/CMakeLists.txt. Run layer_ui_tests --gtest_filter=MergeUi.*;
  expected missing Manual merge action. Cover entry gates, range/chips/body,
  modifiers, atomic commit/Pseudo, Cancel, stale/context, history/disk/output.
- [x] T03 Bind compact Nest Merge menu in RibbonToolbar.cpp without shell shift.
  Add MainWindowManualMerge.cpp coordinator, banner/Exit/context actions/history;
  intercept unrelated actions and invalidate on LayerToken/context changes.
  Extend PlacementStripWidget selection styling and TubeViewerWidget body range
  picking; retain original contour colors and camera gestures. Re-run focused tests.
- [ ] T04 Add actual-app diagnostic states using real controller fixtures and
  ordinary authoring actions. Configure distinct R50 output, build all targets,
  serial CTest plus desktop helper and baseline integrity checks.
- [ ] T05 Capture actual R50 at1366×768/DPR1 and open alongside exact approved
  PNGs for all20states. Record shell vs geometry/fixture limitations separately;
  fix/recapture controls/layout/workflow failures. Verify normal Merge→Pseudo,
  Advanced, Undo/Redo, strict Save/Open and grouped-output rejection.
- [ ] T06 Inspect process inventory, close owned QA processes, update CURRENT,
  PROJECT_STATUS, capability rows and implementation review evidence. Preserve
  prepared/approved packages, user TubeKit and Part correction deferred.

Mapping/geometry: exact frozen CONTROL-MAP.json pins Nest rect795/30/56/101,
Merge798.86/89/47/20; banner viewport inset14/top55; occurrence strip bottom57;
selected blue range separate from original-layer contour selection.
No font tuning; equivalent icons ACCEPTED_COSMETIC. Same real fixture/state must
be recorded; schematic-vs-OCCT full raster parity is not asserted.
