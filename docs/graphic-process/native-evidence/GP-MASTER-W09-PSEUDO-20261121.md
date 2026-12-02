# GP master W09 — Microjoint Pseudo filter

2026-11-21, Asia/Bangkok. **RECORDED_BOUNDED_FILTER / GEOMETRY_HISTORY_OPEN**.
Native survey only; no product/helper/algorithm/approved changes.

## Qualification and paired result

Existing TubeKit PID23776, exact `C:/RayToolSoftWare/TubeKit/TubeKit.exe`,
main HWND8064638, rect[20,0,1384,726], Pillow screen PNG1364x726.
Scratch Result1: two placements of sourceA `gp12-clear-square-r0-20261120`,
80x80/R0/t2/L200, eight rectangular holes per placement, nest length402.
All source/result checkboxes OFF. Result stock6000/remnant5598/utilization6.700%.

Raw evidence: `debug_output/gp-master-w09-20261121/`.
005 Auto merge native description explicitly says middle cutting lines become
pseudo cutting lines. Before Confirm008, automatic micro connection and layer
change were disabled (006/007); no dedicated Microjoint was requested by Merge.
009 Select menu →010 **Select pseudo-cutting line** selects the middle10/11
pair, with other holes and outer ends unselected. This qualifies the target by
native producer plus native semantic selector, rather than color alone.

012 Selected graphic/All size/min0/max999/Count4/width2/auto-startON,
Cutoff+SurfaceON/PseudoOFF →013 log `Batch set microjoint`,
`Set microjoint count: 0`, `Cancel`.
015/016 same form with **only Pseudo changed ON** →017 log
`Batch set microjoint`, without zero-count/Cancel. Do not interpret the
filename `016-pseudo-on-all` as All graphics: the image shows Selected graphic.

Resume018 is byte-identical to017: the earlier Apply was not repeated.
019 Undo →020 Redo →023 final Undo each logs `Batch set microjoint` history.
022 actual native log says **Bottom view**, although Top view menu entry was
chosen.023/024 settled state after final Undo retains middle dotted geometry;
hole labels/markers temporarily disappear.025 Undo **Auto merge part** restores
the hole labels/markers but still displays middle dotted lines. Next Undo tooltip
is Draw part; **do not Undo further**. Neither dotted rendering nor success log
proves actual microjoint gap count/width or successful pseudo metadata rollback.
Keep the visible history discrepancy OPEN under W27/W28.

## Evidence limits

MANUAL: physical/printed41 full image opened this continuation. It shows
Cutoff/Pseudo/Surface filters and Count/Interval/auto-start controls; extracted
text contains page label only. No formula for Pseudo geometry is supplied there.
Native main AX works but its log is stale/truncated; fresh PNG logs are authority.
Native capture remains prior UNVERIFIED/not retried; existing authorized guarded
Pillow route used. Client mapping, monitor and DPI not independently measured.

This continuation opened005/008/010/012/016/017 and018–025 plus the derived
018/019 middle crop. Earlier receipt attestations remain inherited evidence.
018→019 middle ROI(740,280,890,455) has35 changed RGB pixels; no mm inference.
Two source end contours overlap closely in this projection; dotting is not a
measured gap. Filter acceptance is bounded; geometry, exact processed cardinality,
Cutoff/Pseudo union semantics and other scopes remain OPEN.

## Ledger / boundary

Own Auto merge1 and successful Batch1: Batch Undo/Redo/finalUndo, then MergeUndo.
OFF trial canceled and did not create a history entry. No further Undo allowed
for cleanup; prior DrawAngle/DrawU/import/nest edits retained. Last025 Result1,
Bottom view, no modal/Measure/selection; middle dotted display still present.
Parameters remember Count4/width2/autoON/PseudoON; original settings not restored.
TubeKit23776 retained for next authorized survey; R51PID22856 untouched.
No GUI process launched/closed, Save/Export/Delete or product build/tests.
Qt capability unchanged. Next eligible package W10: Arc start-distance/threshold.
