# PC-10 — Curve tool → Replace as line — behavior card

## Current — PC-10-G01 measured, 2026-11-18

[Native length/centerline report](../native-evidence/PC-10-length-centerline-20261118.md):
**MEASURED_NATIVE / RECORDED_BOUNDED**. Fresh STEP/X, selected H-wide only,
one Replace at0.201. Native2D before corners X279.9/280.1, Y120/130;
after line(280,120)→(280,130), Length10 mm. Same before/after frame reference.
Line keeps the measured10 mm extent and lies at both short-edge midpoints on
this fixture, at displayed precision. Undo restores the closed rectangle and
all four coordinates. Native snap vertices show node; new line start endpoint;
settings unchanged, not Endpoint-only. General geometry/metadata gates OPEN.
No new producer/Qt result. Next proposed only: bounded PC-12 unchecked-All protocol;
see [matrix](FUNCTION-MATRIX.md) / [CURRENT](../../ui-inspire/CURRENT.md).

Updated: 2026-11-18, Asia/Bangkok.  
Survey status: `EVIDENCE_READY` basic behavior; G01 `RECORDED_BOUNDED`; general precision gaps `OPEN`.  
Native executable/PID/HWND in G01: `C:\RayToolSoftWare\TubeKit\TubeKit.exe` / 22932 / 528096.
Earlier16-Nov run used PID19852/main134390; that identity is historical.

## 1. Scope and source identity

- Manual: `docs/raytools/TubeKit.pdf`, physical/printed page 58,
  `E-PC-058`; text and full-page PNG reopened. PDF SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
- Evidence: [earlier single-contour matrix](../native-evidence/PC-10-replace-as-line-20261115.md)
  and [fresh mixed-selection follow-up](../native-evidence/PC-10-replace-as-line-20261116-followup.md).
- Fixture: [definition](../fixtures/PC-10-narrow-hole-fixture.md), original
  `pc10-narrow-wide.step`, 80×80×200 mm hollow rectangular tube;
  H-narrow 10×0.05 mm, H-wide 10×0.20 mm on one face.
- Units: mm. Diagnostic STEP long axis is +X; in G01 native2D the measured
  hole's long axis is Y. Numeric line coordinates are recorded below; general
  frame mapping/internal precision and current binary version remain OPEN.
- Existing LaserTubeCam source audit is historical: no PC-10 producer.
  This follow-up did not reread/change production source.

## 2. Function intent

| Field | Behavior | Class |
|---|---|---|
| User goal | Produce a single-cut path from a narrow rectangular hole, because a 3-D source file cannot store the single line | `MANUAL` |
| Eligible input | Selected narrow rectangular hole under Maximum width | `MANUAL`; axis/shape tolerance `OPEN` |
| Output | Replace qualifying hole contour with one line; G01 measured open line(280,120)→(280,130), length10 mm | `MANUAL/OBSERVED`; numeric result bounded to G01 fixture |
| Other selected graphics | Remain unchanged | `MANUAL`; wider hole preserved visually in the fresh mixed run `OBSERVED` |

## 3. Availability and preconditions

- `OBSERVED`: contour selection in the current 3-D Part works; choosing only
  a library row and running without a selected contour was a no-op.
- `OBSERVED`: Select → Select all hole selects both fixture hole contours.
  The fresh mixed run succeeds with every library checkbox unchecked.
- `OBSERVED`: original fixture import with Auto previews Flat steel Width200;
  choosing X yields Rectangular tube Width80 X Height80 X R0.
- `OPEN`: general supported profile/face/shape matrix and unsupported message.
  Already-converted retained copies are unsuitable as fresh classifier inputs.
- No machine/head data or hardware operation was used.

## 4. Native workflow matrix

Detailed per-action screenshots and receipts are in the native evidence files.

| Step | Action | Actual result | Evidence |
|---|---|---|---|
| Baseline | Import fresh original STEP with X axis | Recognized rectangular tube; both holes present | follow-up 33/34 |
| Selection | Select → Select all hole | Both hole strokes dotted selected | 35/36 |
| Open | Curve tool → Replace as line | Form_ReplaceWithLine, width, Confirm/Cancel | 37/38 |
| Parameter | Enter bare numeric 0.1 | Inspected input before Confirm | 39 |
| Confirm | Confirm | H-narrow line-like/start2; H-wide selected contour retained; no Cancel log | 40 |
| Undo | One Undo | Undo: Replace as line logged; next Undo is Add from file | 41 |
| Above boundary | Reselect holes, set 0.201, Confirm | Both hole positions have line-like results/start2 and start3 | 43–47 |
| Cleanup | Undo Replace, then Undo import | New scratch copy removed, previous three-member group retained | 48–51 |
| Cancel | Close unchanged modal in earlier survey | No visible geometry delta | earlier E1 evidence |
| G01 geometry | Fresh H-wide only,0.201, one Confirm | Native endpoints/length/centerline read back; reference unchanged | 18-Nov report31/35/36/39/42/45 |
| G01 Undo | One UndoReplace; remeasure four corners; Undo new import | Closed rectangle/corners restored; two older Parts retained | 18-Nov report47/52/54–60 |

## 5. Parameter contract

| Parameter | Default | Unit | Range/step | Boundary evidence |
|---|---:|---|---|---|
| Maximum width | 0.1 in initial run | mm | `OPEN` | H-wide no-op at 0.199, success at 0.200 in earlier runs; fresh mixed success at 0.201 |
| In-session value | Last entered value retained | mm | Numeric text is not a proven validated range | 0.2 → 0.201 → 0.3 → 0.1 → 0.201 observed |

