# R23 — bounded Auto Nest producer and B04 dialog

R23 continues the approved B07/R02 shell and implements the bounded Nest slice described by B04. It does not claim the OEM geometric solver, machine output or disk LTCP acceptance.

## Implementation

- `buildAutoNest` validates stock length, gap, reserved tail, scope and source contours before changing a copy of `LayerProject`.
- Unlocked results are replaced atomically; locked rows remain. A successful operation increments `contentRevision` once and marks the document dirty.
- `NestDialog` exposes All parts / Checked parts only, section stock length, spacing, reserved tail, Confirm and Cancel. Invalid tail keeps the dialog open and leaves results unchanged.

## Verification

- Binary: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r23.exe`
- SHA256: `506cf0a8cd2801e44d211a5a19fd81a52fa1f05c9df84964df2103bc4994d235`
- Full CTest: `debug_output/qt-part-bridge-r10/ctest-r23-final.log`, 217/217 passed.
- Viewed captures: `debug_output/qt-workspace-r02/r23-nest-dialog2/client.png` and `r23-nest-invalid2/client.png`; each capture child exited 0.
- Viewport: client 1366×768, DPR1; dialog bounds 820×524. Font differences are ignored per the active UI fidelity rule; equivalent icons remain allowed.

The dialog matches the B04 regional hierarchy: header, scope, section table, stock/availability columns, spacing/tail parameters and footer actions. The invalid capture shows the reserved-tail error while retaining the staged form. The fixture uses explicit transcribed names and lengths; it is not solver output. Native desktop QA remains `UNVERIFIED` and whole workspace comparison remains `CONTEXT_MISMATCH`.
