# GP-05 — Auto-start OFF/ON and width at the start slot

AUTO_START_OFF_ON_AND_WIDTH_RECORDED_BOUNDED / **GP-05 PARTIAL**, 2026-11-19. Native behavior survey.
[Card](../behavior-survey/functions/GP-05-microjoint.md) ·
[Index](../behavior-survey/GP-05-START-SLOT-OBSERVATIONS-20261119.json) ·
[Previous Batch](GP-05-batch-20261119.md) ·
[Checkpoint](../../ui-inspire/CHECKPOINT-GP05-START-SLOT-20261119.md).

## Sources and controlled context

MANUAL §2.3.5 physical/printed40–41 text and full PNGs opened. Page40 describes
manual exit and Batch;41 shows Count/Interval, width and checkbox
`自动修改起点到微连处` (automatically modify start to the microjoint).
It does not define the geometry at closure or the distribution equations.
Manual SHA256 `25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8`.

OBSERVED existing user TubeKitPID23776, exact executable
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, file version2.0.0.53437,
SHA256 `608f2b4715f66ebf32e421b5d97ae7ede1f3c5090c48df2ca1247e525021a0ba`. Reused current imported part
`gp08-square-array-r0-20261119`,80×80/R0/t2/L200. Fixture candidate SHA256
`f194fc388d1bd7ac35ce2c9f9d3bfef5112098f5514a7e508ac3ea81c6437aa3`; no new import/round-trip qualification.

Selected hole2 only:12×20mm, perimeter64mm. Constant Selected graphic,
All size/min0/max999, cutoff/surfaceON/pseudoOFF; library checksOFF,
Results empty. EntryInterval10/hiddenCount5/width1/auto-startON.
Display processing pathOFF throughout this run. This is a Count experiment;
Interval was restored without selected geometry, not newly surveyed.

## Measurement and observed results

Old start `(26,40,−40)`mm, Bottom view/U−180°. Define reporting coordinate s
from the right-side midpoint down right, left along bottom, up left, right
along top and down to old start. This is a reporting convention. The enlarged
rectangle spans x814…1018,y195…536 pixels. Raster nominal coordinates below
have conservative±0.1mm bounds; differences±0.2mm. Do not treat them as BREP.

| Count | Width/mm | Auto-start | Visible open gaps | Nominal gap intervals s/mm | Marker s/mm | Settings/detail/Undo |
|---:|---:|---|---:|---|---:|---|
|4|1|OFF|4|12–13;25–26;38–39;51–52|0|10/12/13|
|4|1|ON|3|16–17;32–33;48–49|≈1|17/19/20|
|4|2|ON|3|16–18;32–34;48–50|≈2|24/26/30|
|4|2|OFF|4|11.2–13.2;24.4–26.4;37.6–39.6;50.8–52.8|0|35/37/38|
|1|2|OFF|1|31–33, opposite left side|0|42/44/53|
|1|2|ON|0|None visibly open|≈2|57/59/65|

Numbers refer to PNG prefixes in
[run evidence](../../../debug_output/gp05-start-slot-20261119/).
**Auto-start changes the distribution as well as the start marker.** OFF
retains the old marker and gives four open gaps forCount4; ON shifts the
marker and gives three open gaps. Width1→2 visibly widens open gaps. OFF
also shifts their positions; ONCount4 keeps visible gap starts near16/32/48.

INFERRED fit for the tested OFF cases: intervening cut length
`(64−N×width)/(N+1)`; visible pitch is that cut pluswidth. This fits12/11.2mm
cuts and13/13.2mm pitches forCount4, and31mm cuts forCount1/width2.
ONCount4 visible pitch fits64/4=16mm, independently of tested width1/2.
These are bounded fits, not a recovered algorithm, generalized count rule,
validation contract or guarantee on curved/other targets.

## What remains unresolved at the start

