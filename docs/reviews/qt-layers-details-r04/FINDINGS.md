# Settings/Layers — current Qt detail review

2026-11-11, Asia/Bangkok. Implemented in the existing Qt project.
[Five approved/actual pairs](REVIEW.html) · [Provenance](EVIDENCE.json) ·
[Final editor desktop check](../qt-layers-desktop-r04/FINDINGS.md) ·
[Extended Assign desktop QA before the final label-only edit](../qt-layers-desktop-r03/FINDINGS.md).

Authority: registry-selected TK-LAYERS-008-SL-R02-P1, manifest SHA256
2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010.
Approved/prepared files unchanged; this is an implementation candidate for review.

## Changes

- Chevron: unclipped10×8 vector artwork, butt ends/miter join and area coverage
  filtering. Radio13px retains ring/gap/dot; caption spacing8px; All indicator1px left.
- Combo text padding12px; Assign counts77px with reviewed divider color.
- Corrected header/footer separator positions, Cancel width/footer button positions,
  badge radius/vertical position. Explicit QLabel indent0 removes the extra2–3px
  Qt adds to bordered-text padding. Fixed summary label now explicitly right-aligned.
- Only LayerDialogs.cpp, generated control artwork and its generator changed in this
  follow-up. Model/revision/engine/shell and approved bytes preserved.

The previous captures are the visual regression reproduction. No tests of QSS
constants, screenshot masks or increased pixel tolerances were added. Native widgets
and signal connections are retained. Intermediate detail-r01 through detail-r04
captures/reviews retain their original provenance.

Final **detail-r05** executable:
out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe,
SHA256 **44ed3a93c26f40efb300e801ba069eed728258ac7a443e6e526b49f735edc97b**.
Debug/Machine OFF build exit0; **57/57 relevant CTests PASS**. Pinned logs are in
the manifest. Checks cover ImportOptions/LayerAssign/LayerUi/PipelineState/
ProjectLayers/SelectionManager/TubeInfoFormat. Build/tests are separate from visual QA.

## Visual assessment

Opened all five final actual clients and all five native-size pairs against frozen
references: editor, engrave, invalid, assign, no-selection. Actual clients1366×768/DPR1;
dialog dimensions984×665/646×502 unchanged. Crop pairs do not resize source pixels.
All states have their controls/footer and no observed clipping. Radio spacing,
combo text placement, corrected separators/button bounds/count panel and summary
alignment now follow the measured target. Protected fields retain disabled colors.

**Strict whole-dialog visual FAIL remains:** native glyph rasterization has colored
subpixel edges; fine unit-label/glyph metrics and ring/dot/chevron coverage still vary.
These small differences are visible in diagnostic enlargements and are not granted
a blanket native-renderer exemption. See [radio](../../../debug_output/qt-workspace-r02/detail-study-r04/radio.png),
[chevron](../../../debug_output/qt-workspace-r02/detail-study-r04/arrow.png) and
[caption](../../../debug_output/qt-workspace-r02/detail-study-r04/caption.png), which
remain applicable to unchanged artwork/fonts in detail-r05. DPR2 assets exist;
runtime visual inspection is DPR1 only.

**Full workspace CONTEXT_MISMATCH:** actual OCCT diagnostic scene, source-name
punctuation/project status differ from the approved production fixture. No full
workspace or engine acceptance. Reference screenshots were not updated.

## Desktop QA provenance

Final hash: new launch, maximize, editor/right-aligned summary/eight rows, L8 protected
Engrave/no-pierce, disabled intent click (identical04/05image hashes), Cancel.
Six PNGs/five guarded receipts, all opened. Final app clean/empty, no modal/job,
left running; no input after06. See final editor desktop findings.

Extended DXF/Assign desktop QA on detail-r04 hash
5bed457bfe32d1d9868454665e2e9694aa6c59e88906b9336bebd32df942eb3c:
Selected0/0/None; AllL1=1/0; AllL2=1/1; Apply L1→L2/Craft0→1; reopen BeforeL2;
same-target no-op/disabled Apply and Cancel retaining revision1.28PNGs/24receipts,
including old-binary pre-close images and failed after-capture receipts. That app
was then closed before the final label-only build. **Extended Assign desktop steps
were not rerun on detail-r05**; current Assign has final tests/actual normalized
captures. Older desktop evidence is not relabeled as the current binary.

Native screenshot timeout NOT_FIXED. No new manual/TubeKit intake was required for
this approved-target correction. No hardware, solver/export, persistence, agents,
commits/worktree, deletion/move or global/security/provider changes.

Next: user visual review of this concrete Qt candidate, with residual metrics/edge
differences explicit. Full production context and persistence remain separate gates.
