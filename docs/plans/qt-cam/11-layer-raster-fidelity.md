# Settings/Layers — dialog raster fidelity

User authorized the next implementation review/fix/build/capture cycle on
2026-11-11. Execute inline in the existing project; no agents/worktree/commit.

**Goal:** resolve the colored text edges against registry-selected
TK-LAYERS-008-SL-R02-P1 and measure the residual control coverage. Preserve shell,
geometry, behavior and approved bytes. Full production-context acceptance remains
separate from a normalized diagnostic fixture.

**Architecture:** retain the actual editable Qt widgets. Investigate a dialog-only
QGraphicsEffect that draws the source into RGBA8888 premultiplied; Qt 6.8.3's raster
engine chooses A8 glyph coverage for that format, unlike RGB32/ARGB32. Do not alter
Windows settings, Qt DLLs, fonts or the approved screenshots.

**Visual RED:** closure-r01 Editor/Assign reference/actual pairs opened; enlarged
Matching contours shows colored edge pixels in Qt absent from R02. Radio and
chevron are already close; measure independent bounds before changing geometry.

Source evidence: official Qt v6.8.3 qpaintengine_raster.cpp lines398–412 and
qwindowsfontenginedirectwrite.cpp; local SDK is Qt6.8.3. Requested font strategies
already survive on labels but default on radio controls. No QSS-constant tests;
actual render/re-capture and existing behavioral tests are the verification.

- [x] Fresh Pillow/GDI list/capture/view; exact old executable hash6797340e…;
  dirty QA triangle L2/Craft1, no modal/job, matches retained last observation.
- [x] Read selected baseline/SPEC/mapping; open current pairs and diagnostic crops.
- [x] Preserve old executable/source bytes; close only the observed QA app and
  verify process absence before relinking.
- [x] Experiment with local RGBA dialog rendering in LayerDialogs.cpp; build the
  UI target; capture Assign/Editor, inspect native size and measured glyph edges.
  Retain only a supported improvement; retain failed experiment evidence.
- [x] Measure radio/chevron against exact baseline; repair only demonstrated
  geometry/coverage differences, retaining vector artwork provenance.
- [x] Build final Debug/MachineOFF, then run relevant CTests after link completes.
- [x] Capture/open all five normalized states; publish new revisioned pairs and
  per-region findings with exact executable/source/baseline hashes.
- [x] Fresh final-binary Pillow/GDI checks for editor and Assign interaction;
  capture actual final state, report desktop scope accurately.
- [x] Inspect full workspace fixture requirements and record what can/cannot
  be reproduced without claiming production solver output from diagnostic rows.
- [x] Verify evidence/links and approval integrity; update CURRENT/status/entry.

## Recorded outcome — 2026-11-11

[Final review](../../reviews/qt-layers-raster-r01/REVIEW.html),
[findings/tradeoff](../../reviews/qt-layers-raster-r01/FINDINGS.md),
[desktop QA](../../reviews/qt-layers-desktop-r07/FINDINGS.md).
Final executable SHA25618dc5f97c50dca2131766769e7b53b1af779c7aa3b5b1f12008e4cbb25582822;
Debug/MachineOFF build exit0, subsequent57/57 relevant CTests PASS.

RGBA/vertical hinting removes conspicuous colored count-caption fringes; analytic
radio final crop mean3.282→0.174 checked and1.152→0.126 unchecked. Chevron retained
after unsuccessful coverage probes. **Title raster does not improve uniformly:**
fixed crop mean4.457→5.048; reference title has subpixel edges whereas the current
dialog-wide grayscale policy removes them. Residual heading/font/edge is disclosed;
strict whole-dialog FAIL remains, not a silent design waiver. Full workspace is
CONTEXT_MISMATCH; fixture/capability/real geometry differences are documented.

Five final clients and five pairs plus enlarged details opened. Final-hash desktop
41PNGs/34guarded receipts: editor invalid/Cancel/protectedL8; import; Selected/All;
8targets; pendingCancel; ApplyL1→L2/Craft0→1; reopenBeforeL2; same-target no-op;
disabledclick identicalPNG; finalCancel keepsL2/Craft1. Missing afterPNGs15/23 and
native modal failures/recovery retained. App left running/no input after43-final-main
17:06:00.607988 Asia/Bangkok; no relink while open.

Evidence hash/link checks PASS78/38normalized and123/88desktop; approval integrity
PASS10baselines/1407artifacts. Browser wrapper3pages/51images loaded and screenshots
opened. First sandboxed Chrome GPU startup failed; unchanged check passed outside
sandbox; no security/settings/flag changes. No source edits after final build.

Next: user reviews the concrete implementation and disclosed remaining visual
differences; further strict raster refinement/common-production-context acceptance
stays open. Save/Open/persistence, Reports/advancedCraft are separate, not started.

Commands: installed VS CMake builds `layer_ui_tests laser-tube-cam-ui`, Debug,
parallel2; CTest regex `^(ImportOptions|LayerAssign|LayerUi|PipelineState|ProjectLayers|SelectionManager|TubeInfoFormat)\.`.
Use tools/capture-qt-workspace.py with new raster-r01-* attempt names. Desktop
route: tools/QT_DESKTOP.md, fresh observe/view/one action/view. No Save/Open phase,
hardware, solver/export, deletion/move/cleanup or system/global changes.
