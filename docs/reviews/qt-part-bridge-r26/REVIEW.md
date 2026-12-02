# R26 — final bounded manual stock / placement review candidate

R26 is the final binary for this continuation slice. It contains the R25
manual stock/placement UI and the corrected diagnostic interaction check, which
now reflects the bounded Nest producer instead of requiring Nest to be disabled.

## Verification

- Binary: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r26.exe`
- SHA256: `ae8b0b7545eeec4f0002da871aab5806318e902967ad7314db05cf21b8cd3edf`
- Full CTest: `debug_output/qt-part-bridge-r10/ctest-r26-final.log`, **219/219 passed**.
- Shell checker: `tools/check-qt-workspace.mjs` passed for both R26 capture directories.
- Viewed app-owned captures at client 1366×768/DPR1:
  - `debug_output/qt-workspace-r02/r26-manual-stock/client.png`
  - `debug_output/qt-workspace-r02/r26-manual-stock/manualStockDialog.png`
  - `debug_output/qt-workspace-r02/r26-manual-place/client.png`
  All capture children exited 0 and no R26 process remains.

Manual stock keeps the B04-shaped staged Confirm/Cancel flow. Result context
shows Export current result and Sort current without clipping, with Place part
on a second row. Native Computer Use remains **UNVERIFIED**; the shared
schematic fixture is implementation evidence and full workspace parity remains
`CONTEXT_MISMATCH`. Fonts are ignored under the active UI fidelity rule.
