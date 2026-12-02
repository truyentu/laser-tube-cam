# PC-07 — Curve tool → Merge connecting line — behavior card

## Current sequential result — 2026-11-18

**RECORDED_BOUNDED**. [Native report](../native-evidence/PC-07-offset-gap-20261118.md).
Non-collinear offset3/gap4: Max4.9 no merge;5.1 produces chain retaining offset spans with diagonal connector. Whole-chain pick/single Undo. Nominal Euclidean distance5 is INFERRED, native endpoints/metric/epsilon OPEN.
[13-function summary](SURVEY-CLOSURE-20261118.md) / [matrix](FUNCTION-MATRIX.md).
Native PID22932/main528096; exact-app fallback/native AX, native screenshots
UNVERIFIED. No new LaserTubeCam producer/build/test or approval upgrade.
Earlier context/PIDs/next-cursors below describe historical runs.

Updated: 2026-11-17, Asia/Bangkok  
Survey status: `EVIDENCE_READY` for bounded workflow/layer/nominal-gap behavior; exact geometry/process gates `OPEN`  
Active owner: Part correction behavior survey

## Current return-pass — gap / Max distance

[2026-11-17 evidence](../native-evidence/PC-07-merge-gap-max-distance-20261117.md) adds a controlled rectangular
fixture with nominal5 mm gap, converted to two collinear open lines. Max4.9
does not merge; Max5/5.1 merge into a visibly continuous selectable chain.
One-step Undo/Redo and Cancel retention (edited0.1 cancelled → reopened5.1)
observed. Inclusive nominal boundary is INFERRED; exact native endpoints,
epsilon, distance metric and non-collinear construction remain OPEN. All scratch
changes/import undone;51 opened PNGs/42 fallback receipts plus5 AX edits.
Native screenshots UNVERIFIED. No algorithm/producer or LaserTubeCam change.
The following numbered sections describe the earlier16-Nov run unless updated.

## 1. Scope and source identity

