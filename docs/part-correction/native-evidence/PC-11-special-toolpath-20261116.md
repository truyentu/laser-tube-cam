# PC-11 — Quick set special toolpath — native behavior evidence

Date: 2026-11-16, Asia/Bangkok. Track: E1 behavior survey only.

## Sources and transport

- Manual physical/printed page59 §8, `E-PC-059`. Read TXT and opened full PNG
  `docs/ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-059.png`.
  PDF SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`;
  page PNG SHA256 `47908EE8CDD52FC05E80DF49BA06391D2A12983D09CDABADE60B01D74A4DE308`.
- Native target: `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID19852,
  HWND134390, title `EmpowerTubekit`, visible/non-minimized,
  outer bounds `[6,0,1370,726]`; PNG1364×726. Exact client rectangle,
  monitor/DPI and app build were not remeasured.
- Native AX inventory/read succeeded. Native screenshot timed out on initial
  attempt, one retry, then one fresh attempt after reset/reinventory.
  Native screenshot transport **UNVERIFIED**; no further capture retries.
- Authorized exact-app `tools/tubekit_desktop.py` supplied Pillow screen
  captures and guarded input. Every before/after PNG was opened; no screenshot
  or action from an earlier run was reused. No fallback failure/refusal in
  this run. No native indexed click, typing, setValue or key input used.
- Raw run: `debug_output/part-correction-pc11-20261116/`.
  **31 capture PNGs opened, 30 fallback receipts/30 inputs sent**; manual page
  is additional source inspection. No crops or GUI processes created.

Manual §8 says ordinary cutting of a rectangular tube with zero corner
radius/chamfer may fail to cut through at corners. Selecting the part and
invoking the command generates a four-cut path, similar to a channel-steel
special toolpath. This is intended behavior, not a measured penetration test.

## One-action sequence

All image names below are relative to the raw run. Each row after baseline
is a separate input against the preceding fresh, inspected image.

| After PNG | Action | Inspected outcome |
|---|---|---|
| `00-baseline.png` | Fresh capture only | Current retained purple PC-10 R0 tube; no checked rows/selected contour/modal |
| `01-curve-menu.png` | Open Curve tool | Eight visible entries; Quick set special toolpath first |
| `02-empty-selection.png` | Invoke PC-11 | Log20:39:22 Command + Cancel; no visible change/dialog |
| `03-end-selected.png` | Pick near end contour | Whole rectangle selected, parent1 magenta |
| `04-end-curve-menu.png` | Open Curve tool | Same contour selection retained |
| `05-selected-end-result.png` | Invoke PC-11 | Log20:40:03 Command, no Cancel; labels1_1…1_4 and corner markers |
| `06-result-deselected.png` | Click background | Four labels remain on green rectangle |
| `07-one-side-selection.png` | Pick right side | All four sides selected together, parent1 magenta |
| `08-undo-special.png` | Undo once | Log20:40:58 Undo: Quick set special toolpath; four labels disappear |
| `09-redo-special.png` | Redo once | Log20:41:10 Redo: Quick set special toolpath; four labels return |
| `10-repeat-menu.png` | Open Curve tool | Processed end remains selected |
| `11-repeat-result.png` | Invoke again | Log20:41:45 Command + Cancel; no visible duplication/change |
| `12-undo-restored.png` | Undo once | Log20:42:01 Undo: Quick set special toolpath; labels removed |
| `13-deselected.png` | Click background | No viewport selection |
| `14-library-checked.png` | Check current Part row | Row checkbox checked; viewport contour still unselected |
| `15-library-menu.png` | Open Curve tool | Library-only selection retained |
| `16-library-only-result.png` | Invoke PC-11 | Log20:42:50 Command + Cancel; no special labels |
| `17-unchecked.png` | Uncheck Part row | All library checkboxes unchecked again |
| `18-circle-current.png` | Double-click Circle thumbnail | Only library highlight changes; viewport still PC-10. Filename is an attempted target, not proof Circle became current |
| `19-irregular-group.png` | Expand Free-shaped group | Existing PC-03 card appears partially at bottom |
| `20-irregular-current.png` | Double-click partial PC-03 thumbnail | Library scroll/highlight changes; viewport still PC-10 |
| `21-irregular-active.png` | Double-click fully visible PC-03 thumbnail | Header now pc03-pentagonal-irregular / Free-shaped tube5; actual current switch verified |
| `22-irregular-end-selected.png` | Pick near end contour | Free-shaped end dotted/selected |
| `23-irregular-menu.png` | Open Curve tool | Selected Free-shaped end retained |
| `24-irregular-noop.png` | Invoke PC-11 | Log20:44:43 Command + Cancel; no special labels/warning dialog |
| `25-pc10-restored.png` | Double-click purple PC-10 thumbnail | Library highlight only; viewport still PC-03 |
| `26-pc10-active.png` | Double-click PC-10 name | Header now PC-10 R0 again; inline name text selected, no typing |
| `27-name-edit-exited.png` | Escape | Leaves inline editing; name unchanged |
| `28-cancel-menu.png` | Open Curve tool | Menu shown, no command yet |
| `29-menu-cancelled.png` | Escape | Menu closed, no new command or geometry delta |
| `30-final.png` | Collapse Free-shaped group | Original PC-10 displayed, no selection/modal/active mode; group collapsed |

