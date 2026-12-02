# PC-02 — Section correction → Mirror — behavior card

## Current sequential result — 2026-11-18

**RECORDED_BOUNDED**. [Native report](../native-evidence/PC-02-mirror-undo-redo-20261118.md).
One Mirror Yes, single Undo/Redo visibly reverses/reapplies asymmetric marker positions. Scratch/import cleanup complete. Exact model plane/frame/metadata/CAM/disk OPEN.
[13-function summary](SURVEY-CLOSURE-20261118.md) / [matrix](FUNCTION-MATRIX.md).
Native PID22932/main528096; exact-app fallback/native AX, native screenshots
UNVERIFIED. No new LaserTubeCam producer/build/test or approval upgrade.
Earlier context/PIDs/next-cursors below describe historical runs.

Date: 2026-11-16, Asia/Bangkok  
Survey status: `EVIDENCE_READY` for bounded behavior; exact geometry remains OPEN  
Native status: successful current-part branch `OBSERVED`; exact frame and
metadata `OPEN`  
Evidence: [PC-02 native matrix](../native-evidence/PC-02-mirror-20261116.md)  
Fixture: [PC-02 asymmetric mirror fixture](../fixtures/PC-02-mirror-fixture.md)

## 1. Intent

### MANUAL

Mirror corrects an imported section whose orientation is opposite to the real
machine direction by reflecting the part along the OEM `yoz` plane. Source:
manual page 52, evidence `E-PC-052`.

### OBSERVED

TubeKit exposes `Section correction → Mirror` and asks for confirmation with
`Mirror operation across YOZ plane may alter geometry, confirm?`. On the
asymmetric 80 × 80 × 200 mm fixture, `Yes` appended `Command: Mirror YOZ` and
moved both distinguishable hole markers. A second mirror returned them to their
initial displayed positions. `No` left the displayed geometry unchanged.

### INFERRED / OPEN

The marker movement is consistent with a transverse reflection, but the exact
OEM-to-import coordinate transform and plane origin are not measured. The
successful run does not expose source IDs, process ownership, dependent Results
or persistence.

## 2. Preconditions

- **Current context:** an imported/current section part must be displayed.
- **Checkbox selection:** a checked row is sufficient, but the command also
  ran successfully with no left-tree row checked while the PC-02 part remained
  the current displayed part.
- **Geometry:** a rectangular section with asymmetric features was accepted;
  circular, irregular and unsupported cases were not tested.
- **Machine/tool data:** no cutting head or motion data was requested by the
  dialog.
- **Invalid/empty behavior:** no dedicated rejection was observed; exact
  unsupported-part behavior is `OPEN`.

## 3. Native workflow observed

| Step | Action | Result | Class |
|---|---|---|---|
| 1 | Import the deterministic asymmetric STEP | Current part shows two distinct hole markers and 80 × 80 × 200 mm dimensions | `OBSERVED` |
| 2 | Open Section correction | Four menu entries including Mirror | `OBSERVED` |
| 3 | Choose Mirror | Confirm dialog with exact YOZ warning | `OBSERVED` |
| 4 | Choose No | Modal closes; geometry remains unchanged | `OBSERVED` |
| 5 | Choose Yes with row checked | `Mirror YOZ` log; feature markers move; envelope unchanged | `OBSERVED` |
| 6 | Clear the row checkbox and choose Mirror → Yes | Second `Mirror YOZ`; markers return, proving current-part scope candidate | `OBSERVED/INFERRED` |

Native CUA capture is `UNVERIFIED`; the inspected PNGs use the authorized
exact-app fallback. The user-owned TubeKit process stayed open. No source
creation, save/export, machine command or hardware action occurred.

## 4. Parameter contract

| Parameter | Default | Unit | Range/step | Boundary behavior | Evidence |
|---|---|---|---|---|---|
| Mirror plane | OEM `YOZ` | coordinate frame | fixed in the command | exact origin/normal not exposed | manual p.52; confirm dialog |
| Confirmation | `No` focus/`Yes` available | boolean | Yes/No | No is a no-op; Yes mutates current part | native 21–38 |

