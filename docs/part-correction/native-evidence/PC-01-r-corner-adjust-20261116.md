# PC-01 — R corner adjust — native behavior matrix (E1)

Date: 2026-11-16, Asia/Bangkok  
Scope: TubeKit Part correction only. This is native evidence, not Qt
implementation acceptance.

## Evidence boundary

- **Manual:** printed page 51, evidence [E-PC-051](../../ui-reference/tubekit/PART-CORRECTION-R01-source/evidence/E-PC-051.md); the text and full-page PNG `TK-PC-MANUAL-pdf-051.png` were opened.
- **Native app:** `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID `19852`, main HWND `134390`, title `EmpowerTubekit`.
- **Transport:** user-authorized exact-app Pillow/GDI fallback. Native CUA screenshot transport remains `UNVERIFIED` after timeout/retry/reset.
- **Run directory:** `debug_output/part-correction-behavior-pc01-20261116/`.
- **Fixture:** [PC-01 R-corner fixture](../fixtures/PC-01-r-corner-adjust-fixture.md).

Representative inspected PNG hashes:

| Evidence | PNG | SHA256 |
|---|---|---|
| Baseline R0 | `native-baseline.png` | `B49CB73A8DB375E279FB6A66295A2BA3DE2B5251865524B0C3E8D5E4F967E35E` |
| Dialog default | `r-dialog-native.png` | `B050AB50695A51801313DDE9395EA177D35FF7FE7DCAC26C71E68EAC123B93E7` |
| R1 success | `r-confirm-1.png` | `2BC42417704500F9CBCDFCAFB976BF6972C3070FCB36977F5F78A6A7EBBDBE82` |
| R4 success | `r-confirm-4.png` | `0E18BFDE9950D2837827165D2BEFD5DDF8EC40BBDD2FBFB92D0811D463813DF0` |
| Final restored R0 | `restore-main3-zero.png` | `CEA1F434E6AAC5253C6F848525F988EB3E103A7A860C9997BDFEF6CDA7F83071` |

All native mutations were preceded by a fresh exact-app capture and the
resulting frame was opened. No stale snapshot was replayed. The user-owned
TubeKit process stayed open.

## MANUAL

Manual page 51 describes **R-corner fine adjustment ±3 mm**. It says the
operation changes only the processing/machining effect and retains the original
drawing radius and drawing dimensions. The example keeps a `40 × 40 R3`
drawing while processing may use `R4`. The manual does not define whether the
dialog value is an absolute effective radius or a delta from the source radius,
nor does it define topology, process metadata, CAM invalidation or persistence.

## OBSERVED native sequence

| Step | Fresh action and result | Class | Evidence |
|---|---|---|---|
| 1 | Current fixture title showed `Rectangular tube Width80 X Height80 X R0 X Thickness2 X Length200`. | `OBSERVED` | `native-baseline.png` |
| 2 | Opened **Section correction**; menu showed `R corner adjust.`, `Mirror`, `Rotate section`, `Re-rotate`. | `OBSERVED` | `section-menu.png` |
| 3 | Opened `R corner adjust.`; description read `This function is suitable for fine-tuning the radius of the R-angle of rectangular section parts`; field label `R-angle radius`; default was `0 mm`; `Confirm` and `Cancel` were present. | `OBSERVED` | `r-dialog-native.png` |
| 4 | Clicked `Cancel`; modal closed and the current title remained R0. | `OBSERVED` | `r-cancel-after-2.png` |
| 5 | Entered `1` and confirmed; title became R1 while `80 × 80 × 200 mm` and thickness 2 remained unchanged. Log appended `Command: R corner adjust.` | `OBSERVED` | `r-confirm-1.png` |
| 6 | Reopened the command; the field default was now `1 mm`. | `OBSERVED` | `r-dialog-r1-open.png` |
| 7 | Entered `4` and confirmed; title became R4 while width, height, length and thickness remained unchanged. Log appended the command again. | `OBSERVED` | `r-confirm-4.png` |
| 8 | Reopened, set the field to zero, committed the calculator expression with Enter, and confirmed. The final title returned to R0. | `OBSERVED` | `restore-dialog3-zero.png`, `restore-main3-zero.png` |

The intermediate attempt to set zero without committing the calculator
expression left the displayed title at R4. This is recorded as a workflow
detail, not as a geometry rule: the final Enter→Confirm branch restored R0.

## Parameter contract observed

| Parameter | Default | Unit | Range/step | Boundary behavior | Class |
|---|---:|---|---|---|---|
| R-angle radius | `0` on R0; reopened as current `1` after R1 | mm | exact range/step not exposed | `1` and `4` accepted on this fixture; zero restored R0 after field commit | `OBSERVED` |
| Manual fine-adjust limit | — | mm | approximately `±3 mm` in the manual | enforcement was not isolated; R4 was accepted on the R0 fixture after the intermediate R1 state | `MANUAL/OPEN` |

## Geometry and metadata observations

- **OBSERVED:** displayed width, height, nominal length and wall thickness were
  unchanged across R1 and R4 confirmations. The strongest visible mutation is
  the title metadata (`R0` → `R1` → `R4` → `R0`); the isometric raster does not
  support an exact edge-radius measurement.
- **MANUAL:** drawing radius and drawing dimensions are retained while only the
  processing effect changes.
- **INFERRED:** on this fixture the field behaves like an absolute effective
  radius value: initial R0 → input 1 gives R1, reopen shows 1, input 4 gives R4.
- **OPEN:** whether the value is absolute for nonzero source radii or instead a
  delta around the drawing radius; exact 3-D edge radius, face topology,
  thickness feasibility and machine-frame mapping.

No source ID, layer/process ownership, toolpath, Result/CAM state, revision
epoch, undo/redo stack or Save/Open persistence was measured.

## Branch matrix

| Branch | Fixture/input | Native result | Status |
|---|---|---|---|
| Qualifying rectangular section | 80 × 80 × 200, R0; input 1 or 4 | Command succeeds; title R1/R4; envelope metadata unchanged | `OBSERVED` |
| Cancel | Same fixture, modal open | Modal closes; title and displayed state unchanged | `OBSERVED` |
| Restore/zero | Same fixture at R4; zero committed then Confirm | Title returns R0 | `OBSERVED` |
| Manual ±3 enforcement | R0 fixture, input 4 | Accepted in the tested sequence; strict limit semantics unresolved | `OPEN` |
| Negative radius | Not successfully demonstrated | No reliable native result | `OPEN` |
| Irregular/circular/unsupported/no current part | Not run | Unknown | `OPEN` |
| Mixed selection, stale/locked Result, persistence | Not run | Unknown | `OPEN` |

## Algorithm boundary

### Native facts

- `MANUAL`: processing-only fine adjustment; drawing radius/dimensions retained;
  approximate ±3 mm guidance.
- `OBSERVED`: dialog/default/Cancel behavior, successful R1 and R4 branches,
  reopened value, unchanged envelope metadata and final R0 restoration.

### Candidate interpretation

- `INFERRED`: LaserTubeCam should model nominal drawing radius and effective
  processing radius as separate fields; the current fixture suggests the dialog
  value is an absolute effective value.
- `OPEN`: nonzero source-radius semantics, limit enforcement, exact OCCT shape
  construction, process-path meaning and downstream invalidation.

### PROPOSED LaserTubeCam boundary

1. Capture a uniquely bound rectangular-section `PartContext` and preserve the
   nominal drawing radius/dimensions and source provenance.
2. Validate an explicit effective processing-radius parameter in millimetres;
   reject ambiguous or geometrically infeasible values instead of silently
   clamping them.
3. Build a candidate section with the processing radius changed while retaining
   drawing metadata, layer/process ownership and stable source IDs.
4. Rebuild or invalidate dependent CAM Results and commit only through the
   existing PC-14 atomic boundary.

This is a LaserTubeCam proposal, not a claim about TubeKit's proprietary
implementation. No producer or OCCT operation is authorized by this evidence
alone.

## Remaining gates

- [x] Manual text and page image opened.
- [x] Fresh native baseline, dialog, Cancel and successful mutation captured.
- [ ] Exact 3-D edge-radius/topology measurement.
- [ ] Negative/limit/unsupported branches.
- [ ] Source IDs, layer/process and Result/CAM invalidation.
- [ ] Save/Open and undo/redo persistence.
- [ ] Typed producer contract, RED/GREEN tests and offline runtime evidence.

Final classification: `MANUAL` + `OBSERVED` for intent, UI contract, Cancel,
R1/R4 success and R0 restoration; `INFERRED` for absolute-effective-radius
interpretation; `OPEN` for algorithm, limits, geometry, dependencies and
persistence.
