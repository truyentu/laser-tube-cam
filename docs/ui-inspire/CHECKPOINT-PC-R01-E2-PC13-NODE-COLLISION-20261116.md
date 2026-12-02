# UI Inspire checkpoint — Part correction E2 / PC-13 node + collision return-pass

Updated: 2026-11-16, Asia/Bangkok.  
Scope: TK-PART-CORRECTION-013 / E1 behavior survey.  
Phase: return-pass evidence recorded; modifier gestures, solver geometry and
producer acceptance remain OPEN.

## Current result

- Plain left-drag of the top and right contour nodes was exercised in the real
  `Edit contour vector` modal. The right-node inward drag visibly pinched the
  blue vector boundary and moved the green node with it.
- `Interference detection` on that edited state displayed the cutting-head
  envelope, red inner contour and the exact result `Interference: check contour
  vector`.
- `Restore default` cleared the collision overlay and returned the displayed
  vector to the default. The allowance was explicitly restored from 50 mm to
  1 mm before closing; no hardware or controller action occurred.
- Shift+left add-node and Shift+right delete-node were not exercised. The
  authorized fallback has no guarded held-modifier mouse API and the CUA
  Windows wrapper rejects held clicks.

## Evidence

- [PC-13 node/collision return-pass](../part-correction/native-evidence/PC-13-manual-contour-vector-returnpass-20261116.md)
- Raw captures: `debug_output/part-correction-pc13-returnpass-20261116/`
- Key collision capture: `06-detection-settled.png`, SHA-256
  `c9fe9661c478678e96fc59ff178a1cc4f602e15856433ee72cb677c834838b4e`.
- Final clean main capture: `09-final-main.png`, SHA-256
  `f68699c7fa23f43cde0e257083a81a44c8947911cf30fac303cd2adad919abd0`.

## App, transport and cleanup

TubeKit user-owned PID19852/HWND134390 (`EmpowerTubekit`) remained open with
no modal/menu at the final capture. Native screenshot transport remained
`UNVERIFIED`; AX inventory and the authorized exact-app Pillow/GDI fallback
were used. LaserTubeCam R51 PID22856 was not touched. No GUI process was
launched or closed, no source/build/test was run, and no file/import/save/export
was changed.

## Remaining work / resume

1. Use the existing [PC-09 return-pass evidence](../part-correction/native-evidence/PC-09-split-long-hole-returnpass-20261116.md)
   for its visible segmentation/no-op matrix; keep supported classifier,
   segment placement, C-common-edge, remainder, process and persistence gaps
   OPEN.
2. Use the existing [PC-12 return-pass evidence](../part-correction/native-evidence/PC-12-auto-anti-collision-returnpass-20261116.md)
   for the allowance-50 failure-feedback branch; keep successful correction,
   head sweep/clearance and metadata/CAM/persistence gaps OPEN.
3. Do not select an OCCT operation or write a producer/TDD contract until the
   remaining behavior matrix and exact geometry questions are closed.

