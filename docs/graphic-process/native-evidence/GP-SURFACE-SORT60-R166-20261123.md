# GP R166 — Arc Surface ON with external Sort60

23-Nov-2026 Asia/Bangkok. **ASSESSED_WITH_RESIDUALS; research only; Qt UNCHANGED.**

## Observed result

R166 tests Arc SurfaceON with external Sort60, fixed accuracy0.001/Max200/Y/SegmentON60 and explicit raw SortY. It produces four groups of four in displayed order Bottom-low,Bottom-high,Right-low,Right-high; native2D membership/start markers/visible routes match stored ON100(R163) and OFF60/100(R165). Sort60 is read back after the producer. No external-length or Surface discriminator observed in this bounded case; no universal independence/internal algorithm inferred. No new Square trial, geometry fixture or coverage-row closure; three focus gates stay OPEN.

Current result [main026](../../../debug_output/gp-surface-sort60-r166-20261123/026-arc-ON60-result.png) and [native2D028](../../../debug_output/gp-surface-sort60-r166-20261123/028-ON60-unfold-fresh.png): group2 Bottom-low,3 Bottom-high,4 Right-low,5 Right-high; ends1/6. Right maps to unfolded U20/60, Bottom to U100/140 (native selector mapping inherited R163); low/high rows near40/80 and120/160. Physical slots identify membership; serials are displayed order, not immutable IDs or proven simulated/exported/machine execution order.

| Surface / external Sort | Displayed order2→5 | Evidence provenance |
| --- | --- | --- |
| ON /60 | Bottom-low → Bottom-high → Right-low → Right-high | New R166/[028](../../../debug_output/gp-surface-sort60-r166-20261123/028-ON60-unfold-fresh.png) |
| ON /100 | Same | Stored [R163/054](../../../debug_output/gp-membership-order-r163-20261123/054-arc-Y60-ON-unfold-fresh.png), reopened this run |
| OFF /60 | Same | Stored [R165/056](../../../debug_output/gp-sort-length-r165-20261123/056-external60-unfold.png), reopened this run |
| OFF /100 | Same | Inherited [R165 report](GP-SORT-LENGTH-R165-20261123.md), not rerun |

Start markers and visible within-group connectors in the reopened native2D images match the new result. This is visual comparison, not exact route metrology or screenshot byte identity. The current run adds only ON60; the table is a consolidation of stored trials, not a fresh simultaneous factorial test. No further ON100 control was run because the result did not differ from the stored case. Universal independence and current internal Sort/classifier invocation remain OPEN. Three focus IDs remain OPEN; fullGP PARTIAL.

## Source and controls

- Manual physical/printed72 [text](../../ui-reference/tubekit/B04-B06-manual/TK-MANUAL-pdf-072.txt) and [full image](../../ui-reference/tubekit/B04-B06-manual/TK-MANUAL-pdf-072.png) read/opened again. It describes same-face priority within fractional-length segments and S travel, not a current-build Flycut contract.
- Existing [two-face fixture](../fixtures/GP-08-two-faces-and-square-r0.md) reused: gp08-arc-two-faces-r0-20261119.step, rectangular80×80/R0/t2/L200,16 circles/two ends. Extension Z verified006, import observed008. No geometry generation.
- External100 baseline read012, native set_value60 observed [013](../../../debug_output/gp-surface-sort60-r166-20261123/013-sort60-before.png), Confirm014. Explicit SortY019 restores the same raw physical-slot order as import008 and R165/046;16-hole-only selection [021](../../../debug_output/gp-surface-sort60-r166-20261123/021-sixteen-holes.png). The Face60 support command and rawY are separate owned units.
- Fixed Arc recipe before Confirm: [025](../../../debug_output/gp-surface-sort60-r166-20261123/025-arc-ON60-before.png), accuracy0.001/Max200/Y/SegmentON60/SurfaceON. Only Y and Segment toggled from baseline; Surface remained ON. Command026 succeeds. Sort menu still Y032; external60 read back [033](../../../debug_output/gp-surface-sort60-r166-20261123/033-sort60-readback.png) after the producer. Predictions were written before Confirm in [HYPOTHESES](../../../debug_output/gp-surface-sort60-r166-20261123/HYPOTHESES.md).
- Positive independent Face60/100 ordering difference was qualified in R165 and was not unnecessarily replayed. Restoration Face100035 here again changes the group serials, then Undo036 restores Arc order; this is recipe restoration, not another Surface producer/control.

