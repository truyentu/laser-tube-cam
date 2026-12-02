# PC-05 — Curve tool → Drawing wrapping line — behavior card

## Current survey routing — 2026-11-18

Shift route **RECORDED_BOUNDED** in the approved-helper return-pass:
[native report](../native-evidence/PC-modifier-return-pass-20261118.md).
Matched start(760,330)/end(850,430) on native90×50/R5/t2/L200: ordinary50
crosses the visible upper/right faces; Shift-end56 uses an alternate route
towards the rear and lower edges. Both retained after Escape and undone.
Exact hidden route/winding/seam/coordinates and key-only toggling remain OPEN.
The earlier ambiguous-key/tool-gate findings below are historical.
Current queue/status: [matrix](FUNCTION-MATRIX.md) / [CURRENT](../../ui-inspire/CURRENT.md).
[Two remaining questions](REMAINING-BRANCHES-20261118-R02.md); no native parity/producer/Qt acceptance upgrade.
Earlier findings and next-cursors below are historical.

Date: 2026-11-16, Asia/Bangkok  
Survey status: `EVIDENCE_READY` for bounded UI behavior; geometry gates `OPEN`  
Active owner: Part correction behavior survey

## 1. Scope and source identity

- Native executable/PID/HWND: `C:\RayToolSoftWare\TubeKit\TubeKit.exe` / `19852` / `134390`; exact current build not rechecked.
- Manual: physical/printed page 55, [E-PC-055](../../ui-reference/tubekit/PART-CORRECTION-R01-source/evidence/E-PC-055.md); text and full PNG opened. PDF SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
- [Native evidence and action matrix](../native-evidence/PC-05-wrapping-line-20261116.md), [fixture](../fixtures/PC-05-wrapping-line-fixture.md).
- Run: `debug_output/part-correction-behavior-pc05-20261116/`.
- LaserTubeCam source knowledge is inherited from the [R01 source audit](../../reviews/qt-part-correction/R01-SOURCE-AUDIT-20261115.md); no fresh source audit or app run for LaserTubeCam in PC-05.
- Display units: mm. Native pick coordinates/model frame remain `OPEN`; screen pixels are not geometry measurements.

## 2. Function intent

| Field | Value | Class | Locator |
|---|---|---|---|
| User goal | Manually draw a toolpath/wrapping line on a tube surface | `MANUAL` | page 55 |
| Eligible input | Current irregular tube, valid visible side-face picks | `OBSERVED` | native `12`, `20` |
| Output | Retained green path after a valid second point; picker restarts | `OBSERVED` | native `13`, `21`, `23` |
| Interpretation | Surface route that can cross faces; hidden route may wrap around section | `INFERRED` | native `21`, `23` |

## 3. Availability and preconditions

**OBSERVED:** the imported/current irregular part accepts the operation with
its row checkbox unchecked. Menu selection directly enters picking mode; no
parameter modal appears. No machine/head data was entered.

**OPEN:** empty library, other profile types, end-face eligibility, multiple
selected parts, locked/stale Results and selection scope beyond the current
part. This run does not prove availability rules for those contexts.

## 4. Native workflow matrix

| State/action | After-state | Evidence |
|---|---|---|
| Choose Drawing wrapping line | `Specify starting point of wrapping line`; log mentions Shift | `02`, `19` |
| Pick background before start | Remains in starting-point state; no completed line | `03` |
| Pick valid start | Endpoint prompt and yellow preview | `05`, `12`, `20` |
| Pick background as end | Remains in endpoint state; no completed line | `06` |
| Pick valid end | Green path/ordinal; immediately returns to starting-point state | `13`, `21`, `23` |
| Right-click | Menu with Cancel draw wrapping line and Zoom | `14` |
| Choose context Cancel | Exits mode; completed line remains | `15` |
| Escape with another pair pending | Drops pending preview, exits; completed lines remain | `24`→`25` |
| Undo after two completed lines | Removes newest line only, then older line on second Undo | `26`, `27` |

Each action and its fresh before/after PNG are detailed in the native matrix.
No Finish/Confirm click was required for successful native line creation.

## 5. Parameter contract

| Parameter | Default | Unit | Boundary behavior | Evidence |
|---|---|---|---|---|
| Start point | unset on entry/after each completed pair | surface/model pick; coordinates open | background miss does not advance | `02`, `03`, `12` |
| End point | unset until start accepted | surface/model pick; coordinates open | background miss does not commit | `05`, `06`, `13` |
| Wrapping direction | unknown | route/direction | live tip says press Shift to change; actual toggle not exercised | `02`, `20` |
| Width/length/layer | no numeric control observed in this mode | unknown | no user-entered width or length in tested workflow | `02`–`25` |

The **two-point sequence and Shift tip are OBSERVED**, not statements recovered
from manual page 55. No default numeric geometry or shortest-route policy is
established.

