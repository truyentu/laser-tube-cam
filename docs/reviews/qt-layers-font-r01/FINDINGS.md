# Settings/Layers — heading and chevron correction

2026-11-11, Asia/Bangkok. Changes are in the existing Qt project. This HTML is an evidence viewer for actual Qt captures.

**Heading and chevron improved; dialog structure retained. Strict whole-dialog fidelity remains FAIL for residual font/raster edges. Full workspace remains CONTEXT_MISMATCH. Implementation acceptance has not been granted.**

[Five exact R02/Qt pairs](REVIEW.html) · [provenance](EVIDENCE.json) · [crop diagnostics](DIAGNOSTICS.json) · [shell measurements](SHELL-GEOMETRY.json) · [final-binary desktop QA](../qt-layers-desktop-r08/FINDINGS.md) · [plan12](../../plans/qt-cam/12-layer-font-scope.md).

Authority is registry-selected `TK-LAYERS-008-SL-R02-P1`, BASELINE SHA256 `2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010`. Approved/prepared bytes and preceding review manifests are unchanged. R01 is not implementation authority.

Final executable: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe`, SHA256 `37b6b86b3bb090de5b23cf72874dec9b1721b1b22bfa38f7603f3e149cedc9b5`, Debug/Machine OFF. [Build](../../../debug_output/qt-layers-font-r01/BUILD-final.log) exited0; [subsequent relevant CTest](../../../debug_output/qt-layers-font-r01/CTEST-final.log) passed57/57. No product source edits followed this build. No solver/hardware/export/persistence acceptance.

## Rendering correction and evidence

The preceding dialog-wide RGBA effect removed conspicuous colored fringes in small captions, but also made the heading less like the R02 heading, which itself has colored subpixel edges. An independent18-variant Qt font/surface probe supported Segoe UI Semibold600/vertical hinting/RGB32 for the title. `LayerDialogs.cpp` now gives the live title label a local opaque RGB surface while retaining the parent RGBA surface for small text. Widgets remain live; no reference screenshot is painted into the UI.

The chevron generator now uses a2.05px mathematical stroke instead of2px, without reference-pixel copying. Four chevron assets were regenerated. Radio artwork was not changed. Probe and experiment results are separate from final measurements, retained under `debug_output/qt-layers-font-r01` and hashed in the manifest.

Final actual Assign crop measurements against the same fixed R02 crops:

| Crop | Previous binary18dc mean/max channel delta | Final37b6 mean/max | Assessment |
| --- | --- | --- | --- |
| Heading |5.048 /187 |3.737 /165 | Closer shape/weight; residual glyph coverage and color edges remain. |
| Target chevron |1.367 /12 |0.673 /8 | Coverage closer; residual edge difference remains. |
| Count caption |3.387 /37 |3.387 /37 | Earlier small-text improvement retained exactly in this crop. |
| Checked radio |0.174 /2 |0.174 /2 | Retained. |
| Unchecked radio |0.126 /1 |0.126 /1 | Retained. |

These are diagnostic RGB differences, not acceptance thresholds. Native-size original pairs remain available; magnified details are nearest-neighbor aids only. Runtime DPR1 was checked; supplied2× assets do not establish runtime DPR2 coverage.

## Five final dialogs inspected

All five new native-size pairs, their exact-reference crops, five actual full clients, five detail images, two actual workspace clients and six shell regional context pairs were opened during this run. Each final capture child exited0, client1366×768/DPR1, same executable hash. App-owned captures combine actual QWidget rendering and actual OCCT framebuffer; native outer frames/desktop occlusion are excluded.

| State | Regions inspected / result |
| --- | --- |
| editor |984×665; title/header, units,8rows, selectedL2, name/color/intent, three suggestion fields, warning, BeforeApply and footer retained. Text glyph/edge weight differs slightly from Chromium; strict raster gate remains open. |
| engrave | Same geometry; selectedL8/protected intent, disabled chevron/pierce field, no-pierce hint, shifted warning/BeforeApply/footer retained. Disabled text remains readable and distinct; no missing controls. |
| invalid | Empty Name/red border, Untitled labels, validation message, separator/BeforeApply and Apply placement retained. Residual small glyph raster differences remain. |
| assign |646×502; heading/context, Scope/radios, filter/target/chevrons, three count columns, stale summary, footer and enabledApply retained. Heading/chevron improvement measured from this final PNG. |
| no-selection | Same Assign geometry;0/0/None, no-matching footer and disabledApply retained. No layout substitution for the disabled state. |

No missing groups/columns/dialog controls were found in these five comparisons. This is a scoped structure assessment, not a whole-dialog pixel PASS. Residual font/edges are disclosed and have not been waived or approved.

## Workspace context audit

The diagnostic-only capture entry adds two closed-dialog states, reusing the existing presentation fixture. Source display name uses middle dots consistently. Production model/revision/engine behavior was not changed. The captures explicitly say `presentationOnly:true`, `solverRun:false`, `fullState:CONTEXT_MISMATCH`.

Title27px, ribbon105px, library296px, viewport1037×464 at299/132, playback1015×43 at310/545, bottom panes1037×145, layer strip27px and status23px match the recorded major region geometry. All24ribbon buttons are inside the ribbon; all8groups and7Results headers remain. The precise measurements retain Results width674 versus674.05 and Log width360 versus362.94; ribbon text/group boundaries also retain small framework rounding differences. These differences are not silently converted into exact-match PASS.

Two populated part cards/demand3and2, checked/current states, three source contour IDs and three result rows are present. Closed result context highlights second rowrB brown. This is presentation evidence, not generated nesting data. R02 `result.png` contains an editor modal, so the workspace PNG is **chrome/context reference only** for the closed-result capture.

Actual OCCT D100/t2/L100 tube differs from the R02 schematic contour drawing. Actual metadata/source selection/status and available capabilities also differ: unsupported Craft/Nest/Sort/playback remain disabled, and diagnostic document status reads No project loaded rather than R02 clean/saved. Left context has a scrollbar. Consequently neither full workspace nor production result context passes. No broad image mask, updated approved screenshot, fake solver result or enabled unavailable capability was used to hide this gap.

## Desktop and remaining gates

New final-hash desktop QA has35actualPNGs/33guardedreceipts/1native text input, all successful PNGs opened. It verifies editor input/row switching/protectedL8/Cancel and Assign Selected0/All/8targets/pendingCancel/ApplyL1→L2/Craft0→1/reopen/noop/disabledclick/finalCancel. Positive-selected/filter/stale/locked-result desktop branches were not repeated in this smoke; model/UI tests and previous-hash evidence remain separate.

Last desktop image36 at18:55:26.381682+07:00: dirty agent-created QA triangle,1checkedpart/demand1,1contourL2,0selected,viewL1,Craft1,0results,stopped/no previewdata/modal/job. App left running; no input after36. Fresh list/capture/view before next input; do not relink while open.

Next gates are explicit residual raster review/refinement and a common production fixture/context assessment. Save/Open/persistence/dirty coordinator/adapters/LTCP/normal-arc acceptance, Reports and advancedCraft remain separate work. Native Computer Use screenshot timeout is NOT_FIXED; Pillow/GDI works. Git CLI was unavailable in this session; no commit/worktree/branch claim.
