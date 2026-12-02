# GP master W04 — Batch starting point, first batch

2026-11-21, Asia/Bangkok. **IN_PROGRESS / BOUNDED_FINDINGS_RECORDED**. W04 is not complete.

## Sources/context

MANUAL: §2.3.1, physical/printed34, [text](../behavior-survey/manual/TK-MANUAL-pdf-034.txt) read and [full PNG](../behavior-survey/manual/TK-MANUAL-pdf-034.png) opened. Near is toward native Y=0; Far is away. Manual does not explain the full native priority/avoidance form.

OBSERVED: same TubeKit PID23776/main HWND8064638/executable as [W03](GP-MASTER-W03-DELETE-20261121.md). SourceA `gp12-clear-square-r0-20261120`,80×80/R0/t2/L200/eight12×20holes; actual existing Top view/native bottom face Z−40. PartB remains present1/1. Scratch Result1 retained withtwo placements ofA. Checks OFF for both sources from103. No Save/Export/product/helper/algorithm/approved changes; Qt capability unchanged.

Raw [frames100–176, AX, receipts](../../../debug_output/gp-master-execution-20261121/), all77 PNGs individually opened. Native screenshot remains W01 UNVERIFIED; authorized scoped Pillow plus native AX worked. Client mapping/DPI/monitor unverified. Manual screenshot/native build correspondence UNKNOWN.

## Actual form

Starting point arrow → `Batch set toolpath starting` → dialog **Batch set starting point**. Initial106: All graphics, accuracy0.1mm, both Modify cutoff line/Modify surface hole ON, cutoff Angle with Z-axis0°, all priority checks and avoidance checks OFF. These are session values, not factory defaults.

- Applied to: Selected graphic / All graphics.
- Same accuracy: mm field.
- Cutoff branch: Angle with Z-axis field OR Sort priority; Near/Far/Long side midpoint with up/down order; Corner avoidance/Avoid vertices (disabled while angle mode).
- Surface-hole branch: Sort priority; Near/Far/Long side midpoint/Max Z coordinate with up/down order; Corner avoidance/Avoid vertices.
- Independent Modify cutoff line / Modify surface hole switches, Confirm/Cancel.

Opening106 succeeded, but after-capture was requested with the menu label as title and failed. Fresh inventory found the actual dialog title, then capture106 was inspected; no menu click replay. No native mutation in this navigation failure.

## Measured behavior on hole5

Selected graphic only; Modify cutoff OFF, Modify surface hole ON; Same accuracy0.1mm; Corner avoidance OFF. Hole5 native bounds in the measured face are X14…26/Y70…90/Z−40. Measurements below are native Measure picks coincident with visible white start markers, with exact coordinates in tooltip/log. No pixel-to-mm conversion or universal frame mapping.

| Recipe / input state | Actual outcome | Evidence |
|---|---|---|
| Near only / Avoid vertices OFF | Start at corner **(14,70,−40)mm** | form109, result110, Measure113/AX113; Undo115 restores prior midpoint |
| Far only / Avoid vertices OFF, same baseline | Start at opposite corner **(26,90,−40)mm** | form120/result121/Measure123/AX123; Undo125 |
| Long side midpoint only, already at long midpoint | Retained **(26,80,−40)mm**; no visible displacement | form130/result131/Measure133/AX133 |
| Near+Long checked, Near above Long | Retained original long midpoint in this trial | form143/result144; no separate coordinate read. This does not prove general ordering/interaction between these two criteria |
| Near+Far checked, Near above Far | Marker at same Near corner as110 | form148/result149; Undo150. Metric attributed by same-view marker locator, not a new coordinate measurement |
| Same two checks, Far raised above Near | Marker at same Far corner as121 | form154/result155; Undo156. Up button changes order and preserves both checked states |
| Near only + Avoid vertices ON | Start at short-edge midpoint **(20,70,−40)mm**, rather than corner(14,70,−40) | form160/result161/Measure163/AX163 |
| From that short midpoint → Long only / Avoid vertices OFF | Moved to long-edge midpoint **(26,80,−40)mm** | form170/result171/Measure173/AX173; Undo175 restores short midpoint, Undo176 restores original long midpoint |

Thus the Near/Far priority order changes the selected extreme in this bounded case. Avoid vertices moves Near's start from a vertex to the midpoint of the same near edge. Long chooses a midpoint of a20mm side rather than the12mm side in this fixture; tie-breaking between the two equally long sides remains OPEN. Long+Near interaction remains bounded/no-displacement evidence, not a recovered ranking algorithm.

Other7hole/twoend marker locations remain visually stable in the tested Selected scope. Exact topology, layers, process provenance and source-to-nest propagation were not inspected here. Result accounting stays two placements/A0of2/B1of1; this alone is not freshness/parity evidence.

## History and no-op distinction

Eight Confirm actions: Near, Far, Long on existing midpoint, Near+Long, Near+Far, Far+Near, Near+Avoid, then displaced Long. Six had visible target displacement and each was undone; two retained the original midpoint. All six actual source edits are undone at176.

Important observed side effect135: after the first Long no-displacement trial, one Undo logged **Undo: Auto nest** and removed the own scratch Result. It did not undo Long. Redo136 logged **Redo: Auto nest** and restored that Result/two placements/accounting. No preexisting user edit was undone. The already-correct Long trial did not append a new history entry in this tested context; do not automatically Undo every accepted Confirm. Near+Long144 also had no visible displacement, but its separate history behavior was not directly probed.

After136 a double-click on the thumbnail137 did not activate sourceA; fresh settled138 confirmed nest context. Double-click on source name139 activated sourceA and opened name editing without changing text; canvas pick140 closed the editor. No rename was submitted. History captions can be stale (W03) and redo labels may refer to prior undone operations; log + actual after-state govern conclusions.

## Remaining W04 work

- Same accuracy semantics: controlled near-ties and meaningful precision boundary;0.1mm was held fixed here.
- Cutoff Angle with Z-axis and cutoff priority mode: end contour, qualify native frame and vary angle0/90 with an actual start measurement.
- Max Z coordinate: a contour with unequal native Z; this flat face cannot distinguish it.
- Corner avoidance: qualified corner-crossing/R-corner fixture; do not equate it with Avoid vertices.
- Long+Near order/tie handling beyond the recorded no-displacement case, and selected/unselected metrics if needed by closure gates.

These are OPEN, not unsupported or engineering-deferred. Next concrete case: clean sourceA end contour → cutoff-only Selected/Angle0 versus90; then discriminating MaxZ/corner/accuracy fixtures. W05 and later packages remain in the master queue.

## Boundary176

No modal/measurement mode/contour selection; sourceA current, Rendering OFF/Path starting ON/Serial ON, both part checks OFF. A demand2/remaining0; B1/1; Result1 two placements, remnant5598/utilization6.700%. Form session memory: Selected, accuracy0.1, cutoffOFF/angle0, holeON, Long checked only, order Far/Near/Long/MaxZ, both hole avoidance flagsOFF. Form controls were not restored to entry106; memory differs from data rollback.

No own W04 geometry edit applied; own ImportA/demand2/Auto nest retained for later survey. Current source Undo is own Auto nest; next after that own ImportA, then preexisting Manual microjoint — DO NOT RUN. Redo has undone Batch operations; do not Redo as cleanup. Reobserve before any input. Existing TubeKit kept for continued survey; existing LaserTubeCam untouched; no GUI process created/closed.
