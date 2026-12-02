# Checkpoint PC-R01-E1-PC09 Equal ratio/range — 2026-11-17

Updated: 2026-11-17, Asia/Bangkok  
Scope/track: UI Inspire; Part correction E1 behavior survey; PC-09 Split long hole.

## Latest user steering

Continue PC-09 Equal ratio/range with a fixture whose axial spans distinguish
rounding policies before studying C-edge geometry. This checkpoint records
TubeKit behavior only; algorithm, OCCT, producer, TDD and Qt/source changes are
deferred.

## Completed

- Reused the exact user TubeKit instance (`TubeKit.exe`, PID `19852`, HWND
  `134390`, title `EmpowerTubekit`) and imported a new scratch STEP through Tube
  extension **Z**. TubeKit recognized `Rectangular tube 80×80, R0,
  thickness2, length200`.
- Fixture contains two selected-only axial holes: H135 and H145, each 10 mm
  wide. Source STEP SHA256:
  `F809252C302C4FCEB79AC2A1474BA416405C1EEA8D5DEF966197D19ECBC56868`.
- Ran **Equal parts**, Segment length `40 mm`, tolerance `0.10 mm`,
  Currently displayed / Selected scope. H135 (`135/40=3.375`) produced four
  independently selectable fragments. H145 (`145/40=3.625`) produced a
  matching four-label pattern.
- H135 was repeated after the field visibly displayed `0.10`; the result was
  unchanged from the `0.1` entry. The unselected hole stayed unchanged.
- Undo removed H145, H135 and the scratch import. Final image
  `47-after-undo-import.png` shows the original Circle Result.

## Evidence

- [PC-09 Equal ratio evidence](../part-correction/native-evidence/PC-09-split-long-hole-equal-ratio-20261117.md)
- Raw run: `debug_output/pc09-equal-ratio-20261117/`
- Final inspected image SHA256:
  `44EE617491DF865F258082716E8A7A7CBDCC6F0D30FC423536207A0F28BAE29F`.
- 47 PNGs were opened; PNG sidecars and listed SHA256 values were checked.

## Interpretation boundary

- **OBSERVED:** H135 has four independently selectable fragments; H145 has the
  same four-label visual pattern; Confirm creates a reversible selected-only
  mutation; Undo restores each split and then the import.
- **INFERRED:** H135's non-integral ratio is compatible with
  `ceil(L/segment)` and rules out `floor` and `nearest` for this tested branch.
  H145 is consistent with four but does not distinguish nearest from ceil.
- **OPEN:** general Equal count/rounding/range, exact native lengths and
  endpoints, C-common-edge ownership/order, coordinate/frame mapping, tolerance
  interaction outside this Equal case, invalid numeric policy, process remap,
  scope, Result/CAM invalidation and Save/Open persistence.

## Capability and transport boundary

- Native screenshot transport remains **UNVERIFIED** after bounded recovery.
  The authorized exact-app Pillow/GDI fallback was used with fresh guarded
  frames; relevant after-frames were opened. This is TubeKit evidence, not
  native transport parity.
- No Save/Export, source/build/test, LaserTubeCam QA, producer or algorithm
  work was performed. No approved/prepared package or capability was upgraded.
- TubeKit PID `19852` and LaserTubeCam R51 PID `22856` remain user-owned/open;
  no agent-created GUI process remains.

## Resume

1. Read this checkpoint and the Equal-ratio evidence; do not replay the cleanup
   Undo or mutate the restored user session.
2. Start a new isolated fixture/run for exact C-edge ownership/order and native
   coordinate behavior.
3. Capture and inspect each actual after-frame before classifying a branch.
4. Keep general formula, process/provenance and persistence OPEN until measured.
5. Only after the behavior survey is complete, create a separate producer/
   algorithm plan; this checkpoint is not implementation acceptance.
