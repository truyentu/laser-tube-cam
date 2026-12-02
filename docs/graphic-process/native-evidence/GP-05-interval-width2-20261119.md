# GP-05 — Interval OFF/ON with width2mm

INTERVAL_OFF_ON_WIDTH2_RECORDED_BOUNDED / **GP-05 PARTIAL**, 2026-11-19. Native behavior survey.
[Card](../behavior-survey/functions/GP-05-microjoint.md) ·
[Index](../behavior-survey/GP-05-INTERVAL-WIDTH2-OBSERVATIONS-20261119.json) ·
[Previous Count OFF/ON](GP-05-start-slot-20261119.md) ·
[Checkpoint](../../ui-inspire/CHECKPOINT-GP05-INTERVAL-WIDTH2-20261119.md).

## Sources and controls

MANUAL §2.3.5 physical/printed41–42 text and full PNGs opened again. Page41
shows Count/Interval, microjoint size and auto-start; page42 defines size
filter by **contour trajectory length**, not bounding-box dimensions. No
distribution or closure equation is specified. Manual SHA256
`25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8`.

OBSERVED existing userTubeKit23776, version2.0.0.53437, exact executable
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, SHA256
`608f2b4715f66ebf32e421b5d97ae7ede1f3c5090c48df2ca1247e525021a0ba`. Reused current imported
`gp08-square-array-r0-20261119`, tube80×80/R0/t2/L200; no new import qualification.
STEP candidate SHA256 `f194fc388d1bd7ac35ce2c9f9d3bfef5112098f5514a7e508ac3ea81c6437aa3`.
Onlyhole2 selected,12×20mm/perimeter64mm. Constant Selected graphic/All size,
min0/max999, cutoff+surfaceON/pseudoOFF. ChecksOFF, Results empty, wire view,
Display processing pathOFF throughout. HiddenCount5 inherited/untouched.

## Measured visible behavior

Reporting s starts at old marker `(26,40,−40)`mm, down right, left bottom,
up left, right top, down to old start. Bottom/U−180° qualification inherited.
Enlarged native rectangle x814…1018/y193…534. Nominal raster coordinates
have conservative±0.1mm bounds; differences±0.2mm. No new native Measure.

|Interval/mm|Width/mm|Auto-start|Visible open gaps|Nominal gap intervals s/mm|Pitch/mm|Marker s/mm|Settings/detail/Undo|
|---:|---:|---|---:|---|---:|---:|---|
|10|2|OFF|5|10–12;22–24;34–36;46–48;58–60|≈12|0|09/11/12|
|10|2|ON|5|12–14;24–26;36–38;48–50;60–62|≈12|≈2|16/18/19|
|16|2|ON|3|18–20;36–38;54–56|≈18|≈2|23/25/26|
|16|2|OFF|3|16–18;34–36;52–54|≈18|0|30/32/33|

Numbers refer to actualPNG prefixes in
[run evidence](../../../debug_output/gp05-interval-width2-20261119/).
**In these two matched Interval pairs, ON preserves visible-gap count and
pitch while shifting gaps and start marker≈2mm.** This differs from the
previous Count pairs, where OFF/ON changed distribution/count. Width1 prior
Interval pitches11/17 become12/18 atwidth2, consistent with gap-plus-cut
spacing. INFERRED bounded fit: visible pitch=Interval+width; ON addswidth
to these tested gap positions relative to old start. This is not a recovered
general count/rounding/equality/clipping algorithm or an implementation spec.

The green right edge at start remains continuous. White marker right360–366
OFF/394–400ON is excluded; it does not establish an actual uncut first slot.
Persistent cursor left195–204 and isolated corner raster pixels are excluded.
Gaps touching corners count once along s. **Actual first-slot geometry and
manufacturing/NC uncut count remain OPEN.** No2D window was opened this run;
previous2D visualUNVERIFIED limitation remains. Do not infer full closure
geometry from a marker or reference remainder.

## Rollback and parameters

Native entry→final log preserves prefix and has four selected Batch commits
and four`Undo: Batch set microjoint` entries. Undo restores each own geometry/
start change. One additional empty-selection Confirm39 restoresInterval10,
width1/ON and logs`Set microjoint count: 0`/`Cancel`; reopen41 verifies values,
Cancel42 exits. Count mode/hiddenCount5 not touched/reverified. Final45 restores
framing/geometry/start at screenshot level; cursor/log/history differ.
No disk-persistence claim, Redo or importUndo. Entry/final AX, exact log delta,
windows and processes are in run. No pending modal/selection/mode at final45.

## Transport and ownership

45actual PNGs opened in continuous session;34guarded fallback receipts,
24click/6popup-click/4escape, all captured after-images. Zero input failures,
refusals, unknown outcomes or replay. Native4set_value/6scroll used. Main
native captureUNVERIFIED inherited; zero capture attempts/resets in this run.
Helper/guards/security unchanged. Main rect[20,0,1384,726],PNG1364×726;
modal632×478. DPI/client/DPR not independently measured; no native-parity claim.

Read-only wrap-up initially hit a JS local-binding error before dispatch;
using existing globalThis.sky successfully listed windows, no app input.
Wrap-up inventory retains userTubeKit23776 and untouchedR51PID22856; no process
launched/closed. Keep userTubeKit open for subsequent survey. No Save/Export/
Clear/delete/import, Qt/source/producer/SDK/OCCT or approval change;
production tests NOT_RUN. Older lostR0/R5 remain unrestored.

## Next bounded question

Proposed **GP-05 Batch Size range — Smaller/Larger/Between and min/max equality
around64mm trajectory length**. Not started. Keep actual first-slot geometry,
validation/overlap/length-count boundaries, curved/end/pseudo targets,
multiselect/All/nest/source-sharing, Clear/process/cache/disk and earlier
GP/PC residuals. FullGP-05PARTIAL; survey-first, no implicit algorithm/code.

Index SHA256 `8ad6028b1438d6b4556f71eb7720782c3a484a5f7b4d74968402288e9673bd01`. Evidence/document QA verifies files/hashes/receipts,
bounded raster fits/logs/links/status; it does not verify production geometry,
NC, Qt capability or native capture parity.

Final evidence/document verification: **344 checks PASS / 0 failures**.
QA: `debug_output/gp05-interval-width2-20261119/INTERVAL-WIDTH2-QA.json`.
No production tests or additional app input during finalization.
