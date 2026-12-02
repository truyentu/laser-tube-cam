# PC-08 fixture — angle/channel and I-shaped STEP probe

Date: 2026-11-16, Asia/Bangkok. Units: mm.

## Deterministic source geometry

Scratch generator and CMake file:
[`fixture-tool/`](../../../debug_output/part-correction-behavior-pc08-20261116/fixture-tool/).
The helper constructs a closed polygon at X=0, makes a planar face and
extrudes it 200 mm along +X. It contains BRep validity and STEP read-back
guards. The helper was built during the interrupted preparation; it is not a
LaserTubeCam producer. No new production build/test was run in this continuation.

All three solids have Y extent 0…80, Z extent 0…60 and nominal wall/web 4.
Listed points are (Y,Z); all source corners are sharp, with no fillet.

| Fixture | Polygon, closed in the listed order | SHA256 |
|---|---|---|
| `pc08-L80x60-t4-L200.step` | (0,0), (80,0), (80,4), (4,4), (4,60), (0,60) | `0F7C9AAFB8BE14A530FB6D200EC77A6356929641EEAD065461AD624293514BAA` |
| `pc08-U80x60-t4-L200.step` | (0,0), (80,0), (80,60), (76,60), (76,4), (4,4), (4,60), (0,60) | `D1031DFBF8494E32DD0E9A749C3DEAC461857EBB70420CD1F150FD50DE391F0C` |
| `pc08-I80x60-t4-L200.step` | (0,0), (80,0), (80,4), (42,4), (42,56), (80,56), (80,60), (0,60), (0,56), (38,56), (38,4), (0,4) | `75598FB353707F399151E4298FA376C7A13A1432A1BB8433C5B1B479C5FF1BDC` |

STEP files remain in
[`debug_output/tubekit-b02/fixtures/`](../../../debug_output/tubekit-b02/fixtures/),
the existing authorized Open-dialog fixture directory. Original bytes preserved.

## Native recognition is a separate gate

| Source solid | Open preview / imported identity | Before PC-08 | Actual result |
|---|---|---|---|
| L | Auto → `Angle steel Width80 X Height60`; imported thickness4/length200 | Near end one path with two subspans; far end one path | Select near path → two independent paths; far path retained |
| U | Auto → `U steel Width80 X Left height60 X Right height60`; imported thickness4/length200 | Near end one path with three subspans; far end one path | Select near path → three independent paths; far path retained |
| I-shaped solid | Auto: `Extrusion direction not recognized. Please select manually!`; X → `Free-shaped tube`, imported `Free-shaped tube7`, thickness0 | Closed profile-outline path at each end | Selected near path → command + Cancel, no visible decomposition |

The I-shaped solid is **not** evidence of a recognized I-steel successful or
unsupported branch. A TubeKit-recognized I steel fixture remains required.
Do not reuse L/U counts as an I-section rule.

Other probes use the existing rotated
[`PC-03 irregular fixture`](PC-03-rotate-rerotate-fixture.md): no selected
curve and selected near contour both log command/Cancel with no decomposition.

## Operation and cleanup

Raw evidence:
[`part-correction-behavior-pc08-20261116/`](../../../debug_output/part-correction-behavior-pc08-20261116/).
Image pixels are historical locators, not model coordinates or replay inputs.

- L: select near end; run PC-08; clear selection; select lower leg alone.
  Repeat on that leg is a no-op. One Undo restores the original near path.
  With no curve selected, PC-08 is also a no-op.
- U: select near end; run PC-08; clear selection; select web alone. PC-06
  subsequently splits the web, producing one additional start marker.
  Separate Undo steps restore the web and then the original U contour.
- I probe: import with X after Auto failure; select near outline; PC-08 is a
  no-op in the **Free-shaped** context. Undo removes this scratch import.
- U import and L import also removed with verified Undo. Final current Part is
  the original `pc03-pentagonal-irregular`, green contours/start ordinals 1/2,
  no selection/modal/mode. View scale/position and library scrolling are not
  asserted identical to initial `00`; final camera resembles pre-import `09`.

Exact native endpoint/length/offset, branch-junction treatment, orientation,
metadata, CAM and persistence are unmeasured. In particular, independent paths
do not prove that output endpoints still coincide or that this is a purely
topological split with unchanged coordinates.
