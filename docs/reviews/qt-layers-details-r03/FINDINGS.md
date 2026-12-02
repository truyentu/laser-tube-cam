# Settings/Layers — Qt detail comparison

2026-11-11, Asia/Bangkok. **Intermediate detail-r04; superseded by
[detail-r05](../qt-layers-details-r04/FINDINGS.md).** Changes are in the existing Qt project. This is an
implementation review candidate, not a new HTML design or a new approval.

[Five approved/actual pairs](REVIEW.html) · [Hashes/provenance](EVIDENCE.json) ·
[Fresh desktop QA](../qt-layers-desktop-r03/FINDINGS.md).
Authority: registry-selected TK-LAYERS-008-SL-R02-P1, manifest SHA256
2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010.

## Product changes and evidence

The previous V path clipped its diagonal ends at the top edge. New vector-derived
10×8 artwork keeps butt ends/miter join inside the canvas. Area supersampling
replaces ringing-prone Lanczos filtering. The radio remains13px with ring/gap/dot;
caption spacing is now8px and the All indicator moved1px left. Combo text padding
is12px. Assign counts are77px high with the reviewed separator color.

Header/footer rules, Cancel width and footer button positions were corrected by
pixel samples against the exact approved crops. Role badge gained its radius and
corrected vertical placement. QLabel's default framed-text indent added2–3px to
the explicit QSS padding; the shared dialog label helper now sets indent0. All
changes are scoped to LayerDialogs.cpp and generated control resources. Model,
revisions, shell and engine behavior were not changed.

Final **detail-r04** executable:
out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe,
SHA256 **5bed457bfe32d1d9868454665e2e9694aa6c59e88906b9336bebd32df942eb3c**.
Debug/Machine OFF build exit0; **57/57 relevant CTests PASS**. Logs are pinned in
the manifest. An initial narrower regex ran15tests; the final57-test run covers
ImportOptions/LayerAssign/LayerUi/PipelineState/ProjectLayers/SelectionManager/
TubeInfoFormat. Tests do not grant visual acceptance.

Five final client captures1366×768/DPR1 and all five native-size comparison pairs
were opened: editor, engrave, invalid, assign, no-selection. Exact reference pixels
come from the frozen PNGs, cropped without resizing. Three enlarged diagnostic
pairs were also opened: [radio](../../../debug_output/qt-workspace-r02/detail-study-r04/radio.png),
[chevron](../../../debug_output/qt-workspace-r02/detail-study-r04/arrow.png),
[counts caption](../../../debug_output/qt-workspace-r02/detail-study-r04/caption.png).
Enlargement is diagnostic only; original captures remain available in the viewer.

| Gate / region | Assessment |
| --- | --- |
| Corrected radio caption/indicator placement | Matches the target row/spacing; both selected and unselected exercised on desktop |
| Chevron | Top-edge clipping corrected; footprint/location follows reference; small antialias coverage differences remain at6× |
| Disabled fields | Preserved muted arrow/fill/border/placeholder; desktop protected-intent click makes no change |
| Corrected header/footer/counts geometry | Measured separators/button bounds corrected; no clipping in five states |
| Notice padding / badge | Automatic QLabel indent removed; text starts closer to approved position |
| Strict whole-dialog visual | **FAIL / remaining differences**: Qt text has colored subpixel edges; radio ring/dot and chevron edge coverage still vary. Editor “Fixed in V1” summary label remains left of the approved right-aligned text; some unit-label and glyph metrics remain different. No blanket renderer exemption or auto PASS |
| Full workspace | **CONTEXT_MISMATCH**: actual OCCT/diagnostic scene, source-name punctuation and project status differ from the approved production fixture |

No reference screenshots were updated, large regions masked or tolerances raised.
The remaining geometry item is explicitly retained rather than called a font-only
difference. DPR2 artwork is supplied; runtime visual inspection remains DPR1.
Earlier detail-r01/r02/r03 captures and their reviews retain their original hashes.

## Actual desktop behavior

The same final executable was launched through native Computer Use. Guarded
Pillow/GDI verified L8/no-pierce/disabled intent/Cancel, existing DXF import,
Selected0/0/None, All+L1=1/0, All+L2=1/1, Apply L1→L2/Craft0→1, reopen BeforeL2,
same-target1/0/disabled Apply and Cancel retaining revision1. See desktop findings
for recovery events and the final observed state. Native screenshot timeout is
NOT_FIXED; no hardware, solver/export or persistence acceptance is claimed.

Inline source/resource review retained native widgets and signal connections;
no agents, commits/worktree, deletions/moves or security/provider changes.
Next fidelity work can use this concrete candidate to review the residual text/
summary alignment and small edge coverage. Persistence remains a separate phase.
