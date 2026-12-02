# GP-05 — Microjoint: manual placement and measured width

2026-11-19. **MANUAL_PICK_WIDTH_AND_ROLLBACK_RECORDED_BOUNDED / GP-05_PARTIAL**.
Manual39–43 text/full PNGs +47actual TubeKit PNGs opened.
Manual no-preselection hole2: size2/OFF gives native2mm gap; size4/ON gives
native4mm gap after zoom. Earlier4.0743 cursor probe is not exact metrology.
Confirm→repeat picks; Esc/right-menu Cancel retain committed gaps. First ON
pick moves start to bottom microjoint; second gap retains first start marker.
Per-pick Undo/Redo recorded; 3picks/4Undos/1Redo, all own gaps undone.
Entry2/OFF restored/Confirm/no-pickEsc/reopen44 checked; framing restored48.
FullGP-05PARTIAL: Batch quantitative distribution/interval/range, validation,
corner/curved/end/pseudo targets, scope/Clear/process/cache/disk remain OPEN.
Next proposed **GP-05 Batch Count — measure count/distribution**, then Interval;
inherit T01; all earlier GP/PC residuals retained. No implicit PoC/code phase.
35fallback receipts/34after-images/1sent-aftercapture failure at02,
recovered by fresh exact modal capture04, no replay. Native captureUNVERIFIED
after3timeouts/one reset; list/AX/3set_value/6scroll work. Helper unchanged.
Pre-existing TubeKitPID23776 remains open with original part; no own process
created/closed, no importUndo/Save/Export/Clear/delete. R51PID22856 untouched.
Geometry/start restored at screenshot level; command/redo history differs.
No Qt/producer/SDK/build/production test/OCCTPoC/approval change.
Source index SHA256 `d8759cdc54a6067d6fdd156755053cd0cce35e6bbb702b5ba1056cb97206f645`.

## Sources and entry context

- MANUAL §2.3.5 starts physical/printed39, continues40–43. Text and all five
  full-page images opened. Page39 also contains GP-04 context;43 begins Chop.
  Manual `docs/raytools/TubeKit.pdf`, SHA256
  `25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8`;
  edition/build match UNKNOWN. [M039](../behavior-survey/evidence/E-GP-M039.md),
  [M040](../behavior-survey/evidence/E-GP-M040.md), [M041](../behavior-survey/evidence/E-GP-M041.md),
  [M042](../behavior-survey/evidence/E-GP-M042.md), [M043](../behavior-survey/evidence/E-GP-M043.md).
- OBSERVED TubeKit2.0.0.53437/exact `C:/RayToolSoftWare/TubeKit/TubeKit.exe`,
  SHA256 `608f2b4715f66ebf32e421b5d97ae7ede1f3c5090c48df2ca1247e525021a0ba`.
  Reused userPID23776/mainHWND8064638. Already imported fixture name/header
  matches known80×80/R0/t2/L200/8sharp12×20holes/twoends; not reimported.
  Source candidate/hash in [index](../behavior-survey/GP-05-MICROJOINT-OBSERVATIONS-20261119.json).
- Entry01: no selected contour; part/library checksOFF; Results empty;
  wire view with serial/path-start markers. Current log includes user
  Compensation/Undos before this run. Those are not this run's commands.
  Rendering/view/other display flags not changed; zoom alone changed/reversed.

## Manual intent and UI contract

MANUAL: leave a short section of original cutting trajectory uncut to retain
the piece in the parent tube. Manual mode exits via Esc/right mouse. Clear
microjoint is a separate command. Batch Count/Interval, type filters
cutoff/pseudo-cutoff/hole, Selected/All, size filter by **trajectory length**.
Example min0/below-min applies to nothing. This run does not revalidate Batch.
Historical [T01](../behavior-survey/evidence/E-GP-H02.md) Count5/width1 and
Selected Interval10/width1 visible patterns remain separate14-Nov evidence.

OBSERVED manual form04,317×217: size2mm, Auto modify start point to microjointOFF,
Confirm/Cancel. These are session entry values, not factory defaults. Edit3
then Cancel06; reopen09 remains2/OFF. Confirm closes form and activates
“Set microjoint for contour” repeat picking. No preselection was needed.

## Native before/after and width

| Trial | OBSERVED | Images in run |
|---|---|---|
|2mm / auto-startOFF|One left-edge pick on hole2; Esc retains one gap, original start on right edge remains|10–12,16–17|
|Undo/Redo/reUndo|Gap removed/restored/removed; logs say Manual microjoint|18–20|
|4mm / auto-startON|Bottom-edge pick; gap formed and white start marker/ordinal moves to gap's left boundary|23–25|
|Repeat pick, same mode|Second left-edge gap added; white start marker remains at first bottom gap|26–28|
|Right exit|Right-click opens menu; choosing Cancel microjoint exits, both gaps remain|27–28|
|Per-pick Undo|One Undo removes last left gap only; second removes bottom gap and restores original right-edge start|37–38|
|Session and restore|PostUndo form retains4/ON; restored2/OFF submitted, no-pickEsc, reopen verified|39–45|

