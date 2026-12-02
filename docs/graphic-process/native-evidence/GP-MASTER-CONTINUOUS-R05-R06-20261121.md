# Continuous survey R05–R06 — validation, history, freshness and export

2026-11-21, Asia/Bangkok. **GP-SURVEY-CLOSEOUT-R01 / EXECUTING; full survey PARTIAL; Qt UNCHANGED.** These bounded findings do not close all W25–W29 families. No product/helper/algorithm/approved/security changes or product tests.

## Provenance and runtime

Raw: `debug_output/gp-master-continuous-r05-20261121/` and `debug_output/gp-master-continuous-r06-20261121/`. R05 findings are inherited from the preceding continuation; PNG011/021/028/045/073 and fresh080 were reopened there. Do not interpret this as all R05 images reopened in the next continuation. Successful R06 PNGs were individually emitted/viewed during R06. Missing sequence numbers include refused input or failed after-capture; receipts remain preserved. SHA/sidecar checks are separate from image-view provenance.

User TubeKit PID24212, main HWND48369402, executable `C:/RayToolSoftWare/TubeKit/TubeKit.exe`; bounds[-8,-8,1374,736], PNG1382×744. Prior native capture UNVERIFIED; authorized scoped Pillow/guarded input and native AX usable. Client/DPI/monitor mapping UNVERIFIED. No app launch/close/kill. User instance retained for the continuous task.

SourceA `gp08-square-array-r0-20261119`: rectangular80×80/R0/t2/L200, eight12×20 holes, demand4/checkON; two scratch Results retained. Historical Auto nest is the lower history boundary, never Undo it.

## R05 — bounded validation/history findings

- Ordinary Compensation6 on a12×20 hole logs Complete, without a visible green offset in the inspected view. Clear/Undo011–017 were recorded. This does not prove analytic collapse or deletion semantics.
- Batch Interval0, width2 was accepted; selected contour was almost invisible. Reopen026 shows0.01mm. Negative Interval also reads back0.01mm and is accepted028. Exact resulting gap count/geometry on this dense contour is OPEN.
- Count2 after Interval changes output to visible gaps. Reapplying Count2 adds a separate Batch history unit; changing toCount4 yields four visible gaps. Three Batch units undone046–048, baseline049. Do not infer exact dense-Interval geometry from Count output.
- Overcut0/negative reads back0; Overcut5 adds one unit; repeat5 does not add another retained unit. Negative Gap reads back0 and adds a separate Gap unit after Overcut5. UndoGap077, UndoOvercut078, RedoOvercut079.
- R06 closes inherited history:001 RedoGap,002 UndoGap,003 UndoOvercut, reaching original/nextUndoAutoNest.

## R06 W25–W27 — Lead controls and reapplication

Target hole7; Selected/holeON/cutoffOFF. Lead-in Line+arc90°/length6; Lead-out Line90°/length3; position flagsOFF.

| Probe | OBSERVED | Locator R06 |
|---|---|---|
| Arc radius0, Apply | Accepted; straight-looking lead; reopen0mm |007–008|
| Same parameters again | Set lead logged, similar visible output; own history unit |009,024–027|
| Radius−2, blur | Remains−2mm |011–019|
| Lead-in length−3 or0, blur | Normalizes0.01mm |011–019|
| Angle450, blur | Normalizes180° |011–019|
| Angle−45, blur | Remains−45° |011–019|
| Radius−2 with angle90/length6, Apply | Accepted; reopen retains−2 |020–021|
| Radius3 restored, Apply | Visible arc appears |022–023|

The angle/length blur probes were **not Applied**. Negative-radius output is not metrically characterized. Four Set lead units undone024–027 restore original; nextUndoAutoNest. Lead same-parameter history differs from ordinary Compensation same-value Cancel observed in R04; no blanket idempotency rule.

## R06 W28 — source Lead and existing Results

031 Result1 baseline: placement1 eight holes, no orange Lead. Source Apply036 adds Line+arc90°/6/r3 in + Line90°/3 out onhole7. Result1/037 still shows its eight placement1 holes without Lead; row metrics402/two parts unchanged. Result2/038 visible controls also lack Lead, but view covers only part of the Result: no whole16-hole claim. Source040 retains Lead. No dirty/stale/rebuild indicator was seen in the inspected UI; internal association/cache invalidation is UNOBSERVABLE from this evidence.

Undo060 restores source baseline; Redo063 recreates Lead for export; Undo073 restores source baseline again. Existing W24 Compensation/Microjoint/Reverse/Move/Square evidence can be reused only with its original scope: [W24 R02](GP-MASTER-W24-CONTINUATION-R02-20261121.md).

## R06 W29 — actual EEDF export; reopen OPEN

Manual physical/printed75 text and full PNG were reopened: `docs/ui-reference/tubekit/B04-B06-manual/TK-MANUAL-pdf-075.*`. Manual distinguishes Export single part/EEDF drawing from EPF one-part nest for TubeHMI. Edition/build correspondence UNKNOWN.

Left blue export button opens Select folder; its format dropdown is clipped below the window. Cancel059; no export claimed for that route.

Right-click source → **Export single part**064 → Save As065 → format popup066/068 → guarded popup-click069 selects EEDF → filename focus070/type071 → Save072. Native log **Saved successfully**. New file (no overwrite):

`debug_output/tubekit-b06-live-r02/files/gp-master-lead-r06-20261121.eedf`

- Bytes:16682.
- SHA256:`C2DE960801658E542DD82854A19753820E1356B2D3CAD80AB251D6878E3AD6D4`.
- Saved recipe: Lead onhole7; other holes original. Source Undo073 occurs **before** reopen attempt to distinguish session from disk.

Add→Open074–075: filename WM_SETTEXT076 timed out; fresh077 still empty. Focus078 and one recovery attempt079 timed out again. No more filename retry. Lookin navigation081–083 reached debug_output with983directories; slow paint084–087. Cancel088 was sent, aftercapture failed;089 still showed Open. Fresh read-only inventory later found Open absent/main enabled;090 fresh workspace capture confirms recovery and **no import occurred**.

**Export/file bytes VERIFIED; reopen/geometry/process persistence OPEN.** Filename submission, session form memory or saved bytes alone do not establish round-trip. Do not repeat the same timed-out filename route without a new supported hypothesis.

## Boundary R06/090; continuation

SourceA original, no own geometry edit active, no modal/Open dialog; zoom aroundholes7/6/8/9. Next Undo **Auto nest — DO NOT RUN**. Demand4/checkON/two scratch Results retained. Session Lead memory90°/6/r3 in +90°/3 out is not disk persistence. C: about4.17GB free at R06 boundary.

Next: continue remaining validation/reapply families and independent W30 eligibility/context inventory; W29 remains gated until a distinct supported reopen route is verified. Keep earlier metrology/Surface/Bridge gates. No per-GP approval pause.
