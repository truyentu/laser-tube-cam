# TK-IMPORT-001 — B02 R01

UI: NOT_REVIEWED. Functions: NOT_REVIEWED. No active baseline for this new scope. Target en-US,1366×768. R02 UI1 baselines remain effective for their six existing layouts. No Qt/CAM change.

## Reviewed candidate

- import-empty: Source picker structure; fixed workspace fixtures and normalized English labels. No actual file browser/parser.
- import-preview: Source-backed straight D50/t2/L200 fixture; white preview with magenta contours. SVG fixed, not a renderer.
- import-auto-error: Original STEP Auto failure observed. Source wording retained; target color adapted.
- import-section-error: Section failure observed. Target Open keeps dialog and displays a proposed explanatory error; OEM returned main/Cancel for the tested X/Profile attempt.
- import-options: Profile means section steel; three-mm values observed. Geometry/process outcomes remain untested.
- import-validation: PROPOSED empty-selection error; source is ordinary picker context.
- imported: Multi-part library retained, current imported D50/t2/L200. Target group/thumbnail layout simplified, no CAD result.

Function IDs: TK-I01, TK-I02, TK-I03, TK-I04, TK-I05. Detailed contracts in FUNCTIONS.json / viewer. Sources: actual TubeKit2.0.0.53437, manual PDF12/13 printed12/13; source/OBSERVATIONS.json, SOURCE-STUDY.md and QA below.

## Adaptations and boundaries

HTML numeric fields replace OEM calculator. Source labels normalized (Corner radius, Major/Minor axis, Stadium, Profile / section steel); session values preserved but factory defaults unverified. Target Back keeps staged edits; fresh wizard/open resets them; Cancel/close/Escape preserves committed parts/current. These exit/reset details, validation, names, multi-part simplified grouping/thumbnails and error messages are target proposals. Results stay empty; requested quantities remain part demand.

Validation is proposed envelope checking only: finite positive dims/length, ordered long≥short, square/rectangle radius0..short/2, wall0<t<short/2; active angles strictly(-90,90), finite non-negative section-steel lead lengths. Stadium r=height/2 is target recomputation; OEM only observed at H40/R20. These do not establish a valid solid or safe cut. SVG stays fixed and does not compute nonzero ends, offsets, topology or unit conversion.

Import demonstrates two local fixture outcomes; file list and paths are static, no real filesystem picker/parser. Auto success and original-file Auto/X/Z errors are observed; target successful fixture axis choices only stage options, not recognition algorithms. Manual direction dialog and eedf import remain separate source gaps. Failed target Open stays in the dialog with proposed error, whereas tested source failed X/Profile Open returned main/Cancel. No layer/hole/process result is implied by toggling an option.

Circle behavior is inherited context, not a newly approved scope. Source observed only Stadium final creation among four new profiles; other creation branches/names are proposals. No product source/implementation, persistence, Craft, Nest, Sort, files, G-code or machine commands. Preserve .ltcp primary output and CAM/Machine separation per ADR-002/003.

## Verification and handoff

See VERIFICATION.md, CAPTURE-REPORT.json and CHECKS.json for actual tests/images/limitations. Layout and function acceptance require user decisions against the prepared snapshot. Existing approval is not broadened by this package.

- Manual/build revision match UNKNOWN; session values are not established factory defaults.
- eedf import, arbitrary models/units, Y/Manual direction results, outer-wall/nested-hole/marking-layer consequences remain OPEN.
- Square/Rectangle/Ellipse final OEM creation, OEM validation, numeric editing, nonzero end calculations and duplicate naming remain OPEN.
- HTML uses fixed schematic SVG, no real CAD/STEP parser, Craft, nesting, sorting, persistence or hardware integration.
- Native plugin capture remains NOT_FIXED; authorized TubeKit fallback used. Existing approved R02 bytes remain unchanged.
