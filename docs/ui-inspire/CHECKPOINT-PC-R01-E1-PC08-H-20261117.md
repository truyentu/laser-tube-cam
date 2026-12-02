# PC-08 recognized H/I profile — successful branch

Updated: 2026-11-17, Asia/Bangkok.

## Result

Native TubeKit Draw part uses the label **H steel** for the profile corresponding
to the manual's I-steel list. Default H steel (W100/H100/R5/d1=8/d2=8) was
applied, confirmed into the main app, and its selected near end was processed by
Curve tool → Break up the curve. The near end became four independently
selectable paths; the untouched far path was renumbered 2→5. Break is an
immediate command with no parameter form. One Undo restored the original H end
path; a second removed the scratch H part and restored the original Circle Result.

Evidence: [native sequence](../part-correction/native-evidence/PC-08-break-curve-h-steel-20261117.md),
raw captures `debug_output/part-correction-pc08-i-r01/04`–`20`.

## Boundaries

Manual pages 57 and 14 text/full images were opened. Exact H/I taxonomy,
junction geometry, endpoint policy, metadata/process/CAM and persistence remain
OPEN. Native screenshot transport timed out; exact-app fallback PNGs were
inspected, so native Computer Use screenshot parity is UNVERIFIED. No production
source/build/test or LaserTubeCam QA ran; algorithms/producers remain deferred.

## Final app state

TubeKit.exe PID19852/HWND134390 remains open on the original Circle Result with
no modal or active edit. Existing LaserTubeCam R51 remains open and untouched.

## Next

Continue the ordered E1 behavior matrix with the next function/remaining branch;
do not bind a Break producer until the H/I taxonomy and junction/metadata rules
are measured. Fresh inventory/capture is required before any new input.

