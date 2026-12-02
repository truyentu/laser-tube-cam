# View group Qt Implementation Plan — Plan29

> Execute inline with executing-plans and TDD. No agents unless user requests.
> Work in the current configured workspace/build tree; preserve all user files,
> prior binaries and approved/prepared bytes. No commit/delete/install/security
> changes or hardware commands. Git executable is absent from the current PATH.

**Goal:** implement approved VW-R01-P1 UI and VW-01…06 on actual supported data.
**Architecture:** detached qualified contour inventory and atomic selection query;
staged Advanced dialog; session-only viewer preferences/camera and model-space
Measure. Existing controller selection for Part and Result review selection stay
separate. The viewer never generates geometry or writes project revisions.
**Tech:** C++20, Qt6 Widgets, OCCT7.9, existing GoogleTest and capture helpers.

## Tasks / execution ledger

- [x] T01 freeze exact14states/6contracts; registry/approved viewer/hash verification.
- [x] T02 RED tests: filters, finite/range/union/replace/context guards, placed
  Result refs, mm measurement/signs, camera/navigation, view-only invariance.
- [x] T03 implement `src/ui/ViewTools.h/.cpp`: geometry-backed inventory/query,
  `AdvancedSelectionDialog`, pure measurement validation; add to UI/tests CMake.
  Add controller atomic replace-selection with no document change.
- [x] T04 bind menus14Display/13Select/8layers/7View, Advanced staging and reasons;
  real available overlays, Light/Dark/English availability, model-space Measure,
  MMB/Ctrl/Shift gestures and right-click Zoom/View all. Preserve shell geometry.
- [x] T05 real producer diagnostic states for all14approved target states; final
  r47 build, focused/full CTest, same-context1366×768/DPR1 actual Qt images and
  inspected comparisons; authorized exact-app GDI desktop checks and cleanup.
- [x] T06 inline code review, final evidence/capability/CURRENT/status and delivery.

## Final closeout — A09, 2026-11-15

T01–T06 complete within approved supported scope. Final all-target build exit0,
CTest681/681,18View tests included; new contrast regression separately GREEN.
Helpers58/58 unchanged;14selected baselines integrity PASS. Final SHA256
`816378FA6DA28E4EF6330D4475B311893BEF3D588C704C4AAC86B6E0A6686CFA`.
Fourteen approved pairs +5supplemental states inspected at1366×768/DPR1;
17final images equal already-opened A08 bytes, changed Measure-result/Dark opened.
10final A09 desktop PNGs verify Dark, selection, Rendering, actual200mm Measure,
tooltip stacking/restart/right-click Cancel and serialized/disk project invariance.
PID25492 closed normally; fresh process/window inventory confirms exit. Prior
A08PID11088 also closed. User R46PID16104 and TubeKit19852 retained untouched.
[Review](../../reviews/qt-view/REVIEW.md), [evidence](../../reviews/qt-view/EVIDENCE.json).
Native capture/full OEM/unsupported producers/user implementation acceptance
remain separate OPEN boundaries. No remaining authorized Plan29 task or QA job.

## Interfaces / numeric rules

### Historical candidate execution checkpoint, superseded by final A09

T01?T04 implemented. RED evidence: `view-r47-red-tests.log`,
`view-r47-query-red.log`, `view-r47-additional-red-tests.log` and new Measure
prompt `view-r47-prompt-red.log` under debug_output. Initial focused15/15;
new prompt RED?GREEN; helpers58/58 and registry14/14 PASS.

A05 all-target build exit0 and19 images inspected. Visual findings: missing
Measure stage prompt and Dark footer clipping/summary contrast. A06 fixes built
exit0; product SHA256 `9444A8C7891956D74C0A8A2A3A05642E95D27B613D913D6289AAFECE09778251`.
First full A06 suite677/679: two old test expectations corrected to the approved
axes label / X-axis camera names; affected2/2 GREEN. Product bytes unchanged.
Final full CTest A07 and then capture suite A07 are running/pending; inspect all
14pairs +5 extra states and complete guarded desktop QA/cleanup before T05/T06.

