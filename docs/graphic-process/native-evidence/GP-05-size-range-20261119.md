# GP-05 — Batch Size range around64mm

SIZE_RANGE_EQUALITY_RECORDED_BOUNDED / **GP-05 PARTIAL**,2026-11-19. Native behavior survey.
[Card](../behavior-survey/functions/GP-05-microjoint.md) ·
[Index](../behavior-survey/GP-05-SIZE-RANGE-OBSERVATIONS-20261119.json) ·
[Previous Interval width2](GP-05-interval-width2-20261119.md) ·
[Checkpoint](../../ui-inspire/CHECKPOINT-GP05-SIZE-RANGE-20261119.md).

## Sources and controls

MANUAL §2.3.5 physical/printed42 text and full PNG read/opened. Size range is
defined by **contour trajectory length**, not bounding-box dimensions. Manual
does not specify equality, epsilon or comparison formula. Manual SHA256
`25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8`.

OBSERVED existing userTubeKit23776, executable `C:/RayToolSoftWare/TubeKit/TubeKit.exe`,
SHA256 `608f2b4715f66ebf32e421b5d97ae7ede1f3c5090c48df2ca1247e525021a0ba`. Prior reported
version2.0.0.53437 inherited; About not rerun. Existing imported part
`gp08-square-array-r0-20261119`, tube80×80/R0/t2/L200; no new import.
STEP candidate SHA256 `f194fc388d1bd7ac35ce2c9f9d3bfef5112098f5514a7e508ac3ea81c6437aa3`.
Only hole2 selected, nominal12×20mm/perimeter64mm from prior qualification.
Constant Selected graphic/Interval10mm/width2mm/auto-startON, Cutoff lineON,
Surface holeON/PseudoOFF; part checksOFF/Results empty, wire view,
Display processing pathOFF. This is a filter eligibility survey, not a repeat
of width/distribution metrology. HiddenCount5 remains untouched/inherited.

## Native trial matrix

|Mode|Min/mm|Max/mm|OBSERVED after one Confirm|Settings / result / Undo PNG|
|---|---:|---:|---|---|
|Smaller|63.9|999|No-op / Cancel|09 / 10 / —|
|Smaller|64|999|Applied|13 / 14 / 15|
|Smaller|64.1|999|Applied|18 / 19 / 20|
|Larger|0|63.9|Applied|25 / 26 / 27|
|Larger|0|64|Applied|30 / 31 / 32|
|Larger|0|64.1|No-op / Cancel|35 / 36 / —|
|Between|63.9|64.1|Applied|40 / 41 / 42|
|Between|64|64.1|Applied|45 / 46 / 47|
|Between|64|64|Applied|50 / 51 / 52|
|Between|63.9|64|Applied|55 / 56 / 57|
|Between|63.9|63.9|No-op / Cancel|60 / 61 / —|
|Between|64.1|64.1|No-op / Cancel|66 / 67 / —|

PNG prefixes resolve in [actual run](../../../debug_output/gp05-size-range-20261119/)
or exact paths in the index. APPLIED means new visible gaps and shifted start
marker, with no Cancel log; each has one subsequent `Undo: Batch set microjoint`
and visually restored contour/start. No-op retains the selected contour/start
and logs `Batch set microjoint` then `Cancel`. No-op cases were **not Undone**.
No validation warning was observed at min=max64 (or the two off-target equal
ranges). [64,64] actually applies, so equal min/max is not rejected here.

OBSERVED: nominal64 equality is admitted by Smaller, Larger and either Between
bound. Labels “Smaller than” / “Larger than” therefore do not imply a strict
exclusion of nominal equality in these tests.
INFERRED bounded fit: `L <= min`, `L >= max`, `min <= L <= max`.
**OPEN:** exact floating comparison, internal tolerance/epsilon and portability
to other scales, curved contours or imported approximations. The0.1mm probes
are not a search for the smallest tolerance. Min>max, negative/huge or
unparsable values were not tested. No general validation contract is inferred.

## Visual and log corroboration

80actual PNGs01–80 were opened in the continuous survey.01–64 viewing is
preserved by compaction handoff;65–80 opened after resumption; manual42 and
entry/selected/equality/no-op exemplars reopened. Main1364×726 at window
[20,0,1384,726], dialog632×478; per-image metadata/hash in index/sidecars.
Target enlarged x814…917/y152…322; header obscures part of upper edge.
Dashed selection pixels are **not gaps**. We do not count gaps or derive exact
width/placement from these selected screenshots. Region[810,185,925,325]
green-mask comparison corroborates8same mutation deltas(66pixels),4no-op
deltas0 and8Undo deltas0; this is no geometry/NC algorithm verification.
First-slot actual geometry and NC uncut count remain **OPEN**.

Exact [log delta](../../../debug_output/gp05-size-range-20261119/LOG-DELTA.txt):
13Batch commands =12selected trials +1empty-selection restoration;
8Undos,5Cancel(4filtered-out +1emptyrestore), one `Set microjoint count: 0`.
No Measure/Redo/import/Save/Export/Clear. No-opCancel alone would not prove
the filter; its association with unchanged PNG and matched successful64mm
boundary controls supports the bounded observation.

## Transport and restoration

56guarded fallback inputs:42click/14popup-click; every receipt has a viewed
source, successful packet and opened after-image. No failure/refusal/unknown
result/replay/reset. Native18set_value/4scroll worked, with readback/capture;
no fallback receipts are claimed for those native APIs. Native screenshot
capture remains UNVERIFIED inherited; zero fresh attempts. Helper/security
unchanged. No new process. UserTubeKit23776 retained for next survey;
LaserTubeCam R51PID22856 untouched.

All8successes Undone;68clears selection.71–74 restore min0/max999/width1/
All size;75emptyConfirm logs count0/Cancel without geometry change.
77reopen verifies All size/min0/max999/Interval10/width1/auto-startON and
same target checkboxes/scope; hiddenCount5 not reverified.78Cancel,
79–80reverse both zoom steps. Final80 shows entry framing/contours/start.
Exact entry/final pixel equality is not claimed: cursor moved and zoom
roundtrip changes a few marker raster pixels. History differs. No Save,
Export, Clear, delete, reimport, importUndo or disk persistence assertion.

## Next bounded question

GP-05 Batch Type selection: Surface hole/Cutoff line OFF/ON with qualified targets; proposed, not run. Pseudo needs a qualified fixture. Retain first-slot actual geometry OPEN and all GP/PC residuals. FullGP-05PARTIAL. No Qt/producer/SDK/build/OCCTPoC/approval change;
production tests NOT_RUN. Earlier Count/Interval/manual and all GP/PC residuals
retained. Index SHA256 `d337d791747a73837e91b812f99eec7c50d674d90f5244e292bbb429553047a6`.
