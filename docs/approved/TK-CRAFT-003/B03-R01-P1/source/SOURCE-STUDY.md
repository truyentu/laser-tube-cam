# B03 Craft source study

Date2026-11-09; TubeKit2.0.0.53437. 19 full source PNGs actually opened with view_image; hashes/dimensions/capture identity in OBSERVATIONS.json. Original sources and previous B01/B02 pins unchanged. English screenshots from authorized fallback, main1382×744 with native dialogs of varying dimensions.

## Observed in running app
- **OBSERVED:** Three existing unsaved parts retained; current straight-D50-t2-L200-X with two green end contours.
- **OBSERVED:** Starting point dropdown → Batch set starting point: Selected/All; same accuracy0.1mm; modify cutoff/hole; angle0°, priority near/far/long-side/max-Z; corner/vertex avoidance. Cancel returns main. No source Apply of this batch.
- **OBSERVED:** Lead: Line/Line+arc/N/A choices; independent lead-in/out; angle90°, length3mm; selecting Line+arc exposes Arc r3mm. Lead position and selected/all with cutoff/hole. Cancel returns main. Later fresh Lead reopened Line, not previously canceled arc. These are session observations, not proven defaults or persistence rules.
- **OBSERVED:** Compensation dialog: value0mm, selected/all, cutoff/hole, Auto judge/Shrink/Expand, Allow extended style ticked, Max/Min cutting, corner processing90°. Cancel returns main. No compensation was applied.
- **OBSERVED:** Microjoint batch: selected/all, cutoff/pseudo/hole, Any/below/above/between, min0/max999mm, count5/width1mm, move-start flag. Switching interval gives10mm and retains width1. Cancel returns main. No source Microjoint Apply or manual placement.
- **OBSERVED:** Click contour1 → dotted selection/purple label1. Reopen Lead showed All graphic, Line90°/3mm in/out. Confirm returns main, log Command: Set lead visible; small start/line marks visible at cutoff starts. Exact geometry and distribution not established from this screenshot.

## Manual image/text study
Original PDF SHA256 25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8. Physical/printed34–38,40–42, zero indices33–37,39–41, rendered120dpi in ../B03-manual. All8 pages opened; page35 Lead, page38 compensation example,41/42 Microjoint dialogs inspected at readable full-page scale. Revision/build match UNKNOWN.
- **MANUAL:** White marker denotes starting point; manual mode exits with repeated tool/Escape/right-click. Near/far relative to Y=0.
- **MANUAL:** Lead position cutoff angle is clockwise Z-axis in main view; hole near/far/long-side/vertex; scope all/selected plus cutoff/hole.
- **MANUAL:** Automatic compensation inward for holes, outward for cutoffs; manual recommends before Nest. Half kerf is guidance, not chosen target default.
- **MANUAL:** Microjoint is uncut connection; count or interval; size filters use contour trajectory length. Manual placement exits Escape/right-click.

## Target adaptation and gaps
**PROPOSED:** normalized English fields, direct numeric entry, Apply/Cancel staging with last-applied settings, explicit current-part scope, no-selection/invalid/no-match error, inspector and fixed before/after markers. Optional hole is a review-only fixture, absent from source STEP. Manual placement maps each contour click to one fixed illustrative point; it is not coordinate picking. Cutoff and hole share priority metadata in this target draft; OEM has separate priority UI. Native ext-style/corner options are deferred rather than reproduced without behavior.
- **OPEN / DEFERRED:** Native numeric editing/ranges/errors remain unobserved.
- **OPEN / DEFERRED:** Source manual point placement and batch start/compensation/microjoint results not executed. Hole-specific effects not observed on straight fixture.
- **OPEN / DEFERRED:** Exact Lead Set lead geometry, corner processing, extended styles and interference checking remain OPEN/deferred.
- **OPEN / DEFERRED:** Native Computer Use capture remains NOT_FIXED; authorized GDI/Pillow+Win32 used.
- **OPEN / DEFERRED:** Source app unsaved; three in-memory parts and current imported straight part retained, Lead confirmation executed. No files saved or machine operation.

## Capture/control notes
- Initial after-title for start was wrong; action sent once, list/capture found correct Batch set starting point.
- Opening Lead/Compensation/Microjoint made main appear occluded; helper refused main screenshot, then correct modal captured without repeating input.
- Stale Microjoint snapshot refused before input; fresh capture/view then one interval click.
- Two long desktop calls returned running sessions; output PNGs/receipts later inspected, no repeat Apply.

## Images actually viewed
- 01-main.png · 1382×744 · D5882184A1ED8DA87F65966B5D90EC5D2EFAF80ABEFA2181D59EE6E129CB8072
- 02-start-menu.png · 1382×744 · 54B97ED6EE241CD6FAE455DA63476465EF8795D39579E62F521E944DCD7AEB6C
- 03-start-batch.png · 576×550 · F1783E709D1922240239AF17867084277D7C331957FFF6392E77C21EA4549BCE
- 04-start-cancel.png · 1382×744 · DF2699A6EA251094D9C59480473E2293A63ABC42B047E74130A15B05741F6279
- 05-lead.png · 335×621 · F47690D4833DE14E3B1D81FFE91FFF6F8AEEB775F6F2ED5EC27C9978CD71B3CC
- 06-lead-types.png · 335×621 · 5DCA5CC3DC970AAE9659DB3FB00B59C4D097E9685F43C3A6D30E277719FE722A
- 07-lead-arc.png · 335×621 · C27B0D8D9365FF5894BC7D3180DB6457E160F79D42D63D77C8ABFC0F5137D1AE
- 08-lead-cancel.png · 1382×744 · 314D39340263636238F6D88E85B2F5D1CF68CFCBFB68F87B9E61C97A7148444B
- 09-comp.png · 406×390 · 5D00CD15B5EC4D6FDE15E70FC08EF22A5498383F8AD049B2B029D59EE5ACC6AB
- 10-comp-cancel.png · 1382×744 · C0FA8913F72428E63AA0CC0F47C36AAEE588A11B8D4D030F96D652ABF11D1459
- 11-micro-menu.png · 1382×744 · 4D6835DA335B10190CB4847C56525A23AD3EB839F77EC6FAEA10F2F76F3FA156
- 12-micro-menu-fresh.png · 1382×744 · 7CE21A560B0F0EC22EC00A7FF95816460A58D9094CDC9FC4D4979C65BBDC58EC
- 13-micro-count.png · 632×478 · AEDE417B6DE8918541A183E4BB4F67BA7B1E940B3032638594C96FBEA482C194
- 14-micro-count-fresh.png · 632×478 · AEDE417B6DE8918541A183E4BB4F67BA7B1E940B3032638594C96FBEA482C194
- 15-micro-interval.png · 632×478 · BEAB6B2F7A8ADB908112B140937BF16B04330BA2CC0110DBE840978053AF3756
- 16-micro-cancel.png · 1382×744 · 9B8020CA53FE6029BE1EBA794B82F396BE988CECBDFCD0ABFFFD913FD8B4AD28
- 17-selected.png · 1382×744 · E9B8718E09F9D9BC8CFC86E520C13B7BD738062CF06B63048085DF1468DA65CF
- 18-lead-selected.png · 335×621 · F47690D4833DE14E3B1D81FFE91FFF6F8AEEB775F6F2ED5EC27C9978CD71B3CC
- 19-lead-applied.png · 1382×744 · 790BBDA5125270B23C1697E8FDF8E615D311D1F4E7CACD87E9B1A94F9690AF1E
