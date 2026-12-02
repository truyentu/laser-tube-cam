# Settings/Layers — font origins and common fixture

2026-11-11, Asia/Bangkok. Direct changes in the existing Qt project.

Font/title alignment and fixture/context are corrected. Strict pixel fidelity
remains open for fine glyph/control edges and context spacing. Implementation
acceptance has not been granted. [Review](REVIEW.html), [evidence](EVIDENCE.json),
[measurements](DIAGNOSTICS.json), [desktop](DESKTOP.html).

Registry selects TK-LAYERS-008-SL-R02-P1; manifest SHA256
2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010.
Approved/prepared bytes are unchanged. Current executable SHA256
d811fea9e872c5b433e47ff34aa7587d5ce768552e244558ed10a57d1c67caff,
Debug/Machine OFF. Final sequential build exited0; subsequent59/59relevant CTests
PASS. All9capture children exited0 on this exact hash, client1366×768/DPR1.

## Font root cause and correction

The previous title ink bounds matched Assign but its fractional X origin differed;
Project layers was one pixel too low. Eyebrow letter spacing was1px versus the
approved1.1px, with Assign one pixel too high. An isolated80variant origin/hint
probe, assessed on both actual title strings, supported local RGB live-title
origins: Assign +0.25pxX, editor −1pxY. Eyebrow tracking/origin is corrected.
Gamma variants did not improve both titles and were not applied. Small text keeps
the prior local RGBA rendering. No font install, Windows setting or screenshot
pixels are used by product widgets; controls remain live.

Fixed300×29title crop and279×16eyebrow crop; mean/max per-channel RGB differences:

| Region | Prior37b6 | Finald811 |
| --- | --- | --- |
| Assign title |3.127 /165 |1.686 /118 |
| Project layers title |7.564 /201 |1.533 /118 |
| Assign eyebrow |6.934 /137 |1.869 /113 |
| Project layers eyebrow |4.394 /137 |1.831 /110 |

These are diagnostics, not acceptance thresholds. All5finaldialogpairs and9full
clients were opened, along with4fontdetailtriplets and part/result context/scene
pairs. Title baseline/weight is visibly closer. Small captions, inputs and native
glyph coverage still differ slightly from Chromium. Radio/chevron assets are
unchanged in this pass; earlier corrections remain. No missing dialog controls,
groups or fields found in the five inspected states.

## Common fixture/context

Previously presentation cards/results, viewer profile and core bindings were seeded
independently; refresh overwrote diagnostic status with No project loaded, result
playback used the part label, and context always showed source bindings/readinessL1.
LayerReviewFixture now supplies profile/core/cards/results. Production context
reads selected-layer readiness, separates part/result selection and bindings,
shows stable identity/Craft revision, placements/order and current-result actions.
Two meaningful regression tests were observed RED→GREEN; missing result actions
were also observed RED before the test passed. Source IDs remain integer strings
for Assign; cN aliases exist only in the opt-in review presentation.

The final [common-context check](../../../debug_output/qt-layers-context-r01/COMMON-CONTEXT.json)
verifies four workspaces: D100/t2/L100; pA/pB; c1cutoffL1,c2holeL2,c3markL8;
partselectionc1 or resultselectionnone/rB; activeL1; Craft0/contentRevision0;
threeFreshresults with placements1/2/2 and rAlocked. App-owned view-swatch/capability
checks pass. No fake import source is set: hasImportedGeometry remainsfalse.
Clean diagnostic status says Review fixture / clean, never claims a saved file.

A capture-only vector QWidget uses the core bindings/selection to reproduce R02's
schematic positions for direct comparison. It is guarded by both capture and
schematic opt-ins, unavailable in normal startup. The actual OCCT framebuffer and
two OCCT workspace captures are retained and inspected separately. This removes
the old comparison of a random legacy triangle/long tube against the R02 fixture.
It does not add recognition or solver geometry to the diagnostic contours.

Frozen workspace.png remains the exact approved authority. Frozen result.png has
an editor modal. The closed-rB comparison uses supplementary browser evidence
rendered from the unchanged frozen source, explicitly not a new approved image.

## Remaining visual and production limits

- Context body/heading still use blue where R02 uses black; muted selection text,
  typography/bullet rows/scrollbar/details also differ. These are retained visual failures. Qt
  QLabel rich text does not implement browser line boxes/table height; cell padding
  corrected the compressed bindings. Identity is always expanded in this slice.
- Native checkbox, thumbnail and requested-field rendering differ from HTML.
  Ribbon/Results/Log rounding from prior audits remains; this pass did not redesign
  or silently waive the inherited shell.
- Qt schematic ellipse/axis/text raster edges and subpixel placements differ from
  SVG. The real OCCT tube is a different scene and is not claimed to match SVG.
- Actual unsupported Craft/Nest/Sort/playback/export stay disabled; result-context
  action buttons are present but disabled. R02 fixture can enable demo actions.
- Normal product still has the legacy single-document import path, no authoritative
  multi-part demand/repeats/persistence or real nesting result adapter. Matching
  diagnostic context proves UI comparison conditions, not production completion.

Whole-workspace exact pixel PASS, engine acceptance, project Save/Open, LTCP,
normal/arc acceptance, Reports and advancedCraft remain outside this result.
Native Computer Use screenshot timeout is not repaired; Pillow/GDI supplies actual
desktop evidence. No security/global/provider/credential changes or agent work.

Final-hash desktop smoke completed: editor/protectedL8/Cancel, legacy QA DXF import,
Selected0/All1/8targets/pendingCancel, ApplyL1→L2/Craft0→1, reopenBeforeL2,
same-targetno-op/disabledApply/identicalclick and finalCancel. App remains open;
desktop32 shows dirty QAtriangleL2/Craft1,0selected,0results,stopped/no modal.
See DESKTOP.html and DESKTOP-EVIDENCE.json for images, receipts and recovery.

Inline code review confirmed the schematic requires both capture and schematic
opt-ins; normal startup retains OCCT. Fixtures do not set hasImportedGeometry or
enable unavailable engine actions. Selected readiness validates part/epoch/localId;
result context hides source bindings and keeps actions disabled. No product source
changed after final03. Initial summary-inspection command failed at shell quoting
before execution; this file-based writer is the corrected route.
