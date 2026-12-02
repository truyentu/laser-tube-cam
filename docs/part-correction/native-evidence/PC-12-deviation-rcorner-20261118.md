# PC-12-G05 — Deviation at an unedited R-corner

Date:2026-11-18, Asia/Bangkok. Phase **E1 behavior survey only**.
**ATTEMPTED / bounded R5 comparison recorded; natural-collision qualification
and deviation-dependent early swing remain OPEN.** Neither tested native end
fixture has demonstrated natural interference. This is not a failed feature
or evidence that Deviation is ineffective. PC-12 stays `E1_NATIVE_PARTIAL`.

## Sources and controlled comparison

Manual `docs/raytools/TubeKit.pdf`, physical/printed60, §2.5.3.1, text and full
PNG reopened. PDF SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
**MANUAL:** Deviation distance lets the head swing earlier when approaching
an R-corner; Follow is normally1 mm. No onset formula, allowance geometry or
collision solver is supplied. Manual/build edition match is unknown.

Native user TubeKit `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID19852, main
HWND134390, title `EmpowerTubekit`, visible/non-minimized, bounds[6,0,1370,726],
PNG1364×726. Editor bounds[287,38,1078,690], PNG791×652. DPI/DPR, native client
rectangle and monitor mapping were not remeasured. Normal-vector display in
the main viewport was not toggled. No head configuration was edited.

Two **independently generated** Add standard part → Rectangle fixtures:
90×50/R5/t2/L200 mm, left/right Z0°. Header recognition and wizard fields are
visible in04–08 and33–36. Select near end ordinal1; library/result checks OFF.
Head **BC.BM03E.1002**, Follow1 mm, allowance1 mm, **Current section group**
remain fixed. These are in-memory parts, without a CAD/native-file hash.
Ordinals are UI labels, not proven persistent IDs. No manual vector drag,
Restore default or manual-editor Confirm was used.

| Case | Before Auto | Effective input and submission | After Auto, before detection | Fresh detection |
|---|---|---|---|---|
| R5-A | Default vector11; detection12 `No interference`; Cancel13 | Deviation1 mm after Tab17; Auto18, Command+Complete | Vector20 matches visible baseline | 21 `No interference` |
| R5-B, recreated | Default38; detection39 `No interference`; Cancel40 | Deviation20 mm after Tab44; Auto45, Command+Complete | Vector47 matches visible baseline and Auto1 | 48 `No interference` |
| R2 alternate suitability probe | Native90×50/R2/t2/L200/Z0 header57; unedited vector60 | **No Auto submission**; default detector only | No corrected-vector claim | 61 `No interference` |

Actual images and receipts: [raw run](../../../debug_output/pc12-g05-deviation-20261118/),
[action/image index](../../../debug_output/pc12-g05-deviation-20261118/OBSERVATIONS.json),
[native field/key record](../../../debug_output/pc12-g05-deviation-20261118/NATIVE-ACTIONS.json).
R2 did not supply a natural collision, so no further R2 parameter permutations
were run. The finite fixture search stops here.

## Visible result and its limits

[Labelled native comparison](../../../debug_output/pc12-g05-deviation-20261118/78-r5-deviation-comparison.png)
contains actual default11 / Auto1 frame20 / Auto20 frame47 canvas crops.
[Raster check](../../../debug_output/pc12-g05-deviation-20261118/RASTER-COMPARISON.json):
native editor ROI `(15,220)–(479,517)` contains the full vector boundary and
samples, excluding cursor and controls. All four pairs11/20,38/47,20/47,11/38
have **0 different pixels out of137808**. This is exact equality of that named
raster region only; no tolerance/mask was changed, and no vector-coordinate,
sampling-storage, BRep, history or detector correctness equality is implied.

**OBSERVED:** unedited R5 and R2 near ends are reported non-interfering by the
native detector at Follow1/allowance1. Both R5 Auto submissions close the form,
log Command+Complete, leave the displayed vector unchanged and subsequently
report No interference. Effective numeric values were checked after Tab.

**INFERRED:** these transverse unedited end fixtures may not require the
corner correction for which Deviation matters. This is a fixture-suitability
hypothesis, not a verified general eligibility rule.

**OPEN:** where along a naturally colliding R-corner path the head starts
tilting, whether/how1 versus20 mm changes that onset/orientation, direction,
interpolation or clearance. A positive before-interference case and a
discriminating result are still needed. Do not derive an algorithm, declare
Deviation broken, or promote the earlier controlled manual-distortion repair
to natural-corner/Deviation evidence.

## History observation and independent baselines

After Auto1, AX reports `UndoContour vector edit`; Undo25 actually logs
`Undo: Contour vector edit`, with the scratch part retained and next tooltip
`UndoAdd standard part`. Reopening Manual27 gives a **blank canvas**, and a
fresh capture28 is still blank. No input was replayed. This does not establish
deleted geometry, exact state restoration or the cause of the empty display.

Therefore the1/20 comparison does **not** use that Undo readback as a proven
baseline. Cancel29, Undo Add30, then create an independent identical R5-B.
Its default vector38 matches pristine11 in the named ROI; detection39 is
explicitly rerun. Auto20 is separately reversed by Undo50, again logged
`Contour vector edit`. Auto can create that history entry in these cases
without a visible vector delta. An unchanged raster is not an exact no-op.

## Transport, recovery and evidence accounting

Native screenshot remains **UNVERIFIED** after the earlier PC-05 bounded
recovery in this conversation; no screenshot retry loop in this slice.
Native list/AX/set_value/key calls worked. Existing user-authorized exact-app
Pillow helper supplied captures and guarded inputs; no helper/security/UAC/
provider change. Every input used fresh observed state and an inspected frame.

There are **76 raw PNG/sidecar pairs, all opened**, plus one derived comparison
opened. **66 fallback receipts /65 immediate after-images**. Manual command
from09 was sent, but the after-title was mistakenly `Contour vector edit`;
the actual modal is `Edit contour vector`. Inventory then fresh capture11
recovered without repeating the command. No PNG10 exists. The blank Undo
frames27/28 are preserved, not classified as successful restoration.

The continuation has **4 native set_value +2 Tab actions**, each followed by
AX readback and fresh fallback PNG. These are separate from fallback receipts.
Both Deviation settings were inspected in mm after focus left the editor.
The native-action record describes actual calls, not replay instructions.

## Cleanup and checkpoint

Undo Auto25/50; Undo Add30/51/63. Manual editors always Cancel. Wizard radius
restored2→5, Next accepted, Cancel69; reopening72 confirms90/50/R5. L200/t2/Z0
verified68. Auto reopening75 in original Circle context confirms
BC.BM03E.1002 / Follow1 / allowance1 / Deviation20 / Current, then X76.
These are session readbacks, not Save/Open disk-retention evidence.

Final [77](../../../debug_output/pc12-g05-deviation-20261118/77-final-restored.png)
at02:51:40+07:00: original `Circle D100 Thickness2_Nest_Nest1`, D100/L302/X1;
three results, second active, first locked, checks OFF; no scratch, modal or
picking mode. SHA256 `9DC8289A20CD82E984DDD7470FAFE016553FBEE7B0EF74E504D1B58E8E4FC0BB`.
**No app input after76. Next Undo is older Contour vector edit: do not Undo
further.** Visible restoration is established; history/logs differ from entry.

[Final native readback](../../../debug_output/pc12-g05-deviation-20261118/FINAL-NATIVE-READBACK.json)
confirms only the TubeKit main window remains. User TubeKit19852 and untouched
LaserTubeCam R51 PID22856 remain open for continued survey. No process was
launched/closed; no agent test app, Save/Export, production source/build/test,
LaserTubeCam QA, controller or hardware action. Registry/approved/prepared
bytes remain unchanged per [document QA](../../../debug_output/pc12-g05-deviation-20261118/DOC-QA.json).
No Qt/capability/engine/producer/approval upgrade; target NOT_REVIEWED.

**Next proposed: PC-12-G06 — Current versus All section groups**, NOT_RUN:
two distinct eligible groups with controlled known-bad vectors, inspect both
after each bounded scope submission and reverse each identified mutation.
G05 is deferred until a naturally colliding unedited path is available;
no automatic extra fixture search or algorithm phase.