## Recovery and rollback

- Open input from006 was sent once (2 mouse events). After-capture007 refused foreground; fresh008 verifies one import/card/header/log. No Open replay. Error suffix 'no input sent' does not negate the recorded earlier packet.
- Face menu input from010 was sent once, but the requested capture title was incorrect ('Sort by face'). Inventory returned actual modal 'Set sort by face'; fresh012 captured it. No menu replay or helper/guard change. Absent011 is not evidence. An unrelated bottom Parts Sort menu015 was inspected and escaped016 without applying a sort.
- Native2D027 shows partial repaint; fresh028 fills the unfolded view, without re-entering editor. Exit Complete→Cancel030 without editor mutation/Save.
- Five established owned units, all individually undone: import008→040; Face60 support014→039; rawY019→038; ArcON60026→037; recipe restorationFace100035→036. See [ledger](../../../debug_output/gp-surface-sort60-r166-20261123/OWN-EDITS.json). Tooltip040 and final nativeAX show protected next R corner adjust. No lower Undo.
- Native AX toolbar Undo text was stale during the trial (reported lower Rcorner despite positively established own units); rollback used own ledger plus fresh visible tooltip/log, not stale AX alone. Native value edits are separately recorded in [audit](../../../debug_output/gp-surface-sort60-r166-20261123/NATIVE-VALUE-AUDIT.json).
- External100 restored034/Confirm035, geometry sort undone036; readback043/Cancel044 verifies numeric persistence. Arc restoration049 reports requirements-not-met/Cancel, no established unit and no Undo. Reopen [051](../../../debug_output/gp-surface-sort60-r166-20261123/051-arc-baseline-final-readback.png) confirms baseline0.001/Max200/X/SegmentOFF60/SurfaceON, Cancel052. Geometry rollback and numeric recipe restoration are separate facts.

## Final state and handoff

R166/053: original gp08-arc-array-r0-20261119 active,80x80/R0/t2/L200/eight circles/two ends; no selection/menu/modal/pick/retained own unit. All5 established task history units individually undone; protected next R corner adjust/lower history untouched. Sort100 reopened043,Cancel044; Arc0.001/Max200/X/SegmentOFF60/SurfaceON reopened051,Cancel052. Restoration Confirm049 reports requirements-not-met/Cancel and creates no established own history unit; no Undo sent for that failure. Square/Batch/Bridge unchanged; inherited Lead/Profile obligations separate. Sort menu Face042 matches starting Face010; no broader UI-state rollback claimed. Square2/6,Arc4/4/sourcechecksOFF; old locked Results402/600,Count1/two placements/remnants0/198 preserved. Pre-existing unsaved user TubeKit PID18940/main16779300/exact C:/RayToolSoftWare/TubeKit/TubeKit.exe retained for workspace preservation/continuation; no agent-created app. Guarded Pillow main1364x726/window[23,-12,1387,714],editor1188x732; native screenshots/client/DPI/monitor inherited UNVERIFIED. Last input052;053 capture-only. No Save/Export/Delete/kill/discard/product/helper/algorithm/security/approved/prepared change or product build/test.

444 questions:309 RECORDED_BOUNDED/91 inherited/17 OPEN/8 BLOCKED_EVIDENCE/6 N/A/13 DEFERRED;115 baseline IDs retained;25 exact residuals. Full GP PARTIAL; master EXECUTING;18/36 packages DONE_BOUNDED; Qt UNCHANGED.

All51 generated PNGs were opened; manual72 and historical R163/054,R165/056 were reopened. Missing007/011 are refused after-captures, not images. Research QA checks artifact integrity, not independent visual review, native capture parity or algorithm acceptance. No product tests for this research-only slice.

[R166 report](GP-SURFACE-SORT60-R166-20261123.md) · [25 residuals](../behavior-survey/handoff/R166-RESIDUAL-HANDOFF.md) · [Research QA](../../../debug_output/gp-surface-sort60-r166-20261123/DOC-EVIDENCE-QA.json)

Next: The planned SurfaceON/external60 branch is assessed; the existing two-face order hypothesis now has no observed discriminator across stored ON/OFF and60/100 trials. Do not repeat these arrays or sweep more lengths without a distinct source-backed prediction. Arc Surface, Square Surface and generic eligibility remain OPEN. Before another producer, qualify a different cross-face path/partition condition or supported native membership/process property; no next fixture is yet qualified. Use read-only source/property review first, retain25 residual gates and keep research separate from implementation.
