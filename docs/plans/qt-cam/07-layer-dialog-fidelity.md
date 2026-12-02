# Settings/Layers Qt fidelity follow-up

**Goal:** Correct the remaining Editor/Assign typography and validation copy against
registry-selected TK-LAYERS-008-SL-R02-P1, without changing shell or model behavior.
User authorized this follow-up. Execute inline; no agents or new worktree/commit.

**Architecture:** Keep the existing `LayerDialogs.cpp` widgets and geometry. Inspect
effective Qt fonts in the opt-in `LayoutDiagnostics.cpp` report before choosing a
font correction. Preserve all approved/prepared packages and earlier QA evidence.

**Tech Stack:** C++/Qt6, CMake Debug/Machine OFF, GTest, existing Qt capture helper.

- [x] Add a regression assertion to `tests/test_layer_ui.cpp` for visible invalid-name
  guidance in `layerImpact`, while modal remains open and revision stays unchanged.
  Build `layer_ui_tests`; run `LayerUi.InvalidApplyStaysOpenAndValidMetadataCommitsOnce`
  and retain the expected missing-guidance failure before fixing product code.
- [x] Add requested/effective font diagnostics (family, size, weight, spacing, style)
  for actual dialog child widgets in opt-in `src/ui/LayoutDiagnostics.cpp` captures.
  Capture Editor and Assign before font correction; inspect alongside frozen PNGs.
- [x] In `src/ui/dialogs/LayerDialogs.cpp`, restore invalid impact detail and small
  metadata/process help, escaping validation text. Align Assign wording and middle-dot
  punctuation with the approved target. Correct only typography differences supported
  by font diagnostics and images; retain approved weight500 counts unless evidence
  establishes a mapping problem.
- [x] Build `layer_ui_tests` and `laser-tube-cam-ui` sequentially with the installed
  VS CMake. Confirm the exact executable is not running before linking. Run relevant
  CTests and retain output under `debug_output/qt-workspace-r02` with new names.
- [x] Use `tools/capture-qt-workspace.py` with unique attempts for `layers-editor`,
  `layers-engrave`, `layers-invalid`, `layers-assign`, `layers-no-selection` at actual
  client1366x768/DPR1. Open every selected actual PNG and exact approved reference;
  fix and recapture unexplained drift. Keep full fixture/real solver context separate.
- [x] Create revisioned evidence (final `docs/reviews/qt-layers-fidelity-r05/`) with baseline/executable/source
  hashes, build/test/capture provenance, comparison viewer and per-region findings.
  Run approval integrity and evidence checks; update CURRENT/PROJECT_STATUS/this plan.

Commands use `C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe`
and adjacent `ctest.exe`. Build: `--build out/build/windows-cam --config Debug --target layer_ui_tests laser-tube-cam-ui --parallel 2`.
Capture runtime: `C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe`.
No tests for QSS constants: typography is verified through effective font reports and
actual images. No old verifier/evidence hashes are rewritten to match new source.

## Result

[Final findings](../../reviews/qt-layers-fidelity-r05/FINDINGS.md): fidelity-r08
build/test57/57PASS,5states/10original actual PNGs and5pairs individually opened.
Browser weight500 resolves to Segoe UI Semibold; Qt500 resolved Regular, so Qt600
selects the matching face. Geometry/count/paragraph offsets were corrected through
capture iterations. Initial direct Semibold family/Tahoma fallback and percentage
line-height experiments were rejected and retained as historical evidence.

Font/copy slice verified; **whole dialog visual gate remains FAIL** for known
radio/chevron/disabled appearance differences. Full workspace CONTEXT_MISMATCH and
engine/persistence gates remain OPEN. No full visual acceptance implied by these
completed plan steps. Next separate fidelity slice is control appearance, then
fresh desktop QA of the exact new binary. Registry authority remains R02.
