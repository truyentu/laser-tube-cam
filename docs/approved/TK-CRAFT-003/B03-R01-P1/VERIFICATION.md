# B03 R01 visual and interaction verification

2026-11-09, English en-US1366×768. UI/functions NOT_REVIEWED. No Qt/CAM implementation or hardware acceptance.

## Evidence actually inspected

- Manual TubeKit.pdf physical/printed34–38,40–42 rendered120dpi; all8 full-page PNGs opened with view_image. Source hash in source/OBSERVATIONS.json.
-19 native app PNGs opened full size; menus, four dialogs, Line+arc radius, Microjoint count/interval, Cancel, contour selection and Lead Confirm inspected. See source/SOURCE-STUDY.md. Source Starting Point/Compensation/Microjoint Apply results remain OPEN.
-18 final target PNGs in screens-v3 opened individually; viewport1366×768, no document scroll overflow or broken images. Hierarchy/English fit/field conditions/errors/visible before-after inspected against source. All five final flow PNGs opened too, from debug_output/tubekit-b03-qa-20261109T025943004Z.

## Executed browser checks

CAPTURE-REPORT.json:23 scenarios,113 action/assertion steps PASS, zero browser errors. Five flows: Lead selected commit/Cancel retention; empty-selection plus Automatic compensation on review-only hole; Microjoint fractional-count/interval/range/no-match; manual placement/Exit and reordered priority; Lead None/arc/position/type filters.18 state captures PASS. DOM actions dispatch click/input/change on actual rendered HTML; they are not native desktop coordinate/keyboard tests.

Confirmed state separation: selected scope changes only contour1; all current-part scope affects two cutoffs and optional hole; Auto chooses inward for hole/outward for cutoffs in metadata; Cancel preserves last committed values; invalid input and no matching scope commit nothing. Direct mode changes fixed illustrative per-contour marker/metadata; explicit Exit ends it, retaining edits. Requested quantity remains1 and Results empty.

## Issues corrected before preparing

- First flow run failed at SVG el.click (not a function). Added accessible HTML button overlays inside SVG, then reran all five flows successfully. Failed report retained at debug_output/tubekit-b03-qa-20261109T025211298Z/placement-and-priority.png.json.
- Opened first renders: inherited selection-badge top+bottom stretched it; Scope text clipped. Overrode positioning and made Scope selection fit; compacted Lead to keep arc/error/Apply/Cancel visible.
- Opened second renders: Far-end metadata did not move illustrative marker because display text was compared to lowercase key. Fixed exact display-value comparison; final start-applied image visibly moves marker to opposite side. Increased Exit button text contrast. Final code rerun in full113-step/18-state pass above.

## Intentional differences / remaining limits

English labels normalized; Lead-in/out grouped adjacently; target dialogs are roomier. Source main1382×744, target1366×768, so no pixel-identity claim. Inspector, explicit tool banner/Exit, errors and shared priority list are target adaptations. Native numeric keypad/ranges, model accuracy, OEM batch results, exact Lead geometry, arbitrary hole/section behavior and advanced Craft remain open/deferred. A single orange mark indicates presence, not computed joint count; preview sizes/offsets/angles are not physical calculations. Zero-offset demo rendering is not acceptance of actual compensation geometry. Optional hole is not in the imported STEP.

Button Cancel/Exit paths tested. Physical Escape/right-click and full keyboard navigation were not exercised by this DOM harness; event handlers are present but test status stays UNVERIFIED. No STEP/CAD/CAM engine, persistence, .ltcp serialization, solver validation, nesting, sorting, export or machine operation. Capture/control native plugin remains NOT_FIXED; authorized TubeKit fallback supplied source images. No new dependency or OS/app/security setting changed.

Prepared-package inventory/links/hashes and final entry/viewer/flow checks are recorded separately in FINAL-QA.md after snapshot preparation. Approval is a later explicit user decision; existing B01/B02 packages remain immutable.
