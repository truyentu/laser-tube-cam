# R50 A13 ? Manual Merge Qt implementation

2026-11-15. MM-R02-P2 (20 states, MM-01?06) is APPROVED/FROZEN. Candidate A13 is the final binary used for this verification pass.

## Verification

- All-target Windows CAM Debug build completed with exit code 0 (`debug_output/manual-merge-r50-build-a13.log`).
- Serial CTest: **726/726 passed** (`debug_output/manual-merge-r50-ctest-a13.log`). Focused `MergeUi.*`: **12/12 passed**, with a prior three-repetition run also passing 36/36.
- App-owned 1366?768/DPR1 capture matrix contains all 20 approved states. Contact sheets and representative full PNGs were opened. Shell, controls, state transitions and workflow are reviewed in `comparisons-r50-a06/PAIRS.json`.
- Authorized GDI desktop fallback on the same A13 binary verified Nest?Manual Merge, range selection, real producer commit, Pseudo/Advanced consumers, Undo/Redo and grouped Export rejection. The final receipt records one Result-owned group and two Pseudo refs.

## Findings and limits

The Export correction is present: current grouped Result shows an inline warning, keeps the project unchanged, and writes no file. File Export keeps its existing scope selector/dialog for other Results. This is recorded as an integration delta until user implementation acceptance.

The actual Qt fixture is OCCT/controller data while the approved package uses a schematic SVG scene, so full-scene raster parity is `CONTEXT_MISMATCH`; controls and workflow were checked separately. Font family/weight/raster and equivalent icons are `ACCEPTED_COSMETIC` under the user decision. Native Computer Use initialization returned OS error 3, so the authorized GDI fallback was used.

Auto Merge, optional layer override, arbitrary CAD/OEM parity, full-workspace/native/Machine/hardware acceptance and user implementation acceptance remain open. Part correction stays deferred.
