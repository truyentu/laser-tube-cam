# R42 — regional visual inspection

Inspected 2026-11-14. **12 pairs opened**, exact R42 SHA256
`9777CF581DF55F68E8A0C24B68EB6F06C8CCFA8DC0E5C33E500AC9A8BA65B9BE`,
1366×768 client / DPR1. References come from registry-selected B06-R02-P1 and
Reports RP-R01-P1; B07 remains shell authority. Baseline/PNG/run hashes are in
[PINS.json](../../../debug_output/r5-r42-visual-a06/PINS.json).

The conclusions below concern the named dialog/menu regions. Every full pair
remains **CONTEXT_MISMATCH**: real OCCT geometry, source/result names, checks and
richer current-context contents differ from HTML schematic fixtures. No large
mask, changed baseline, tolerance increase or font-adjustment loop was used.

| Actual state / opened comparison | Regional finding |
| --- | --- |
| [Save](../../../debug_output/r5-r42-visual-a06/workflow-save.png) | 620×382 dialog; header, path, summary, staged footer, Save/Cancel/close controls retained. `.ltcp`/embedded-assets wording is the G0 engineering delta. |
| [Save invalid](../../../debug_output/r5-r42-visual-a06/workflow-save-invalid.png) | Path remains editable; error band and footer visible, no obscured control; pending destination canceled notice is intentional. |
| [Dirty](../../../debug_output/r5-r42-visual-a06/workflow-dirty.png) | 430×266; body-wide Discard and footer Save/Cancel match selected control hierarchy. Destination and disk-save text are declared deltas. |
| [Dirty → Save](../../../debug_output/r5-r42-visual-a06/workflow-dirty-save.png) | Save geometry retained; New destination explicit; footer and Cancel visible. Live cancellation behavior separately verified. |
| [Open](../../../debug_output/r5-r42-visual-a06/workflow-open-retained.png) | 620×292; input/summary/footer anchors retained. Editable disk path replaces static review-fixture choice under G0. |
| [Files menu](../../../debug_output/r5-r42-visual-a06/reports-file-menu.png) | Centered 250 px surface, 39 px action rows, close control/order retained; extra Import/Save As/legacy destinations account for increased height and are listed in UI-MAP. All rows visible. |
| [Export Current](../../../debug_output/r5-r42-visual-a06/workflow-export-current.png) | Scope, filename, summary, Build review preview/Cancel retained; no writer or production action. |
| [Export Checked](../../../debug_output/r5-r42-visual-a06/workflow-export-selected.png) | Checked scope and independent result check visible; form/footer geometry retained. |
| [Export All](../../../debug_output/r5-r42-visual-a06/workflow-export-all.png) | All scope visible; form/control ordering retained. |
| [No checked results](../../../debug_output/r5-r42-visual-a06/workflow-export-unchecked.png) | Inline error band and retry/Cancel controls retained; no data mutation. |
| [Stale export](../../../debug_output/r5-r42-visual-a06/workflow-export-stale.png) | Stale result and rejection visible; no usable scene/playback; dialog error/footer retained. |
| [Read-only preview](../../../debug_output/r5-r42-visual-a06/workflow-export-preview.png) | 820×488; header, scrollable summary, Done/Cancel retained. More typed provenance requires vertical scrolling; footer remains fixed and accessible. |

No missing control, obscured action or unintended dialog-layout regression was
found in these regions. Fonts/raster/equivalent icons are ACCEPTED_COSMETIC.
This is bounded visual verification within [UI-MAP](UI-MAP.md), not user acceptance
of a new UI baseline. Behavior, engine and native capture have separate outcomes
in [REVIEW](REVIEW.md).

Four additional final-binary persistence images were opened: Save-a06, Open-a06,
old stale-open-a06 (fresh current), and corrected stale-current-open-a07. The last
shows disabled Simulate/Sort/Export and a visible Stale result after disk Open of
an explicitly constructed persisted-stale fixture. Its immutable predecessor is
retained; no old PNG or fixture was overwritten.
