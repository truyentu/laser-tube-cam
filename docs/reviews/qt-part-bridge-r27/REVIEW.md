# R27 — final byte-pinned manual stock / placement candidate

R27 is a byte-pinned copy of the last tested R26 build. No source or binary
rebuild occurred after this copy; the executable hash below is the one used for
both captures.

## Verification

- Binary: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r27.exe`
- SHA256: `39b43cc1b8a2546131bf6630f3750df5a5dcd26a506507b56f9070a06ff42888`
- Full CTest from the source/build immediately before pinning: **219/219 passed**;
  log: `debug_output/qt-part-bridge-r10/ctest-r26-final.log`.
- Shell checker passed on fresh, non-overwriting copies of both R27 capture
  directories; the original evidence remains untouched.
- Viewed app-owned captures at client 1366×768/DPR1:
  - `debug_output/qt-workspace-r02/r27-manual-stock/client.png`
  - `debug_output/qt-workspace-r02/r27-manual-stock/manualStockDialog.png`
  - `debug_output/qt-workspace-r02/r27-manual-place/client.png`

Both capture children exited 0 and no diagnostic process remains. Native desktop
Computer Use is **UNVERIFIED**; the shared schematic fixture remains
implementation evidence and full workspace parity is `CONTEXT_MISMATCH`.
