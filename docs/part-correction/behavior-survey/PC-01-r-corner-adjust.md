# PC-01 — Section correction → R corner adjust — behavior card

## Current sequential result — 2026-11-18

**RECORDED_BOUNDED**. [Native report](../native-evidence/PC-01-fractional-negative-20261118.md).
R5→2.5; negative input−0.1 yields0; from0,3.001 no-op/2.999 accepted. Identified radius/Add commands undone; nominal/name retained. Exact feasibility/solver/metadata/CAM/disk OPEN.
[13-function summary](SURVEY-CLOSURE-20261118.md) / [matrix](FUNCTION-MATRIX.md).
Native PID22932/main528096; exact-app fallback/native AX, native screenshots
UNVERIFIED. No new LaserTubeCam producer/build/test or approval upgrade.
Earlier context/PIDs/next-cursors below describe historical runs.

Date: 2026-11-17, Asia/Bangkok.
Survey status: `EVIDENCE_READY` for the declared R0 and nonzero-R slices.
Native/engineering status: `E1_NATIVE_PARTIAL`; full geometry/producer acceptance OPEN.

## 1. Scope and source identity

- Latest [nonzero-R evidence](../native-evidence/PC-01-r-corner-adjust-nonzero-20261117.md),
  earlier [R0 evidence](../native-evidence/PC-01-r-corner-adjust-20261116.md),
  [fixture definitions](../fixtures/PC-01-r-corner-adjust-fixture.md).
- Manual: TubeKit.pdf SHA25625C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8,
  physical/printed51, §2.5.1 item1, E-PC-051; text and full PNG opened.
  Installed app/manual edition match UNKNOWN.
- Native: C:/RayToolSoftWare/TubeKit/TubeKit.exe, user PID19852/main134390,
  EmpowerTubekit. Current native standard Rectangle90×50/R5/t2/L200, endsZ0°.
- Raw run: debug_output/part-correction-pc01-nonzero-r01;57 opened PNGs,
  44 fallback receipts plus AX numeric edits. Native screenshots UNVERIFIED.
- Units mm; exact OEM/import frame unmeasured. No LaserTubeCam source/build/test
  or app QA in this return pass.

## 2. Function intent

**MANUAL:** fine-tune the processing radius when the drawing's rectangular-tube
corner differs from the actual stock. Original drawing radius/dimensions remain;
manual describes approximately ±3 mm and R3→processingR4 as an example.

**OBSERVED:** the field is an absolute effective radius: nominalR5, input4→R4,
not R9. The first drawing/name line remains R5 while the effective section line
changes. Reopening defaults to the current effective value.

## 3. Availability and preconditions

**OBSERVED:** current displayed native rectangular scratch works with unchecked
library and no selected contour. Earlier imported80×80/R0/t2/L200 also works.
No head or motion data was requested. Exact checked/multiple/current semantics,
circular/irregular/unsupported, empty/stale/locked Result contexts remain OPEN.

## 4. Native workflow matrix

The linked evidence contains per-input raw images/receipts. Condensed branches:

| Before | Parameter/action | Result | Class |
|---|---|---|---|
| Native R5 | Open | Default5 mm; Confirm/Cancel | OBSERVED |
| R5 | Input4, Confirm | EffectiveR4, drawing/nameR5 | OBSERVED |
| R4 | Input8, Confirm; repeat with Return then Confirm | R4 retained; no new command log/warning visible | OBSERVED |
| R4 | Input7, Confirm | R7; new R-corner command log | OBSERVED |
| R7 | Input8, Confirm | R8 | OBSERVED |
| R8 | Input9, Confirm | R9; drawing/name stillR5 | OBSERVED |
| R9 | Undo then Redo | R8 then R9 | OBSERVED |
| R9 | Undo successful edits | R8→R7→R4→R5 | OBSERVED |
| R5 | Input1, Confirm | R5 retained; reopen5 | OBSERVED |
| R5 | Input2, Confirm | R2; reopen2 | OBSERVED |
| R2 | Input3, Cancel | R2 retained; reopen2 | OBSERVED |
| R2 | Cancel; Undo radius; Undo Add | R5 then original Circle Result | OBSERVED |

