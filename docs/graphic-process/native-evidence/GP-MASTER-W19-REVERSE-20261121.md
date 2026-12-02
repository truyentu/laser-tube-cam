# GP master W19 — Reverse / open path / Lead

2026-11-21. **RECORDED_BOUNDED / NEXT_W20**. Full GP07 survey PARTIAL.
Manual physical/printed43–44 text and both full PNGs reopened. Manual describes
contour direction reversal; part180/nest reversal remain separate W24 contexts.
No internal algorithm/OCCT/producer conclusions.

## Setup and evidence

Existing user TubeKit24212/main48369402, exact executable
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`; scoped Pillow1364×726/[2,42,1366,768],
native AX works, native screenshots priorUNVERIFIED/not retried. Client/monitor/
DPI separately unverified. No GUI launch/close/kill. Existing F04 from W17 retained;
same STEP hash621ea9e536a9db197dd252d7fe5cade4b73cea37c4201689e017468fcb7053e2.
80×80/R0/t2/L200, C60 corner hole2/F40 flat hole3. ChecksOFF/Results empty.
[Raw/index](../../../debug_output/gp-master-w19-20261121/OBSERVATIONS.json),
59 actual PNGs individually opened; FINAL-AX preserves log. Two native scrolls,
all remaining inputs existing guarded helper. All after-images inspected.

## OBSERVED — mixed Batch CW and repeat (001–019)

Display processing pathON.005 F40 only selected, baseline CW; Direct006 changes
arrow to CCW, C60 unchanged. Full008 exposes both. Selected C60 BatchCW011
logs Cancel/no direction change. Select all hole013 selects both, ends remain
unselected. BatchCW015 changes F40 back CW, C60 retains its direction. Repeat017
logs Cancel/no visible mutation. One Undo018 restores mixed state (F40 CCW,
C60 original); Undo019 restores F40 original CW. Matching repeat inserted no
intervening Undo unit in this sequence. This is not a global no-op contract.

## OBSERVED — closed F40 with Lead (020–035)

Selected F40, Line-in90°6mm and Line-out90°3mm, Selected/holeON/cutoffOFF,
position flagsOFF. Confirm024; zoom/deselect028 shows inward coincident Lead
rays at right-edge midpoint. Native samples030–031:
(-10.9961,100,-40)→(-5,100,-40), chord5.9961mm. Curve picks near free end and
at junction; not certified exact6mm output or separate Lead-out measurement.
Reverse033 changes contour arrow, preserves visible Lead rays/junction. Undo034
restores winding; UndoSetLead035 removes rays. Closed coincident rays alone
cannot distinguish transfer of Lead-in/out ownership; next open case does.

## OBSERVED — qualified open wrapping path (036–048)

Fixture dependency only: Drawing wrapping line037, surface first038/second039,
Esc040 retains new serial5. Native output wraps around profile; projected route
crosses other geometry. This is not a newly imported hole. Distinct open ends
and independent selection044 qualify this path. First marker at A=(875,300)
screen reference; B=(905,430) has no start marker. Before Reverse, native samples:

- A=(5.3281,84.2672,-40)
- B=(12.4256,115.023,-40)
- Endpoint chord31.5641mm; **not wrapped path length**.

Direct045 moves serial5/start marker to B and reverses arrow on shared visible
segment; original holes/arrows retained. Samples047–048 pick B then A and return
the same displayed coordinates/chord with opposite deltas. Endpoint location
retention and direction/start exchange are bounded native observations. No
claim for exact hidden route/topology equality or all open path classes.

## OBSERVED — open Lead roles under Reverse/history (049–059)

Selected open path while start=B; Lead-in90°6/Lead-out90°3, Selected/both role
filtersON/position flagsOFF.052 shows long yellow Lead at B/short yellow Lead
at A. Reverse053 moves start marker to A, long Lead to A, short to B, reverses
path arrow. Thus visible long/short Lead roles follow new path start/end in
this case, rather than staying attached to the previous physical ends.
Actual output lengths/angles and native process IDs not measured.

Undo054 restores B-start/long-B; Redo055 restores A-start/long-A; Undo056
restores B-start again. UndoSetLead057 removes both Lead rays independently;
UndoReverse058 restores original A-start open path; UndoDrawing059 removes it.
Original F40/C60 outlines, serials and direction retained. No Microjoint or
Compensation applied here; their Reverse interactions remain W22/W30, not
inferred from Lead. Role-filter union/individual eligibility remains W23.

## Final boundary and residuals

059 original F04/Top menu(log Bottom)/no selection/modal/Measure/pick mode,
checksOFF/Results empty. Processing pathON/Highlight leadON/RenderingOFF;
forms retain Line-in6/Line-out3/both rolesON (session memory only).
All eight own mutations undone: four successful Reverse, one BatchCW, two
SetLead plus one Drawing; one open Reverse Redo/re-Undo
adds a history cycle, not a new recipe. Two matching CW probes canceled.
NextUndo retained F04 Import DO_NOT_RUN. No import removed or source saved.

W19 open direction/start, mixed-CW/repeat, closed/open Lead and independent
Undo/Redo recorded bounded. Exact Lead geometry and other process combinations
remain W22/W34; part/nest orientation W24. Full GP07/full survey PARTIAL.
Qt unchanged; no product/helper/security/approved/algorithm changes, no product
tests or Save/Export. User instance retained for automatic continuation W20.
