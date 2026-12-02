# GP master continuous R63 — Conner meaningful lower bounds

22-Nov-2026. **RECORDED_BOUNDED / W25/W27.** Source survey only, full survey
PARTIAL; Qt UNCHANGED. Raw `debug_output/gp-master-continuous-r63-20261122/`.
PNG001–003 and005–037 each opened/inspected;004 was not produced because the
after-capture expected a wrong dialog title. Input was not replayed: inventory
identified **Conner cutoff**, fresh005 verified it. No helper/security changes.

## Source and fixture

Manual physical/printed43 text reread and full PNG reopened in this run,
`docs/graphic-process/behavior-survey/manual/TK-MANUAL-pdf-043.*`.
It defines Grid for planar holes, Conner for corner holes, Manual for picked
cutoff lines and blue cutoff paths before the hole cut. Numeric limits below
are native observations, not stated by that manual.

Responsive exact TubeKit.exe PID18940/main16779300 retained. Imported R59
80×80/R0/t2/L200 source, same geometry as sourceC/F04 corner-crossing hole2,
flat control3 and imported bridgedD4. Right view/RenderingOFF/Results empty,
checksOFF. One own import active, no own process/text at entry.
Selected hole2 by its upper projected boundary002; flat3 and D4 unselected.
Entry form005 Offset hole3mm/Double/distance5mm: session memory, not default.

## Native observations

| Trial | Result / evidence |
|---|---|
| Positive Single/Offset3/distance5 |006–007: Confirm creates cyan projected route and changes marker2 to right side; Undo008 removes route/restores marker. |
| Offset0 |010 input0.; Tab011 moves focus and formats0mm. |
| Offset−1 |012 input−1.; Tab013 image shows0mm, while immediate AX still reports stale−1. Fresh AX014 shows0mm. No warning. |
| Confirm Offset0/distance5/Single |015: cyan projected route/marker change accepted; Undo016 removes it. Reopen017 retains0/5. |
| Distance0, Offset3 |018–020: restored Offset3; distance0 retained as0mm after Tab. |
| Distance−1, Offset3 |021–022:−1mm remains after blur, unlike Offset hole. |
| Confirm distance−1 |023: no warning/Cancel; marker2 moves from upper-mid projection to lower-right. Blank click024 selects wholepart rather than deselects; Esc025 clears selection. No distinct cyan route is resolved in this view. Undo026 logs Undo:Conner cutoff and restores original marker. |
| Reopen negative |028 retains Single/Offset3/distance−1 after geometry Undo. |
| Confirm distance0 |029–030: accepted with lower-right marker like negative probe; Undo031 restores original marker. Exact route geometry is not established by this projection. |
| Restore entry settings |032 reopens3/0/Single. Set distance5 in033, Double034, Confirm035 then Undo036. Form memory restored to Double/Offset3/distance5 through Confirm; only this restore recipe undone. Esc037 clears selection. |

OBSERVED: the two fields have different lower-bound policies. Tested negative
start Offset clamps0; tested chamfer distance−1 remains and commits an Undo
unit plus marker change. Both zero submissions are accepted. Do not generalize
negative-distance acceptance to a recovered signed-offset algorithm or safe
physical toolpath. Distinct cyan output is visible for positive/offset0 cases;
exact zero/negative cutoff geometry/length/face and all upper bounds remain OPEN.
No Redo trial here; inherited Conner Clear/Undo/Redo evidence is separate.

## Boundary and continuation

037: original corner/flat controls and importedD4 retained, far end5, no cyan
recipe/selection/modal, Results empty. Ownimport1/process0/text0; next UndoImport
known, deliberately retained. Agent-created18940 responsive/kept for continuous
survey. Bridge10/1 restoredR62; ConnerDouble/Offset3/distance5 restored here.
TextD20 reobservedR61; old Nest/Comp settings require fresh qualification after
restart. Nativecapture inheritedUNVERIFIED; scopedPillow/guarded inputs/native
AX usable, with transient stale AX readback013 resolved014. Client/DPI/monitor
unverified. No Save/Export/newprocess/product/helper/algorithm/approved/security
changes or product builds/tests. Next W25 Grid count/offset fields with qualified
flat-hole view; no need to repeat known Conner positive/Clear contracts.
