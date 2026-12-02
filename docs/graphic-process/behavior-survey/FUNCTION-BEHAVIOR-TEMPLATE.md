# GP-XX — <function name> — behavior card

Date: YYYY-MM-DD, timezone.  
Survey status: `INVENTORIED` | `IN_PROGRESS` | `RECORDED_BOUNDED` | `PARTIAL_GATED`
Inventory and behavior-completion status must be separate. Historical evidence is not a new run.  
Active owner: Graphic Process behavior survey  
Native executable/PID/HWND: <exact identity or `not run`>

## 1. Scope and source identity

- TubeKit executable/build: <path, version if visible>
- Manual source: <file/hash/revision>
- Manual physical page and evidence ID: <page / `E-GP-...`>
- Native run directory: <path, or `none`>
- LaserTubeCam source areas inspected: <paths/classes>
- Fixture: <path and deterministic geometry>
- Units and coordinate frames: <explicit values; never assume>

## 2. Function intent

One sentence describing the user goal.

| Field | Value | Evidence class | Locator |
|---|---|---|---|
| User goal |  | `MANUAL`/`OBSERVED`/`INFERRED` |  |
| Eligible input |  |  |  |
| Output |  |  |  |
| Non-goal |  |  |  |

## 3. Availability and preconditions

- Required selection: <part/section/curve/group/current/all>
- Required source/Result state: <state>
- Supported profile/face/section types: <types>
- Required machine/tool/head data: <data or none>
- Rejection message or disabled reason: <exact text>
- Empty selection behavior: <behavior>

Keep `MANUAL`, `OBSERVED`, `INFERRED`, `PROPOSED` and `OPEN` in separate
sentences. A menu item or enabled button is not evidence that the producer ran.

## 4. Native workflow matrix

| Step | Fresh observation and single action | Expected/actual after-state | Evidence |
|---|---|---|---|
| Baseline |  |  |  |
| Open menu/dialog |  |  |  |
| Set parameters |  |  |  |
| Confirm/Apply |  |  |  |
| Finish/position, if any |  |  |  |
| Cancel/Escape/right-click |  |  |  |

Record one action per row. Never reuse coordinates or a stale screenshot after
a modal, resize, repaint or focus change.

## 5. Parameter contract

| Parameter | Default | Unit | Range/step | Boundary behavior | Evidence |
|---|---:|---|---|---|---|
|  |  |  |  |  |  |

## 6. Geometry behavior

### Before

- Part/profile/face: 
- Source feature IDs and topology:
- Coordinates and orientation:
- Layer/process/toolpath ownership:

### After

- Created/removed/modified geometry:
- Endpoints, direction, length, radius/width/angle:
- Surface/developed mapping and seam behavior:
- Continuity, closure and orientation:
- Nonqualifying selected graphics:

### Geometry assertions

| Assertion | Value | Evidence class | Measurement/tolerance |
|---|---|---|---|
|  |  |  |  |

Do not call a line a valid solid feature unless the source format and target
model can represent that meaning. For open cutting paths, record the domain
representation explicitly.

## 7. Metadata and dependency behavior

- Source ID/provenance before → after:
- Layer inheritance or remapping:
- Process/intersection ownership:
- Selection/current-group/all-group scope:
- Revision/epoch change:
- Result/CAM cache invalidation and rebuild:
- Undo/redo:
- Save/Open persistence:

Unknown fields remain `OPEN`; do not fill them from UI appearance.

## 8. Branch matrix

| Branch | Fixture/input | Native result | Manual expectation / OPEN | Status | Evidence |
|---|---|---|---|---|---|
| Qualifying input |  |  |  |  |  |
| Mixed qualifying/nonqualifying |  |  |  |  |  |
| No match/no-op |  |  |  |  |  |
| Cancel |  |  |  |  |  |
| Invalid/unsupported |  |  |  |  |  |
| Stale/locked Result |  |  |  |  |  |

## 9. Behavior boundary and OPEN questions

### Native facts

- `MANUAL`:
- `OBSERVED`:

### Candidate interpretation

- `INFERRED`:
- `OPEN`:

### Later engineering — DEFERRED

Record only questions/dependencies for later algorithm/library research. Producer contracts, OCCT operation choice, PoC/TDD/code are a separate phase and are not needed to record native behavior. Do not reconstruct proprietary formulas from a menu or diagram.

## 10. Survey gate

Assess the declared behavior slice from manual/app evidence. Keep a bounded
slice recorded even when exact geometry or persistence remains explicitly OPEN;
do not require a producer or tests to finish a behavior survey task.

- [ ] Manual text and page image opened.
- [ ] Fresh native baseline captured.
- [ ] Successful mutation observed, or blocker recorded.
- [ ] No-match/no-op observed.
- [ ] Cancel observed.
- [ ] Invalid/unsupported branch observed.
- [ ] Before/after geometry measured.
- [ ] Metadata and Result/CAM effects checked.
- [ ] Persistence and undo/redo checked or marked `OPEN`.

### Later engineering acceptance — separate phase

These are not requirements for recording survey completion and must not start
algorithm/implementation work implicitly:

- [ ] Typed producer contract written after the behavior/research phase.
- [ ] RED/GREEN tests and offline runtime evidence recorded in implementation.

Final classification: `MANUAL` / `OBSERVED` / `INFERRED` / `PROPOSED` / `OPEN` /
`VERIFIED`.
