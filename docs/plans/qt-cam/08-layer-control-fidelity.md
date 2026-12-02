# Settings/Layers control appearance implementation plan

User authorized radio, chevron and disabled appearance corrections followed by
normalized capture comparison and fresh Pillow/GDI desktop QA on the new binary.
Authority: registry-selected TK-LAYERS-008-SL-R02-P1. Execute inline, no agents,
worktree, commit, approved-package edits or model/engine changes.

**Goal:** match the approved controls while preserving their existing behavior.
**Architecture:** retain Qt radio/combo/edit widgets. Replace the undersized
chevron and solid radio artwork with explicit resource artwork; use composited
disabled colors and explicit placeholder palette. Keep dialog geometry unchanged,
except the radio indicator/caption placement required by the reference.
**Tech stack:** Qt6 Widgets/QSS/resources, CMake Debug/Machine OFF, existing capture
helper and guarded Pillow/GDI desktop helper.

- [x] Read current findings and inspect exact approved assign/engrave/no-selection
  PNGs and existing Qt comparison pairs. Identify QSS artwork/opacity differences.
- [x] Correct `src/ui/dialogs/LayerDialogs.cpp`, `src/ui/resources.qrc` and scoped
  resources under `src/ui/resources/`. Check artwork against native-size references.
  Existing failing images are the visual regression reproduction; no test of QSS
  constants. Existing LayerUi tests cover protected controls, validation and Assign.
- [x] Ensure the exact executable is not running; build layer_ui_tests and
  laser-tube-cam-ui sequentially. Run the relevant Layer/LayerUi CTests and preserve
  new logs under debug_output/qt-workspace-r02 (CONTROL-* names).
- [x] Capture editor/engrave/invalid/assign/no-selection under unique control-r01-*
  names using tools/capture-qt-workspace.py. Open actuals against approved PNGs;
  fix and recapture if needed, retaining each iteration. Client1366x768/DPR1.
- [x] Launch exact new binary; fresh list/capture/view, then one guarded action per
  observation. Verify protected Engrave/Cancel and actual DXF import/Assign scope,
  target, no-op, commit/reopen/Cancel on the desktop. Preserve all action receipts.
- [x] Create revisioned review/evidence with binary/source/baseline hashes and
  per-region limits; verify approval integrity and links; update CURRENT/status.

Build tools: C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/{cmake,ctest}.exe.
Runtime: C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe.
No full workspace PASS with mismatched OCCT/production context; no claim that native
Computer Use screenshot timeout is fixed. No hardware, export or persistence scope.

## Result

[Normalized findings](../../reviews/qt-layers-controls-r01/FINDINGS.md) and
[fresh desktop QA](../../reviews/qt-layers-desktop-r02/FINDINGS.md). Final control-r02
binary167c241f41468794b6977b87992d2af29537dbd6bb99abb40d6b2798ecc99a6b;
build exit0/57relevant CTests PASS. Five normalized states inspected;26actual desktop
PNGs/23guarded receipts, including one after-title failure recovered by observation.
No-op disabled intent/Apply clicks preserve identical before/after image hashes.
Actual Assign L1→L2/Craft0→1, reopen/no-op/Cancel retains revision1.

Strict whole-dialog visual FAIL remains for small artwork edge/coverage and existing
typography/geometry differences; full workspace CONTEXT_MISMATCH. Completed checklist
records implementation/verification actions, not full visual acceptance. DPR2 artwork
is supplied but only DPR1 was visually checked. App left running at28-final-main,
dirty QA fixture L2/Craft1, no modal/job. Do not relink while running.
