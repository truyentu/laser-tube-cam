# GP master W08 — end Microjoint history

2026-11-21, Asia/Bangkok. **RECORDED_BOUNDED / MARKER_ROLLBACK_DISCREPANCY_REPRODUCED**.
[Queue](../behavior-survey/MASTER-QUEUE.md). No product/helper/algorithm change.

## Qualified context

Existing TubeKitPID23776, exact executable `C:/RayToolSoftWare/TubeKit/TubeKit.exe`.
F01/sourceA `gp12-clear-square-r0-20261120`,80x80/R0/t2/L200/eight12x20holes.
Full view002/005; end10 only selected006; opposite end1/eight holes control.
All source/Result checksOFF; Result1 retains2placements/remnant5598/6.700%.
Count4/width2/autoON/Selected graphic/All size/min0/max999/Cutoff+SurfaceON/PseudoOFF
verified008. Reuses W07/manual41 source; no new manual page read for W08.

## Apply → Undo → Redo → Undo

Raw `debug_output/gp-master-w08-20261121/`; all19 native PNGs opened.

| State | Observed target | Evidence |
|---|---|---|
| Baseline | Continuous end10, white start at apparent edge midpoint |002/005; native Measure004 logs(0,200,40),U0° |
| Apply | Three visible gaps across end10 edges, shifted start+label |009/010;012 snap near marker still returns(0,200,40), not independently resolved shifted endpoint |
| Undo | Gaps removed, marker+label stay shifted |014/017;016 same native snap(0,200,40) |
| Redo | Gaps restored to applied geometry, shifted marker retained |018 + actual log `Redo: Batch set microjoint` |
| Final Undo | Continuous end10, same shifted marker as firstUndo |019 + actual log `Undo: Batch set microjoint` |

No batch/form/reset between history actions; Measure is read-only and canceled
before each history action. One own Batch edit, firstUndo/Redo/finalUndo; no
earlier edit undone. Stale Undo/Redo tooltips are not authority: logs+geometry
identify actual operation. Redo **does** restore the visible gaps in this case.

Offline RGB comparisons in [QA](../../../debug_output/gp-master-w08-20261121/EVIDENCE-QA.json):
target ROI(910,150,1062,390),baseline005→apply010506pixels;005→Undo017465pixels
(includes shifted label/header overlap; not interpreted as geometry error).
Apply013→Redo0181pixel; firstUndo017→finalUndo0190pixels.
Opposite-end+holes ROI(580,340,980,590):005→0101pixel/005→0171pixel,
013→0180pixels/017→0190pixels. Raw residuals retained; no blanket metadata equality.
[Derived comparison](../../../debug_output/gp-master-w08-20261121/derived-end-history-r2.png)
opened; original frames remain authoritative. Native snap at geometric midpoint
does not quantify the shifted marker; no pixel-to-mm conversion.

Conclusion: earlier end marker rollback discrepancy **reproduced in a clean
independent F01 context**. Geometry gaps Undo/Redo correctly in this bounded
cycle, while marker display does not return exactly. Internal start metadata,
cause and any CAM implication remain OPEN under W27/W28; this is not a product fix.

## Boundary and verification

019 Full view/sourceA/no selection/modal/Measure, end10 gaps removed but marker
retains observed shift. Controls Count4/width2/autoON retained for next survey;
original W07 entryInterval10/Count5/width1 still not restored. No current W07/W08
Batch edit applied. Prior own DrawAngle/DrawU/imports/nest retained; **do not Undo
for cleanup**. UserTubeKit23776 kept for next authorized package; R51PID22856
untouched; no GUI process launched/closed. No Save/Export/Delete/build/product tests.

Scoped Pillow receipts18/18 captured after input; no input errors this package.
Native main AX still has stale/truncated text; PNG native log used for fresh claims.
W07+W08 offline evidence checks366PASS/0fail: hashes/dimensions/identity/receipts,
not production tests. Qt capability unchanged. Next W09 pseudo qualification.
