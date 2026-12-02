# Result-owned viewport — bounded implementation plan

2026-11-13. User approved sequential long-task execution. Execute inline with
executing-plans/TDD; no agents, worktree, commit or approved-package changes.

**Goal:** selecting a result displays its stock/placements, independently of the
active source; clicking a placement opens the existing approved placement menu.
**Architecture:** a read-only core scene adapter resolves ResultId → stock,
section source, placement source and transformed contour identity. The existing
OCCT viewer renders the scene; MainWindow switches source/result presentation.
**Tech stack:** C++20, Qt6 Widgets, existing OCCT SDK, GoogleTest, scoped GDI.

## Authority and boundaries

APPROVALS selects B04 R02 TK-N04..N06 and B07/R02 shell. Opened exact B04
manual-placed.png and placement-menu.png; unchanged ribbon/panels/columns/footer.
Read manual65 text and full image. Fresh TubeKit observations are
debug_output/result-viewport-20261113/01..03: mixed L100/L200 result; clicking
the first body selects that placement and opens the six-button native popup;
Escape closes it without changing result counts/accounting. This does not prove
native move/remove/rotation outcomes. Target keeps approved three-action menu.

## Contract

- Use one selected ResultId, not active source geometry. Resolve each placement
  by stable PartId and placementId; contour key is placementId/localId. Repeated
  stocks show one pattern with repeats in the summary, not duplicate geometry.
- The adapter is read-only: context/selection/Cancel never changes revisions,
  source IDs, demand, source geometry or stock accounting. Existing transactions
  own move/remove/insertion and retain the locked-manual exception.
- Apply axial offset and X-axis rotation to source boundary3D in mm. Body solids
  are profile envelopes, not recovered arbitrary CAD solids/collision proof.
  Round/rectangular supported profiles use the existing display convention.
  Rounded corners/holes/end cuts remain source-contour overlays; no production
  solver, compensation, machining timing or Y/face sort is introduced.
- Display the real stock length, used span/remnant/tail and repeats. Frame the
  placed region with a short visible continuation of remnant (full accounting
  remains in Results/Current context/strip). Never scale placement dimensions.
- Empty stock uses its section anchor, shows empty stock and no placement action.
  Missing/invalid stock, stale result, missing source/contour, inconsistent
  section/length/identity/order or unavailable 3D points produces an explicit
  unavailable message and clears the previous source scene. Never silently draw
  active source as the result. No partial scene is accepted.
- Body/wire picking routes stable IDs into the existing PlacementMenuDialog;
  Close is a no-op. Busy/stale/context/generation guards remain. Source feature
  Assign and selection paths cannot be triggered by a result-body click.
- Switching result/part, New/restore, placement edits and stale changes refresh
  presentation. Selection-only refreshes must not reset the camera repeatedly.
- Font/equivalent icons ACCEPTED_COSMETIC. Real OCCT vs schematic geometry is an
  explicit renderer delta; regional controls/layout can pass independently, full
  schematic match cannot be asserted from a different fixture.

## Mapping / delta

| Region/control | Authority | Existing/new implementation |
| --- | --- | --- |
| Main viewport (300,132 to1335,595) | B04 manual-placed; manual65 | TubeViewerWidget + core/result_scene.* |
| Result selection/table | B04 result rows; independent check/current | MainWindow::refreshLayerBindings; NestingResultsWidget unchanged |
| Pn strip | B04 manual-placed | PlacementStripWidget unchanged |
| Placement modal 250x158 centered | B04 placement-menu | Existing PlacementMenuDialog, additional body-pick route |
| Source activation | B07 part context | Existing activatePart/refreshViewport |
| Ribbon/Library/layers/Results/Log/playback | B07/R02 | No layout changes |

## Milestones / acceptance

- [x] M1: inspect selected images/manual/native click+Escape; audit source bridge;
  write bounded contract, mapping, failure policy and capture matrix above.
- [x] M2a RED→GREEN: core scene tests for mixed sources/offsets/rotation/order,
  empty anchor, repeats, malformed/missing/stale data, read-only invariants and
  refreshed move/remove. Add src/core/result_scene.{h,cpp}; register in core.
- [x] M2b: render profile bodies plus transformed source wires in OCCT; pick
  stable placement; connect MainWindow scene refresh and existing menu. Verify
  source/result switch, stale clearing and no source selection in result context.
- [x] M3: build final r32, focused then full CTest, helper policy and baseline
  integrity; pin executable/source hashes. Capture mixed result, empty stock,
  moved/removed, placement menu, source switch and stale at1366x768/DPR1. Open
  every selected PNG, compare exact B04/B07 unchanged controls; fix/recapture.
- [x] M3 desktop: inventory/reuse or launch exact final binary; use fresh GDI
  frames for real source→Nest→result→body menu→Close/move/remove→source switch.
  Check demand/accounting/lock and stale guards; close agent-created process and
  confirm exact PID/window exit. Update review/CURRENT/status with remaining gates.

Build with the CMake executable pinned in out/build/windows-cam/CMakeCache.txt;
configure -DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r32, build Debug sequentially.
Evidence goes to debug_output/result-viewport-20261113 and docs/reviews/qt-result-r32.
No destructive cleanup; check free disk before build. Geometric Nest/production
engine/rotation UI/material/multiple-length/LTCP/G0/fullV1 remain OPEN.

## Final execution receipt — 2026-11-13

Final r32 SHA2564961939120141498e699b5a416ce8c7cce1bbb5cd483cb107a34823936e4b8cc;
build exit0, CTest250/250, helper43/43, ten baselines intact. Seven final normalized
states plus menu crop opened; all seven shell checks PASS. Real desktop source→
Auto→result→body menu→Close/move/remove→source/result→stale/disabled input verified
with30 viewed final GDI PNGs. Row lock and source-specific demand/accounting retained.
Desktop-found alpha caption ghosting repaired with an opaque background and retested.
Pre-fix18336/final11960 QA PIDs closed normally and exit confirmed; no QA app remains.
See docs/reviews/qt-result-r32/REVIEW.md and EVIDENCE.json. Regional UI only; full
schematic workspace CONTEXT_MISMATCH and the engine/fullV1 gates above stay OPEN.
