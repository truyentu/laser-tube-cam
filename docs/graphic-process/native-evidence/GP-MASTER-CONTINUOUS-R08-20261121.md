# GP master continuous R08 — Open recovery boundary

2026-11-21, Asia/Bangkok. **W29 BLOCKED_EVIDENCE; full survey PARTIAL.**

## Question and authorized route

Reopen the EEDF exported in [R05/R06](GP-MASTER-CONTINUOUS-R05-R06-20261121.md)
by observed folder/file clicks, avoiding the previously timed-out WM_SETTEXT route.
The hypothesis was recorded before input in
[HYPOTHESIS](../../../debug_output/gp-master-continuous-r08-20261121/HYPOTHESIS.md).
No helper, product, algorithm, approved package or Windows setting was changed.

## Observed sequence

Raw images/sidecars/receipts:
[R08](../../../debug_output/gp-master-continuous-r08-20261121/).
001–008 are inherited from the preceding continuation; 009 and 011 were opened
in the recovery continuation. 010 was not produced because after-capture failed.

| Frames | Actual observation |
|---|---|
|001–003|Original Square source → Add → Open; no own geometry edits active.|
|004–006|Up navigation from fixtures to tubekit-b02 then debug_output.|
|007–008|One Name-header sort input; next frame did not establish completion.|
|009|Fresh helper inventory/capture: Open HWND9702814, PID24212, exact TubeKit executable; folder debug_output with a descending-looking list. No EEDF selected. Sort completion remains unverified.|
|009 action receipt|One Cancel click at (851,700), input_result requested2/inserted2 and input_status SENT_NOT_YET_VERIFIED. Later error says foreground was not granted/no input sent; preserve this conflicting receipt rather than treating it as a clean pre-input refusal.|
|011|Fresh Open capture after that attempt still shows the same folder/dialog. No import, recovery or Cancel completion verified. No replay.|

Read-only process checks reported Responding=False with increasing CPU
(20628.15625 → 20686.84375 seconds during recovery). Native list_windows exposed
only the main EmpowerTubekit window, not Open. The scoped helper returned both
main HWND48369402 and Open HWND9702814, visible/not minimized, exact executable
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID24212. Open rect[0,0,1366,728];
main rect[-8,-8,1374,736]. Separate client/DPI/monitor remains unverified.

## Data and history boundary

Before Open, [R07](GP-MASTER-CONTINUOUS-R07-20261121.md)/099 verified original
Square source with no own geometry edit/import active, no Measure/selection,
demand4/checkON and two scratch Results retained. Next Undo **Auto nest — DO NOT RUN**.
That is the last verified workspace; the current modal prevents re-verifying it.
The queued sort/Cancel outcomes are unknown. No Save, Export, Delete, Close,
force termination or new GUI launch in R08. User-owned PID24212 remains open.

The saved EEDF is still separate verified disk evidence (16682 bytes,
SHA256 C2DE960801658E542DD82854A19753820E1356B2D3CAD80AB251D6878E3AD6D4).
No EEDF import or process round-trip was observed in R08. Form memory and the
existing file do not close W29. Native capture remains inherited UNVERIFIED;
Pillow capture works but input delivery/processing in this busy dialog does not.

## Continuation

Freeze app input while it remains unresponsive; continue independent W31 source
inventory, W32 reconciliation and W33 traceability work. Fresh inventory/capture
is required before any next app action. A forced restart would discard unsaved
workspace and requires the user's decision under project process-lifecycle rules;
do not kill the user instance or open a competing instance without that decision.

## Final read-only recovery check

Still Responding=False/CPU21309.96875, exact same PID/path/main/Open returned.
Capture012 failed without an inspected frame;011 remains last inspected Open.
No further input or replay; no Close/kill/launch. C free4131315712 bytes.
[W32/W33 audit](GP-MASTER-W32-W33-RECONCILIATION-R08-20261121.md) records independent documentation progress.
