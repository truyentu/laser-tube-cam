# PC-13 â€” Toolpath anti-collision â†’ Manual modify contour vector â€” behavior card

## Current survey routing — 2026-11-18

Shift add/delete **RECORDED_BOUNDED**:
[native report](../native-evidence/PC-modifier-return-pass-20261118.md).
Native90×50/R5/t2/L200 editor baseline8 control nodes; Shift-left adds ninth,
Shift-right removes it. Offset addition Confirm/reopen retains9; tentative
deletion Cancel/reopen retains9; committed deletion Undo/reopen restores9
with sparse sampling. Exact interpolation/storage/solver/CAM/disk remain OPEN.
Current queue/status: [matrix](FUNCTION-MATRIX.md) / [CURRENT](../../ui-inspire/CURRENT.md).
[Two remaining questions](REMAINING-BRANCHES-20261118-R02.md); earlier tool-gate statements below are historical. No native parity/producer/Qt acceptance upgrade.
Earlier findings and next-cursors below are historical.

Date: 2026-11-16, Asia/Bangkok.  
Survey status: `EVIDENCE_READY` for bounded editor/form/detection plus plain
node-drag and interference feedback; modifier node-edit and solver details
remain `OPEN`.  
Active owner: Part correction E1 behavior survey.  
Native executable/PID/main HWND: `C:\RayToolSoftWare\TubeKit\TubeKit.exe` /
19852 / 134390.

## 1. Scope and source identity

- Manual physical/printed page **61**, Â§2.5.3 item 2, evidence `E-PC-061`;
  text and full PNG opened. PDF SHA256:
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
- [Native evidence and action matrix](../native-evidence/PC-13-manual-contour-vector-20261116.md).
- [Node/collision return-pass](../native-evidence/PC-13-manual-contour-vector-returnpass-20261116.md).
- [Fixture/context](../fixtures/PC-13-manual-contour-vector-fixture.md).
- Raw runs: `debug_output/part-correction-pc13-20261116/` and
  `debug_output/part-correction-pc13-returnpass-20261116/`.
- Units: displayed mm. Native coordinate frame, node IDs and exact vector
  coordinates are `OPEN`.
- LaserTubeCam source/producer was not changed or tested in this survey.

## 2. Function intent

| Field | Behavior | Evidence class | Locator |
|---|---|---|---|
| User goal | Manually adjust contour vectors when automatic correction fails or is unsatisfactory | `MANUAL` | page61 |
| Drag | Left-drag a node to adjust the contour vector | `MANUAL` + `OBSERVED` return-pass | page61; return-pass 03/04 |
| Add/delete | Shift+left adds a node; Shift+right deletes a node | `MANUAL`; not exercised | page61 |
| Check | Run Interference detection after editing | `MANUAL` + `OBSERVED` collision feedback | page61; return-pass 06 |
| Reset | Restore default returns the contour vector to its default state | `MANUAL` + `OBSERVED` after collision | page61; return-pass 07 |
| Commit | Confirm closes and logs `Contour vector edit` + `Complete` | `OBSERVED` | 12/20 |

The manual does not specify the vector data structure, collision solver,
clearance formula or whether numeric fields are global, per-part or per-edit.

## 3. Availability and preconditions

- `OBSERVED`: menu entry is available under Part correction â†’ Toolpath
  anti-collision, immediately below Auto anti-collision.
- `OBSERVED`: editor opens with the retained R0 rectangular Part; no separate
  selection warning was shown in the tested empty and selected-end contexts.
- `OBSERVED`: editor displays head `BC.BM03E.1002`, Follow height1 mm and
  Cutting head allowance1 mm on first open.
- `OPEN`: exact required selection, all/current group scope, profile eligibility,
  missing-head behavior, locked/stale Result and collision-producing input.

## 4. Native workflow matrix

| Step | Fresh observation/action | Actual result | Evidence |
|---|---|---|---|
| Baseline/menu | Open Toolpath anti-collision | Auto + Manual entries | 00/01 |
| Open editor | Invoke Manual | `Edit contour vector` modal and vector canvas | 02 |
| Detect default | Click Interference detection | `No interference` label | 03 |
| Numeric edit | Set Follow5 mm; detect | Value5 mm; still `No interference` | 04/05 |
| Restore | Restore default | Detection label clears; displayed default geometry returns; Follow remains5 | 06 |
| Cancel | Cancel editor | Main Part returns | 07 |
| Selected context | Select near end and reopen | Same editor; selected context retained | 08â€“10 |
| Confirm | Set fields back1 mm; Confirm | Modal closes; log `Contour vector edit` + `Complete` | 11/12 |
| Cancel persistence | Set allowance2 mm; Cancel; reopen | Allowance2 mm persists across Cancel/reopen | 15â€“18 |
| Final restore | Set allowance1 mm; Confirm | Main context returns; second edit completion logged | 19/20 |

