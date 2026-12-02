# Results / Library fidelity implementation plan

> Execute inline with executing-plans. User authorized remaining Results,
> thumbnail/demand and font/edge corrections. No agents, commits or worktrees.

**Goal:** correct remaining local Results and Library presentation against the
registry-selected TK-LAYERS-008-SL-R02-P1 without changing model behavior.

**Architecture:** retain native QTableWidget/QCheckBox/QSpinBox and their input,
roles and accessibility. Correct scoped stylesheet/layout/painter values from
measured frozen source. No approved/prepared bytes or engine capabilities change.

**Tech stack:** existing Qt6.8.3/C++20, Debug/Machine OFF, Pillow/GDI, local Chromium.

Authority: BASELINE SHA256
2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010.
Exact reference qa/screens-r02/workspace.png. Other frozen-source renderings are
supplementary, not newly approved PNGs. R05 hash8212 is preserved under
debug_output/qt-shell-r06/prior-8212; evidence outputs use unique names.

## Investigation and mapping

- Results: `src/ui/NestingResultsWidget.cpp`, nestingTable, x300/y601.
  HTML border-collapse th starts601.5/height25 and td starts626.5/height28;
  Qt header25 puts rows one pixel early. Header borders currently fall on the
  rightmost pixel of each integer section instead of the next section start.
  Source checks are12x13 at first cell x305.5/y632 and lock x926.265625/y632.5;
  Qt paints12x12 at x305/y632 before the header correction.
- Selected stale: layers.css specifies #ffe0a1; Qt paints white for all selected
  tags. Keep full DisplayRole, stable IDs, native selection, flags and tooltips.
- Library: `src/ui/PartsListWidget.cpp`, partRow105px, content x99/y180;
  source info heights15/15/21/15, gaps6; source demand input x156.09375/y222.
  Qt QLabel sizing/layout adds width/height drift and count overrides10px.
- Thumbnail: browser platform-font lookup proves Cambria Math50px for U+25D2,
  CSS box62x50 centered in row and rotate(-28deg). Qt ellipse/polygon is an
  approximation with different geometry. Retain QLabel semantics; draw live glyph.

## Execution

- [x] Read R05 findings, registry, exact target, map source and inspect enlarged
  reference/actual pairs. Fresh desktop01 observed QA triangle L2/Craft1/1selected;
  preserve prior executable/source without delete/move.
- [x] Auto-review rejected closing the dirty R05 app. Do not retry or close it.
  Use existing LTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r06 for a separate binary;
  original process/window/unsaved state and executable remain unchanged.
- [x] Correct Results locally: header height26, left rather than right section
  border; checkbox12x13 with fractional offsets; selected-stale tag #ffe0a1.
  Build `laser-tube-cam-ui`; capture `r06-results01-workspace` and inspect Results
  beside exact R02 before further edits.
- [x] Replace thumbnail approximation with measured50px CambriaMath glyph rotated
  -28deg. Match info line heights and requested label measured width; retain native
  quantity capability guards. Build/capture and inspect Library before proceeding.
- [x] Debug build + relevant CTests using R05 command pattern. Pure presentation
  fixes use before/after render verification, not tests mirroring style constants.
  Any behavior change requires a meaningful failing test before implementation.
- [x] Capture final-hash part/result schematic and OCCT clients; five dialog states
  plus stale selected state. Inspect actual PNGs and exact/reference pairs, retain
  residual differences and context/capability limitations. Desktop smoke on final
  binary: checks, menus, editor/Assign/Cancel and revisions.
- [x] Inline source review; R06 review/manifests/hash/link/browser checks, CURRENT
  and latest status checkpoint. Tests/hash do not grant visual/engine acceptance.

Build command: VS2022 bundled cmake --build out/build/windows-cam --config Debug
--target laser-tube-cam-ui layer_ui_tests --parallel2. Test filter follows R05:
^(ImportOptions|LayerAssign|LayerUi|PipelineState|ProjectLayers|SelectionManager|TubeInfoFormat)\.
Capture route: tools/capture-qt-workspace.py with unique r06 prefixes; desktop
tools/qt_desktop.py observe/view/one-input/view. No general Windows changes.

R06 tooling: add an explicit fixed r02/r06 build selector to the Qt desktop helper
with data-only guard tests first. One invocation authorizes exactly one build path,
never both; old snapshots/foreign paths remain rejected. This avoids touching the
dirty R05 app; it does not authorize its closure. Capture scripts pin the r06 path.

## Recorded outcome

R06 hash57167c49…; BUILD-final02 exit0;60/60 relevant CTests and33/33 helper tests PASS.
10actual normalized clients/5dialog pairs/4regional triplets/2full pairs/1stale Results
pair/2OCCT framebuffers opened. Desktop22PNGs/19receipts; Selected1/All1/L1no-op/
8targets/ApplyL2Craft0→1/reopen pendingL1Cancel checked. Browser3pages/34images;
normalized134hashes/38links,desktop67hashes/38links,approval10baselines/1407artifactsPASS.
[Review](../../reviews/qt-shell-r06/REVIEW.html), [findings](../../reviews/qt-shell-r06/FINDINGS.md),
[gates](../../../debug_output/qt-shell-r06/FINAL-GATES-R06.json).
Strict visual FAIL: fine text/check edges, dialog field/footer and context/shell/scene
residuals. Implementation/engine OPEN. R05/R06 left running; no close/relink.
Next scoped correction: dialog field/footer typography/control edges, then context
disclosure/scrollbar. This outcome does not grant whole-UI or engine acceptance.
