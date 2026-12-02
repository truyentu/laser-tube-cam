# GP master continuous R58 — Bridge direction discriminator

22-Nov-2026. **RECORDED_BOUNDED / exact Max metric and equality OPEN.**
Raw: `debug_output/gp-master-continuous-r58-20261122/`. Reused TubeKit
PID30412/main HWND17238856; native capture inherited UNVERIFIED. Scoped
Pillow captures/guarded inputs and native AX value entry used. No restart.
Manual physical/printed47 text read and full PNG opened; section2.3.10 says
Bridge links adjacent curves with configured maximum distance and width;
TubeKit-authored text must have Disrupt enabled. It does not define the metric.

## Fixture and measurements

SourceC/F04 `gp06-corner-manual-r0-20261119`, native rectangular80×80/R0/t2/L200,
Right view/RenderingOFF. Draw text Arial Black/D/height20/layer1/Rotate90OFF/
DisruptON, placed009. Independent glyph outlines4/5, far end6. This adds two
straight parallel left strokes, unlike the curved O used previously.

Native Measure011–012: outer **(40,142.3282,1.9095)**, inner
**(40,148.5083,1.9095)**; displayed interval **6.18mm**, deltaY6.18/Z0.
Outer samples014–015 retain Y142.3282, Z11.8816 and−8.0625, chord19.9441mm.
These are curve picks, not certified exact text endpoints/height.

Oblique samples024–025: outer **(40,142.3282,5.9408)**, inner
**(40,148.5083,0.2122)**; interval **8.4268mm**, deltaY6.18/Z−5.7286.
Samples lie near the subsequent gesture crossings; they are not qualified
exact line/curve intersections. Do not call8.4268 the threshold.

## Controlled comparison

Width1mm in all three cases; no contour preselection. Form Confirm enters
two-pick mode; right-menu Cancel bridge exits after each case.

| Max distance | Gesture in the same view | Native outcome |
|---|---|---|
| 7mm | Perpendicular (1010,367)→(1070,367) | 019 bridge strip, glyph merged4/far end5; Cancel021 then UndoBridge022 restores separate4/5/far6 |
| 7mm | Oblique (1010,330)→(1070,385) | 029 no visible strip/group change; first-point prompt returns; Cancel031 |
| 10mm | Same oblique gesture | 036 diagonal strip, merged4/far end5; Cancel038 retains completed bridge |

**OBSERVED:** changing only gesture direction at Max7 changes success/no-match;
changing Max7→10 allows the same oblique gesture. Original corner-hole and end
controls show no visible change. The shortest parallel separation alone does
not explain both Max7 outcomes. **INFERRED:** a distance along the crossing
direction is consistent with the result. Exact formula, equality, tolerances
and oblique output width remain OPEN; no proprietary algorithm is recovered.

## History, transport and handoff

Positive perpendicular bridge removed by one owned Undo022. The obliqueMax7
case has no observed output; a separate no-op-history sentinel was not run.
At038 two own edits remain intentionally: Draw D + positive obliqueBridge.
They are immediately reused for W29 in [R59](GP-MASTER-CONTINUOUS-R59-20261122.md).
Bridge memory10/1; text memoryD20 pending restoration toO20.

Attempt005 expected an `Insert text` after-title but the input had already
opened native `Insert wrapping text`; fresh inventory/capture006 recovered
without replay. All37 actual app PNGs were viewed live; selected measurement/
outcome PNGs and manual47 were reopened during R59 reconciliation. No product,
helper, algorithm, approved-artifact or security changes; no product build/test.
Full GP-10 and full survey remain PARTIAL.
