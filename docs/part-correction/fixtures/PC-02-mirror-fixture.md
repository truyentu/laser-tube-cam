# PC-02 scratch fixture definition

Status: **IMPORTED / successful native branch observed**  
Owner: Part correction E1  
Purpose: isolate the native **Section correction → Mirror** transform on a
section with distinguishable transverse features.

## Geometry

- One hollow rectangular tube, nominal `80 × 80 × 200 mm`, wall `2 mm`.
- Diagnostic STEP construction uses axial `+X` and the top face at `Z=40`.
- `H-left`: through-hole box `X=60..72`, `Y=-26..-14`, `Z=37..43` (12 × 12).
- `H-right`: through-hole box `X=132..140`, `Y=10..22`, `Z=37..43` (8 × 12).
- The two holes are intentionally different in position and width so a
  reflection can be distinguished from a no-op or a camera change.

The deterministic STEP is
`debug_output/part-correction-behavior-pc02-20261116/pc02-asymmetric-mirror.step`.
The helper-approved import copy is
`debug_output/tubekit-b02/fixtures/pc02-asymmetric-mirror.step` with SHA256
`AF72AFDDEA6714FE588BF8CEC2C741F8A89C0D5AD4126F51C0C879550F76CA5B`.
The construction script is retained beside the STEP in the debug directory.
TubeKit imported the file as an `80mm X 80mm X 200mm` rectangular tube and
displayed two marked hole contours.

## Required observations

1. Record the unmirrored marker positions and the current-part/checkbox state.
2. Select the fixture, run **Section correction → Mirror**, and capture the
   confirmation text and successful `Mirror YOZ` log entry.
3. Use **No** once and verify the displayed geometry is unchanged.
4. Clear the fixture checkbox and run **Mirror → Yes** once. This determines
   whether the command requires an explicit row selection or uses the current
   displayed part.
5. Keep exact 3-D coordinates, provenance, layer/process, Result/CAM effects,
   persistence and undo/redo as separate open measurements.

This fixture is scratch-only. No source part was created, saved or exported,
and no machine or motion command was used.
