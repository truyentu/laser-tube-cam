# T04 — R34 desktop receipt

R34 (`laser-tube-cam-ui-r34.exe`, SHA256 `92b5ccd2c5c03406ccae22c7ddda2941c5e411f7b0ca7e974408b797fa9ef89f`) was observed with the Pillow/GDI fallback bound to PID 1244. Every mutation used a fresh screen capture, one guarded click, and an inspected after-image. The final app remains open because T05 continues in the same session; TubeKit PID 19852 was not touched.

The live sequence confirmed Auto nest Confirm returns to the shell, the result checkbox can be checked while Current context remains source-only, selecting the Results row enters result-owned context, and Lock can be toggled and restored. Selecting the source row switches back to source context while the checked result remains intact. Display and View menus were opened and inspected: Display contains Serial number, Path starting and Coordinate axes; View contains all seven approved presets. The deferred Review scope notice was opened and inspected with its document-preserving body and OK/Cancel controls.

The inspected actual images are under `debug_output/qt-workflow-v1-20261113/t04-r34-desktop/`, including `29-after-auto-confirm.png`, `31-result-row.png`, `33-result-select.png`, `35-result-lock.png`, `37-source-switch.png`, and `39-after-unlock.png`, with JSON sidecars and guarded action receipts. The shell regions are regionally verified against the selected B07 target. Font rasterization and equivalent icon glyphs are recorded as `ACCEPTED_COSMETIC`.

The full schematic fixture is still `CONTEXT_MISMATCH`, and native Computer Use screenshots remain `UNVERIFIED` after the earlier timeout. This receipt does not claim geometric Nest/Solver, native parity, or engine acceptance.
