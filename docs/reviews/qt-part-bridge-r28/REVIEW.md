# R28 — visual audit, superseded implementation candidate

R28 builds successfully and passes 230/230 CTest (`ctest-r28-verified2.log`).
Exact executable SHA256: `4ff39294ac5e6f5c30d4d08a9182d9d7858429cecc053ea401f7a7a071e6f489`.
Nine actual app-owned PNGs under `debug_output/qt-workspace-r02/r28-final-*`
were opened beside selected B04; every capture child exited 0. The word `final`
in those attempt names records the attempted candidate, not visual acceptance.

Visual result: **FAIL / correction required**. Header/footer QSS borders inherit
into child controls; persistent stock editors show duplicate underlying cell
text; the Library caps visible cards at two instead of three. It also reports
zero unplaced demand regardless of results and formats Rectangle as a diameter.
Placement buttons are created hidden when the strip refreshes on an already
visible parent; layout.json confirms `placement-1 visible:false`. The three-action
dialog is visible but cannot establish acceptance of the missing live strip.

These findings are being corrected in **R29**, preserving R28 executable and raw
evidence. See `../qt-part-bridge-r29/REVIEW.md` when available. No native desktop
interaction was performed on R28. Full workspace remains CONTEXT_MISMATCH;
unsupported geometric options are capability-disabled. Fonts are accepted
cosmetic differences under the current user rule; these findings are controls,
state and layout defects. Approved packages remain unchanged.

Build incident: an overlapping incremental build was started before an earlier
deployment command had completed. Both attempts failed during low-disk pressure;
they are not passing build evidence. The verified build then ran sequentially
and exited 0. A first CTest was interrupted by disk exhaustion; only the second
230/230 run is accepted. Lossless NTFS compression was attempted under project
build/SDK directories; no files were deleted or moved. Logs remain under
`debug_output/qt-part-bridge-r10/r28-*`.
