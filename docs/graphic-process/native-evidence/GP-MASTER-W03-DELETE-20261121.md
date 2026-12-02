# GP master W03 — Delete placement

2026-11-21, Asia/Bangkok. **RECORDED_BOUNDED**; full GP-11 contracts and full GP survey remain PARTIAL.

## Sources and context

- MANUAL: TubeKit.pdf §2.3.11 physical/printed47, text read and full PNG opened in this continuation. Click a placed part's blank area, then the floating X. [Text](../behavior-survey/manual/TK-MANUAL-pdf-047.txt) / [image](../behavior-survey/manual/TK-MANUAL-pdf-047.png).
- OBSERVED: reused TubeKit PID23776, executable `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, main HWND8064638, rectangle[20,0,1384,726], visible/not minimized. Existing LaserTubeCam R51 PID22856 untouched. No GUI process launched or closed.
- F08 bounded qualification: A = own imported `gp12-clear-square-r0-20261120`, rectangular80×80/R0/t2/L200, eight holes/two ends. B = preexisting `gp08-square-array-r0-20261119`, untouched control. A demand2/checked; B demand1/unchecked. Only one scratch Result, two placements of A; no second Result created in W03. F08 cross-result sharing remains W24.
- Entry Auto nesting para had Part only, stock6000/count999, interval2mm, tail0, co-edge/rotation flags OFF. Confirm85→86 created Result1; displayed occupied length402, two placements, stock row Count1/Part number2/Remnant5598/Utilization6.700%.
- Native capture remains UNVERIFIED from W01; existing exact-app Pillow and native AX/key APIs used. Client rectangle/DPI/monitor not independently measured. No helper/security/product/approved changes, Save or Export.

## Native observations

Raw images/sidecars/receipts/AX: [run directory](../../../debug_output/gp-master-execution-20261121/). Frames85–99 were opened individually in this continuation;79–84 are prior preparation evidence, not new native trials here.

| Step | Evidence | Result |
|---|---|---|
| Resume dialog, Confirm | 85–86 | Scratch Result created with two placements; B1/1, A0/2 |
| Wireframe click | 87 | Selected contour7; no floating part toolbar. This pick was not a blank-surface trial |
| Rendering ON, blank pick | 88–90 | First placement blue, second stays teal; floating toolbar visible with X |
| Initial main-window X attempt | 90 sidecar action receipt | Guard refused BEFORE input: another window owns foreground/action point. No Delete happened |
| Fresh inventory/capture of exact floating window | 91 | `Form_ManualOperateNestPart`, HWND52954668, same PID/executable, rect[724,405,860,477];136×72 PNG inspected |
| X on that toolbar | 91→92 | Immediate removal; no confirmation modal. Part number2→1, A remaining0→1/demand2 retained, B1/1 retained. Displayed occupied length402→200; remnant5598→5800; utilization6.700%→3.333%. Remaining placement is shown at the start of the occupied tube; serials renumber to1–10 |
| Escape, activate main | 93–95 | Escape did not hide the floating toolbar. No geometry mutation |
| Ctrl+Z | 96 + settled96b AX | Restored two placements, A0/2, B1/1, remnant5598/utilization6.700%; log `Undo: Manually delete layout parts` |
| Ctrl+Y | 97 + settled97b AX | Removed one again; A1/2, B1/1, one placement,5800/3.333%; log `Redo: Manually delete layout parts` |
| Ctrl+Z | 98 | Restored two placements and original accounting again |
| Activate source A | 99 | SourceA still exists, header80×80/R0/t2/L200 and original8hole+2end labels. SourceB still present; Result1 retained with2placements |

Undo/Redo warning: main AX button captions stayed `UndoAdd from file`/`RedoAdd from file` during nest operations. Those captions did NOT identify the active nest history. A single Ctrl+Z was tested within known own scratch actions; native log and actual result establish that it undid placement removal. The first AX read after96/97 returned transient old accounting; settled96b/97b and the PNGs agree. Do not infer stable state from a single immediate AX read.

## Bounded contract and limits

- GP-11 removes one selected placement from the current Result, preserves source demand and the other placement in this tested two-copy nest, and makes the removed quantity available again. It is not source-part deletion.
- Deletion and its inverse are supported by the current nest's history: Delete → Undo → Redo → Undo verified. Pixel equality or unchanged native topology/process metadata is not claimed.
- No numeric form/parameters occurred in this command. Other contexts, repeated final-placement removal, multi-selection, another Result/source-sharing, process retention, persistence and cache remain in later packages.
- Result geometry/count/length/accounting were visible after each step. Internal placement identity and exact numeric relocation of the surviving copy were not measured; apparent reindex/repack is not an algorithm claim.

## Retained boundary

Frame99: sourceA current, Rendering ON, Path starting/Serial ON, A checked/demand2/remaining0; B unchecked1/1. Scratch Result1 has2placements. The deletion is undone; no own deletion remains applied. Own ImportA, demand edit and nesting context remain. Nest/global history differ: never use stale `UndoAdd from file` captions as permission to probe history, and never Undo into preexisting Manual microjoint. Continue W04 on sourceA with a fresh observation.
