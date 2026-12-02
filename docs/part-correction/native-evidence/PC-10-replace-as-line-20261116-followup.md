# PC-10 — Replace as line — mixed-selection follow-up

Date: 2026-11-16, Asia/Bangkok. Track: E1 behavior survey only.
Earlier evidence: [E1 threshold runs](PC-10-replace-as-line-20261115.md).

## Source and observation boundary

- Manual physical/printed page 58, `E-PC-058`; text and full-page
  `docs/ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-058.png`
  reopened and inspected. Manual PDF SHA256:
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
- Native executable `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID `19852`,
  main HWND `134390`, title `EmpowerTubekit`, visible/non-minimized,
  outer bounds `[6,0,1370,726]`. Fallback PNGs are `1364×726`; modal PNGs
  `259×208`. Build, client-only rectangle and monitor/DPI were not remeasured.
- Run directory: `debug_output/part-correction-pc10-e2-20261116/`.
  The `e2` directory suffix means this second PC-10 evidence batch, **not**
  roadmap phase E2 or a producer contract.
- User-authorized exact-executable Pillow/GDI fallback supplied visual
  evidence. Native AX read/setValue worked; native indexed click reported
  `coordinate input geometry is unavailable`, screenshot reported
  `window capture timed out: timed out waiting on channel`. Native screenshot
  transport remains `UNVERIFIED`; the prior recovery boundary was retained.
- 56 PNGs opened (53 captures and 3 enlarged crops); 37 fallback action
  receipts: 36 inputs sent, one refused before input. One sent menu click
  opened a modal but its requested main-window after-capture was refused;
  fresh inventory/capture of the exact modal recovered without replay.
  A duplicate attempt against the already-consumed receipt was refused before
  input. No helper guard was weakened.

## Controlled sequence and findings

| Run | Input/context | Observed result | Evidence in run directory |
|---|---|---|---|
| R0 | Retained PC-10 copies, both strokes selected with Select all hole; Maximum width `0.2 mm` | Command then `Cancel`; no visible geometry delta | `00-baseline.png` → `02-holes-selected.png` → `05-replace-dialog.png` → `06-mixed-after.png` |
| R1 | Retained context, individual stroke at `0.201 mm`, later other stroke at `0.3 mm` | Command then `Cancel`; no visible geometry delta | `12-dialog-0p201.png`, `13-above-after.png`, `19-dialog-wide.png`, `20-wide-0p201-after.png`, `26-dialog-0p3.png`, `27-wide-0p3-after.png` |
| F0 | Select unchanged original `pc10-narrow-wide.step` in Open | Auto previews `Flat steel Width200`; selecting X changes preview to `Rectangular tube Width80 X Height80 X R0` | `31-selected-fixture.png` → `33-axis-X.png` |
| F1 | Open one fresh scratch copy with X axis | Current Part is fresh light-blue `Rectangular tube Width80 X Height80 X R0 X Thickness2 X Length200`, both thin hole contours present | `34-fresh-import.png` |
| F2 | Select → Select all hole on the fresh copy | Both hole strokes show dotted selection; all library checkboxes remain unchecked | `35-select-fresh-menu.png` → `36-fresh-holes-selected.png` |
| F3 | Curve tool → Replace as line; Maximum width `0.1 mm`; Confirm | H-narrow position becomes a line-like stroke with white start marker `2`; H-wide remains dotted selected contour. Log `20:05:32 Command: Replace as line` with no trailing Cancel | `37-fresh-curve-menu.png`, `39-fresh-0p1.png` → `40-fresh-mixed-0p1-after.png` |
| F4 | One Undo | Log `20:05:53 Undo: Replace as line`; next Undo tooltip is Add from file. The renderer still shows a magenta marker `2`; exact topology restoration was not measured | `41-undo-mixed.png` |
| F5 | Select all hole again; Replace as line at `0.201 mm`; Confirm | Both positions now show white start markers `2` and `3`; log `20:07:54 Command: Replace as line` without Cancel | `43-allholes-again.png`, `46-above-0p201.png` → `47-fresh-mixed-0p201-after.png` |
| F6 | One Undo, then Undo Add from file | Logs `20:08:17 Undo: Replace as line`, `20:08:43 Undo: Add from file`; scratch fourth group member disappears, prior three-member group retained | `48-undo-above.png` → `50-undo-import.png` → `51-final.png` |

R0/R1 used copies already processed during earlier sessions. Their no-ops
must **not** be interpreted as a mixed-selection failure, threshold rejection,
or unsupported-geometry rule. Single-clicking a different library row only
highlighted it and did not switch the displayed Part. Fresh import F1 removed
that context ambiguity. F3/F5 are the authoritative new success observations.

The first numeric experiment used AX `setValue` with a unit suffix; leaving
the field displayed `0.01 mm`. That attempt was corrected to bare numeric text
before Confirm. It is an input-transport observation, not a native numerical
range or tolerance result. The fresh F3/F5 values were captured and inspected
before Confirm.

## Behavior classification

- `MANUAL`: selected narrow rectangular holes below Maximum width become one
  line; other selected graphics are unaffected; purpose is a single-cut path.
- `OBSERVED`: mixed qualifying/nonqualifying hole selection works on the fresh
  fixture at `0.1 mm`; the nonqualifying `0.20 mm` hole retains its visible
  contour/selection. The `0.201 mm` run gives line-like results/start markers
  at both hole positions. A checked Part library row is unnecessary in this
  tested current-Part context. The native dialog remembers values in-session.
- `INFERRED`: combined earlier `0.199/0.200 mm` evidence and fresh `0.201 mm`
  success support an inclusive boundary for this fixture. Internal dimensional
  tolerance and imported width were not read back, so this is provisional.
  The line lies along the long dimension, but exact centerline/endpoints,
  direction and length are not measured from raster pixels.
- `OPEN`: exact geometry/direction/length, eligibility for rotated/rounded/
  cross-face shapes, stable source identity, actual layer/process retention,
  Result/CAM invalidation, invalid input, Save/Open, Redo and exact Undo
  geometry. White ordinals are display markers, not proven stable source IDs.

No geometry/export/persistence or producer acceptance is implied by this
bounded behavior survey. These OPEN items are later measurement/research
follow-ups; they do not block surveying PC-11 next.

## Key hashes and final process state

| PNG | SHA256 |
|---|---|
| `34-fresh-import.png` | `5f3ad2fec654409d0cb21b287535601c74f585e3d8348654777448d8ceea13ac` |
| `36-fresh-holes-selected.png` | `9fed340decc99638cc4f2f8f8a2bfcc5736ca203d94dcb8626857cca38edb256` |
| `40-fresh-mixed-0p1-after.png` | `7ae39ceda26a0cd3af1a0d9dc0667fcfc4c60c5561262c2c03a85bba35d9dc71` |
| `47-fresh-mixed-0p201-after.png` | `2e178785a42c944e4d4466e2677bf801958ef8b41e1691fa1cde06ec73849dd3` |
| `51-final.png` | `b03cabc5bb7819024c7183cd693a00d2a90cede8cf04a709097d4595a9645517` |

Final capture: 2026-11-16 20:09 Asia/Bangkok. Prior purple PC-10 Part current,
original three-member group, no modal or active tool. No input after final
capture. Both successful scratch replacements and the one new import have
Undo receipts/logs; no user file was saved, exported, overwritten or deleted.
Camera/library view, numeric remembered value (`0.201 mm`) and history changed.

TubeKit PID `19852` and pre-existing LaserTubeCam R51 PID `22856` remain open;
R51 was untouched. No GUI process launched/closed; no running job remains.
No LaserTubeCam source/build/test/app QA, approval registry or approved/prepared
package changed.
