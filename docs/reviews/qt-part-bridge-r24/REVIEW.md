# R24 — bounded Manual Sort and result-only playback

R24 continues the B05 Sort/Simulation workflow while preserving the geometry and engine capability boundary. Manual Sort uses the existing result-owned contour order and commits only a permutation. Result-only playback uses the same order as an ordinal review timer/seek model; it does not invoke legacy machine paths or claim toolpath timing, collision or kinematics.

## Implementation

- Sort menu now enables only **Manual sort**. Y-axis and face strategies remain disabled until a geometry/placement identity bridge is available.
- `ManualSortDialog` stages the current order with Move up/Move down, Finish and Cancel. Controller guards reject stale/locked/busy results; Cancel and no-op Finish preserve revision.
- Result context configures the existing playback strip from `prepareResultPlayback`: Simulate/Pause, Stop, speed selector, 0–100 seek and result-only ordinal status. Stop retains the ordinal position; the machine-path AnimationController is untouched.

## Verification

- Binary: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r24.exe`
- SHA256: `97edbc7f4c31147de853a01a8e9d5737ee88225196649487d9da9bbb36b42686`
- Full CTest: `debug_output/qt-part-bridge-r10/ctest-r24-final.log`, 218/218 passed.
- Viewed app-owned captures: `r24-sort-menu/client.png` + `resultSortMenu.png`, `r24-manual-sort/client.png` + `manualSortDialog.png`, and `r24-result-playback/client.png`; all children exited 0.
- Client 1366×768, DPR1. Font differences are ignored under the active fidelity rule; equivalent icons are allowed.

The reviewed captures preserve the B07 shell, Results table and B05 dialog/footer hierarchy. Native desktop QA remains `UNVERIFIED`; the captures are app-owned QWidget/OCCT evidence. Whole-workspace fixture matching remains `CONTEXT_MISMATCH`.
