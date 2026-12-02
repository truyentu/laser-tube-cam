# Plan29 — inline code review

2026-11-15. Reviewed inline under the project rule against delegation. This is
engineering review, separate from user implementation acceptance. Final run/hash
and image decisions are in EVIDENCE.json and REVIEW.md.

## Boundaries checked

- `ViewTools` reads actual enabled source boundaries or `buildResultScene` placed
  boundaries. Result keys include placement identity, source refs retain part
  epoch/local ID, and placement transforms are applied once by the producer.
  Ambiguous, stale, missing, nonfinite or over-budget geometry is unavailable.
- Type/layer groups use OR internally and AND between groups. Named face filters
  require the whole sampled contour on one rectangular face. Round cutoffs and
  rotated unsupported faces do not acquire an invented planar face. Length is
  actual 3D polyline length with one closing segment; this approved target metric
  is not an assertion about the unknown OEM Advanced metric.
- Advanced captures a detached token/selection, stages changes, previews counts,
  and validates again before atomic replace/union. Invalid, late-context and
  Cancel paths preserve selection/document. Part selection does not mutate the
  library check state or revisions; Result review selection is separate.
- Camera changes operate on the installed OCCT camera API and tube +X convention.
  Six directions, fit versus full, MMB/Ctrl/Shift and Measure/navigation exclusion
  have regression coverage. Measure uses selector world points in mm, finite
  coordinates, Euclidean norm and signed end minus start. No screen-distance
  conversion supplies a measurement. Coordinate axes/decorations are unpickable.
- Display overlays consume committed immutable CAM segments. No synthetic travel,
  Section, pseudo/similar or physical placed Result CAM producer was introduced.
  Missing actions remain disabled with reasons. Theme/language are session-only;
  other languages stay visibly unavailable. Saved project bytes exclude all View
  changes.
- Diagnostic fixtures are opt-in, use real controller/producers and save only
  owned files under debug_output. Normal startup remains unseeded. User R46 and
  TubeKit are preserved. The desktop helper adds only fixed R47 build selection;
  original freshness/hash/foreground/window/hit/one-attempt guards remain intact.

## Findings fixed during QA

1. A05 lacked the Measure stage prompt and Dark footer retained insufficient
   layout styling. Prompt RED→GREEN and A07 inspected pairs verify the correction.
2. Live selected-contour measurement exposed serial text over the numeric tooltip.
   `updateSerialLabelPositions` raised serials on every repaint after the tooltip
   was raised on opening. The regression overlaps the real selected serial and
   tooltip, then repaints/grabs actual QWidget pixels. Before the fix it found
   10 magenta serial pixels covering the tooltip (`view-r47-stack-red.log`).
   Measurement surfaces are now raised after scene-label projection on repaint.
   Final A09 full-suite GREEN and live selected200mm recapture verify the fix.
3. A08 supplemental Dark inspection still found a dim demand summary. Its
   declaration-only stylesheet had been followed by a selector block, mixing
   incompatible forms. The new regression failed with actual foreground
   lightness102, then passed after appending only the final color declaration.
   The test also checks unchanged geometry, exact Light-style restoration and
   project invariance. A09 final captures/tests carry the resulting hash.

No destructive cleanup, commit, dependency installation, source TubeKit mutation,
or Machine/hardware action belongs to this slice. Full OEM parity, general
localization and physical Result CAM remain open dependencies.
