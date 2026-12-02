# Settings/Layers V1 — actual desktop QA

2026-11-11, Asia/Bangkok. User authorized Pillow/GDI fallback and continuation of
the existing Qt task. [Image comparison](REVIEW.html), [evidence inventory](EVIDENCE.json),
[helper guide](../../../tools/QT_DESKTOP.md), [evidence verification](VERIFICATION.json).

## Authority and provenance

APPROVED target: [registry](../../APPROVALS.md) →
[TK-LAYERS-008-SL-R02-P1](../../approved/TK-LAYERS-008/SL-R02-P1/BASELINE.json).
Manifest SHA256 `2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010`.
Approved/prepared/source evidence is unchanged; R01 is not the implementation target.

Actual executable: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe`,
SHA256 `cf02d3c54cad8e9e63c1b31234172f59524655235c14e972a16dfc188044e233`.
Existing r08 Debug, UI/OCCT ON, Machine OFF. No product source or rebuild this QA run.
The retained implementation run has 57/57 relevant CTests; that is prior evidence,
not a rerun in this desktop QA. See [implementation findings](../qt-layers-v1-r01/FINDINGS.md).

OBSERVED images are actual desktop Pillow.ImageGrab.screen captures. All successful
numbered PNGs in this run were opened individually; the inventory distinguishes
unique captures, receipts and scenario coverage. Counts of images are not counts
of independent acceptance scenarios. Sidecars keep their original NOT_RECORDED field;
model inspection is recorded here/in EVIDENCE, without rewriting raw receipts.

## Actual interactions

| Scenario | OBSERVED result | Original evidence |
| --- | --- | --- |
| Open editor | Actual modal, 8 stable catalogue rows; L2 selected; blank optional suggestions; No changes disabled | [02](../../../debug_output/qt-layers-desktop-r01/02-editor.png) |
| Protected Engrave | L8 intent disabled, Pierce disabled, no-pierce notice; feed/power remain optional | [03](../../../debug_output/qt-layers-desktop-r01/03-engrave.png) |
| Invalid name | Focus Name, Ctrl+A/BackSpace, Apply; empty name highlighted red with validation message; modal remains open | [07](../../../debug_output/qt-layers-desktop-r01/07-name-blank.png), [08](../../../debug_output/qt-layers-desktop-r01/08-invalid.png) |
| Cancel and reopen | L2 returns to Layer 2 / No changes. Reopened image hash equals initial editor; invalid draft discarded | [09](../../../debug_output/qt-layers-desktop-r01/09-cancel.png), [10](../../../debug_output/qt-layers-desktop-r01/10-reopen-restored.png) |
| Escape | Editor dismissed to main | [11](../../../debug_output/qt-layers-desktop-r01/11-editor-escaped.png) |
| Import DXF | Same-byte triangle imports as one source contour, L1, Craft revision 0; dirty main | [29](../../../debug_output/qt-layers-desktop-r01/29-imported-refresh.png), [41](../../../debug_output/qt-layers-desktop-r01/41-reimported.png) |
| No selection | Selected contours: 0 matched / 0 changes / None; Apply disabled | [32](../../../debug_output/qt-layers-desktop-r01/32-assign-no-selection.png), [43](../../../debug_output/qt-layers-desktop-r01/43-assign-relaunched.png) |
| All current-part / same L1 | 1 matched / 0 changes / Before L1; No changes and Apply disabled | [33](../../../debug_output/qt-layers-desktop-r01/33-assign-all-noop.png), [44](../../../debug_output/qt-layers-desktop-r01/44-assign-all.png) |
| Stage L2 | All current-part, target L2: 1 matched / 1 change / Before L1; Ready to assign | [46](../../../debug_output/qt-layers-desktop-r01/46-assign-l2-ready.png) |
| Apply L1→L2 | Dialog closes; context shows hole L2/yellow and Craft revision 1, from 0. Preview unavailable, no result/automatic stage generated | [47](../../../debug_output/qt-layers-desktop-r01/47-assigned-l2.png) |
| Reopen after commit | All current-part shows Before L2; choosing target L2 gives 1 matched / 0 changes, No changes / Apply disabled | [50](../../../debug_output/qt-layers-desktop-r01/50-reopen-before-l2.png), [52](../../../debug_output/qt-layers-desktop-r01/52-l2-noop.png) |
| Final Cancel | Main retains L2 / Craft revision 1, dirty, no modal, no result; no further desktop input | [53](../../../debug_output/qt-layers-desktop-r01/53-final-main.png) |

The original process was absent at the later fresh inventory; cause is UNKNOWN.
No claim of a Qt crash or user close. One relaunch of the same hash through supported
Computer Use, then reimport, resumed the remaining Assign checks. Old handles were
not reused. This was not a persistence test: the fixture was explicitly reimported.

## Visual comparison

Exact approved full PNGs editor/engrave/invalid/assign/no-selection were opened,
along with the actual dialog images. The review page supplies native-size crops
of the unchanged approved bytes and links both originals. Crops are derived aids,
not replacements for the approved package; no screenshots were retouched/resized.

| Region | Finding / scope |
| --- | --- |
| Editor geometry | SCOPED_LAYOUT_PASS: actual 984×665; header66, units36, left catalogue238, eight rows, fields/suggestions/impact/footer58 follow R02 hierarchy and placement |
| Engrave and invalid | SCOPED_LAYOUT_PASS: protected role, no-pierce notice/disabled field, red name/error strip and footer controls present in reviewed regions |
| Assign geometry | SCOPED_LAYOUT_PASS: actual646×502; header66, scope radios, filter/target, three count columns, impact/help/footer58 retain R02 arrangement; no missing controls observed |
| Typography | Qt rasterization/weights and native radio/chevron differ. Count values appear lighter than HTML bold values. This is a recorded difference, not pixel identity or a typography PASS |
| Validation text | Actual invalid Before Apply reads Check entered fields before Apply; approved repeats the Name requires 1–40 validation detail and retains the metadata/process explanation below. Actual omits those repeated details; error/Cancel behavior is verified separately |
| Fixture/state | CONTEXT_MISMATCH: actual triangle one contour/no results versus HTML two parts/three contours/seeded results; Assign uses All rather than reference Selected. No native stale-result, Mixed or multi-part coverage claimed here |
| Desktop viewport | CONTEXT_MISMATCH: initial full-window1296×703; relaunched/maximized1382×744 with rect−8,−8…1374,736 and exterior clipping. Client/DPR not measured. Neither establishes1366×768/DPR1 baseline acceptance |
| Workspace/OCCT | Inherited shell visible; real CAD is a default tube/source bridge, not schematic baseline geometry. No full-workspace or geometry fidelity PASS from this run |

Full visual match remains CONTEXT_MISMATCH. Layout structure and behavior results
above do not close typography, production context or engine acceptance gates.
Normalized app-owned1366×768/DPR1 evidence remains separately documented in the
existing implementation review; the desktop captures add real input/modal evidence.

Final read-only checks:47capture/36receipt hashes,5comparison pairs and65local
review links PASS (before adding this verification link). Current product source
inventory29files/12retained captures/108mutable links PASS. Approval verifier
PASS10selected baselines/1407artifacts. These verify bytes/links and retained
evidence, not a fresh build/CTest run or an automatic visual acceptance decision.

## Tool corrections and permission finding

Reusable helper `tools/qt_desktop.py` pins only this exact Qt executable and reuses
the original guard backend in isolation. Qt QMenu is titled Laser Tube CAM; the
untitled window can be a shadow. Initial shadow-only popup action was refused
before input, then the Qt-specific pinned-title policy was corrected and live-tested.

Two native Open dialogs shared a title when a warning appeared. Capture-only
optional --hwnd was added with RED/GREEN to select one exact freshly listed handle;
scope/identity/foreground/occlusion guards remain. 30/30 data-only helper tests PASS.
No arbitrary typing/launch/resize/termination API was added. Supported Computer Use
provided literal typing and one relaunch; GDI supplied the usable images.

The old137-byte integration fixture exists but its ACL permits content reads only
to CodexSandboxOffline (others had attributes/permissions only). Native Open reported
[permission denied](../../../debug_output/qt-layers-desktop-r01/25-open-warning.png).
The same137bytes/SHA256 were written as a NEW desktop-readable QA fixture under
debug_output and imported successfully. Original file/ACL unchanged; no Windows
security, UAC or driver/service settings changed. Fixture hash:
`2a0395ee3fd154ad2a8bf9761baafcd981be7053dae5cf9dfbf9238cf9acefaa`.

Retained failed after-captures include main dirty-title change and actual Assign
title mismatch. Input had happened; fresh inventory/capture verified the result.
No failure was treated as automatic permission to repeat a click. Native screenshot
timeout remains NOT_FIXED; this route avoids that failing capture API.

## Handoff

Final observed main: 2026-11-11 10:23:45 Asia/Bangkok, title laser_asking *, actual
fixture triangle-host-readable, one source contour bound L2, Craft revision1,
demand1, part checked, no contour selection, view-only L1, no result, preview
unavailable, dirty. No modal/input after53. App left running. Fresh-observe on resume;
do not reuse any saved HWND/PID/coordinates. Do not relink while executable runs.

Current QA slice is recorded. Remaining fidelity work requires same production
context or the existing normalized harness, including the recorded typography/copy
differences; real multi-part/Nest/stale/locks, persistence, engine adapters and LTCP
remain separate gates. No new roadmap implementation, agent delegation, TubeKit/
hardware input, delete/move/cleanup or global/provider/credential change.
