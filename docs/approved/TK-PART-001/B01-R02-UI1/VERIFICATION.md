# B01 R02 authoring verification

2026-11-09 Asia/Bangkok. UI and functions NOT_REVIEWED. No active approved baseline or Qt/CAM implementation.

## Source viewing and actual app behavior

Manual PDF13 / printed13 was opened at full page. Ten selected English native images were opened and pinned in source/OBSERVATIONS.json. Circle -> diameter -> tube parameters -> final Next -> loaded/current part was observed. Contour click and background clear, Add-menu activation, parameters Back and diameter Cancel were observed. App was left maximized with one in-memory Circle D100 (D100, thickness2, length100), no selection and empty nesting results; no source part file saved. Keypad numeric 0 input was refused before injection. OEM range validation, edited-value retention, X/Z changes and nonzero angles remain OPEN. Native plugin capture remains unfixed; a guarded fallback popup-click extension works for the Add menu. 12 pure helper tests passed. Source protocol limits, refused inputs, partial repaint and window placement recovery are preserved in source/SOURCE-STUDY.md.

## Browser execution

Chrome headless, isolated local profile, sandbox enabled, DPR1, exact 1366 x 768. See CAPTURE-REPORT.json and the two verification reports included with this snapshot.

- Creation / Back / Cancel / proposed errors / selection: 87 steps PASS. Checks include diameter0, thickness half diameter, angle90 rejection; Back preserves staged D60/L300/angle15; Cancel leaves empty data or existing D100/L100/quantity3/selection unchanged; final Next creates part, quantity changes do not nest; existing-part creation notice preserves fixture; selection/all/clear; New Cancel preserves fixture.
- Chooser Back / deferred profile / fresh empty New: 11 steps PASS.
- Nine target screenshots PASS: empty, chooser, diameter, parameters, diameter-error, parameter-error, loaded, selected, add-menu. Each is native 1366 x 768, no document overflow, broken images or browser runtime errors.

All nine screenshot PNGs were actually opened. Compared against manual/01 chooser,02 diameter,06 parameters,09 loaded,11 contour clicked and21 Add menu. Layout/wording adaptations are declared in SPEC and function contracts. Diameter HTML has no calculator dropdown; schematic preview and icons differ intentionally; target shows editable numeric fields and clearer demand labels. Error banners clearly say Proposed validation. No clipping/overflow was found at the target viewport. The earlier parameters.png is an authoring image; final screenshot is parameters-R02.png.

SVG visibility was corrected during authoring by toggling the hidden attribute on SVG elements; all captured nine final states and the interaction scenarios ran after that correction. Initial parameter capture had no runtime error. Final packaged viewers and relocation smoke checks are recorded separately in the R02 final QA dossier after snapshot preparation; do not infer they ran solely from this pre-package record.

## Practical limits

This verifies HTML demo behavior only. Fixed SVG does not scale from entered dimensions, calculate end cuts or prove geometric validity. Native checkbox edit/quantity controls, save/dirty semantics and naming collision rules are not established. Exact empty source remains missing (manual loaded context clearly labeled); that exact-source-dependent layout scope is still pending. Profile branches beyond Circle are deferred. No import, geometry engine, process application, nesting, sorting, export, Qt or hardware operation was tested. 98 successful demo steps do not grant user approval or factory-default status.