Earlier R0→1→4→0, Cancel and reopen-current branches remain historical evidence.
R4 in that run followed R1; it did not prove direct R0→4 acceptance.

## 5. Parameter contract

| Field | Default/unit | Tested boundary | Interpretation |
|---|---|---|---|
| R-angle radius | Current effective radius, mm | +3 and −3 succeed; +4 and −4 retain prior state on the tested branches | Absolute value OBSERVED; inclusive per-invocation ±3 around current is INFERRED |

R7→R8→R9 succeeds beyond nominalR5+3. A permanent nominalR±3 window is not
consistent with these observations. Fractional threshold/tolerance, negative
radii and other section/wall feasibility limits remain OPEN; no general
source-code comparator is claimed.

## 6. Geometry behavior

**OBSERVED:** same-view small section icon/end-contour corner rounding changes
between R2, R5 and R9. Displayed Width90/Height50/Thickness2/Length200 stay fixed.
First drawing/name line stays R5; the library group follows the effective R.
The purple solid remains drawing context; its topology was not measured.

**MANUAL:** only processing effect changes; original drawing values remain.

**OPEN:** measured exact inner/outer arc radius, tangent continuity, wall/solid
replacement, source feature IDs, side-face holes, oblique contours, actual cut
coordinates, orientation and processing output. Header/display is not exact
geometry proof or proof of internal nominal-storage/persistence behavior.

## 7. Metadata and dependency behavior

- OBSERVED: displayed envelope unchanged; nominal/name versus effective line
  distinct; current unchecked Part branch; Cancel/reopen and Undo/Redo.
- OPEN: actual source/provenance IDs, layers/intersection processes, revisions,
  dependent Result/CAM invalidation, selection batch semantics, Save/Open.
- Cleanup: all successful scratch radius edits/Add undone. Original Circle
  Result returned; logs/focus/history changed. Do not Undo older user history.

## 8. Branch matrix

| Branch | Native result | Status |
|---|---|---|
| Qualifying R0/R5 rectangle | Successful radius commands | OBSERVED |
| +3/−3 tested steps | R4→7; R5→2 | OBSERVED |
| +4/−4 tested steps | R4→8 and R5→1 retain previous state | OBSERVED; general validation reason INFERRED |
| Cumulative nominal+4 | R5→4→7→8→9 succeeds | OBSERVED |
| Cancel of valid edit | Effective2 preserved after input3/reopen | OBSERVED |
| Undo/Redo | R9↔R8 plus cleanup toR5 | OBSERVED at visible-state level |
| Fractional/negative/unsupported/mixed/stale/locked | Not tested | OPEN |

## 9. Algorithm boundary

Native facts are above. Candidate interpretation: absolute processing radius,
nominal drawing kept distinct, tested step limit relative to current effective R.
Exact OEM geometry/validation/storage remains OPEN. No OCCT API, typed producer,
tolerance/provenance/CAM policy or LaserTubeCam behavior was selected here.
Those belong to later research/engineering; they do not block recording this
bounded behavior slice.

## 10. Survey gate

- [x] Manual text/full page image and fresh native baseline opened.
- [x] Successful nonzero-R mutation, visible corner change and no-change probes.
- [x] Absolute/delta ambiguity resolved at UI/effective-section level.
- [x] Integer ±3/±4 and cumulative nominal+4 branches recorded.
- [x] Cancel/reopen, Undo/Redo and scratch cleanup observed.
- [ ] Exact geometry, fractional/negative/unsupported eligibility and full
  metadata/CAM/disk persistence remain OPEN.

Final classification: MANUAL + OBSERVED + INFERRED + explicit OPEN.
No producer or full native-parity VERIFIED claim.
