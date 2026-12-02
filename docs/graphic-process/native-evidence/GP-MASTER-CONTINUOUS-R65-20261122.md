# GP master continuous R65 — Grid first, Microjoint second, Clear cutoff

22-Nov-2026. **RECORDED_BOUNDED / W22/W27; full survey PARTIAL; Qt UNCHANGED.**
Raw: `debug_output/gp-master-continuous-r65-20261122/`. Native PNG001–005,
007–014,016–019 opened;015 is an explicitly derived inspection strip.
Manual physical39–40 text and full PNG reopened, printed39–40. Manual explains
Microjoint and Clear but does not specify this process-order interaction.

## Context and trial

Responsive agent-created PID18940/main16779300; same own R59 EEDF import,
80×80/R0/t2/L200. Flat hole3 separate from corner2, imported bridgedD4 and ends;
Results empty, checksOFF. One own import/process0 at entry. Current face-on
projection inherited R64 (native log Bottom view; menu-name discrepancy retained).
Native screenshot UNVERIFIED inherited; authorized scoped Pillow/input and
native AX used. Client/DPI/monitor remain UNVERIFIED.

| Step | Observed result / evidence |
|---|---|
| Select flat3, Grid |003–005: Offset3mm/X1/Y0 Confirm creates cyan line and moves marker3 to lower edge. |
| Manual Microjoint |006 input reached a differently named modal; after-capture expected title was wrong. No click replay. Fresh inventory/capture007 identifies **Set microjoint size**,2mm, Auto modify start point OFF; AX agrees. |
| Confirm then one boundary pick |008–010: pick right boundary above its midpoint, away from cyan; red local mark appears. Esc exits tool; log Cancel microjoint refers to exit, not rollback. Cyan remains. |
| Select same3 → Clear cutoff |011–014: cyan disappears; right boundary has a short visible interruption at the Microjoint pick. Marker3 returns to right-midpoint. Unselected controls retained in this projection. |
| Undo Clear |017 actual log Undo: Clear cutoff; cyan and lower marker return, right-boundary interruption remains without active red pick highlight. |
| Undo Microjoint |018 actual log Undo: Manual microjoint; interruption closes, cyan remains. This independently qualifies a retained Microjoint unit, rather than inferring success from tool-entry log. |
| Undo Grid |019 actual log Undo: Grid; cyan removed, marker3 right-midpoint; next toolbar Undo Add from file, deliberately not executed. |

**OBSERVED:** in this Grid-first/manual-Microjoint-second case Clear cutoff
removes Grid while preserving Microjoint. Three independent Undo units are
verified in the actual log and visible state transitions. Raster gaps are not
native measurements of2mm or proof of internal recipe topology.015 enlarges
unaltered source crops for inspection; it is not another native frame/metric.

## Boundary and limitation

019: no modal/selection/cyan/gap; own process/text depth0, own import1 retained.
No launches/closes/Save/Export/product/helper/algorithm/approved/security changes
or product tests. Keep PID18940 for next continuous case. PID30412 force-close
permission consumedR60; never applies to18940.

**Direction/marker restoration discrepancy retained:** entry002 flat3 arrow is
on left edge pointing upward; after Undo Microjoint018 and final019 it is on top
edge pointing right. Corner2/end controls appear unchanged. Therefore do not
claim pixel-identical restoration of flat3 direction/start merely because all
own process units were undone. Exact cause and native direction/start semantics
need a separate discriminator; no extra Undo beyond known import boundary.

Next qualified W22 case: Microjoint with contour Reverse; test marker/direction,
gap retention and individual Undo, using final019 as a new observed baseline.
See [queue](../behavior-survey/MASTER-QUEUE.md) and [register](../behavior-survey/COVERAGE-REGISTER.md).
