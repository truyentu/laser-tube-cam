# Checkpoint PC-R01-E1-PC09 Equal40 — 2026-11-17

Updated: 2026-11-17, Asia/Bangkok  
Scope/track: UI Inspire; Part correction E1 behavior survey; PC-09 Split long hole.

## Latest user steering

Continue PC-09 or the remaining E1 behavior gap. This checkpoint records native
TubeKit behavior only. Algorithm, OCCT, producer, TDD and Qt/source changes are
deferred.

## Completed

- Read the manual text and full page images for Split long hole (printed pages
  57–58) and retained MANUAL/OBSERVED/INFERRED/OPEN separation.
- Reused the recognized STEP fixture with Tube extension Z:
  `80×80/R0/t2/L200`; selected-only H125 branch.
- Set Equal parts Segment length40 mm and tolerance5.1 mm through AX field edit.
  Confirm produced a visible reversible topology/start-label mutation.
- Opened and inspected five new fallback PNGs: dialog, result, Undo split,
  cleanup source and final restored Result. Final AX log ends with
  `Undo: Add from file`; no scratch Part row remains.
- Preserved the exact source STEP and approved/prepared UI packages. LaserTubeCam
  R51 stayed untouched.

## Evidence

- [PC-09 Equal40 evidence](../part-correction/native-evidence/PC-09-split-long-hole-equal40-20261117.md)
- Raw run: `debug_output/pc09-equal-followup-20261117/`
- Final inspected image:
  `debug_output/pc09-equal-followup-20261117/23-after-undo-import.png`
  SHA256 `B6FEF10EA4CCBFB650CAEBD2CD41555DC442954F2BA35B3F5C65334B99C2D46C`.

## Capability and transport boundary

- Native screenshot transport timed out on retry and one runtime reset; mark
  native capture **UNVERIFIED** for this session.
- Native AX state remained readable. AX click reported coordinate geometry
  unavailable. The live Confirm/Undo/cleanup inputs used the existing,
  user-authorized exact TubeKit Pillow/GDI fallback with fresh guarded frames.
- No Qt capability, approval registry, prepared snapshot, source/build/test or
  LaserTubeCam runtime status changed.

## Remaining PC-09 gaps

- General Equal count/rounding/range and invalid-value policy.
- Exact fragment count/length and C-type common-edge ownership/order.
- Native coordinate/frame mapping, process remap/provenance and Result/CAM
  invalidation.
- Part/Nest/Result/mixed-selection scope and Save/Open persistence.

## Resume

1. Read this checkpoint and the Equal40 evidence; do not replay the cleanup Undo.
2. Continue with one isolated PC-09 behavior gap using a new fixture/run folder.
3. Capture and open the actual after-frame before classifying the branch.
4. Update the PC-09 card, matrix, STATUS, CURRENT and PROJECT_STATUS.
5. Only after behavior gaps are understood, start a separate producer/algorithm
   plan; do not treat this evidence as implementation acceptance.

TubeKit PID `19852` and LaserTubeCam R51 PID `22856` remain user-owned/open;
no agent-created GUI process remains.
