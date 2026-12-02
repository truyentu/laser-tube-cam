# GP master R27 — Square Deviation discriminator

2026-11-22 Asia/Bangkok. EXECUTING; full survey PARTIAL; Qt UNCHANGED.

## Sources and context

[R25–R26](GP-MASTER-CONTINUOUS-R25-R26-20261122.md) restores the source/nest
boundary before this return. [W12](GP-MASTER-W12-SQUARE-20261121.md) tested
two offset holes without a route discriminator. The recorded R27 hypothesis
adds a third target to establish an aligned reference; this is behavior
research, not algorithm implementation.

Manual physical/printed45–46 text and full PNG opened, including after resume.
Original TubeKit.pdf SHA256
`25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
MANUAL46 describes admitting segments near the same Flycut line; it does not
specify the internal comparator/tolerance. Edition/build correspondence UNKNOWN.

Responsive user TubeKit PID30412, main17238856, executable
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, main rect[-8,-8,1374,736], visible/
not minimized; Pillow PNG1382×744. Native capture initial/retry/reset-fresh
failed earlier in this continuous session; UNVERIFIED. Existing exact-app
Pillow/guarded input and native AX work; separate client/DPI/monitor UNVERIFIED.
PID24212 restart permission was used in R09; no restart/kill of30412 occurred.

Raw: `debug_output/gp-master-continuous-r27-20261122/`.
HYPOTHESIS.md, Tcl, runner and actual fixture log preserve provenance.
All successful numbered PNGs001–055 were individually opened across this
continuous run;008/013/016 have no PNG because capture/input was refused.
Resume047 confirms the active2.001 operation before any further action.

## Fixture and metrology

[Fixture card](../fixtures/GP-08-square-three-reference-r27.md).
New STEP76903bytes/SHA256
`1D1142704C2F0EE257E01233B20FC1A8AEC05ECA4898707116A087332D757AB4`.
Offline DRAW checkshape valid; source mm,80×80/R0/t2/L200, long axisZ.
Three sharp12×20 holes on one wall, source centerX−20/−18/−20 atZ60/100/140.
Inherited Tk library warning retained in log; not a warning-free runtime claim.
ExplicitZ import006 recognizes Rectangular80×80/R0/t2/L200, holes2/3/4,
ends1/5. Bottom-view menu logs Top view; discrepancy retained.

Native corner snaps, not pixel conversion:

| Evidence | Native start/end XYZ mm | Result |
|---|---|---|
|015|(-26,70,-40) → (-26,150,-40)|Interval80; ΔX0/ΔY80/ΔZ0|
|019/AX019|(-26,150,-40) → (-24,110,-40)|Interval40.05; ΔX2/ΔY−40/ΔZ0|

## Observed Deviation behavior

Same baseline, Select all hole excludes ends, X direction, SegmentOFF60,
SurfaceOFF. One own Undo after every successful operation.

| Deviation mm | Form/output | Vertical-side ordering | Verified Undo |
|---|---|---|---|
|0.1|024/025, zoom026|Low route|027|
|3|030/031|High route|032|
|1.999|035/036|Low route|037|
|2|040/041|High route|042|
|2.001|045/046, resume047|High route|048|

Every result is ONE group of3holes/12sublabels. Group count alone fails to
distinguish the behavior. Low left-side ordering: top2_7, bottom2_8, middle2_9;
right: top2_10, bottom2_11, middle2_12. High left: top2_7, middle2_8,
bottom2_9; right: bottom2_10, middle2_11, top2_12. Connecting moves visibly
follow these different orders. These labels describe the displayed route;
they do not certify NC execution or laser state.

RECORDED_BOUNDED: on this native2mm-offset fixture the transition is between
1.999 and2, with equality2 on the high route. Do not generalize this to a
universal <= comparator or recovered tolerance/geometry algorithm. W12's
earlier two-target observation is consistent but did not discriminate this
policy; it is not replaced by a claim that membership/group count changes.

## Surface control and restoration

049–052 restore session Deviation0.1/SurfaceON, X/SegmentOFF60. Confirm053
gives one group with the LOW route/order, like the corresponding OFF0.1 case.
Undo054 restores3 separate holes. This bounds the same-face OFF/ON pair only;
Surface's general cross-face meaning remains OPEN. No equivalent sweep added.

Six Flycut operations, six individually verified Undos027/032/037/042/048/054.
Undo055 removes ONLY the own R27 import. Twelve retained sources restored,
demands4/4/1/1/1/2/4/4/4/4/1/1; onlyArcF checked, Results empty. Current original
F05, original contour2/unselected, no modal/Measure. Own operation edits0;
nextUndo retained Add from file DO_NOT_RUN. NativeAX055 records history.
Square memory0.1/X/SegmentOFF60/SurfaceON restored; not factory/disk persistence.

## Recovery and limits

-008 view action refused BEFORE send; fresh009 then correct popup-click010.
-013 middle measurement target blocked by tooltip; no input sent. Pick order
 changed to the top anchor instead of clicking through the tooltip.
-016 Measure action SENT2/2; aftercapture refused as occluded. Fresh017 confirmed
 Measure active; no replay.015/019 completed two-point measurement and exited.

Offline DRAW console exited; only user TubeKit30412 remains for the next
continuous survey. No new GUI process, Save/Export, product/helper/algorithm/
approved/security change or product build/test. Evidence hashes/receipt inventory
are offline QA, not product tests. Full GP08/W12 and survey remain PARTIAL;
16/36 whole packages DONE_BOUNDED unchanged. Next eligible return must state a
new discriminator, e.g. Segment anchor vs geometry location; Surface requires
a suitable cross-face/curved context, not another equivalent same-face sweep.

Offline [QA index](../../../debug_output/gp-master-continuous-r27-20261122/evidence-index-055.json):
52PNG hashes/44receipts (41aftercapture successes,3refused/failed), register
counts and links in10current document sections checked. Initial link checker
included unrelated historical packages; scope corrected to new current sections,
query strings excluded from filesystem paths. No historical artifact changed.
