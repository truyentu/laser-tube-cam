# R22 — result-owned stock, Results adapter and lock workflow

R22 is the next implementation revision inherited from B07/R02. It adds producer-owned optional stock accounting to each `LayerResult`, makes the Results table read the authoritative `LayerProject.results`, and adds guarded lock/unlock. Export summary, context header and diagnostic captures read the same record.

## Evidence

- Binary: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r22.exe`
- SHA256: `cd9a64523260b9beea7234fe5e929487e6b5f5373aa074a972d88edbb9a3e1fa`
- CTest: `debug_output/qt-part-bridge-r10/ctest-r22.log`, 216/216 passed.
- App-owned receipt: `debug_output/qt-part-bridge-r10/R22-RECEIPT.json`.
- Actual captures viewed: `debug_output/qt-workspace-r02/r22-export-preview/client.png`, `r22-sort-menu/client.png` and `resultSortMenu.png`, `r22-lock-toggle/client.png`.

## Findings

The export preview keeps the B06/B07 staged dialog hierarchy and footer while showing result-owned stock, repeats, spacing, reserved tail, used span and remnant. The Results table displays the same stock record and preserves checked IDs when rows are inserted or refreshed. The lock checkbox emits the stable result ID; a no-op does not revise the project, and unlocking a stale result does not alter its source, order or stale reasons.

Sort remains a capability-gated menu with Y, face and manual entries disabled until the geometry/placement identity bridge exists. This is an intentional truthful disabled state, not a claim that the legacy lexical order is geometric sorting.

The whole workspace remains `CONTEXT_MISMATCH` against the frozen B06 target because the diagnostic fixture contains three results and a different producer capability set. Native desktop QA remains `UNVERIFIED` after the Computer Use launch denial; app-owned QWidget/OCCT captures are the evidence for this revision.
