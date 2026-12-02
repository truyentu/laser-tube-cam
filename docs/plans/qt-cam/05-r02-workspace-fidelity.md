# R02 → existing Qt workspace implementation plan

> Use `executing-plans` inline and `verification-before-completion`. No agents. User approved R02 and explicitly agreed to implementation sequence; do not request repeat design approval.

**Goal:** deliver the first real Qt workspace slice matching selected B07 shell plus R02 catalogue8 delta, with actual screenshot comparison before implementing new process dialogs.

**Architecture:** keep existing MainWindow/DocumentController/OCCT viewer. Compose title/ribbon, library, viewport/playback, side-by-side Results/Log and layer strip as existing Qt widgets. Native window frame is outside the measured client. No HTML/webview replacement, second production project or fixture substituted for production model. Presentation-only review fixture is opt-in and recorded separately from normal app state.

**Tech stack:** existing C++20, Qt6.8 Widgets, OCCT, CMake windows-cam Debug with Machine mode OFF. Use installed SDK/toolchain, no new downloads. Existing checkout is the user-selected project; Git is not on PATH/standard Program Files location. Keep source backups in new evidence directory and avoid reset/cleanup or relocating the checkout.

## Exact authority and scope

- [Registry](../../APPROVALS.md) selects TK-LAYERS-008-SL-R02-P1, BASELINE SHA256 `2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010`.
- First reference: frozen `qa/screens-r02/workspace.png`, state SL-workspace. [SPEC](../../approved/TK-LAYERS-008/SL-R02-P1/SPEC.md), [source map](../../approved/TK-LAYERS-008/SL-R02-P1/QT-FIDELITY-MAP.md), [mandatory gate](../../ui-inspire/UI-FIDELITY.md).
- Approved deltas: catalogue10→8; Project layers title entry; Process→Assign; later editor/Assign/suggestions. Titlebar historical review tag is review apparatus, not production functionality.
- This milestone repairs shell and truthful availability. Existing incomplete CAM/model/serializer behavior is not accepted by shell work. Do not wire Nest to legacy full Generate or label G-code as LTCP.

## Task4 contract trace — concrete follow-on tasks

| Contract | Model / validation (`01-document-model`) | Explicit stage (`02-explicit-stages`) | I/O (`03-ltcp-io`) | Qt (`04-qt-bindings`) |
| --- | --- | --- | --- | --- |
| SL-01 | Add `project_layers.h/.cpp` with8stable LayerIds, L1/L8 protected intents; staged edit command validates all rows/token before atomic commit. Name/color increments content only; intent/suggestions deduplicate affected parts and increment each Craft revision once, retain results/locks/order with stale reason | Resolve only assigned-layer suggestions; layer edits never invoke downstream operations | Catalogue8 and optional values in validated DTO; reject unknown/duplicate/missing/protected IDs; retain source contracts' historical bytes | New `ProjectLayersDialog` after shell gate; row switching preserves draft, no-op Apply disabled; Cancel/Escape/window close discard entire draft; context token mismatch commits nothing |
| SL-02 | `ContourRef{PartId,epoch,localId}`→LayerId; capture current part/selection/context/content token; selected/all-current-part + kind filter; deduplicate and validate all refs; count matched versus changed and Mixed; same-layer no-op | Assignment invalidates only affected part Craft/result stamps; preserve geometry/kind/demand/order/locks; do not auto Craft/Nest/Sort | Round-trip references/epochs/assignments; reject dangling layer, cross-part/stale epoch and mixed-segment import before replacing document | Separate `AssignLayerDialog`, captured Part context; result/no-part disabled; explicit Apply only; view swatch never assignment; Cancel keeps selection/revisions |
| SL-03 | Optional feed mm/min,power W,pierce ms; blank≠0; finite complete en-US numbers; feed/power>0,time≥0; Engrave pierce unset; intent switch clears staged suggestions | Capability-aware Cut needs3fields,Engrave2; missing fields/capability unavailable; W/% adapter remains technical gate | Encode unset separately from0 and preserve units; incomplete valid suggestions round-trip; no implicit defaults | Editor fields/units/protected intent/readiness/affected counts match frozen states; invalid remains open and commits nothing |
| SL-04 | Active LayerId in WorkspaceState only; units mm/deg/en-US read-only; no dirty or stale from swatch | Busy/playing guards reject conflicting commands; no hidden stage execution | Save/Open persists process data, clears transient dialogs/checks as declared; in-tab HTML snapshots are not disk acceptance |8view-only swatches; editor inspectable in empty/result contexts; pending New/Open Save/Discard/Cancel via coordinator; no staged draft survives destination |

Meaningful tests for later commands: atomic invalid-row rejection; protected L1/L8; metadata versus aggregate per-part revision; same local ID across parts; stale epoch/context; matched/changed/Mixed; invalid/blank/Engrave suggestions; Cancel/no-op; unavailable capabilities; dangling-layer and optional-value round-trip. Actual model/stage/I/O work follows existing technical G0/assets/normal/arc gates and needs implementation verification; this trace closes design ambiguity only.

## Slice Q-SHELL-01

