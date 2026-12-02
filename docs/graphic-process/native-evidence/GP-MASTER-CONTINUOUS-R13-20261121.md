# GP master R13 — Cutoff numeric validation

2026-11-21. **Full survey PARTIAL; Qt unchanged.** R13 raw evidence existed beyond
the R12 written boundary. This report was reconciled in R14 from receipts,
selected actual images and the live app. It is not a claim of a new R13 run.

Raw: `debug_output/gp-master-continuous-r13-20261121/`. Original F04, rectangular
80×80/R0/t2/L200, flat-hole3 and corner-hole2; retained imported comparison D.
Exact TubeKit30412 was reused, no restart. Manual physical/printed43 text and
full PNG reopened in R14. No product/helper/algorithm/approved/security changes.

## W25 — Grid

|Input|Confirm/reopen/output|Evidence|
|---|---|---|
|X0/Y0, Offset3|Native command commits one axial cyan path; reopen X1/Y0|010–012|
|Negative counts (X already reads0, Y edit−2)|Reopen X1/Y0; command accepted|014–016|
|X2.9/Y2.9|Reopen2/2; two axial and two cross paths visible|018–020|
|Offset−3 with2/2|Reopen0mm; cyan paths remain|021–023|
|Restore3/1/Offset3|Confirm then five separate UndoGrid operations restore original|024–034|

Both-zero is not a no-output trial: the native readback and visible axial path
disprove that hypothesis. Integer truncation is bounded to positive2.9; do not
generalize arbitrary rounding/overflow. Negative X/Y normalize nonnegative,
with the both-zero recipe further forcing X1. No output dimensions newly measured.
005–009 and017/024–031 are inherited evidence, not newly opened in R14.

## W25 — Conner

039 input distance−5, Offset3/Double;040 command accepted;041 reopen **−5mm**.
042 distance restored5;043 Offset−3;044 command accepted;045 reopen **Offset0**.
Distance and Offset use different observed validation. Two separate operations
were still active when R13 stopped with dialog045 open; not a clean boundary.

R14 restored Offset3 by one Confirm and individually undid that restoration,
Offset probe, then distance probe (R14/003–006). Next native Undo tooltip is
Add from file: **DO NOT RUN**. No import was undone.

R14 independently opened R13/010–012,014–016,018–023,032,039–041,043–045
(19 PNGs); all other R13 viewing claims remain inherited. R14/001 matches045
hash and confirms the live dialog. Original F04 restored, D comparison import
retained; A/B/F04/D demands4/4/1/1, onlyB checked, Results empty. Geometry
rollback is separate from session form memory. Full W25/W26/W27 not closed.