`INFERRED`: tested width boundary behaves inclusively. Native imported width
and dimensional tolerance were not read back, so do not freeze a numeric policy
from this observation alone. An AX unit-suffix input normalized unexpectedly;
only captured/inspected bare numeric values were used for fresh success runs.

## 6. Geometry behavior

Before: closed narrow/wide rectangular through-holes, each nominally 10 mm
long on the same tube face; stable native feature IDs unavailable.

After at 0.1 mm: the narrow position is line-like with start marker2; the
0.20 mm position retains its dotted selected contour. After at 0.201 mm,
both positions have line-like results and markers2/3. End cutoff geometry
shows no visible change.

**G01 numeric return-pass (18-Nov):** fresh native2D A(280.1,120),
B(279.9,120), C(279.9,130), D(280.1,130) mm. AB/CD measure0.2, BC10.
After one selected H-wide Replace at0.201, actual line endpoints(280,120)
and(280,130), Length10/ΔX0/ΔY10. Reference(0,0)→(320,200), Length377.3592,
is unchanged before/after. Native readback places the line at X280,0.1 mm
from either long side, with endpoints at the two short-edge midpoints.
See [report and raw numeric logs](../native-evidence/PC-10-length-centerline-20261118.md).
These are native displayed measurements, not source-nominal/pixel estimates.

| Assertion | Classification | Limit |
|---|---|---|
| One line replaces qualifying narrow hole | `MANUAL/OBSERVED` | G01 actual open line exposed/measured in native2D; no exported geometry |
| Wider selected hole remains unchanged | `OBSERVED` | Visible contour/selection only; metadata not measured |
| Line preserves10 mm length and lies between long sides | `OBSERVED`, G01 | Endpoints(280,120)/(280,130) equal short-edge midpoints at displayed precision; general geometry/internal precision OPEN |
| Output is an open path | `MANUAL/OBSERVED`, G01 | Native2D line/endpoints; source STEP solid rewrite and stored cutting direction OPEN |
| Tolerance, rotated/rounded/cross-face eligibility | `OPEN` | Not covered by fixture |

## 7. Metadata and dependency behavior

- Source IDs/provenance: `OPEN`; display ordinals2/3 are not proven stable IDs.
- Layer/process/intersection ownership: `OPEN`; no object-level readback.
- Current Part/selection: mixed hole selection works without checked Part rows.
  Broader group/Result scope remains `OPEN`.
- Revision/Result/CAM invalidation: `OPEN`; existing unrelated Result rows
  staying visible does not prove cache correctness.
- Undo: one logged history step per successful Replace `OBSERVED`.
  Earlier magenta markers lingered. G01 remeasures all four original corners
  and both0.2 mm widths after Undo; closed rectangle restored `OBSERVED`.
  Internal topology/metadata byte identity and Redo remain `OPEN`.
- Save/Open persistence: `OPEN`; no save/export/reopen was attempted.

## 8. Branch matrix

| Branch | Fixture/input | Native result | Status |
|---|---|---|---|
| Qualifying | Earlier individual H-narrow at 0.199/0.200 | Successful command/line-like result | `OBSERVED` |
| Exact threshold | Earlier H-wide at 0.200 | Successful command | `OBSERVED`; inclusive policy `INFERRED` |
| Mixed qualifying/nonqualifying | Fresh both holes at 0.1 | Narrow converted, wider visible contour preserved | `OBSERVED` |
| Both qualify | Post-Undo both holes at 0.201 | Line-like results/start2 and start3 | `OBSERVED` |
| G01 selected H-wide | Fresh original/X,0.201 once | Actual10 mm centerline, native endpoints/reference; four-corner Undo readback | `OBSERVED / RECORDED_BOUNDED` |
| No match | H-wide at 0.199; no contour selection | Command then Cancel | `OBSERVED` |
| Already-processed context | Retained copies at 0.2/0.201/0.3 | No-op, not classifier evidence | `OBSERVED` diagnostic |
| Cancel | Unchanged dialog closed in earlier run | No visible delta | `OBSERVED` |
| Invalid/unsupported, stale/locked Result | Not run | Unknown | `OPEN` |

## 9. Algorithm boundary

The survey establishes user-visible purpose, selection, parameter, successful
single/mixed outputs and no-match behavior. It does not establish TubeKit's
algorithm or proprietary data representation.

`PROPOSED` implementation choices from the earlier card (a developed-coordinate
classifier, centerline representation, provenance retention and PC-14 commit)
remain unapproved candidates. No typed contract or OCCT API is selected here.
G01 supplies one measured length/centerline case. General geometry, tolerance,
direction and dependency questions stay in the bounded return-pass backlog;
the survey does not select or reconstruct a proprietary algorithm.

## 10. Acceptance gate

- [x] Manual text/full-page image and fresh native baseline inspected.
- [x] Single-contour and mixed-selection successful branches observed.
- [x] No-match/no-op and unchanged-modal Cancel observed.
- [x] New scratch import removed; one-step Undo logs recorded.
- [x] G01: native original corners, actual output endpoints/length/centerline,
  unchanged reference and four-corner Undo readback on the tested fixture.
- [ ] Invalid/unsupported matrix, general geometry/tolerance/direction and metadata/CAM.
- [ ] Save/Open, Redo and exact Undo topology.
- [ ] Typed producer contract, RED/GREEN tests and runtime acceptance — later phase.

Final classification: `MANUAL + OBSERVED` basic behavior and G01 measured
geometry on this fixture; general precision/metadata/persistence `OPEN`.
No `VERIFIED` producer. G01 is no longer NOT_RUN; older cursors are historical.

Historical next ordered survey: **PC-11 — Quick set special toolpath**. PC-09 remains
OPEN. This bounded survey is sufficient to move the cursor; it is not full parity.
