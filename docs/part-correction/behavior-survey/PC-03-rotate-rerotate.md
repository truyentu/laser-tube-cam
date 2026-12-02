# PC-03 — Section correction → Rotate section / Re-rotate — behavior card

## Current sequential result — 2026-11-18

**RECORDED_BOUNDED**. [Native report](../native-evidence/PC-03-repeat-rotation-20261118.md).
Confirm30 then two Re-rotate invocations each mutate/history independently; bounds consistent with30→60→90. Single Undo/Redo observed; reopened Angle/Total0. Total versus additional-angle reuse not distinguished.
[13-function summary](SURVEY-CLOSURE-20261118.md) / [matrix](FUNCTION-MATRIX.md).
Native PID22932/main528096; exact-app fallback/native AX, native screenshots
UNVERIFIED. No new LaserTubeCam producer/build/test or approval upgrade.
Earlier context/PIDs/next-cursors below describe historical runs.

Date: 2026-11-16, Asia/Bangkok  
Survey status: `EVIDENCE_READY`  
Active owner: Part correction behavior survey  
Native executable/PID/HWND: `C:\RayToolSoftWare\TubeKit\TubeKit.exe` / `19852` / `134390`

Evidence: [PC-03 native matrix](../native-evidence/PC-03-rotate-rerotate-20261116.md)  
Fixture: [PC-03 pentagonal irregular fixture](../fixtures/PC-03-rotate-rerotate-fixture.md)

## 1. Scope and source identity

- TubeKit source build: exact installed executable; build/version not exposed in this run.
- Manual: `docs/raytools/TubeKit.pdf`, printed page 53, evidence `E-PC-053`; page image opened.
- Native run: `debug_output/part-correction-behavior-pc03-20261116/`.
- Units: TubeKit displayed millimetres. The imported fixture was an X-axis, 200 mm extrusion; the OEM-to-import coordinate frame is not proven.
- LaserTubeCam source was not edited. Existing source audit still identifies no operation-specific PC-03 producer.

## 2. Function intent

| Field | Value | Evidence class | Locator |
|---|---|---|---|
| User goal | Orient an irregular tube section so a chosen edge faces upward, then optionally apply an additional angle. | `MANUAL` | E-PC-053 / page 53 |
| Eligible input | Current free-shaped/irregular section; rectangle is rejected. | `OBSERVED` | `02`, `05`, `13`, `17` |
| Output | Rotated current section with a new displayed orientation/bounds; Re-rotate advances a previously corrected state. | `OBSERVED` / `INFERRED` | `34`, `37`, `40` |
| Non-goal | Camera-only view rotation; no machine command was sent. | `OBSERVED` | main/log captures |

## 3. Availability and preconditions

- **Current context:** TubeKit uses the current displayed part when no left-tree checkbox is selected; this is stated in the dialog tips and was used in the successful run.
- **Supported profile:** the accepted fixture was imported as `Free-shaped tube1 Width80 X Height45`; a rectangular tube was rejected.
- **Import precondition:** the synthetic irregular STEP required Profile checked and explicit X tube extension. Auto recognition showed `Section identification error`.
- **Rejection:** exact text is `Please select an irregularly shaped section part that has not been sampled!` for both Rotate section and Re-rotate on the rectangular fixture.
- **Machine/tool data:** no cutting head or motion data was requested.
- **Selection:** one section was present in the selector. Multi-section behavior is `OPEN`.

## 4. Native workflow matrix

| Step | Fresh observation and single action | Expected/actual after-state | Evidence |
|---|---|---|---|
| Rectangle invalid | Choose Rotate section on rectangular current part | `prompt` rejection; no geometry mutation | `02` → `03` |
| Rectangle Re-rotate invalid | Choose Re-rotate on same rectangle | Identical rejection; no geometry mutation | `05` → `06` |
| Open dialog | Choose Rotate section on accepted irregular current part | `Section rotation` dialog; selector, thumbnail, Angle, CW/CCW, Total, tips, Confirm/Cancel | `17` |
| Select edge | Click left/right slanted edge in thumbnail | Staged total `135°` / `225°`; main document unchanged | `18`, `23` |
| Additional angle | Set Angle to `30°`, close keypad, choose Clockwise | Total `225° → 255°`; thumbnail rotates | `30` → `32` |
| Reverse angle | Choose Anticlockwise with Angle `30°` | Total `255° → 225°`; prior staged orientation returns | `33` |
| Cancel | Cancel after staged edge selection | Main capture hash returns to imported baseline | `19` |
| Confirm | Confirm total `225°` | Log `Command: Rotate section`; current section becomes tube3 `58.69 × 58.69 × 200` | `34` |
| Re-rotate | Choose Re-rotate on corrected current part | No dialog; log appends `Command: Rotate section`; current section becomes tube5 `77.274 × 53.302 × 200` | `37` |
| Reopen after Re-rotate | Choose Rotate section again | Dialog opens with tube5 and staged totals reset to `0°`; Cancel is no-op | `40` → `41` |

## 5. Parameter contract

