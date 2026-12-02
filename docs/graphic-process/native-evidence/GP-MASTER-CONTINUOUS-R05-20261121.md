# GP continuous survey R05 — validation and reapply/history

2026-11-21, Asia/Bangkok. **EXECUTING; full survey PARTIAL; Qt unchanged.**
Continues the approved sequential master task without per-GP approval stops.

## Context / source / transport

Reused user TubeKit PID24212, main HWND48369402, exact executable
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`. Fresh native inventory/AX and scoped
Pillow captures. Main bounds[-8,-8,1374,736], PNG1382×744; separate client/DPI/
monitor mapping unverified. Prior native screenshot failure remains UNVERIFIED;
not retried here. No GUI launch/close, product/helper/algorithm/security/approved
package changes or product tests. Manual physical/printed36–37 text and full PNGs
read/opened; unchanged source SHA256
`25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8`.

Raw new evidence: `debug_output/gp-master-continuous-r05-20261121/`.
SourceA square-array80×80/R0/t2/L200, eight12×20 holes; hole7 target, hole6/8/9
controls. Demand4/checkON/two pre-existing scratch Results retained.

## Reconciled inherited R04/066–098

The mutable R04 report/cursor stopped at065, but actual evidence and live app
continued to098. R05/001 matches098. Reopened actual inherited images:
068–071,073–075,078,080–085,090–095,097–098 (22 PNGs).

| R04 input / action | OBSERVED readback/output | Locator |
|---|---|---|
| Line Lead-in361°, length6; out90°/3 | Reopen180°; Set lead logged |068–070|
| Lead-in−1° | Reopen−1°; marker moves along right edge |071,073–074|
| Reapply same−1° recipe | Set lead logged; three actual Undos reach Auto nest |075,078|
| Lead-in−181° | Reopen−180° |080–082|
| Lead-in length−5 | Reopen0.01mm |083–085|
| Line+arc in90°/6/R0 | Reopen0mm; Set lead; no visible arc |090–092|
| R−3 | Reopen−3mm; Set lead; no positive arc visible |093–095|
| R3 | Positive arc visible; own Undo098 returns prior output |097–098|

These are field/session readbacks and visible output, not recovered internal
radius policy or independent lead metrology. Lead-out fields not inferred from
Lead-in. Four inherited positive units remained at098: −181°, negative length,
R0, R−3. R05/003–006 individually Undo all four; final tooltip Auto nest.
**Auto nest was never Undone.**

## W25 — ordinary Compensation at nominal collapse

009–011: Auto/90°/extendedOFF/Selected/holeON/cutoffOFF, entered6mm on nominal
12mm-wide hole7. Log Compensate+Complete, no warning; original contour remains
visible, no distinct offset path visible. Do not claim analytic zero-width line,
machining-valid result or discarded offset from that image alone.
Clear compensation015 logs Delete compensation without Cancel. Undo016 restores
compensation state; Undo017 logs Compensate and reaches Auto nest. Two distinct
history units exist despite no distinct visible offset. Exact collapse topology,
slightly-below/above threshold and internal tolerance remain OPEN.

## W25 — Batch microjoint Interval lower bound

Common recipe: Selected, All size, Surface hole+PseudoON/CutoffOFF,
autoStartOFF, width2mm, target hole7.

| Entered interval | OBSERVED | History / evidence |
|---|---|---|
|0|No warning; Batch logged; outline nearly absent at this zoom; reopen0.01mm|020–026; Undo022/Redo023/Undo024 restore/remove/restore outline|
|−1|Same nearly absent outline; reopen0.01mm|027–030; own operation subsequently Undone049|

Raster absence is not proof of zero cutting length. Readback0.01mm supports a
positive lower limit for these inputs; exact tiny cut geometry unmeasured.
Form readback persists across Undo independently of geometry.

## W26/W27 — Batch microjoint replacement and same-value history

While negative-interval output was active, Count2/width2 applied034: two actual
open gaps visible after Esc036. Reselect same hole037, reapply same Count2 via
039–040: logs Batch set microjoint again, visibly unchanged output. Change to
Count4 via042–044: four gaps visible045; old Count2 gap locations no longer open.
Unselected hole6/8/9 visibly unchanged in the inspected view.

Four sequential positive units: interval−1(028), Count2(034), sameCount2(040),
Count4(044). Undo046→049 produces2gaps, same2gaps, nearly-absent outline,
original closed outline; every step logs Undo: Batch set microjoint. This proves
same-value application has its own history unit, unlike ordinary Compensation
same-value Cancel in R04. Count changes replace the earlier visible recipe;
do not infer manual/Batch coexistence or hidden process equivalence.

## Input recovery ledger

-008: input sent; after-title mistakenly expected Compensation. Fresh list found
  Cutting seam compensation, capture009; no repeated opener.
-013: ordinary click on Clear popup refused before input (foreign hit surface).
  Fresh list/capture014; guarded popup-click015 succeeded; no guard relaxed.
-031 AX query: foreground PID unavailable; no input. Fresh native inventory and
  AX032 succeeded before setting the returned actual child edit.

## Running boundary049

No own geometry edits active. SourceA original, no canvas selection/modal/
Measure; nextUndo Auto nest DO_NOT_RUN. Demand4/checkON/two Results retained.
Batch session memory Count4/width2/Allsize/autoStartOFF, interval0.01;
min65/max63 retained but inactive Allsize. Compensation6/Selected/Auto/90°/
extendedOFF. Lead-in Line+arc90°/6/R3, outLine90°/3 from inherited form memory;
not requalified disk state. Continue remaining W25 fields and W26/W27 families,
then W28 onward; earlier geometry gates remain queued.