| Region | Approved client geometry/appearance | Existing source → objectName |
| --- | --- | --- |
| Title |0,0,1366,27; blue #516f97; title left, Project layers right | MainWindow title widget → `camTitleBar` / `projectLayersEntry` |
| Ribbon |0,27,1366,105; gray #dedede;8groups View/Part correction/Graphic process/Nest/Sort/Process/File/Help; exact reviewed icon shapes/order | RibbonToolbar.cpp/Layout → `camRibbon`, `ribbonGroup*`, `tool-*`; no collapsed groups at1366 |
| Library |0,132,296,613;38px tools; cards105px (actual R02 capture); checks/context/footer; no dock title | MainWindow/PartsListWidget → `camLibrary`, `partTools`, `partList`, `currentContext`, `libraryFooter` |
| Center |299,132,1037,613; viewport464px then4px gap/bottom145px | MainWindow → `camCenter`, `camViewportRegion`; existing `TubeViewerWidget` remains real OCCT |
| Playback |inside viewport lower edge,10px inset; stopped controls and progress | MainWindow::setupAnimationPanel → `camPlayback`; retain AnimationController wiring; disable if unavailable |
| Results/Log |299,600,1037,145;65%/35% separated3px;7headers Name/Repeats/Parts / stock/Stock mm/Remnant mm/Utilization/Lock | NestingResultsWidget/LogWidget → `camBottomPanes`,`camResults`,`camLog`; old previews remain accessible separately |
| Layers |1339,132,27,613;46px top tools;8x22x23 swatches with1px gap | LayerPanelWidget → `camLayers`,`viewLayer1`…`viewLayer8`; view-only signal |
| Status |0,745,1366,23;Ready/CAM,project state,English/mm/offline | MainWindow → `camStatus` |

- [x] Read selected SPEC/map and open exact SL-workspace PNG before code. Review existing source/build config.
- [x] Preserve pre-edit application source hashes/bytes under new evidence directory. Capture actual pre-change app with client1366×768/DPR1, if executable can run; record failures honestly.
- [x] Add repeatable app-owned capture/geometry diagnostics with opt-in unique output folder; real shown Qt/client and real OCCT scene, no screenshot of HTML called Qt. Record executable SHA256/build config, widget rects, fixture and capture method/limitations. Refuse overwriting artifacts.
- [x] Add a geometry/structure acceptance runner against real widget report: expected groups/order,widths,heights,7columns,side-by-side panels,8swatches,playback inside viewport, no clipped ribbon. Run pre-change and record expected FAIL (or UNVERIFIED if no image).
- [x] Repair existing Qt composition/ribbon/icons/library/layers/playback/results/log; keep unsupported operations unavailable/truthful and legacy features reachable without falsely binding new stage commands.
- [x] Build existing windows-cam Debug target,MachineOFF. Run shell acceptance runner and relevant existing tests. Do not test by mirroring source strings.
- [x] Capture populated presentation fixture + result context and normal empty startup; open all selected actual PNGs beside frozen reference. Scene may be CONTEXT_MISMATCH; shell requires per-region findings and fix/recapture. Do not call the full state PASS from fixture-only geometry.
- [x] Save comparison/evidence/current status. First milestone requires usable screenshot and scoped shell assessment; missing capture stays UNVERIFIED. New process dialogs start after this gate, not while shell drift remains.

## Follow-on slices (after shell gate)

- [x] M-LAYERS: pure binding/revision model and atomic commands,9core tests PASS; existing
  single-source controller bridged. Full multi-part/assets project model remains separate.
- [x] Q-LAYERS: actual staged Qt editor, protected roles, suggestions, validation/Cancel;
  inspected r08states. Scoped layout PASS, full state CONTEXT_MISMATCH.
- [x] Q-ASSIGN: actual selected/all/filter/Mixed/no-target/result guards and transactional
  Apply/Cancel/stale;7Qt/controller tests PASS. Real solver results/persistence remain open.
- [ ] I-LAYERS/S-CAPABILITY: validated persistence and real preview capability integration under existing technical gates; HTML fixtures do not satisfy these.

User acceptance and verification are separate. No machine operation, approved-package edit, source-app mutation, new design request or agent delegation is needed for this first shell milestone.


## Q-SHELL-01 checkpoint — 2026-11-11 (historical shell milestone)

Existing Qt source edited and final Machine-OFF build PASS. Scoped shell layout PASS after actual3state image inspection,22checks/state;41existing tests PASS. Full-state CONTEXT_MISMATCH; scene/actual model/context/modal/playback acceptance remains open. [Findings/evidence](../../reviews/qt-workspace-r02/FINDINGS.md), [comparison](../../reviews/qt-workspace-r02/REVIEW.html). Next M-LAYERS before enabling editor/Assign. No approved/prepared edits, no TubeKit input, no agents, no cleanup. Optional side-by-side executable preserves the old open window.

## M/Q-LAYERS checkpoint — 2026-11-11

The requested8layer/revision-stale/editor/Assign slice is now implemented and built in
the existing project.57relevant CTests PASS;12actual r08state PNGs plus empty startup
opened. Scoped dialog/shell layout PASS; full state CONTEXT_MISMATCH. See
[plan06](06-layer-model-dialogs.md), [current findings](../../reviews/qt-layers-v1-r01/FINDINGS.md)
and [final evidence check](../../reviews/qt-layers-v1-r01/FINAL-VERIFICATION.json).
Multi-part geometry/Nest results, validated persistence and real preview adapters
remain separate. No new roadmap slice started.
