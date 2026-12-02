# Plan28 T04 — Qt binding GREEN; T05 final QA separate

Updated: 2026-11-14 (Asia/Bangkok). Continuing the approved CV-R01-P1 scope.

## Latest result — a20/a21

Actual immutable cache/scene → OCCT binding is implemented in R45. Final focused
controller8/8 and viewer7/7 PASS, including rendering-mode synchronization,
qualified picking, source/Result/New clearing, failed Apply retention, read-only
refresh, camera bounds and source-only marker suppression. See
`debug_output/craft-viewport-controller-green-a21.log` and
`debug_output/craft-viewport-display-viewer-green-a21.log`.

All-target Debug build a20 exit0, Machine OFF/OCCT ON. Missing Display Rendering
mode reproduced RED and was corrected by sharing the existing View preference.
Final T05 regression/captures/desktop results are tracked separately; T04 GREEN
does not close exact F02 fixture parity, M4 or user implementation acceptance.
The sections below retain the earlier investigation history.

## Evidence so far

- Controller RED: C2039 for missing `camPathPresentation`. Initial controller
  GREEN: 4/4 CamViewportUi tests. Expanded coverage awaits the current rebuild.
- Role-policy RED: missing `compensationReferences`, retained in
  `debug_output/craft-viewport-t04-style-red.log`.
- Viewer RED: missing `camSceneDiagnostics`, retained in
  `debug_output/craft-viewport-t04-viewer-red.log`. Expected failing build.
- Current build targets layer_ui_tests, g4_geometry_tests and core_tests; log
  `debug_output/craft-viewport-t04-green-build-a01.log`. Check exit/test results.

## Implementation under verification

Validated immutable cache → detached scene memo → OCCT role objects. Complete
preflight and geometry construction before publication. Source/Result dispatch,
unavailable clearing, selection/camera separation, qualified contour picking,
white motion-entry marker, red solid/dashed leads, white nonzero compensation
reference and orange dotted beam-off indicator. Decorations do not add
selectable contours. Source-only fallback carries an explicit reason.

LayerReviewScene remains opt-in schematic capture-only. No product binary was
rebuilt/launched yet. R44 is the retained verified product. T05 same-context
visual and desktop verification NOT_RUN. T04 is not yet closed.

## Remaining

Read build exit, fix failures, run focused/full relevant tests; add opt-in actual
producer diagnostics, then build R45 and perform T05/T06. Preserve approved
bytes and user-owned TubeKit PID19852. Close agent QA instances after use.

## Resume verification and fixes

- Expanded controller8/8 PASS: `craft-viewport-t04-controller-a05.log`.
- Picking RED was traced to missing pixel diagnostics in an old object. A new
  assertion reproduced empty coordinates before input, rather than clicking0,0.
  Source recompile restored coordinates and viewer4/4 passed (a08).
- Visual capture exposed source Fit All clipping behind playback/status and old
  readiness labels. Both reproduced RED in `craft-viewport-layout-red-a10.log`.
  Fit All now uses an unobscured source area; current geometry labels do not
  enable recipe/timed playback. Final affected viewer5/5 PASS (a11).
- `qt_desktop.py` r45 guard suite56/56; Inspire Node25PASS/2SKIP. These are
  independent from final product visual/workflow acceptance.
- a12 final-binary capture batch reached transformed DXF, then correctly rejected
  a diagnostic MARK mapping absent from that file. Only the diagnostic mapping
  was corrected; final build a13 and a fresh same-binary capture batch follow.
- F02-B is actual reconstructible hole/mark, not approved F02's unsupported
  four-contour composite. Keep full-state parity OPEN; do not forge a source.