Attempted library activation at18/20/25 was not treated as a successful
current-Part switch. Fresh after-frame inspection determined the actual
context before any command was invoked. Circle was **not tested**.

## Findings and limits

- `OBSERVED`: direct command, no parameter/Confirm form; end-contour selection
  succeeds without checked library rows. Nothing selected or a checked row
  alone no-ops. This refines the manual's general phrase “select the part”.
- `OBSERVED`: selected near end gains parent1 plus yellow1_1 right,1_2 bottom,
  1_3 left,1_4 top in this view; white corner markers appear. Far end4 and
  side strokes show no visible change. No exact path coordinates measured.
- `OBSERVED`: after deselect, picking the right side selects the whole end.
  Do not label PC-11 as four independent selectable curves. PC-08 has separate
  evidence for independent fragments; PC-11 exhibits grouped selection here.
- `OBSERVED`: Undo/Redo remove/restore four labels, and repeat invocation is
  a no-op. Stale Undo/Redo tooltips do not match the actual log; rely on the
  captured log and visible result, not the tooltip's operation name.
- `OBSERVED`: tested Free-shaped end no-ops without a dedicated warning.
- `INFERRED`: special portions/process representation may remain attached to
  a parent contour. Actual storage, topology and metadata not inspected.
- `OPEN`: R>0/numeric eligibility, other profiles/faces/ends, mixed/multiple
  selection, exact overlap/extension/sequence/direction, process/layer/lead
  ownership, stable provenance, Result/CAM invalidation and Save/Open.

## Cleanup and process boundary

Successful special path, its Redo restoration and the repeated no-op were
followed by Undo at12. PC-10 near end is visibly back to parent1 without four
labels. No import, save, export, file deletion/overwrite or source editing.
No geometry action on the Free-shaped Part succeeded. Inline name editor
was exited without text input. Library scroll/focus and command/Redo history
changed; pre-run Redo stack is not claimed restored.

Final capture30: 2026-11-16 **20:46:35 Asia/Bangkok**, original PC-10 purple
Part current, three-member rectangle group, collapsed Free-shaped group,
unchecked rows, green contours, no modal/menu/active tool. No input afterward.
TubeKit user-owned PID19852 and untouched R51 PID22856 reconfirmed; both retained
for user/next survey. No GUI launched/closed, no background job remains.

No production source/build/test, LaserTubeCam QA, registry, approved/prepared
package or hardware change. Next ordered survey: PC-12 Auto anti-collision;
PC-09 remains OPEN. Algorithm/producer research deferred.

## Key image pins

| PNG | SHA256 |
|---|---|
| `05-selected-end-result.png` | `ac6b4c177a01c44c8b2a6a2d55e9005a47257e4fd11a0e6887e0f8d525ea0131` |
| `09-redo-special.png` | `5848103d67c51bc433204434b3d41ab39e22b1ec461de5aba9822f2eccd78825` |
| `24-irregular-noop.png` | `8211b17c5b7e4b6dbe99c66d522afb14a6ce8a90d6111801f045377227ab7d8f` |
| `30-final.png` | `feb6549b7dc17c5052a5860f7c95af22d271472edf13d0823c6c6d4767e78d66` |

Full PNG/receipt inventory and documentation checks are recorded by
`debug_output/part-correction-pc11-20261116/VERIFICATION.json`.
