# Qt desktop QA — new control artwork binary

2026-11-11, Asia/Bangkok. Fresh actual Pillow/GDI QA on the newly built executable,
SHA256 `167c241f41468794b6977b87992d2af29537dbd6bb99abb40d6b2798ecc99a6b`.
[Capture viewer](REVIEW.html) · [Hashes/actions](EVIDENCE.json) ·
[Normalized approved comparison](../qt-layers-controls-r01/REVIEW.html).

OBSERVED on the real desktop, every selected numbered PNG opened individually:

- 01→05: Project layers/eight rows, L8 Engrave, protected intent and no-pierce disabled.
  Clicking disabled intent produced the identical03/04 image hash, no popup. Cancel
  returns clean empty Main. These are actual controls, not the HTML fixture.
- 09→15: File→Import legacy DXF opens Open DXF File. Literal filename entered using
  supported Computer Use after visually verified focus. Existing137-byte
  triangle-host-readable.dxf imported; one source contour L1/Craft0, dirty project.
- 17→20: Selected/no selection gives0/0/None, disabled Apply. All gives1/0/L1 and
  No changes. Target dropdown displays all8layers; L2 gives1/1/L1, enabled Apply.
- 21: Apply changes binding L1→L2 and Craft revision0→1 in the actual inspector.
- 23→28: Reopen→All shows BeforeL2. TargetL2 gives1/0/L2, No changes/disabled Apply.
  Clicking disabled Apply preserves the identical26/27 image hash and open modal.
  Final Cancel retains L2/Craft1; no additional commit.

Route recovery is retained, not counted as successful extra coverage: Add from file
actually opened **Import Part from STEP**. The05 action sent input, then after-capture
failed because expected title Open DXF File was wrong. A subsequent main capture
was refused because the modal prevented foreground. Fresh inventory/accessibility
identified the STEP modal,08 captured it and09 cancelled it; no replay of05 input.
One accessibility click to filename index99 returned unavailable-in-cache and sent
no successful input. Fresh GDI12/13 established field focus; supported literal typing
then succeeded and14 was viewed before Open. No helper guards were relaxed.

Captured windows include native frames. Main image1382×744 has clipped maximized
outer bounds; client viewport/DPR unmeasured, **not** a1366×768 fidelity capture.
Dialogs984×665/646×502 are visible; desktop mouse spotlight is present in some PNGs.
Five sampled occlusion hit tests are not per-pixel occlusion proof.

Actual fixture is a legacy imported triangle, not the full approved multi-part/
results context. No full-state match, solver/geometry acceptance or Save/Open round
trip. Validation behavior remains covered by final57CTests and normalized invalid
capture, not newly exercised as desktop text editing in this run.

Final observed [28-final-main](../../../debug_output/qt-layers-desktop-r02/28-final-main.png),
2026-11-11 14:00:05 Asia/Bangkok, title laser_asking*, one checked part/demand1,
one contour L2,0selected, active view L1/view-only, Craft1, dirty unsaved,0results,
preview unavailable, no modal. No further input. App left running/no job pending.
Do not reuse PID/HWND/snapshot after resume. Source/exe not changed after this QA.

Pillow/GDI guarded helper is unchanged. Native Computer Use launch and literal
typing complemented it; native screenshot timeout remains NOT_FIXED. No TubeKit,
hardware, deletion/move, export, security/UAC or global/provider changes.