Native measurement, mm, U-axis−180°:

| Trial | Start(X,Y,Z) | End(X,Y,Z) | Interval |
|---|---|---|---|
|2mm left-edge gap|(14,41.6429,−40)|(14,43.6429,−40)|2mm|
|4mm bottom gap, zoomed|(16,50,−40)|(20,50,−40)|4mm|

[2mm AX](../../../debug_output/gp05-microjoint-20261119/MANUAL-WIDTH2-AX.json)
and [4mm AX](../../../debug_output/gp05-microjoint-20261119/MANUAL-WIDTH4-ZOOM-AX.json).
These are two straight planar examples. Second4mm gap was not separately
measured; curve arc-length/geodesic/frame/general placement formula OPEN.
OFF and ON examples use different width/edge; not a matched-pair isolation.
At screenshot level, the clicked point lies at one boundary of the gap in
these examples; do not generalize a centered/one-sided/direction formula.

Measurement boundary:30–31 returned15.9257→20,4.0743mm. The first point was
not verified endpoint-snapped. Zoom33 and corrected pick35 produced16→20,
4mm36. Keep both raw records;4.0743 is neither accepted output width nor
evidence of a producer error. No geometry changed between these measurements.

## Commit, cancel, rollback and ownership

Esc logs Cancel microjoint but keeps completed placements. Right-click opens
a menu; Cancel microjoint there also keeps them. Restored2/OFF Confirm then
Esc with zero picks did not create a visible gap. Each of two same-session
picks has its own Manual microjoint Undo. First2mm trial also Redo/reUndo.
Tooltip/AX cached Undo Add from file and Can't Redo labels were stale;
actual log and before/after frames establish what happened.

Final log delta:3Microjoint entries/3Cancel microjoint,3Measure/3Cancel
measurement;3placements/4Manual microjointUndos/1Redo. No Add from file or
Compensate command added during this run; existing import and user log remain.
Geometry/start restored at screenshot level and zoom returned to entry framing48.
Form restored2/OFF and reopen44 verified. Command/redo history differs from
entry; do not claim byte-identical session restoration. No Save/Open trial.

## Tools, evidence and process lifetime

[Index](../behavior-survey/GP-05-MICROJOINT-OBSERVATIONS-20261119.json):
47actual app PNGs, all opened; no derived image; no03PNG.
35receipts, 34after-images. Source02 click sent2/2,
aftercapture refused because new modal occluded main; fresh inventory then
capture04 on exact “Set microjoint size” recovered, no input replay.
No helper/adapter/security changes. Native capture3timeouts/one reset→UNVERIFIED;
native list/AX/3set_value/6scroll work. Fallback exact executable/hash/foreground/
hit/bounds/freshness/one-attempt guards retained.
Main outer rect[2,42,1366,768]/image1364×726; modal317×217. DPI/DPR/client/monitor
not separately measured, no native capture/UI fidelity parity claim.

No process launched or closed. Final current TubeKitPID23776/main window and
user fixture retained; pre-existing LaserTubeCamR51PID22856 untouched.
[Final processes](../../../debug_output/gp05-microjoint-20261119/FINAL-PROCESSES.json),
[windows](../../../debug_output/gp05-microjoint-20261119/FINAL-WINDOWS.json),
[log](../../../debug_output/gp05-microjoint-20261119/FINAL-AX.json).
No import/Save/Export/Clear/file deletion/hardware/Qt/producer/helper/SDK/build/
production test/OCCTPoC/approval change. Prior lostR0/R5 remains unrestored.

## Remaining / next

Manual placement/physical width/exit/per-pick rollback now RECORDED_BOUNDED;
**fullGP-05PARTIAL**. Batch Count/Interval quantitative number/distribution/
remainder, min/max equality/type/scope, move-start matched pair/existing-start
rules, invalid/overlap/corner/curved/end/pseudo targets, Clear/independent
process preservation/cache/source-sharing/disk remain OPEN.

Next proposed: **GP-05 Batch Count**, count/distribution on known12×20mm
rectangle/perimeter64mm, then Interval; inherit historical T01 rather than
repeat UI-only confirmation. No implementation prerequisite.
[Evidence QA](../../../debug_output/gp05-microjoint-20261119/MICROJOINT-QA.json)
checks files/hashes/logs/links only, not production tests or engine acceptance.
Final verification: **475 checks PASS / 0 failures**. Initial QA path-literal
escaping was corrected in the checker; source screenshots/receipts unchanged.
