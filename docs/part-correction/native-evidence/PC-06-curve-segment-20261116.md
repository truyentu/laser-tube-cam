# PC-06 — Curve segment — native behavior matrix (E1)

Date: 2026-11-16, Asia/Bangkok  
Scope: bounded TubeKit Part correction survey, not producer acceptance.

## Source, transport and fixture

- Manual physical/printed **page 55**, [E-PC-055](../../ui-reference/tubekit/PART-CORRECTION-R01-source/evidence/E-PC-055.md). Text and full-page image were opened for PC-06.
- PDF `docs/raytools/TubeKit.pdf`, SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`. Edition/build match unknown.
- App `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, user-owned PID `19852`, HWND `134390`, title `EmpowerTubekit`, bounds `[6,0,1370,726]`, PNG `1364×726`.
- Authorized exact-app `Pillow.ImageGrab.screen` fallback; native CUA screenshot remains `UNVERIFIED`, with no fresh native capture retry in PC-06. Exact client viewport, monitor/DPI and other-monitor behavior are unmeasured.
- [Fixture definition](../fixtures/PC-06-curve-segment-fixture.md): current rotated PC-03 irregular tube plus one temporary PC-05 open line created solely for PC-06 testing.
- [Raw evidence](../../../debug_output/part-correction-behavior-pc06-20261116/): **37 PNGs**, all opened; **35 guarded inputs**, each with an inspected after-frame. No refused/unknown input in this run. Sidecar `NOT_RECORDED` is the helper's field; visual inspection is recorded here separately.

## MANUAL

Curve segment divides one curve into multiple curves so different portions of
the toolpath can be edited separately. Escape or right-click exits the
function. The same page gives a use case: split out a circular-arc portion and
apply intersecting-hole processing to that portion.

The manual does not specify picking tolerance, the closed-contour seam rule,
Ctrl semantics, immediate mutation, duplicate suppression or Undo granularity.

## OBSERVED workflow

Coordinates are historical **image pixels**, never model mm or replay inputs.
Each action used the latest inspected snapshot, one attempt, then capture/view.

| PNG | Single action / actual after-state |
|---|---|
| `00-before.png` | Capture only: current irregular part; original ordinals 1/2; no scratch line. |
| `01-curve-menu.png` | Open Curve tool; Curve segment is present. |
| `02-segment-mode.png` | Choose Curve segment: no modal; prompt `Please select the contour setting curve segmentation, hold down the ctrl key to reverse it`. |
| `03-background-noop.png` | Click background `(700,300)`: no new marker; same picking state. |
| `04-contour-selected.png` | Click end contour `(660,505)`: marker appears near the pick; far-end ordinal changes 2→3; prompt still asks for contour. Filename records the initial interpretation; later selection/Undo confirms a split result. |
| `05-first-split-visible.png` | Click background `(700,270)`: no additional split; moved tooltip exposes new ordinal 2 on near contour. |
| `06-face-interior-noop.png` | Click face interior `(850,400)`: no additional marker; contour required. |
| `07-second-split.png` | Click another point on the same near contour `(650,475)`: another marker; far-end ordinal 3→4; mode continues. |
| `08-escape-keeps-splits.png` | Escape: mode exits, log `Command: Cancel curve segment`; both new near-contour markers remain. |
| `09-undo-second-split.png` | Undo: log `Undo: Curve segment`; only the second added marker disappears, far ordinal 4→3. |
| `10-undo-first-split.png` | Undo: first split removed; original ordinals 1/2 restored. |
| `11-menu-repeat.png` | Open Curve tool. |
| `12-repeat-mode.png` | Choose Curve segment. |
| `13-repeat-split-created.png` | Click `(660,505)` again from restored baseline: one new split marker. |
| `14-before-duplicate.png` | Click background `(700,300)`: no new split; tooltip moves away. |
| `15-duplicate-pixel.png` | Click the same image pixel `(660,505)`: no extra marker; PNG hash exactly equals `13`. |
| `16-segment-context-menu.png` | Right-click background `(700,300)`: menu contains `Cancel curve segment` and `Zoom`; mode has not exited yet. |
| `17-context-cancel-keeps-split.png` | Choose context Cancel: exits, logs Cancel curve segment, retains new marker. |
| `18-select-fragment.png` | Ordinary click `(674,540)` after exit: only part of near contour is dotted/highlighted, its ordinal 2 changes color; remaining contour stays green. |
| `19-deselect-fragment.png` | Click background: clears highlight, split remains. |
| `20-undo-repeat-clean.png` | One Undo removes the split after duplicate-pixel test; original ordinals 1/2 restored. Next Undo tooltip is Rotate section. |
| `21-menu-open-line-fixture.png` | Open Curve tool for temporary open-line preparation. |
| `22-wrap-fixture-mode.png` | Choose Drawing wrapping line. This is fixture preparation, not a new PC-05 survey milestone. |
| `23-wrap-fixture-start.png` | Pick `(800,400)` on light face: end-point preview. |
| `24-open-line-created.png` | Pick `(950,320)`: visible open green line, ordinal 3. |
| `25-open-line-baseline.png` | Escape wrapping mode: open line remains, no modal. |
| `26-menu-split-open-line.png` | Open Curve tool. |
| `27-open-line-segment-mode.png` | Choose Curve segment. |
| `28-open-line-split.png` | Click visible line at `(875,360)`: split marker appears; same prompt. |
| `29-open-line-split-retained.png` | Escape: ordinal 4 now visible at split; open line's visible locus unchanged. |
| `30-open-first-fragment-selected.png` | Click first portion `(838,380)`: only start→split portion dotted/highlighted, ordinal 3 colored; second portion green. |
| `31-open-fragments-deselected.png` | Background click clears highlight. |
| `32-open-second-fragment-selected.png` | Click second portion `(912,340)`: only split→end portion dotted/highlighted, ordinal 4 colored; first portion green. |
| `33-before-open-split-undo.png` | Background click clears highlight. |
| `34-open-split-undone.png` | Undo Curve segment: ordinal 4 disappears; original unsplit open line/ordinal 3 remains. |
| `35-open-line-fixture-removed.png` | Undo Drawing wrapping line: temporary line disappears; original end contours/ordinals 1/2 remain. |
| `36-final-clean.png` | Final capture/inventory only: no added split, line, selection, modal or active mode. |

