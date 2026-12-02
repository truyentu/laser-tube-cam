# R25 — manual stock / placement UI continuation

R25 continues the bounded B04 Nest slice on the selected B07 shell. It adds the
producer-owned Manual stock dialog and a result-context Place part action while
keeping placement separate from Auto Nest and preserving requested demand.

## Implementation

- `ManualStockDialog` stages stock length, spacing and reserved tail, then appends
  one empty result only after Confirm. Cancel and invalid input leave the project
  unchanged.
- Result context exposes `Place part` for one checked source part. The controller
  enforces fresh/unlocked result state, source identity, remaining demand and
  capacity before attaching a placement.
- The result context buttons now use two rows so the existing Export current
  result and Sort current labels remain readable after Place part was added.

## Verification

- Binary: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r25.exe`
- SHA256: `70bdc3e144637ddfce8efa8bd16733d5be5db36c35f9adb2a85a5cef2a9d784c`
- Full CTest: `debug_output/qt-part-bridge-r10/ctest-r25-final.log`, **219/219 passed**.
- Focused regression: `LayerUi.ResultContextHasPlacementOrderAndNoSourceSelectionOrBindings`
  passed after the button-row layout fix; the pre-fix assertion caught clipped/overlapping
  placement controls.
- Viewed app-owned captures at client 1366×768/DPR1:
  - `debug_output/qt-workspace-r02/r25-manual-stock/client.png`
  - `debug_output/qt-workspace-r02/r25-manual-stock/manualStockDialog.png`
  - `debug_output/qt-workspace-r02/r25-manual-place/client.png`
  All capture children exited 0 and no `laser-tube-cam-ui-r25` process remains.

The captures use the shared R02 schematic review fixture and actual Qt widgets;
they are implementation evidence, not a new approval package. Fonts remain
outside acceptance and equivalent icons are allowed by the active fidelity rule.
Native desktop Computer Use remains **UNVERIFIED**; full fixture parity remains
`CONTEXT_MISMATCH`. Per-section stock policy, placement move/remove, geometric
Nest, Y/face Sort, full engine capability, disk LTCP/G0 and full V1 remain open.
