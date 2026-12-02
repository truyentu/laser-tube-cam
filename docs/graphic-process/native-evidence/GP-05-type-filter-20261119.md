# GP-05 — Batch type filters: Surface hole / Cutoff line

2026-11-19. **TYPE_FILTERS_RECORDED_BOUNDED / GP-05_PARTIAL**.
Eight selected OFF/ON trials on planar hole2 and end10, same imported
80×80/R0/t2/L200 tube, Interval10/width2/auto-startON/All size/PseudoOFF:
hole applies iff Surface holeON; end applies iff Cutoff lineON, bounded to
these targets. Four applied/fourUndos; four count0/Cancel no-ops not Undone.
BothOFF rejects both targets; bothON admits each individually; mixed/All not
tested. Manual42 text/full PNG reviewed.67actual PNGs stored;45key PNGs
opened in this continuation.51successful fallback receipts/51after-images
(41click/10popup); helper/security unchanged. Native captureUNVERIFIED
inherited/no new attempts/reset. Latest AX log stale; new log corroborated
with actual PNG51/55/61, not relabeled as fresh AX. No-op emptyConfirm61
restores entry parameters; reopen63 verifies Interval10/width1/autoON/
All size/min0/max999/Selected/cutoffON/surfaceON/pseudoOFF. HiddenCount5
inherited/untouched. Visible gaps Undone, whole-part framing68 restored at
same scale with raster offset. **End10 start-marker rollback discrepancy
OPEN**; do not claim full start/metadata restoration. History differs.
UserTubeKit23776 retained for next survey; R51PID22856 untouched; no process
created/closed. No Save/Export/Clear/delete/import/Qt/producer/SDK/build/
production tests/OCCTPoC/approval change. Next proposed **GP-05 Clear
microjoint — Clear and separate Undo/Redo on one planar hole**; not run.
Pseudo needs a qualified native target. First-slot/other GP/PC gaps retained.
Index SHA256 `c8ed6d4f5bd1cb8169807f8b2998a32eceedd9a5a0cc65c7485981e5010a2cc8`.

[Card](../behavior-survey/functions/GP-05-microjoint.md) ·
[Index](../behavior-survey/GP-05-TYPE-FILTER-OBSERVATIONS-20261119.json) ·
[Checkpoint](../../ui-inspire/CHECKPOINT-GP05-TYPE-FILTER-20261119.md).

## Sources and controlled context

MANUAL §2.3.5 physical/printed42, text/full-page PNG read/opened: type
selection sets whether microjoint applies to cutoff line, pseudo cutting,
and surface hole. Manual does not promise exact internal classification,
combination logic, Undo implementation or NC geometry. Source hashes and
fixture identity are pinned in the index. Existing userTubeKit23776, build
2.0.0.53437 inherited; About not reopened. No fixture imported in this slice.

OBSERVED: same current part `gp08-square-array-r0-20261119`, recognized
rectangular80×80/R0/t2/L200, eight12×20mm surface holes plus two ends.
Only hole2, then only end10 selected; part checksOFF/Results empty;
wire view/processing pathOFF. All size/min0/max999; Interval10mm,
width2mm/auto-startON; PseudoOFF throughout. Every Confirm changes only
the two tested type checkboxes, with successful trials individually Undone.

## Native trial matrix

|Selected target|Cutoff line|Surface hole|OBSERVED|Settings / result / Undo PNG|
|---|---|---|---|---|
|Hole2|OFF|ON|Applied|10 / 11 / 12|
|Hole2|OFF|OFF|No-op/count0/Cancel|15 / 16 / —|
|Hole2|ON|OFF|No-op/count0/Cancel|19 / 20 / —|
|Hole2|ON|ON|Applied|23 / 24 / 25|
|End10|ON|ON|Applied|33 / 34 / 35, settled36|
|End10|ON|OFF|Applied|42 / 43 / 46, fresh45 beforeUndo|
|End10|OFF|OFF|No-op/count0/Cancel|50 / 51 / —|
|End10|OFF|ON|No-op/count0/Cancel|54 / 55 / —|

