# R40 — final continuous desktop QA

Executable SHA256 `e90c55ea2f2c93a28a136dd2d911992dfc26cfee3e6b15c312bcba55ca599948`.

**SUPPORTED_CHAIN_VERIFIED.** One continuous real project, no injected results. 73 PNGs inspected; 65 guarded click attempts (including preserved failures), plus six native text/key actions. The first two images were inspected in the preceding checkpoint; all remaining successful images were opened during this continuation.

Exact process19684 was closed normally using Alt+F4 after the clean-session image076; both native window inventory and delayed process inventory confirm it is gone. User TubeKit19852 was preserved. [Hashed timeline and cleanup](FINAL-DESKTOP.json).

| Stage | Observed outcome | Actual image |
|---|---|---|
| Create A | Real Circle D100/t2/L100; demand1, two source contours, no result or automatic downstream stage. | [009-created.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/009-created.png) |
| Assign | Selected contour1 L1→L2; contour2 remains L1; Craft revision0→1, demand unchanged. | [016-assigned.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/016-assigned.png) |
| Craft | Apply all-source Compensation outward0.2 intent; Craft revision1→2. No offset trajectory claimed. | [020-crafted.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/020-crafted.png) |
| Create B | Real Circle D100/t2/L200 appended, demand1; existing A retained. | [028-two-sources.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/028-two-sources.png) |
| Shared Nest | Explicit All Confirm: one6000 stock,2 placements, span302 including gap2, remnant5698, utilization5.033%; both sources unplaced0. | [030-shared.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/030-shared.png) |
| Result scene | Result-owned bodies/source contours and P1/P2, independent current/checked, order1→2→3→4. | [031-result.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/031-result.png) |
| Placement Close | P1 Close preserves order/accounting. | [033-placement-close.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/033-placement-close.png) |
| Placement Move | Move later changes body positions;2 placements/span302/remnant5698 unchanged. | [035-moved.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/035-moved.png) |
| Manual mouse | Real mouse click on Manual starts inline staging and disables editing. | [037-manual.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/037-manual.png) |
| Manual picks | Observed picked IDs4→2. Filename pick3 is historical naming only; the displayed second ID is2. | [039-pick3.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/039-pick3.png) |
| Manual Finish | Finish commits4→2→1→3, retains placements/span/remnant/source demand. | [040-manual-finish.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/040-manual-finish.png) |
| Manual Cancel | New draft pick2 then Cancel retains committed4→2→1→3. | [044-manual-cancel.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/044-manual-cancel.png) |
| Review progress | Ordinal review active36%/2of4, Pause/Stop visible, editing disabled. | [045-play.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/045-play.png) |
| Review completion | Complete100%, committed order/accounting unchanged. This is ordinal review, not timed geometric simulation. | [046-play-complete.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/046-play-complete.png) |
| Export preview | Current result2placements, stock6000/gap2/tail0/span302/remnant5698, stable-ID order, source A Craft2/Compensation0.2 and B Craft0/no Compensation; no file written. | [048-preview.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/048-preview.png) |
| Save | Retain snapshot; demand1/Fresh, clean title and Project clean · session only. No disk write. | [052-saved-clean.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/052-saved-clean.png) |
| Demand stale | A demand1→2, unplaced1; Stale, geometry cleared, review reset0/unavailable. | [055-stale.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/055-stale.png) |
| Blocked playback | Disabled Simulate click has no playback or content effect. | [056-stale-play-blocked.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/056-stale-play-blocked.png) |
| Blocked Export | File Export Build review preview reports Result is stale; rebuild Nest first; no partial preview. | [059-export-blocked.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/059-export-blocked.png) |
| Dirty New Cancel | Cancel preserves demand2/Stale/order and current project. | [063-new-cancel.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/063-new-cancel.png) |
| Dirty Open Save | Dirty Open captures the old target; Save retains current demand2/Stale before opening pinned target. | [067-open-pinned.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/067-open-pinned.png) |
| Restore old target | Old pinned snapshot restores A demand1/Fresh; checks/selection/review reset; clean session label. | [070-restored-original.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/070-restored-original.png) |
| Restore order | Re-enter result: committed4→2→1→3/span302/remnant5698 retained; review reset0. | [071-restored-order.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/071-restored-order.png) |
| New | Clean New empties sources/results and displays No project loaded. | [073-new-empty.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/073-new-empty.png) |
| Restore current Save | Open retained now restores A demand2/Stale, B demand1, checks reset; clean session status distinguishes dirty from stale. | [076-restored-current-save.png](../../../debug_output/qt-workflow-v1-20261113/final-desktop-a05/076-restored-current-save.png) |

Capture-title mismatches after the two wizard clicks were recovered by fresh list/capture without replay. An unsupported CLI argument and an outside-image point were rejected before input; preserved receipts distinguish these from successful mutations.

GDI desktop1382×744 is native outer-window evidence, not client1366×768. The separate93 normalized captures supply regional comparisons. Fonts/equivalent icons ACCEPTED_COSMETIC; full workspace CONTEXT_MISMATCH. Native screenshots, physical Craft producers/geometric simulation, arbitrary-solid Nest, disk persistence/LTCP and full V1 remain OPEN.