## What the native evidence establishes

**OBSERVED:** a click on a qualifying contour produces a retained split
immediately; no separate contour-selection stage, numeric dialog or Finish
was needed in these runs. Further clicks can subdivide the same contour.
Fragments can be selected independently after exit, including both portions
of the temporary open line. Each successful split has a separate Undo entry.

**OBSERVED bounded no-op:** background/face-interior clicks did not split.
Repeating the same image pixel after a successful split made an identical
after-frame and did not require an extra Undo to restore the baseline. This
does not measure model-space deduplication tolerance.

**OBSERVED exit:** Escape and context Cancel exit but retain completed splits.
Right-click alone opens the menu. The log's Cancel label is not rollback.

**INFERRED:** the operation changes editable toolpath segmentation/ownership
while preserving the underlying visible curve locus. Native storage may be
geometric fragments or logical segmentation; raster/selection evidence cannot
distinguish those representations.

**OPEN:** exact 3-D split coordinate/parameter, nearest-point/snap tolerance,
closed-start/seam handling, corner and endpoint picks, curved/spline/cross-face
input, fragment orientation, IDs, layer/process inheritance, Result/CAM
invalidation, Redo, Save/Open and unsupported/stale/locked contexts. Ordinals
are display labels, not stable IDs or an exported topology count.

Ctrl instruction is directly observed. Its effect is **not exercised**: the
authorized fallback has no held-Ctrl/general modifier action. Do not label
this as direction reversal, merge or split removal until tested. No new input
transport/helper or Windows settings were introduced.

## Geometry and target contract boundary

- Displayed section remains `77.274 × 53.302 × 200 mm`, thickness `1.273 mm`.
- Splitting is not evidence of removing material or changing a solid.
- Manual separate-process use case is documented, but no process was assigned
  in this run; inheritance/independent process editing is not yet verified.
- Immediate per-click mutation, Cancel retention and per-split Undo must be
  reconciled with any staged whole-session target transaction. Record the
  delta for later design/producer work; registry and immutable packages stay
  unchanged.

## Key hashes and cleanup

| PNG | SHA256 |
|---|---|
| `08-escape-keeps-splits.png` | `0E5E73B737AF1FBD4C0E235468FDA28B29703CB423280FFF909A4E7C89A7473B` |
| `13-repeat-split-created.png` = `15-duplicate-pixel.png` | `22819CFCEBA84B72F9DD2E14A11EE02A2E5F424F3862C49727AEB7C96B7FE191` |
| `29-open-line-split-retained.png` | `61107EEA361AA452E661084A50EA43A777EFF1BC28D5BDF98BBA60185E2C939F` |
| `30-open-first-fragment-selected.png` | `9E4C29C3E185C51C7C264F4D9BFD92C7052EE1BB30AB6475A145C856176CAE38` |
| `32-open-second-fragment-selected.png` | `85A75577F7082EC85172BF87739154D46E2C54855BA538AA6D694961AD87D6B1` |
| `36-final-clean.png` | `DA2A457A4433CD10214BB0F20D123234167A75E294432DED4E7DB50EDFE97845` |

Final capture `2026-11-16 15:00:02` Asia/Bangkok, Unix
`1794816002.100759`. Four successful PC-06 split actions and the temporary
PC-05 line were removed by verified Undo. No Save/export or source-file change.
User TubeKit PID `19852` retained for next survey; user R51 PID `22856`
untouched. No process launched/closed. No Qt/source/build/automated producer
test, approved/prepared bytes or hardware state changed. Next ordered function:
**PC-07 — Merge connecting line**.

Fresh [evidence/docs integrity report](../../../debug_output/part-correction-behavior-pc06-20261116/PC06-DOCS-EVIDENCE-VALIDATION.json):
37 PNG hashes/identities, 35 receipts, two source hashes and 30 selected local
links checked with zero errors; duplicate-pick frame hashes match. This checks
artifact integrity, not numerical geometry or producer correctness.