Exact PNG paths and hashes: index and
[run directory](../../../debug_output/gp05-type-filter-20261119/).
APPLIED denotes visible contour interruptions/marker change and native
Batch command followed by its own Undo. Selected dashes alone are not gaps;
the comparison is against the same selected target before the command.
This slice tests eligibility, not exact gap counts/width/NC geometry on ends.
No-op outcomes have unchanged visible contour and explicit count0/Cancel;
no Undo was sent for a no-op, avoiding an accidental Undo of the import.

OBSERVED bounded conclusion: Surface hole controls hole2; Cutoff line
controls end10. Enabling the other category alone does not admit that target.
BothOFF rejects both tested targets; bothON admits each separately.
INFERRED: checkboxes enable a union of recognized contour categories.
All-graphics/mixed-selection union, duplicate handling and pseudo cutting
are **OPEN**, not established by these eight single-target trials.

## Rollback and session behavior

Four successful edits/four logged Undos. Unselected26 and56 show continuous
target contours again;68 shows all eight holes/two ends at the original
whole-part scale. **Start metadata is not fully restored:** end10 marker
moves after the first applied command; afterUndo35/36 it differs from31.
After second result43 it moves to the projected end; Undo46 returns it to
the post-firstUndo location. Final56/68 still differs from the pre-trial
marker. This is an observed display/rollback discrepancy, not a proven
internal algorithm defect or measured global3D coordinate. Do not apply
extra Undos: tooltip46 identifies the preceding action as Add from file.
Hole/start geometry and process metadata beyond inspected raster remain OPEN.

Empty-selection Confirm61 restores parameters without changing visible
geometry and logs count0/Cancel. Reopen63 verifies width1/Interval10/autoON,
All size/min0/max999/Selected/cutoffON/surfaceON/pseudoOFF;64Cancel.
HiddenCount5 is inherited/untouched, not reverified.68 returns the same
scale as01 with a few pixels of framing offset; exact pixel equality is
not claimed. History/redo stack differs. Nothing saved or exported.

## Evidence and transport limits

67actual PNGs stored (01–43 and45–68);45opened/reopened in this continuation,
enumerated in the index. Other prior PNGs are retained, not falsely labeled
independently reviewed here. Manual42 full image was opened separately.
51fallback receipts,41click/10popup-click, all successful packets and51
after-images with pinned source hashes. Missing sequence44 has no receipt
and is not counted as an attempted/sent action. Fresh45 backs Undo46.
Current continuation uses native one set_value60 and four scrolls65–68;
65 unexpectedly zooms in and66 reverses that before67–68 restore scale.
Earlier native actions are not reconstructed as exact counts from filenames.
No helper/security changes. Native capture remains inheritedUNVERIFIED;
no new capture attempt/reset. list_windows missed a current modal, while
fresh list_apps returned the exact dialog; no invented identity was used.

AX entry-to46 log delta is reliable for the first six trials. Later
51/52/61 AX document_text still ends20:54:05 although actual PNGs show the
new events. [LOG-DELTA](../../../debug_output/gp05-type-filter-20261119/LOG-DELTA.txt)
therefore explicitly combines prior AX delta with visual transcription of
PNG51/55/61:9Batch commands (8trials +1emptyrestore),4Undos,
5count0/Cancel. This is no claim that stale AX became fresh.

Final process/window inventory: one userTubeKit23776/main/no modal;
LaserTubeCam R51PID22856 untouched. No process created/closed. Keep the
user part/instance for the next survey. No input after final68.
Evidence/document QA is separate from product tests, which were NOT_RUN.

## Next bounded question

GP-05 Clear microjoint: one planar hole, Clear and separate Undo/Redo; proposed, not run. Pseudo cutting still needs a qualified native target. Retain end-start-marker rollback discrepancy and other GP/PC residuals.