| Parameter | Default | Unit | Range/step | Boundary behavior | Evidence |
|---|---:|---|---|---|---|
| Section selector | Current `Free-shaped tube1` | section ID | one item observed | multi-section selector is open | `17` |
| Edge target | none until thumbnail click | profile edge | finite profile edges | click stages orientation; exact hit tolerance open | `18`, `23` |
| Additional Angle | `0°` | degree | numeric calculator; tested `30` | Clockwise adds, Anticlockwise subtracts; numeric limits open | `17`, `30`, `32`, `33` |
| Total rotation angle | `0°` on fresh dialog | degree | normalized display observed at `135°`, `225°`, `255°` | exact normalization/sign convention open | `17`, `18`, `23`, `32` |

## 6. Geometry behavior

### Before

- Current imported free-shaped hollow section: displayed `80 × 45 × 200 mm`, thickness `1.273`.
- Profile thumbnail is an irregular five-edge shape; the source STEP is a deterministic synthetic fixture.

### After

- Confirm at staged total `225°`: displayed current section is `Free-shaped tube3`, `58.69 × 58.69 × 200 mm`, thickness `1.273`.
- Re-rotate then produces `Free-shaped tube5`, `77.274 × 53.302 × 200 mm`, thickness `1.273`.
- Cancel leaves the imported or current main image byte-identical within the captured branch.

### Geometry assertions

| Assertion | Value | Evidence class | Measurement/tolerance |
|---|---|---|---|
| Length preserved in displayed metadata | `200 mm` before/after | `OBSERVED` | UI text |
| Thickness preserved in displayed metadata | `1.273` before/after | `OBSERVED` | UI text |
| Displayed section bounds change | `80×45 → 58.69×58.69 → 77.274×53.302` | `OBSERVED` | UI text; not a 3-D measurement |
| Exact transform/edge mapping | unknown | `OPEN` | no native geometry export |

## 7. Metadata and dependency behavior

- Source ID/provenance: `OPEN`.
- Layer/process/intersection ownership: `OPEN`.
- Scope: current displayed part; no checked row was needed in the successful branch (`OBSERVED`).
- Revision/epoch, Result/CAM invalidation and rebuild: `OPEN`.
- Undo/redo: manual tip is visible, but not exercised in this evidence slice (`OPEN`).
- Save/Open persistence: `OPEN`.

## 8. Branch matrix

| Branch | Fixture/input | Native result | Candidate target result | Status |
|---|---|---|---|---|
| Qualifying input | accepted free-shaped section | Dialog, staged angle, Confirm mutation | typed section-orientation candidate | `OBSERVED/OPEN` |
| Rectangular unsupported | `pc02-asymmetric-mirror` rectangle | exact rejection prompt; no-op | structured unsupported diagnostic | `OBSERVED` |
| Cancel | accepted irregular section | no main mutation | staged no-op | `OBSERVED` |
| Re-rotate after correction | tube3 current part | direct second `Rotate section` command, tube5 bounds | explicit stored-correction policy | `OBSERVED/INFERRED` |
| Mixed/multi-selection | not run | unknown | preserve unrelated parts | `OPEN` |
| Stale/locked Result | not run | unknown | guarded rejection | `OPEN` |

## 9. Algorithm boundary

### Native facts

- `MANUAL`: selected edge is made upward; additional angle can be applied CW/CCW; Re-rotate is a further rotation.
- `OBSERVED`: the accepted branch stages total angles, preserves displayed length/thickness, commits a changed current section, and Re-rotate directly changes the current section without reopening the dialog.

### Candidate interpretation

- `INFERRED`: TubeKit stores an orientation correction separate from the current view and uses that state when Re-rotate runs.
- `OPEN`: whether the stored state is an absolute edge frame, a relative delta, or a canonical section-normal transform; exact sign/frame and topology mapping remain unknown.

### Implementation proposal

- Domain input: captured `PartContext` with one eligible irregular section and a stable selected-edge identity.
- Candidate output: a validated candidate section transform plus affected part IDs; preserve source IDs and process metadata.
- OCCT may provide a rigid `gp_Trsf` rotation around the normalized tube axis, but the axis, edge-to-up convention and OEM frame must be measured first.
- Re-rotate should be represented as an explicit stored orientation state, not inferred from displayed width/height.
- Commit only through `DocumentController::commitPartCorrection()`; invalidate dependent CAM results atomically.

This proposal is not a claim about TubeKit's proprietary algorithm.

## 10. Acceptance gate

- [x] Manual text and page image opened.
- [x] Fresh native baseline captured.
- [x] Successful mutation observed on a recognized irregular fixture.
- [x] Invalid/unsupported rectangular branch observed.
- [x] Cancel observed.
- [x] Additional-angle CW/CCW behavior observed.
- [ ] Before/after 3-D geometry measured.
- [ ] Metadata and Result/CAM effects checked.
- [ ] Persistence and undo/redo checked.
- [ ] Typed producer contract and TDD tests written.

Final classification: `MANUAL` + `OBSERVED` with `INFERRED` Re-rotate state;
producer geometry, provenance, dependency effects and persistence remain `OPEN`.
