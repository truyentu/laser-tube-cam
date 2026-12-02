# Checkpoint — PC-09 one selected hole in three placements

Updated: 2026-11-17 21:56+, Asia/Bangkok.
Scope: Part correction E1 behavior survey; no algorithm/producer implementation.
User request: Currently displayed → Selected on one hole of one placement;
check the other placements. This bounded case is observed; PC-09 remains PARTIAL.

## Result and evidence

[Evidence](../part-correction/native-evidence/PC-09-split-long-hole-placement-current-selected-20261117.md)
and [behavior card](../part-correction/behavior-survey/PC-09-split-long-hole.md), section3F.
One source imported once, quantity3; Auto nest Part only creates one unlocked
Count1/Part number3/L604 X1 result. All result checks OFF. Select only P1 left
H135; Current/Selected ON, Part/Nest OFF, equal40/tol0.01. Only that hole gains
three internal dividers; companion H145 and both holes of P2/P3 stay visibly
whole. Later serial labels renumber; geometry-only29 versus Undo32 resolves
the distinction. One Undo30 restores the selected hole.

37 app PNG/sidecars plus two derived PNGs all inspected, including inherited01–07.
32 guarded receipts:30 immediate after-images, two sent-input after-capture
failures recovered with fresh captures/no replay. AX quantity edit timed out
UNKNOWN_NO_REPLAY;10/11 show3/3 and13 proves three actual placements. Native
capture UNVERIFIED after initial/retry/reset retry; authorized fallback worked.
Manual physical/printed57–58 text and full PNGs reopened. No vector/internal
sharing/metadata/persistence claim. [DOC-QA](../../debug_output/pc09-placement-current-selected-20261117/DOC-QA-r01.json).

## Final app and process boundary

- User-owned `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID19852, HWND134390,
  `EmpowerTubekit`, visible/nonminimized, rect[6,0,1370,726], PNG1364×726.
- Undo30 Split; Serial number/Path starting restored34/36; Undo37 Auto nest,
  Undo38 import. **Cleanup done; do not repeat.** Next Undo older Contour vector edit.
- Capture-only39 at21:56:41: original Circle D100 L302/X1, three original results,
  second active, first locked, checks OFF, scratch absent, no modal.
  SHA256 `7FE37C31A79FE851B18E1E32C92AD5D1153E84493443A33D7BD2369188318A1F`.
  **No app input after38.** No Save/Export; internal history/focus/log restoration
  and disk/form persistence unclaimed.
- Last submitted form Current/Selected only40/0.01; entry Nest/Selected only,
  Current value All. New form persistence not checked after cleanup.
- TubeKit19852 and untouched R51 PID22856 retained user-owned/open for next survey.
  Final runtime/process inventory saved. No GUI launch/close, source/build/test,
  new LaserTubeCam QA, Qt capability upgrade or approval/prepared-byte change.
  Producer unavailable; client/DPI/native parity unverified.

## Resume

1. Read CURRENT/latest PROJECT_STATUS/QT_CAPABILITY_STATUS; fresh runtime/process
   inventory and app capture/view before input. Never reuse snapshot/coordinates.
2. This selected-contour task is complete within its fixture; do not repeat cleanup.
3. Next proposed control: Currently displayed/All on three placements, result
   checks OFF; inspect all six holes. **Not started, recommendation only.**
4. Controlled transforms, mixed/hidden scopes, other Lock contexts, complete
   geometry/numeric/internal process/CAM/persistence remain OPEN; defer producers.

Authorities: [APPROVALS](../APPROVALS.md), [QT capability](../QT_CAPABILITY_STATUS.md).
Prior [three-placement Nest/Selected checkpoint](CHECKPOINT-PC-R01-E1-PC09-MULTIPLACEMENT-20261117.md)
remains historical and unchanged.