**The green edge through the old/new start remains continuous when ON**,
includingCount1/width2 with no visible open gap elsewhere. White marker
pixels are not an open gap. Thus the result supports a shifted marker and
different visible-gap distribution, but not an actual uncut segment at
closure or a manufacturing/NC uncut count. The index excludes right-side
white marker runs, cursor at upper-left in12/19/26, and corner raster pixels
from open-gap counting. Raw missing-green runs are diagnostic only.

The native2D editing window was opened to look for a distinct representation,
without editing. Its visual capture failed; it was closed normally. No
2D geometry claim follows. **Actual first-slot geometry stays OPEN.** This
bounded survey does not require recovering the internal algorithm.

## Native Measure probes

| Case | Native XYZ/mm and distance | Limit | Images |
|---|---|---|---|
|Count4/width2/ON|(26,40,−40)→(26,41.968,−40),1.968mm|Cursor near shifted marker; not exact gap endpoint|28–29|
|Count1/width2/OFF|(14,38.9709,−40)→(14,41.0278,−40),2.0568mm|Cursor probes near visible gap endpoints; consistent with nominal2mm|51–52|

First OFF probe placed only one start before foreign tooltip/foreground
refusal and Cancel46–49; it is **incomplete**, not a completed measurement.
Neither1.968 nor2.0568 is evidence of a width defect or exact metrology.

## Commit, rollback and session restoration

Six selected Confirms and six`Undo: Batch set microjoint` records in the
entry→final native log delta. No Redo/importUndo. Each Undo restores own
gap/start changes; final77 restores framing at screenshot level. Entry01
and77 have the same part/contours/markers, different cursor/log content.

Two empty-selection Confirms restore hiddenCount5/width1/ON69→70,
then activeInterval10/width1/ON73→74. Reopen72 confirmsCount5/width1/ON.
Both log`Set microjoint count: 0`/`Cancel`; geometry unchanged. Values
survive geometryUndo. No disk persistence claim. Command/redo history differs.

## Capture, failures and process ownership

72actual TubeKit PNGs opened;59fallback receipts:44click/8popup-click/7escape.
56have captured after-images. Two inputs sent2/2 but aftercapture failed:
30→selection recovered fresh32;59→wrong expected titleDRAW, fresh inventory
found`2D editing`. One46click refused **before input**, with receipt; fresh
activation48, Esc49 and restarted Measure50→52. No uncertain input replay.
Missing31/47/60/61/62/63 are not evidence images.

2D screen61/62 refused for occlusion; one native screenshot attempt timed out;
window63 rejected1186×731 image versus1188×732 bounds.2D visualUNVERIFIED.
Main native capture inheritsUNVERIFIED from prior survey. No resets, guard/
helper/security changes. Native list/AX,5set_value,6scroll,1AltF4 used.
Main rect[20,0,1384,726], PNG1364×726; modal632×478. DPI/client/DPR not
independently measured; fallback success does not prove native capture parity.

No process launched/closed. Closed only the owned2D window; final inventory
shows main userTubeKit23776 retained for the next survey and R51PID22856
untouched. Final no modal/selection/pending mode, checksOFF, Results empty,
wire view/processingOFF. No Save/Export/Clear/delete/import, SDK/Qt/producer/
OCCT work, production tests or approval change. Old lostR0/R5 remain unrestored.

## Remaining work

Next proposed: **Interval auto-startOFF/ON + width2**, to distinguish whether
the Count-only distribution difference also applies to Interval. First-slot
actual geometry remains separatelyOPEN. Keep count/length boundaries,
validation/overlap, size/type filters, curved/end/pseudo targets, multiselect/
All/nest/source-sharing, Clear/process/cache/disk and prior GP/PC residuals.
FullGP-05PARTIAL; no automatic transition to algorithm/implementation.

Evidence/document checks:
`debug_output/gp05-start-slot-20261119/verify-evidence.py` and`START-SLOT-QA.json`.
These verify recorded files/hashes/logs/links, not production geometry/NC.

Final evidence/document verification: **451 checks PASS / 0 failures**. Wrap-up inventory unchanged: userTubeKit23776 retained, R51PID22856 untouched; no new app input or production test. QA: `debug_output/gp05-start-slot-20261119/START-SLOT-QA.json`.