## 5. Parameter contract

| Parameter | Initial/default | Unit | Observed boundary behavior | Status |
|---|---:|---|---|---|
| Cutting head | BC.BM03E.1002 | identifier | Displayed in editor; exact head selection rules unknown | `OBSERVED/OPEN` |
| Follow height | 1 mm | mm | Set to5; visible value persisted across Cancel/reopen; restored to1 | `OBSERVED`; range/effect `OPEN` |
| Cutting head allowance | 1 mm | mm | Set to2; visible value persisted across Cancel/reopen; restored to1 | `OBSERVED`; range/effect `OPEN` |
| Interference detection | button | â€” | Default reports `No interference`; inward node drag reports `Interference: check contour vector` with red contour/head overlay | `OBSERVED`; solver details `OPEN` |
| Restore default | button | â€” | Clears detection result and restores displayed default vector geometry | `OBSERVED`; numeric reset policy `OPEN` |

## 6. Geometry behavior

### Before

Retained R0 rectangular tube 80Ã—80Ã—200 mm, thickness2. The editor shows a
rectangular contour/vector canvas with green nodes, blue/green contour lines and
a cutting-head schematic. Node IDs, path samples, coordinate frame and exact
head envelope are not exposed by the UI.

### After

- Default detection: `No interference` appears beneath the canvas.
- Follow5 detection: no visible contour/vector change and the same label.
- Plain left-drag of the top and right nodes was exercised. The right-node
  inward drag visibly pinched the blue vector boundary.
- Detection on that inward-drag state drew the head envelope, marked the inner
  contour red and displayed `Interference: check contour vector`.
- Restore default cleared that collision state and returned the default vector.
- Exact model-space node coordinates and clearance values remain `OPEN`.

## 7. Metadata and dependency behavior

- `OBSERVED`: Confirm appends `Command: Contour vector edit` followed by
  `Complete` in the main log.
- `OBSERVED`: Follow/allowance values remain visible after Cancel/reopen in the
  same session. This is session-level persistence evidence only.
- `OPEN`: source ID/provenance, layer/process ownership, revision/epoch,
  Result/CAM invalidation, Undo/Redo, Save/Open and disk persistence.
- No hardware, controller or machine operation was performed.

## 8. Branch matrix

| Branch | Native result | Status |
|---|---|---|
| Default fixture + detection | `No interference` | `OBSERVED` |
| Follow5 + detection | Same label; no visible delta | `OBSERVED`; solver effect `OPEN` |
| Restore default | Display reset; detection label clears | `OBSERVED` |
| Cancel | Editor closes; numeric edits persist on reopen in tested session | `OBSERVED`; scope/disk `OPEN` |
| Confirm | Editor closes; `Contour vector edit` + `Complete` logged | `OBSERVED` |
| No-op / Confirm without a vector edit | Not isolated as a separate control; unchanged geometry, history and revision semantics are not established by a generic Confirm log | `OPEN`; do not infer no-op suppression |
| Drag node | Top and right plain left-drag exercised; right inward drag produced a visible pinch | `OBSERVED` return-pass |
| Shift+left add node | Not exercised | `OPEN` |
| Shift+right delete node | Not exercised | `OPEN` |
| Actual interference/collision | Inward right-node drag + detection produced red contour/head overlay and `Interference: check contour vector` | `OBSERVED` return-pass; solver details `OPEN` |

## 9. Algorithm boundary

`MANUAL`: node-based contour-vector adjustment, head/follow/allowance context,
interference check and Restore default. `OBSERVED`: bounded editor layout,
default detection result, plain node drag, collision feedback, field editing,
Restore, Confirm/Cancel and session value persistence.

`INFERRED`: vector nodes likely represent a path-normal/tool orientation input
used by the head clearance check. This is a candidate interpretation only.
`OPEN`: data model, sweep/clearance solver, node constraints, interpolation,
failure feedback and exact numeric semantics. No OCCT operation or producer
contract is selected by this card.

## 10. Acceptance gate

- [x] Manual text and page image opened.
- [x] Fresh exact-app baseline and editor form inspected.
- [x] Detection, Restore default, Confirm and Cancel observed.
- [x] Numeric field session persistence observed and values restored to1 mm.
- [x] Plain drag node behavior and actual interference feedback.
- [ ] Shift+left add and Shift+right delete node behavior.
- [ ] Successful interference correction and measured model-space before/after vectors.
- [ ] Invalid/unsupported/selection-scope branches.
- [ ] Metadata/Result/CAM, Undo/Redo and Save/Open persistence.
- [ ] Typed producer contract, TDD and LaserTubeCam runtime acceptance.

Final classification: bounded `MANUAL + OBSERVED` including plain node drag and
collision feedback; modifier gestures, solver geometry and producer acceptance
remain `OPEN`. PC-09 and PC-12 precision/producer gaps remain.

