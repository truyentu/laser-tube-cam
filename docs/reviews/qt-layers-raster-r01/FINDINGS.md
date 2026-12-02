# Qt Settings/Layers — raster correction R01

**Candidate for implementation review; not accepted.** Registry selects
TK-LAYERS-008-SL-R02-P1, manifest SHA256
`2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010`.
Approved/prepared bytes were not changed. R01 Settings/Layers is not authority.

[Five native-size pairs](REVIEW.html) · [Provenance](EVIDENCE.json) ·
[Measured crops](DIAGNOSTICS.json) · [Desktop QA](../qt-layers-desktop-r07/FINDINGS.md).

Final executable: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe`,
SHA256 `18dc5f97c50dca2131766769e7b53b1af779c7aa3b5b1f12008e4cbb25582822`.
Final Debug/Machine OFF build completed successfully; subsequent relevant
CTest **57/57 PASS**. No product source edits after that build. Build/test logs
and exact source/artwork hashes are pinned in the manifest.

## Implementation and evidence

- `LayerDialogs.cpp`: dialog-local QGraphicsEffect draws live widgets into
  RGBA8888 premultiplied, selecting grayscale A8 glyph coverage. Vertical font
  hinting retains fractional horizontal advances. This is live widget rendering,
  not a screenshot substituted for controls. Editing, validation, disabled states,
  mouse interaction and Cancel were exercised on the final binary.
- `generate-layer-control-artwork.py` and four radio assets: analytic circle
  coverage, derived from circle geometry rather than copying reference pixels.
  DPR1/DPR2 artwork supplied; runtime visual verification is **DPR1 only**.
- Chevron assets retained: polygon area, distance and browser-canvas experiments
  did not improve the measured reference match. Failed experiments are retained.
- No model/revision/shell/engine changes in this correction. The old tested
  executable and old source were archived before relink. Historical manifests
  were not rewritten to hide executable/source drift.

Qt source rationale: official Qt6.8.3
[qpaintengine_raster.cpp](https://raw.githubusercontent.com/qt/qtbase/v6.8.3/src/gui/painting/qpaintengine_raster.cpp)
lines398–412 select A32 for RGB32/ARGB32 and A8 otherwise. The existing
NoSubpixelAntialias request alone did not prevent colored caption edges on the
observed Windows raster surface. This source explains a render path; actual PNGs
provide the visual evidence.

## Visual findings

All five final actual clients and all five newly assembled pairs were opened in
the image tool: **editor, engrave, invalid, assign, no-selection**. Exact approved
PNGs are cropped at recorded bounds, without resizing. Editor984×665 and
Assign646×502; actual client1366×768/DPR1. Each pair has reference on the left and
actual Qt on the right, separated by20pixels. Enlarged details use nearest-neighbor
and are diagnostic only; original PNGs remain accessible.

| Region | Observed result / remaining issue |
| --- | --- |
| Editor structure | Eight rows, left catalogue, unit strip, fields, role badge, preview section, notices, summary and footer retain R02 arrangement. No missing control or new panel hierarchy in this dialog scope. Fine text width/stroke differences remain. |
| Engrave / disabled | L8 role protected; intent and pierce disabled; no-pierce note, moved readiness/summary and disabled fills remain present. Typography still differs slightly. |
| Invalid | Empty name, Untitled row/heading, invalid border, error stripe/text, validation summary and enabled Apply retained. Border/stripe raw RGB189,89,96 matches the prior R02 correction; caret blink phase is dynamic. |
| Assign / empty selection | Scope, filter, target, counts, Before, impact, footnote and footer remain in the reviewed positions. Count captions lose the conspicuous colored fringes visible before this fix. Heading and some small label metrics still differ. |
| Radio | Final checked crop max channel delta22→2, mean3.282→0.174; unchecked7→1, mean1.152→0.126. Ring/dot improve visibly in the opened detail. These numbers are not acceptance thresholds. |
| Chevron | Same fixed crop max12/mean1.367 before and after. Small edge-coverage difference remains. No enlarged tolerance or mask was used. |
| Text tradeoff | Count-caption crop mean7.231→3.387, max82→37. **Title does not improve uniformly:** mean4.457→5.048, max113→187 in the fixed title crop. R02 title itself has colored subpixel edges; grayscale policy removes those in Qt. Final title shape/weight remains a visible difference and is explicitly open for review. |

**Strict whole-dialog fidelity: FAIL remains** for residual glyph metrics,
heading rendering and control edge coverage. No automatic visual approval is
inferred from tests, crop numbers, geometry or hashes. The grayscale policy is a
candidate implementation choice with the title tradeoff disclosed, not an approved
change to the target design.

## Full workspace context

**CONTEXT_MISMATCH** remains. Approved workspace uses a schematic SVG contour
fixture, populated part/result context and simulated result rows. The Qt capture
uses a real OCCT D100/t2/L100 tube, presentation-only diagnostic result rows and
different capability state. The normalized capture metadata explicitly records
`solverRun:false`; no production solver output was created to imitate the fixture.
Desktop QA instead uses the one-contour triangle DXF and zero results.

The unchanged shell can be audited regionally against its existing mapping, but
neither these dialog crops nor the desktop maximize operation establishes a full
production-workspace match. A common production fixture, actual geometry/results,
selection and capability context is required for that gate. No broad masks, resized
references, enabled unavailable controls or modified approved screenshots were used.

## Scope closed and scope open

Behavior QA for the recorded final-binary editor/one-contour Assign path is
complete; see desktop findings for exact coverage and retained recovery failures.
Build/tests and evidence integrity are separate from visual acceptance.

Remaining: user review of this concrete candidate and the disclosed raster
differences; strict visual refinement and same-context workspace verification.
Save/Open/persistence/dirty coordination, adapters/LTCP/normal-arc acceptance,
Reports and advanced Craft remain separate phases. No hardware, solver, export
or persistence acceptance is claimed. App is left running; do not relink while open.

Review-wrapper browser QA passed for entry, five-pair viewer and desktop gallery:
all10 comparison/detail images and41 desktop images loaded; no outer-page overflow
or JavaScript exceptions at1366×768. All three browser screenshots were opened.
The first sandboxed attempt disconnected after Chrome GPU process access failures
and exited before any screenshot. The same local viewer check succeeded via the
authorized outside-sandbox route; no browser flags, Windows settings or security
controls were changed. This verifies the viewer, not the Qt product's fidelity.
