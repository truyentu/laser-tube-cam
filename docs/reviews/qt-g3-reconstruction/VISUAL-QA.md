# R43 — bounded visual evidence

Inspected 2026-11-14, final binary/hash in [EVIDENCE](EVIDENCE.json).
Method: app-owned QWidget grab + actual OCCT framebuffer, client1366×768/DPR1.
No schematic replacement, image rescaling or masked controls.

## Selected authority and context

Registry still selects B07-R01-P1 for Main/Integrated workflow and SL-R02-P1 for
Layers. This continuation changes source reconstruction and source rendering;
it introduces no shell/dialog layout delta. The inherited G0 File engineering
delta remains described in [R42 UI map](../qt-r5-persistence/UI-MAP.md).

Opened exact `TK-MAIN-001/B07-R01-P1/screens/part-context.png` and
`TK-FLOW-007/B07-R01-P1/screens/nested.png` and both comparison sheets:

- [Source comparison](../../../debug_output/g3-r43-binary-a01/source-comparison.png)
- [Result comparison](../../../debug_output/g3-r43-binary-a01/result-comparison.png)

| Region | Observed final R43 | Finding |
| --- | --- | --- |
| Ribbon | View, Part correction, Graphic process, Nest, Sort, Process, File, Help groups and action placement retained | No missing control/layout regression identified in this scope; enabled states depend on real source/result capability |
| Panels | Library left, viewport center, narrow layer strip right, Results/Log below, playback along viewport bottom | Hierarchy retained; six-source Library and Current context scroll where the one-source reference does not |
| Results | Name, Repeats, Parts/stock, Stock, Remnant, Utilization, Lock columns; checks and locks retained | Seven rows vs two reference rows; horizontal/vertical scrolling visible, no full-state match claimed |
| Source geometry | Embedded STEP body with recognized hole contours; Square60/Rectangle60×40 end outlines; parametric through-hole body with ends1/2 and holes3/4; transformed/tiled DXF contours1/2 | Actual OCCT source rendering inspected. Numeric/frame/recipe correctness is separately verified by tests. Some lower end geometry reaches the playback overlay; this is not evidence of complete all-angle viewport visibility |
| Fresh result | Profile-body layout, stock200, repeats3, retained order and accounting | Real length-Nest result; not collision/toolpath simulation |
| Stale result | Demand4, Stale rows, blank result preview with rebuild notice, disabled playback | Visual state verified; export-disabled property verified in layout receipt, offscreen context button not visually claimed |
| Unsupported Open | Open project dialog, path input, readable reconstruction error, Open/Cancel footer | Expected rejection visible; empty live project retained. Populated-live preservation has controller test evidence |
| Font/icons | Font raster/weight differs; equivalent icons retained | ACCEPTED_COSMETIC per user policy; no font iteration |

**Whole-state verdict: CONTEXT_MISMATCH**, because B07 is a one-Circle schematic
fixture with different names/geometry/demand/stock/results/selection, while this
is six actual reconstructed sources. Regional inspection does not close that gate.
No claim of native TubeKit parity or new UI approval.

## Images actually opened

All originals under `debug_output/qt-workspace-r02/`:

| Attempt | Actual images inspected |
| --- | --- |
| g3-r43-save-a01 / g3-r43-open-a01 | client.png, fresh result before/after process restart |
| g3-r43-stale-save-a01 / g3-r43-stale-open-a01 | client.png, real demand edit and retained stale after restart |
| g3-r43-part3-a01 | client.png, embedded hollow STEP with holes |
| g3-r43-part4-a01 / g3-r43-part5-a01 | client.png, Square and Rectangle |
| g3-r43-part6-a01 | client.png, parametric body/ends/through-hole contours |
| g3-r43-part2-a01 | client.png, DXF rotated/scaled/tiled and round seam |
| g3-r43-reject-a01 | client.png and openSnapshotDialog.png, expected unsupported seam error |

Total11 actual originals,2 selected references and2 comparison sheets.
Raw standalone framebuffer files were not separately inspected; composited actual
client images were. CUA/GDI interactive File smoke was not repeated. Native frame,
desktop occlusion/minimized/other-DPI cases remain unverified in this run.