## 6. Geometry behavior

### Before

- `pc03-pentagonal-irregular` / `Free-shaped tube5`, displayed
  `Width77.274 × Height53.302 × Thickness1.273 × Length200 mm`.
- Two original end markers, no visible PC-05 line. Stable face/feature IDs and
  layer/process ownership are not exposed.

### After

- Pair A `(800,400)`→`(950,320)` on the light face creates a visible straight
  line with ordinal `3`.
- Pair B `(850,290)`→`(950,380)` on adjacent visible side faces creates a path
  with a visible bend at their common edge.
- Pair C `(750,440)`→`(850,350)` on the light face creates another ordinal
  `4`, with separated visible pieces extending to other face boundaries.
- These are historical **image pixels**. Exact 3-D endpoints, route length,
  hidden-face connectivity and continuity were not measured.
- Section dimensions shown in the viewport do not change. Undo restores the
  original visible state; no solid subtraction is established by these images.

| Assertion | Class | Measurement |
|---|---|---|
| Valid second point creates a retained result | `OBSERVED` | before/after UI |
| Cross-face result bends at visible boundary | `OBSERVED` | raster only |
| A route may continue around hidden faces | `INFERRED` | consistent with separated visible pieces; not measured |
| Developed-space line/seam/winding/shortest path | `OPEN` | requires native geometry/direction experiments |
| Open path can be stored as target domain geometry | `PROPOSED` | representation and CAM meaning require a typed contract |

## 7. Metadata and dependency behavior

- Source IDs/provenance, layer/process/intersection ownership: `OPEN`.
- Current-part scope with unchecked row accepted: `OBSERVED`; batch/mixed scope: `OPEN`.
- Revision/epoch and Result/CAM invalidation/rebuild: `OPEN`.
- Undo: one completed line per action, including two lines created in the same
  drawing-mode session: `OBSERVED`.
- Redo and Save/Open persistence: `OPEN`.
- Ordinals `3/4` must not be treated as native persistent IDs.

## 8. Branch matrix

| Branch | Fixture/input | Native result | Status |
|---|---|---|---|
| Same-face success | Pair A | green line; picker restarts | `OBSERVED` |
| Cross-face success | Pair B | green path bending at shared edge | `OBSERVED`, exact geometry `OPEN` |
| Repeated creation | Pair C after B | both results retained | `OBSERVED` |
| Background start/end | off-face clicks | no completed line; state does not advance | `OBSERVED` |
| Escape pending pair | third start only | pending preview removed, prior results retained | `OBSERVED` |
| Right-click / context Cancel | one completed line | menu first; Cancel exits and retains result | `OBSERVED` |
| Shift direction | not sent | only instruction observed | `OPEN` |
| Same-point/on-edge/seam/round tube | not run | unknown | `OPEN` |
| Mixed/unsupported/stale/locked | not run | unknown | `OPEN` |

## 9. Algorithm boundary

**MANUAL:** draw a toolpath on the tube surface; Escape/right-click exit.

**OBSERVED:** start→end picking, preview, immediate per-pair result, repeated
creation, cross-face visible bend, retained results after exit and per-line Undo.

**INFERRED:** a developed/surface mapping likely participates. This does not
identify TubeKit's kernel, interpolation or proprietary algorithm.

**PROPOSED LaserTubeCam work:** capture part context, two model-space surface
picks and an explicit route choice; produce validated surface path(s) with
stable provenance/process ownership. Commit each accepted pair through PC-14
if native per-line semantics are selected for the target; exiting should then
discard only the pending pair. Preserve CAM invalidation and undo granularity.

The existing selection Finish/Cancel shell requires reconciliation with this
new evidence before implementation. This is a recorded design delta, not a
change to immutable packages or a new approval. OCCT may supply geometric
primitives/projection after frame, route and seam behavior are measured; no
specific OCCT API or shortest-path algorithm is selected here. Tolerances,
open-curve representation, unsupported-profile behavior and route validation
remain to be specified.

## 10. Acceptance gate

- [x] Manual text and full page image opened.
- [x] Fresh app baseline and successful line creation inspected.
- [x] Background no-op and pending-pair cancellation inspected.
- [x] Exit retains completed lines; per-line Undo inspected.
- [x] Cross-face visual branch captured; geometry limits stated.
- [ ] Shift direction, seam and round-tube branches measured.
- [ ] Exact before/after 3-D geometry measured.
- [ ] Unsupported/stale/locked branches checked.
- [ ] Metadata, Result/CAM effects and persistence checked.
- [ ] Typed producer contract, RED/GREEN tests and offline runtime recorded.

Final classification: `MANUAL` + `OBSERVED` for bounded workflow; `INFERRED`
for surface-route interpretation; exact geometry, producer and persistence
remain `OPEN`. Next ordered survey function: **PC-06 — Curve segment**.
