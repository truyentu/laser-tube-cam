# GP master W12 — Square branches

2026-11-21. **SEGMENT_AND_CHAMFER_DISCRIMINATED / DEVIATION_SURFACE_OPEN**.
Full GP-08 PARTIAL. No product/helper/approved changes; Qt capability unchanged.

## Sources and fixtures

Manual physical/printed45–46: text and full PNGs opened in this return. Manual45
excludes chamfered rectangles;46 describes distance from a common flycut line.
Raw evidence [index](../../../debug_output/gp-master-w12-20261121/evidence-index-078.json):
78 app PNGs each opened; all sidecar hashes checked. Pixel comparisons are display
facts, not native metadata or algorithm evidence. This is offline evidence QA,
not a product test suite.

Existing sharp eight-hole fixture is [F03](../fixtures/GP-08-two-faces-and-square-r0.md).
New diagnostic F09 definitions: [Tcl r2](../../../debug_output/gp-master-w12-20261121/create-diagnostic-fixtures-r2.tcl),
[runner](../../../debug_output/gp-master-w12-20261121/run-diagnostic-fixtures-r2.cmd),
[actual log](../../../debug_output/gp-master-w12-20261121/fixture-log-r2.txt).
Four checkshape valid/four STEP outputs, files/hash/bytes in index. Source units mm,
outerX/Y±40, inner±38, long axisZ0…200; TubeKit native frame separately measured.
Initial Tcl-procedure attempt produced no files/null shapes; retained r1/log.
Top-level shape commands following installed OCCT samples succeeded. Inherited
Tk `tcl_findLibrary` warning remains in log; no claim of a warning-free runtime.

| New fixture | Geometry | Native qualification |
|---|---|---|
| square-offset2 | Two12×20 sharp holes, centers(-20,+40,60),(-18,+40,120); lateral offset2 | 018 Auto misrecognizes Flat steel;019 explicitZ→80×80/R0,020 maint2/L200/two holes |
| square-chamfer2 | Two12×20 octagonal holes atx−20/z60,120; four2×2 corner chamfers per hole | 054 explicitZ;055 main80×80/R0/t2/L200/two holes;057 native hole selection |
| square-twofaces | Four12×20 atx20/+Y and four at+X/y20, z40/80/120/160 | 065 explicitZ;066–068 main80×80/R0/t2/L200/eight holes |
| arc-seam-stagger | EightØ12 near adjacent-face corner: +Y/x32/z50,90,130,170; +X/y32/z30,70,110,150 | STEP valid/hash only here; native NOT_RUN at this milestone |

## Observed behavior

All Square trials use X direction and SurfaceOFF unless stated. Ends excluded by
Select all hole; part checkboxes OFF; preexisting scratch Result1/two placements
untouched.

| Subcase | Before / action / after | Result |
|---|---|---|
| Segment60 | 006 eight sharp holes;012 Deviation1/SegmentON60;013 result | Two groups4+4, each16 sublabels; end10→4.014 one Undo restores8 separate holes. Prior OFF/X core is existing evidence. Exact anchor/boundary remains OPEN. |
| Offset metrology | 023 Measure;024 native(-26,70,-40);025 native(-24,130,-40) | Native ΔX2/ΔY60/ΔZ0, interval60.0333mm. Bottom-view menu logs Top view. These are corner snaps, not a pixel conversion. |
| Deviation1.999 | 032 form;033 result;034 Undo | Both holes become group2/eight sublabels; end4→3. |
| Deviation2 | 037 form;038 result;039 Undo | Same group and apparent slanted connectors. |
| Deviation2.001 | 042 form;043 result;044 Undo | Same output. |
| Deviation0.1 | 047 form;048 result;049 Undo | Same output despite native lateral offset2. |
| Chamfer | 057 two selected holes;059 Deviation0.1/SegmentOFF/SurfaceOFF;060 Confirm | `Square hole fly-cutting requirements not satisfied`, `Cancel`; two separate holes/ends retained.061 next Undo removes only own Import: no extra Flycut history entry observed in this context. |
| Surface OFF | 068 eight holes;070 Deviation0.1/SegmentOFF/SurfaceOFF;071 result | Two groups, each16 sublabels, end10→4;072 Undo restores8. |
| Surface ON | Same baseline;075 only SurfaceON;076 result | Same two groups/route display;077 Undo restores8. |

Index comparisons:033 vs038/043/048 and071 vs076 use full viewport excluding
logs/shell; preserve exact changed-pixel counts. Input2 is **not** established as
the effective Deviation threshold: the manual compares a segment to a common
line, not necessarily the measured displacement of two holes. No `<`/`<=`,
midline model, tolerance formula or disabled-control claim follows from this pair.
A third near-collinear target with a qualified common-line reference is needed.
Surface meaning remains OPEN; current two-face pair alone is inconclusive.

## Ledger, tools and boundary

Seven successful Flycut edits/seven verified individual Undos:014/034/039/044/
049/072/077. Three new imports removed once each:050/061/078. Chamfer no-match
was not blindly Undone. Last078 returns existing original square array, eight
separate holes/end10, no modal/Measure/selection. Do not Undo older W11 import or
Draw edits for cleanup. Last Square form memory: X/Deviation0.1/SegmentOFF60/
SurfaceON; Undo does not restore parameters. Original Square entry wasY/1/OFF200/
SurfaceOFF; parameter restoration remains pending/explicit, not silently claimed.

Native AX leaf188 failed before setting Segment; fresh AX stable parent14 worked.
Five numeric values successfully set/captured:60,1.999,2,2.001,0.1. No retry of
Confirm or uncertain input. Native screenshot UNVERIFIED after bounded recovery;
existing exact-app guarded Pillow and native AX used. Main PID23776/HWND8064638,
current screen bounds[-8,-8,1374,736],1382×744; client/DPI/monitor unverified.
R51PID22856 untouched. One offline DRAW console created/exited normally; no GUI
launch/close, Save/Export, machine activity, product build/tests or algorithm work.

## Remaining / next

W12 has native evidence for all four requested branch families but remains
IN_PROGRESS: Deviation metric/transition, exact Segment bins and Surface
discriminator unresolved. Proceed with W11 near-corner staggered Arc fixture,
then independent W13; retain these behavior gates for a motivated return pass.
