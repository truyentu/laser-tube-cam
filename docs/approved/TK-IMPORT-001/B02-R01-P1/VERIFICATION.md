# B02 R01 — verification and visual comparison

UI and functions: NOT_REVIEWED. No product implementation or hardware acceptance.

Manual PDF12/13 (printed12/13) were rendered and opened; all 19 selected source images in source/OBSERVATIONS.json were opened at native size. Source/build/fixture provenance and limitations are in SOURCE-STUDY.md. The generated straight STEP fixture was read back by installed OCCT7.9; solid validity and analytic volume comparison passed. TubeKit recognized Circle D50, wall2, length200mm and appended it while preserving existing Circle/Stadium groups. Later Import Cancel preserved the three-part/current context. Source app remains unsaved; no source part file was written.

## HTML execution

- 19 state screenshots, exact1366×768/DPR1: all PASS for native dimensions, page overflow, missing assets and browser errors. Every final state PNG in screens-v2 was actually opened and compared with its corresponding selected source image. Four additional interaction screenshots were opened; final rerun QA image openings recorded below.
- 90 action/assertion steps PASS: profile38, Import32, Stadium9, Ellipse11. Tests exercise staged edit/Back, invalid dimensions/wall, Stadium derived radius, multi-part append, Cancel preservation, import empty/failure/success, option enabling and preview toggle. CHECKS.json and CAPTURE-REPORT.json retain exact steps/reports.
- Fresh complete state capture run: debug_output/tubekit-b02-qa-20261108T231502290Z, screens-v2. After fixing Square result text only, four relevant flows reran at debug_output/tubekit-b02-qa-20261108T232006013Z; preset states show existing Circle/Stadium/imported fixtures so their images are unaffected by that text correction. Reports preserve actual capture paths/times. Original pre-fix captures remain in screens/ and debug logs; they are not review authority.
- A visibility regression first reproduced hidden SVG (#tube-scene wait timeout); fixed by setting the SVG hidden attribute correctly. A later screenshot caught Square60×6 (radius rendered as height); an added assertion failed before correcting it to60×60·r6, then the profile flow passed38 steps. These tests establish HTML state behavior, not CAD geometry correctness.
- First sandbox browser attempt ended with GPU-process failure before a usable capture. Authorized execution outside that sandbox succeeded. A subsequent EBUSY on startup DevToolsActivePort was fixed with bounded polling for temporarily locked/incomplete files; three regression tests first failed then passed. Browser sandbox settings were not disabled.
- TubeKit helper:14 pure policy tests PASS, including two new tests first failing before scoped filename entry. Live filename entry uses only observed/pinned Open Edit1148 and existing B02 workspace CAD fixtures; no automatic Open. Native plugin capture remains NOT_FIXED.

## Visual assessment and intentional differences

The profile chooser and 511×348 wizard hierarchy, field counts, units, button order, profile outline colors and two-step structure correspond to inspected source. English labels are normalized and kept on one line; all final screenshots have readable fields and no page overflow. The Stadium radius is gray/read-only. The end sketch is a generalized fixed illustration; it does not reproduce profile-dependent or nonzero-end geometry. Error callouts are target proposals over the lower sketch area, with inputs/actions readable.

Import preserves the left file-list / right preview arrangement, white preview with magenta contours, recognition header and compact bottom options. Target dialog1034×708 fits1366×768. File rows/sidebar are static fixtures, source OS icons and navigation are simplified, and source values/options are session observations. Source Auto/X/Z error messages were observed; target explanatory errors, reset/retention rules and disabled Manual-axis destination are proposals or source gaps. Profile toggles do not calculate section-steel paths, layer mapping or holes.

Main library uses simplified section thumbnails/grouping and fixed two-contour SVG; requested quantity, current part and downstream nesting results remain separate. Source names Oblate/Width/R are normalized to Stadium/Width/Height. Square/Rectangle/Ellipse final native creation, eedf input, OEM numeric validation, model units conversion, nonzero-angle geometry and duplicate names remain unverified. The HTML does not parse STEP, persist files or call Qt/CAM/hardware. No pixel-identity claim is made.

## Pending review

Import:7 variants / TK-I01..I05. Standard profiles:12 variants / TK-P21..P25. Existing R02 layout baselines remain effective and unchanged. Prepare these exact bytes, verify the packaged viewers and links, and request scoped feedback; no new approval is inferred from test success.