## 5. Geometry contract status

### Before

- Hollow rectangular tube, nominal 80 × 80 × 200 mm, two top-face through-holes.
- Fixture source coordinates: H-left `X=60..72, Y=-26..-14`; H-right
  `X=132..140, Y=10..22`; `Z=37..43`.
- Two markers are visually distinguishable; current display is isometric.

### After

- The outer envelope and displayed dimensions remain unchanged.
- Marker 2 moved approximately `(798,338) → (731,297)` and marker 3 moved
  `(855,239) → (910,267)` in the inspected projection; a second mirror
  returned both to the initial positions.
- Exact 3-D endpoints, hole centers, orientation vectors and topology were not
  available from the native UI.

| Assertion | Value | Class | Measurement |
|---|---|---|---|
| Envelope dimensions | 80 × 80 × 200 mm before/after | `OBSERVED` | TubeKit title and left row |
| Reflection plane label | `YOZ` | `OBSERVED` | Confirm text/log |
| Marker displacement | non-zero then reversible | `OBSERVED` | inspected PNGs |
| Exact frame mapping | unknown | `OPEN` | native geometry export not performed |

## 6. Metadata and dependency behavior

- Source ID/provenance before → after: `OPEN`.
- Layer/process/intersecting-hole ownership: `OPEN`.
- Scope: current displayed part; explicit checked-row requirement is not
  observed (`OBSERVED`, candidate current-part rule `INFERRED`).
- Revision/epoch, Result/CAM invalidation and rebuild: `OPEN`.
- Single Undo/Redo: `OBSERVED` in18-Nov report above. Save/Open persistence: `OPEN`.

## 7. Branch matrix

| Branch | Fixture/input | Native result | Candidate target result | Status |
|---|---|---|---|---|
| Qualifying input | asymmetric rectangular section, row checked | `Mirror YOZ`, markers move | typed reflection candidate | `OBSERVED/OPEN` |
| Current part without row checkbox | same section, no row checked | `Mirror YOZ`, markers return on second run | use current-part context if uniquely bound | `OBSERVED/INFERRED` |
| Cancel/No | same section | no visible mutation | no-op | `OBSERVED` |
| No current/unsupported part | not run | unknown | structured rejection/no-op | `OPEN` |
| Mixed selection | not run | unknown | preserve unrelated parts | `OPEN` |
| Stale/locked Result | not run | unknown | guarded rejection | `OPEN` |

## 8. Algorithm boundary

### Native facts

- `MANUAL`: reflect along OEM `yoz` plane for orientation correction.
- `OBSERVED`: current TubeKit command uses a fixed YOZ confirmation, mutates
  the displayed section on Yes, and is reversible by applying it again.

### Candidate interpretation

- `INFERRED`: normalize the captured section into the OEM frame, reflect all
  eligible section geometry with a fixed plane transform, then normalize back.
- `OPEN`: exact frame mapping, eligibility, path/process metadata and Result
  invalidation.

### Proposed LaserTubeCam boundary

1. Require a uniquely bound current `PartContext` and capture all source IDs.
2. Resolve the explicit OEM mirror plane from the part's normalized frame;
   reject ambiguous/unsupported frames instead of guessing.
3. Transform the candidate section geometry and preserve stable provenance,
   layer and process ownership.
4. Validate bounds/topology, invalidate dependent CAM Results and commit only
   through `DocumentController::commitPartCorrection()` (PC-14).

This is a LaserTubeCam proposal, not a claim about TubeKit's proprietary
implementation. Do not code until the exact plane mapping and metadata branches
are measured.

Final classification: `MANUAL` + `OBSERVED` for menu, confirmation, reversible
success and current-part scope; `OPEN` for exact geometry, provenance,
dependencies, unsupported branches and persistence.