A04 early capture caused LNK1104 while product was linked. Only the owned QA
orchestrator was stopped; its closed child exited itself. Partial A04 is not
final; later A05/A06 builds succeeded. A03/A05 are historical candidates, not
final acceptance. Preserve all evidence and approved/prepared bytes. Native
first/retry/one-reset screenshots timed out; native UNVERIFIED, existing
user-authorized exact-app GDI remains available. User R46/TubeKit untouched.

`ViewContour` stores a unique context key, qualified source ContourRef, optional
Result placement identity, kind/layer and actual world-space boundary samples.
`ViewInventory` captures LayerToken + context and content/Craft identities. Part
inventory resolves active enabled geometry; Result inventory comes only from
`buildResultScene` and exact source contour bindings, already transformed once.
No source-only fallback is used for stale/ambiguous Result selection.

`ViewFilter`: type OR/layer OR/groups AND; empty group means any; planar-face
filter requires all contour samples on one supported rectangular face; round
cutoffs have no single planar face. Path length uses actual3D boundary segments
plus closing edge once. Finite0≤min≤max; smaller/larger strict, between inclusive.
`queryViewSelection` returns detached keys. Apply validates fresh inventory token,
then replaces/unions one complete set; Cancel/invalid/race leaves old selection.

Measure state Idle→AwaitStart→AwaitEnd→Complete; real OCCT selector PickedPoint
supplies world mm. Finite points only, Euclidean norm and signed end−start;
background misses ignored. Escape/right-click/toggle/context/New/Open cancels.
Never calculate mm from pixel separation. Placement geometry is not transformed
again. Viewer line/tooltip/log are transient and excluded from persistence.

Camera front eye-to-target+X, rear−X, left+Y,right−Y,top−Z,bottom+Z;
Full=isometric+fit. Adapt/View all fit without orientation change. MMB orbit,
Ctrl+MMB pan,Shift+MMB tube-axis rotation. Verify OCCT header semantics first.

## Files / integration

Create `ViewTools.h/.cpp`, `MainWindowView.cpp`, `ViewDiagnostics.h/.cpp` and
`tests/test_view_tools_ui.cpp`; register in `src/ui/CMakeLists.txt` and
`tests/CMakeLists.txt`. Modify RibbonToolbar, MainWindow, DocumentController and
TubeViewerWidget narrowly. Reuse existing source/Craft/Result producer interfaces.
Use separate r47 output so retained user r46 process remains untouched.

Actual normal/cut/lead overlays use immutable CamPathScene nodes/roles. Missing
travel/Section/pseudo/similar producers visibly disable controls with reasons;
do not invent inter-contour rapid paths or CAD intersections. Unclosed highlight
uses actual boundary closure; layout info uses current Result placement data.
Appearance changes session state only; other languages remain unavailable.

## Verification / exit

First run failing new tests against old behavior/API (RED), implement then rerun
focused tests (GREEN). Revise old4-entry menu assertions only for approved14-entry
delta. Test current/stale/empty/Part/Result, late Advanced, no-match/union/Cancel,
nonfinite/units/Δsign, selection/revision/project-byte invariance and actual pick.

Build from existing CMakeCache command, output `laser-tube-cam-ui-r47`; inspect
PID/executable before app launch and close task-owned diagnostics normally.
Final CTest once after fixes, baseline verification14selected, helper guards.
Capture actual state and exact selected target side by side; font/equivalent
icons accepted. Controls/layout/behavior required; OCCT-vs-SVG projection noted
separately. Required unexplained drift is fixed/recaptured, not marked PASS.

Approval is target authorization; product/numeric/engine/full OEM acceptance
remain separate. Source unknowns in approved SPEC remain unknown; available
bounded behavior must be real. Checkpoint ongoing jobs/hash/processes on interrupt.
