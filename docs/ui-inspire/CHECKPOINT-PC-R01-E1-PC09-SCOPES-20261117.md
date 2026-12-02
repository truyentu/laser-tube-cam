# Checkpoint — PC-R01 E1 / PC-09 application scopes

Updated: 2026-11-17, Asia/Bangkok  
Scope/track: TubeKit UI Inspire; Part correction; PC-09 Split long hole; E1
native behavior survey.

## Latest user request

Continue PC-09 by surveying application scope for `Currently displayed`, `Part
list` and `Nest list`, each with `Selected` and `All`.

## Result

Native TubeKit behavior is now boundedly observed on the recognized STEP fixture
(80×80, R0, thickness2, length200; Tube extension Z; Equal parts40 mm;
tolerance0.01 mm):

- `Currently displayed / Selected`: only H135 changes; H145 remains whole.
- `Currently displayed / All`: both displayed H135 and H145 change.
- `Part list / Selected`: requires the checked part-tree row and changes both
  holes in that part. A dotted H135 without a checked part row is a no-op/Cancel.
- `Part list / All`: changes both holes in the eligible scratch part; other
  library parts in this fixture have no qualifying long hole, so no additional
  delta is observed.
- `Nest list / Selected`: requires a checked nesting-result row and changes both
  holes in that result.
- `Nest list / All`: same visible result because only the scratch nesting result
  contains eligible long holes; the existing Circle D100 result stays unchanged.

The scope rows are independent checkboxes and retain Selected/All values when
the dialog is reopened. The process-loss warning remains visible. Each confirmed
scope mutation is one Undo action.

Evidence: [PC-09 scope evidence](../part-correction/native-evidence/PC-09-split-long-hole-scopes-20261117.md)  
Behavior card: [PC-09 card](../part-correction/behavior-survey/PC-09-split-long-hole.md)

## Manual and evidence boundary

Manual pages 57–58 were read and the rendered images opened. They describe the
three scope rows, Selected/All combos, Equal/Max modes, and process-loss warning;
they do not specify the exact cross-part/cross-nest enumeration algorithm.
Native screenshot transport is `UNVERIFIED` after bounded recovery; the
user-authorized exact-app Pillow/GDI fallback supplied the inspected PNGs.
Frames 10–66 are the continuation; all cited result frames were opened. The run
folder contains 69 PNGs, 65 sidecars and 59 action receipts.

## Final app and cleanup

The scratch nesting result, all scope splits and the scratch import were undone.
No Save/Export was performed. Final inspected frame:
`debug_output/pc09-scope-20261117/66-final-restored.png`, SHA256
`7D082F580E54E438C4401B0CA9BB8AB9FE275D248036CA4034665FE016E47C2F`.
TubeKit PID19852 remains user-owned/open. Existing LaserTubeCam R51 PID22856
remains untouched/open. No agent-created process remains.

## Capability and implementation status

- PC-09 remains `E1_NATIVE_PARTIAL` / `PARTIAL`.
- Cross-part and cross-nest differentiation, mixed scopes, hidden/locked/result
  items, process/layer/provenance mapping, Result/CAM invalidation and
  Save/Open persistence remain `OPEN`.
- No Qt capability, production source, build, test, producer, OCCT or
  LaserTubeCam runtime change was made. Algorithm/TDD implementation remains a
  later phase.

## Next bounded step

Use a fixture with two eligible rectangular parts and two nesting results to
separate `Part Selected` from `Part All` and `Nest Selected` from `Nest All`, or
continue the remaining PC-09 geometry/process/persistence gaps. Do not mark the
producer contract complete from this scope slice.
