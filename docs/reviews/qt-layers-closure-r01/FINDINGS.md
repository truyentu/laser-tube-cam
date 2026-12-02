# Settings/Layers — final-binary QA and implementation review

2026-11-11, Asia/Bangkok. Implemented in the existing Qt project.
[Five native-size R02/Qt pairs](REVIEW.html) · [Evidence](EVIDENCE.json) ·
[Final-binary desktop QA](../qt-layers-desktop-r06/REVIEW.html) ·
[Desktop findings](../qt-layers-desktop-r06/FINDINGS.md).

Authority: registry-selected **TK-LAYERS-008-SL-R02-P1**, manifest SHA256
2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010.
Approved/prepared bytes unchanged. This is a concrete implementation candidate;
design approval and implementation acceptance are separate.

## Result

**Behavior QA: PASS for the recorded scope on the final executable.**
Pillow/GDI verified Selected/All,8targets, pending Cancel, ApplyL1→L2/Craft0→1,
reopenBeforeL2, same-target no-op/disabledApply, disabled click unchanged and final
Cancel retainingCraft1.24PNGs/22guarded receipts, all opened. One existing137-byte
QA triangle was used; positive selected commit/filter/stale/locked-result branches
are covered separately by CTests, not claimed as desktop scenarios.

**Strict whole-dialog visual: FAIL remains.** Fine glyph metrics/subpixel-colored
edges and radio/chevron antialias coverage still differ. No blanket renderer
exemption, tolerance increase, screenshot replacement or control masking was used.
**Full workspace: CONTEXT_MISMATCH**, including production geometry/part context,
source punctuation/project status and diagnostic result provenance. No full-screen
or engine acceptance is claimed. Candidate is ready for scoped user review with
these differences visible, not automatically accepted.

## Changes and assessment

Only `src/ui/dialogs/LayerDialogs.cpp` changed in this closure pass:

- Unit captions mm/min/W/ms were10px/#728995 versus R02CSS11px/#7a8e9c;
  corrected their size/color while retaining right alignment and field geometry.
- Invalid input border was#ff424f versus approved#bd5960; corrected the dynamic
  style and the property rule. Guidance text was#b02f36 versus#a12f35; corrected.
- Apparent missing error stripe in a fitted pair was checked against raw pixels:
  both old Qt and R02 have the3px#bd5960 stripe. It was not a missing-control bug.

Opened all5new1366×768/DPR1actual clients and all5native-size pairs against frozen
references: editor, engrave, invalid, assign, no-selection. Editor984×665 and
Assign646×502 retain exact outer sizes. No source image was rescaled in the pairs.

| Region/state | Observed result | Remaining limit |
| --- | --- | --- |
| Editor catalogue/header/footer |8rows, protected badges, hierarchy, bounds and controls retained; no clipping | Fine text edges and summary glyph advances differ |
| Editor suggestions |11px unit labels restored, all3inputs/right-aligned units present | Native glyph raster differs; not exact-pixel acceptance |
| Engrave |L8role/disabledintent/no-pierce appearance and explanatory text present | Same text/chevron edge residual |
| Invalid |Input border/error stripe rawRGB189,89,96 match R02; full guidance/Apply remain | Font raster and captured caret blink phase differ |
| Assign |Scope,2combos,77pxcount panel,2dividers,notice/footer and targets present | Radio ring/dot/chevron coverage and context punctuation differ |
| No selection |0/0/None, disabledApply and no-matching message present | Same raster/context residual |

The normalized scenes exercise the actual layer model/UI and real OCCT renderer;
result rows are diagnostic presentation fixtures, not production solver output.
The dialog comparisons do not validate the different full-workspace content.
Runtime review is DPR1 only; DPR2 assets have not received equivalent visual QA.

Font diagnostics show relevant styled labels resolve to SegoeUI Regular/Semibold/
Bold as requested and retain PreferNoHinting/NoSubpixelAntialias; some controls
resolve default font strategy. Colored edge pixels remain despite that preference.
No system-rendering setting or global shell/font replacement was attempted. The
retained [radio](../../../debug_output/qt-workspace-r02/detail-study-r04/radio.png),
[arrow](../../../debug_output/qt-workspace-r02/detail-study-r04/arrow.png) and
[count caption](../../../debug_output/qt-workspace-r02/detail-study-r04/caption.png)
enlargements remain applicable because those assets/fonts were unchanged here.

## Verification and provenance

Executable: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe`, SHA256
**6797340e4a8bed862e4c1c34d30d41c6e7cf760fa92149d8f7abd717e7170d63**.
Debug/MachineOFF build exit0. **57/57relevant CTests PASS** after build completion.
The first test invocation ran before the test executable finished linking and
reported7BAD_COMMAND cases; its log is preserved separately. The post-build rerun
completed57/57 with0failures. No source change after this final build.

Prior [r05desktop](../qt-layers-desktop-r05/FINDINGS.md) verified the previous hash
44ed3a93… with27PNGs/24receipts. Its exact executable bytes were archived before
relink; it is not relabeled as final evidence. Final desktop is r06/hash6797340e….
No historical manifest was rewritten to hide changed executable/source hashes.

App left running at [24-final-main](../../../debug_output/qt-layers-desktop-r06/24-final-main.png),
15:49:05Asia/Bangkok: dirty QA triangle,1checked part/demand1,1contourL2,0selected,
activeviewL1,Craft1,0results,stopped,no previewdata/modal/job. No input after24.
Do not relink while open. Native Computer Use screenshot timeout remains NOT_FIXED;
the authorized guarded Pillow/GDI route supplied actual desktop evidence.

Next is scoped user review of this implementation candidate and the explicitly
remaining raster differences. Production fixture/full-workspace acceptance,
persistence/Save–Open/dirty coordination, adapters/LTCP/normal-arc acceptance and
Reports/advancedCraft remain separate OPEN work. No solver/export/hardware claim,
agents, deletion/move/cleanup, commit/worktree or global/provider/security changes.
