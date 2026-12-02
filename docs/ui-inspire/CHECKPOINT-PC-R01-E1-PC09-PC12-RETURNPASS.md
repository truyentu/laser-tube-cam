# UI Inspire checkpoint — Part correction E1 / PC-09 + PC-12 return-pass

Updated: 2026-11-16, Asia/Bangkok.  
Scope: TK-PART-CORRECTION-013 / E1 behavior survey.  
Phase: return-pass evidence recorded; exact geometry, solver and producers remain OPEN.

## Current results

- PC-13 bounded form slice remains recorded. Drag node, Shift+left add,
  Shift+right delete and a qualifying collision were not exercised because the
  native screenshot transport is `UNVERIFIED` and the authorized fallback has
  no guarded drag/held-modifier API.
- PC-09 return-pass opened the fresh axial v2 fixture, which TubeKit labelled
  `Flat steel Width200 × Thickness80 × Length80`. On the selected contour,
  equal 5 mm, max length 5 mm and equal 9.8 mm produced visible green segmented
  geometry. Equal/max 20 mm and equal 9.9 mm at tolerance 0.1 mm returned
  command + `Cancel` with no visible delta. Each successful result and the
  scratch import were undone.
- PC-12 return-pass on recognized `pc10-narrow-wide` set cutting-head allowance
  to 50 mm. Auto produced the native warning `There are parts that have failed
  to be modified, please confirm!`; after confirmation the log named the
  failed rectangular tube and appended `Cancel:Auto anti-collision`. No
  corrected vector was visible. Allowance was restored to 1 mm and Normal
  vector display was returned off.

## Evidence

- [PC-09 return-pass](../part-correction/native-evidence/PC-09-split-long-hole-returnpass-20261116.md)
- [PC-12 return-pass](../part-correction/native-evidence/PC-12-auto-anti-collision-returnpass-20261116.md)
- Raw PNGs/receipts: `debug_output/part-correction-returnpass-20261116/`;
  final inspected frame `73-final-main.png`, SHA256
  `2878ac4b3695d072067f090daf7c8855ec450cfba2c39029fada5c1ef6a26229`.

## App, transport and cleanup

TubeKit user-owned PID19852/HWND134390, `EmpowerTubekit`, remained open with
the recognized PC-10 tube visible and no modal/menu at the final capture.
LaserTubeCam R51 PID22856 was not touched. Native screenshot remained
`UNVERIFIED`; every return-pass input used the authorized exact-app fallback
after a fresh inspected frame. Allowance was verified at 1 mm in
`72-final-form-allowance1.png` before closing. No GUI process was launched or
closed, no source file/import was saved/exported, and no hardware/controller
action was issued.

## Remaining gaps and resume

1. Keep PC-09 classifier, exact segment count/placement, C-common-edge,
   remainder strictness, process remap and persistence OPEN.
2. Keep PC-12 successful correction, head-envelope/sweep rule, numeric policy,
   current/all scope and metadata/CAM/persistence OPEN.
3. Return to PC-13 only if a guarded drag/modifier transport or a supported
   collision fixture becomes available; otherwise continue PC-01 nonzero-R and
   the remaining precision branches (PC-04/05/06/07/08/10/11).
4. Do not select OCCT operations or write producer/TDD contracts until the
   behavior matrix is complete and explicitly separated from inference.

No Qt capability, approval registry, approved/prepared package, source, build
or test result changed in this checkpoint.
