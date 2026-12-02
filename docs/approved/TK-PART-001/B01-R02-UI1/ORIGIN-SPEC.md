# TK-PART-001 — B01 R02

UI: NOT_REVIEWED. Functions: NOT_REVIEWED. No approved active baseline. Target English en-US, 1366 x 768. Prepared snapshot R02-P1 is a review candidate only.

## Scope

- chooser: Single click Circle opens observed diameter step. Other parameter branches deferred.
- diameter: 100 mm is a session value. Native HTML numeric input replaces OEM calculator popup.
- parameters: Final Next creates a sample part. End-axis input behavior and nonzero geometry remain proposals/unimplemented respectively.
- diameter-error: PROPOSED error at diameter 0; not an observed TubeKit validation rule.
- parameter-error: PROPOSED error at thickness 50 and diameter 100; no source numeric validation was exercised.

Function IDs: TK-F02, TK-F03, TK-F04, TK-F13, TK-F14. Detailed trigger/input/condition/result/cancel/data/source contracts are in FUNCTIONS.json and the viewer.

## Source and intentional adaptations

TubeKit 2.0.0.53437, manual PDF13 / printed13, actual English captures listed in source/OBSERVATIONS.json and source/SOURCE-STUDY.md. Popup native 511 x 348; main native 1382 x 744 includes border padding; target viewport differs. Circle -> diameter -> length/thickness/end surfaces -> final Next -> part is OBSERVED. There is no observed name-entry page. Target generated name Circle D{diameter} is a naming proposal based on one observation.

Use HTML numeric controls instead of the clipped OEM calculator. Source values 100/100/2/Z0 are sample observations, not factory defaults. Target validation: finite D,L >0, 0<t<D/2, active end angles finite and strictly (-90,90), requested quantity integer 1–9999. Edited-value preservation through Back, reset on fresh open, close/Escape, checkbox behavior, broad hit targets/toggle/all/clear, badges, view/layer binding and New confirmation are PROPOSED. Cancel preserves committed local part; final Next with an existing part is a demo scope notice, not OEM multi-part behavior.

## Data / exclusions

One local in-memory part fixture, default requested quantity1. Library selection, current part and contour selection are separate. Schematic SVG does not scale from dimensions or compute end cuts. No real CAD engine, import, nesting, sorting, file save/export, Qt or hardware control. Target CAM/Machine separation and .ltcp primary output per ADR-002/003 remain unchanged. No G-code production behavior inferred from this review.

## Open dependencies and acceptance

- OEM numeric validation, edited-value persistence, axis switching/nonzero end angles and naming/collision rules remain OPEN. No source file saved. Manual revision match unknown.
- Fixed schematic SVG and icons; no CAD import, geometry calculation, Nest, Sort, export or Qt implementation.
- Factory defaults are not established: 100/100/2 are observed session values.
- Exact empty source is missing; its source image is labeled context only.
- Review each screen/state/function separately. OEM ranges and calculation validity are not established by HTML checks.
- Acceptance evidence: VERIFICATION.md, CAPTURE-REPORT.json and checks/*.json. Automated checks verify demo behavior; user design decision remains pending.