- App: `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, user-owned PID `19852`, main HWND `134390`; build/edition match unmeasured.
- Manual physical/printed pages **55–56**: [E-PC-055](../../ui-reference/tubekit/PART-CORRECTION-R01-source/evidence/E-PC-055.md), [E-PC-056](../../ui-reference/tubekit/PART-CORRECTION-R01-source/evidence/E-PC-056.md). Both text and full PNGs opened. PDF SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
- [Native matrix](../native-evidence/PC-07-merge-connecting-line-20261116.md), [fixture](../fixtures/PC-07-merge-connecting-line-fixture.md).
- Raw run `debug_output/part-correction-behavior-pc07-20261116/`: **48 inspected PNGs**, **47 guarded input attempts**; 46 normal after-captures and one sent input whose capture failed, followed by read-only recovery.
- LaserTubeCam findings inherited from [R01 source audit](../../reviews/qt-part-correction/R01-SOURCE-AUDIT-20261115.md); no new source audit, LaserTubeCam run or producer implementation here.
- Display units mm. Exact model frame, split parameters and endpoint gap unmeasured; raster pixels are historical observations only.

## 2. Function intent

| Field | Value | Class | Locator |
|---|---|---|---|
| User goal | Combine curves connected end-to-end into one continuous cutting path, reducing separate starts/piercings | `MANUAL` | page 55 |
| Eligible tested input | Three portions of one closed end contour created by PC-06 | `OBSERVED` | native `08`–`10` |
| Output | Three start ordinals become one; merged contour selectable as a whole | `OBSERVED` | `22`–`23`, `32`–`33` |
| Path-only intent | Retain each segment's layer process and intersecting-hole process | `MANUAL`; UI label `OBSERVED` | pages 55–56; `02` |
| Path-only layer display | Green/yellow portions remain after checked merge; yellow disappears after unchecked merge | bounded `OBSERVED` | `29`, `32`, `38` |
| Non-goal | No evidence of straightening the contour or changing the tube solid | `OBSERVED/OPEN` | visible locus retained; no geometry export |

Manual page 56 illustrates continuous cutting through a separately colored
arc: cutting starts at start 1 and continues through the arc using its yellow
layer parameters and intersecting-hole process. That machining behavior is
**MANUAL**, not a live cutting/simulation result from this survey.

## 3. Availability and preconditions

**OBSERVED:** opens a modal from the current displayed irregular Part with its
library row unchecked. There are two graphic scopes: `Apply to selected
graphic` and `Apply to all graphic`. With no graphic selected, selected-scope
Confirm closes without a visible change or new log entry; before/after PNG
hashes match. Selecting only one of the three connected fragments does not
merge its unselected neighbors; log records command then `Cancel`.

All-graphic scope successfully merges the current Part's three connected
fragments with no checked library row. The distant other end remains a
separate contour. This does not establish scope across other library Parts,
Result groups or hidden/locked data.

**OPEN:** empty library, batch/group/Result/stale/locked contexts, unsupported
curves, branch junctions, intersecting-but-not-end-connected input and machine
data dependencies. No hardware/head input was required in this tested context.

## 4. Native workflow matrix

| Action | Actual result | Evidence |
|---|---|---|
| Curve tool → Merge connecting line | Modal; max distance `0.1 mm`; selected scope; path-only checked on first open | `01`–`02` |
| Open scope selector | Selected/all graphic options | `03` |
| Confirm selected scope with none selected | Closes, identical main PNG, no new log | `00` = `05` |
| Cancel with three-fragment fixture | Closes without merging; identical main PNG | `10` = `17` |
| Confirm all scope, checked, same layer | Three near starts → one; far ordinal 4→2; command logged | `21`–`22` |
| Click merged contour | Entire near contour highlighted | `23` |
| Undo successful merge | Three fragments/start markers restored in one step | `24` |
| Assign middle fragment yellow, then deselect | Only middle portion yellow; log `Set layer` | `27`–`29` |
| Confirm all scope, checked, mixed layer | One near start; yellow portion remains; entire contour selectable | `31`–`33` |
| Undo, reopen, uncheck, Confirm all scope | One near start; former yellow portion green | `34`–`38` |
| Reopen after Confirm | Remembers all scope/unchecked in same session | `42` |
| Restore selected scope/checked; Confirm one fragment | No merge; three starts remain; command + `Cancel` | `40`–`46` |
| Undo layer and two fixture splits | Original two end contours, all green | `47`–`50` |

The distance dropdown click caused after-capture refusal. No options/range or
changed numeric value were visually established. Read-only native main-window
AX inspection and a new fallback capture recovered the dialog; no click was
replayed. See the native matrix for the transport boundary.

## 5. Parameter contract

| Parameter | First observed value / unit | Tested rule | Remaining gap |
|---|---|---|---|
| Merge accuracy (max distance) | `0.1 mm` | Connected fragments accepted at this setting | Nominal5 gap:4.9 no-op,5/5.1 merge (return-pass); exact endpoints/epsilon/metric and non-collinear construction, range/validation OPEN |
| Graphic scope | `Apply to selected graphic` | Empty selection no-op; one fragment excludes neighbors; all scope succeeds | Selected multi-fragment success, cross-Part/group scope `OPEN` |
| Only merge the cutting path | checked | Checked mixed-layer color preserved; unchecked color becomes green | Actual process objects, winner policy and intersection process `OPEN` |
| Remembered options | all/unchecked reopened after Confirm | Same-session retention observed | Cancel of unconfirmed numeric edit restores last confirmed value (return-pass); restart persistence OPEN |

First observed values are not proof of factory defaults. No numeric input or
maximum-distance boundary experiment was performed in the16-Nov run; see the
17-Nov nominal5 mm return-pass above.

## 6. Geometry behavior

### Before

- Current `pc03-pentagonal-irregular` / `Free-shaped tube5`; displayed
  `Width77.274 × Height53.302 × Thickness1.273 × Length200 mm`.
- PC-06 splits the near end at two observed picks, giving three near starts
  1/2/3; far end ordinal 4. The source split endpoints are intended to be
  coincident, but no exported coordinates measure their actual distance.
- Same-layer branch all green. Mixed-layer branch only the middle fragment
  assigned yellow through the live layer palette.

### After

- Each successful merge gives one start on the near end (1); far end becomes
  ordinal 2. No visible straightening, contour displacement or envelope change.
- Checked mixed-layer merge retains a yellow subspan within the merged
  selectable contour. Unchecked merge makes that span green in this fixture.
- One Undo restores all three fragments and, in mixed cases, their yellow
  subspan. Display ordinals are not stable IDs or exported entity counts.

| Assertion | Class | Measurement boundary |
|---|---|---|
| Three connected portions become one selectable contour with one start | `OBSERVED` | markers, whole-contour highlight and Undo |
| Separate far end remains separate | `OBSERVED` | ordinal 2 remains, no highlight with near end |
| Checked mode retains visible segment color | `OBSERVED` | yellow span before/after, log Set layer |
| Unchecked mode normalizes tested yellow span to green | `OBSERVED` | one mixed-layer fixture only |
| Geometric length/locus/closure conserved numerically | `OPEN` | raster only; no export |
| Collinear gap visibly filled; one selected chain | `OBSERVED` in17-Nov return-pass | nominal5 mm fixture, Max5/5.1; exact endpoint construction/orientation and non-collinear gap policy OPEN |

## 7. Metadata and dependency behavior

- Layer display retention/loss is observed; actual layer IDs, process parameter
  values and persistence were not read back.
- Intersecting-hole process retention and continuous machining: `MANUAL` only;
  no process assigned or cutting simulation run.
- Native identity/provenance and representation of segment subspans: `OPEN`.
- One successful merge → one Undo entry: `OBSERVED` for all three successes.
- Single-fragment no-match logs Cancel and creates no extra Undo ahead of the
  earlier Set layer operation: `OBSERVED` (`46`–`47`).
- Visible Redo of the gap merge: `OBSERVED` in17-Nov return-pass.
- Revision/epoch, Result/CAM invalidation and Save/Open: `OPEN`.
- No new source file, Save/export, Qt producer, build or test result here.

## 8. Branch matrix

| Branch | Input | Native result | Status |
|---|---|---|---|
| Qualifying same layer | PC-06 three-fragment closed contour; all scope; checked | one start; whole contour selectable; Undo restores | `OBSERVED` |
| Mixed layer, checked | green/yellow/green portions | one start, yellow retained | `OBSERVED` display only |
| Mixed layer, unchecked | same fixture | one start, former yellow green | `OBSERVED` display only |
| Empty selection | selected scope | closes unchanged, identical PNG | `OBSERVED` |
| Insufficient selected subset | only middle fragment selected | no merge; command + Cancel | `OBSERVED` |
| Cancel | three-fragment fixture | closes unchanged, identical PNG | `OBSERVED` |
| Nonzero collinear gap | source nominal5 mm after Replace as line; checked/all | Max4.9 no-op;5/5.1 continuous selectable chain; Undo/Redo | OBSERVED; exact metric/comparator INFERRED/OPEN |
| T junction, overlap, crossing, arcs/splines, opposite orientation | not isolated | unknown | `OPEN` |
| Mixed intersection process, invalid value, stale/locked, persistence | not run | unknown | `OPEN` |

## 9. Algorithm boundary

**MANUAL:** end-to-end chain merge and per-segment process retention in
path-only mode. **OBSERVED:** actual merge/Undo, selected/all distinctions and
different layer display results between checked/unchecked modes.

**INFERRED:** a merged cutting chain can retain segment metadata subspans;
flattening everything into one curve-wide layer would lose the checked-mode
behavior. The native internal topology/storage and unchecked winner policy
remain unknown. Do not call this a recovered proprietary algorithm.

**PROPOSED LaserTubeCam:** define a typed endpoint-chain producer over a
captured Part context, stable curve IDs, maximum distance and explicit
path-only mode. Return ordered oriented spans, preserved per-span metadata
or a documented normalization policy, provenance, affected IDs and structured
no-op/diagnostics. Specify endpoint metric, unit/frame, tolerance boundary,
closed-loop seam/start choice, gap handling and ambiguous branches before
coding. Commit one successful dialog operation through PC-14 and invalidate
dependent CAM once. OCCT is not selected by this survey; metadata, ownership,
scope, ordering and transaction policy require application logic regardless
of the geometry library.

Record unchecked metadata normalization as a behavior to resolve for the
target; no new design approval or approved-package edit is implied.

## 10. Acceptance gate

- [x] Manual text + both full page images and fresh native baseline inspected.
- [x] Successful same-layer and mixed-layer merges observed.
- [x] Checked/unchecked display behavior, selected-subset no-match and Cancel observed.
- [x] One-step Undo per successful merge and fixture restoration observed.
- [x] Nominal5 mm collinear-gap acceptance at4.9/5/5.1 and visible fill/Undo-Redo observed.
- [ ] Exact native endpoints/metric/epsilon, non-collinear and invalid-value rules measured.
- [ ] Orientation, branch/crossing, seam and curved/offset open-chain inputs measured. Collinear open-chain success observed.
- [ ] Actual layer/process IDs, intersection process and provenance verified.
- [x] Visible one-step Redo for the gap merge observed.
- [ ] Result/CAM and Save/Open verified.
- [ ] Typed producer contract, RED/GREEN and offline integration evidence.

Final classification: bounded `MANUAL` + `OBSERVED`; chain representation
`INFERRED`; geometry/process/persistence/producer `OPEN`.
**Next E1: PC-08 recognized I-section successful branch** (proposed, not started).
