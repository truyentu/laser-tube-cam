# Settings/Layers V1 — milestone closure implementation plan

> **For agentic workers:** use `executing-plans` task-by-task **inline**. No agents,
> commits or worktrees. Continue authorized corrections across internal milestones;
> routine build/capture/review does not require another user confirmation.

**Goal:** deliver one reviewable Settings/Layers V1 implementation candidate from
the existing Qt project, with complete approved controls/layout/workflow, final-binary behavior
evidence and an explicit disposition for every approved state and acceptance rule.

**Current user priority (2026-11-12):** focus on missing buttons/controls/screens,
layout and workflow versus the selected approved TubeKit target. Font differences
are ignored; semantically equivalent similar icons are allowed. Stop typography
tuning. Clipping/overlap, missing UI, incorrect states and workflow still block.
See [current fidelity rule](../../ui-inspire/UI-FIDELITY.md). Historical strict
font/icon findings are retained; no whole-state PASS is inferred from this change.

**Architecture:** keep the current `LayerProject`/controller/dialog ownership and
native Qt input/accessibility. Use registry-selected R02 as implementation authority;
keep app-owned diagnostic captures separate from real desktop/import/engine evidence.
Reuse existing plan, capture, verification and checkpoint tooling.

**Tech Stack:** C++20/MSVC2022, Qt6.8.3 Widgets/Test, existing CMake/CTest/GoogleTest,
OCCT, Python/Pillow/GDI and the existing local browser review runner.

---

Updated: 2026-11-12, Asia/Bangkok. **CANDIDATE_REVIEW_READY / SUPPORTED_SCOPE_VERIFIED / DEPENDENCY_OPEN / FULL_V1_OPEN**.
Latest §16 supersedes pending desktop/font work with supported-slice verification.
Current launch/capture/close retest and process rule are in §15; initial launch
recovery is in §14; §12 records R09 fixes/tests/captures and residual
visual findings. Earlier native launch denials are historical. R07 desktop evidence remains valid for R07;
it does not verify R09. Earlier checkpoints below are historical.

## 1. Authorization, design and authority

User agreed “ok,đồng ý” after the proposal to inherit the existing templates, create
one active Settings/Layers V1 milestone plan, define outputs/acceptance/autonomy/
blockers and reconcile older master/roadmap status. This approves that coordination
work. Existing authorization for direct Qt fidelity fixes and Settings/Layers QA
continues. It does not approve new UI designs, G0/file formats or engine acceptance.

The chosen organization is one coordinating milestone with internal checkpoints.
Retaining only tiny per-revision plans would keep the task fragmented; replacing
the project with a second framework would duplicate approval and state. Plans05–17
remain historical evidence and concrete references, not competing execution cursors.

- [Registry](../../APPROVALS.md): `TK-LAYERS-008-SL-R02-P1`, SL-01…SL-04,
  17 approved states. [Baseline](../../approved/TK-LAYERS-008/SL-R02-P1/BASELINE.json)
  SHA256 `2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010`.
- [Frozen SPEC](../../approved/TK-LAYERS-008/SL-R02-P1/SPEC.md),
  [contract](../../approved/TK-LAYERS-008/SL-R02-P1/CONTRACT.md) and
  [Qt mapping](../../approved/TK-LAYERS-008/SL-R02-P1/QT-FIDELITY-MAP.md).
  Historical pending wording inside them is superseded by the registry decision.
- [UI fidelity policy](../../ui-inspire/UI-FIDELITY.md),
  [workflow](../../ui-inspire/WORKFLOW.md), [Qt desktop guide](../../../tools/QT_DESKTOP.md).
- [Current coverage ledger](settings-layers-v1-coverage.md): all 17 states and A01…A24.
  This is an evidence index, not a second approval registry.
- [R06 findings](../../reviews/qt-shell-r06/FINDINGS.md) and
  [R06 manifest](../../reviews/qt-shell-r06/EVIDENCE.json) are the starting evidence.
  Executable `laser-tube-cam-ui-r06.exe`, Debug/MachineOFF, SHA256
  `57167c493e33879402be8cc065fe64c4f5bec88ed0c3b5b86e5b0083c3c27ebc`.
- [Planning intake](../../../debug_output/settings-layers-longtask-plan-20261112/INTAKE.json)
  pins 28 inspected documents/source/test/binary files before routing edits.

## 2. Scope and delivery gates

Included: 8-layer catalogue/protected roles; editor staging/validation/Apply/Cancel;
optional suggestions; explicit current-part Assign selected/all/filter/counts;
metadata versus process revision/stale rules; view-only swatches; inherited shell
fidelity; capability-aware messages; same-fixture screenshots and desktop QA.
Fix regressions in these existing behaviors with meaningful failing tests first.

Dependency audit is included for import/Create, multipart result adapters, dirty
New/Open/snapshot and export/playback boundaries. Building those missing subsystems
is not silently added to this fidelity milestone. Their approved design remains
effective; a missing dependency is an implementation gap, not a new exemption.

Separate follow-up: full CamProject migration, complete import mapping UI/reader,
project persistence/LTCP/G0, geometric producers/W-versus-percent adapter,
normal/arc production gates, Reports and advanced authoring/Craft. No hardware work.

| Gate | Completion evidence | Current disposition |
| --- | --- | --- |
| P — coordination | Active plan/coverage, master/roadmap/current routing, checked links and protected bytes | Verified documentation deliverable; see §8 |
| V — supported Qt UI/workflow scope | Actual final-hash images beside exact R02 at matching viewport/context; complete controls/layout/states/workflow; fonts ignored and similar meaningful icons allowed | Pending structural/workflow re-audit; font-only F01/F05 ACCEPTED_COSMETIC; workspace CONTEXT_MISMATCH still limits full-state claims |
| B — supported behavior | Named tests and final-hash desktop actions; atomic Apply/Cancel/no-op/revision guards | Prior R09 scoped60/60 CTests,37/37 helper tests; launch/capture/close verified; editor/Assign desktop QA NOT_RUN |
| D — dependency coverage | All 17 states/A01…A24 mapped; missing producers/flows identified with owner and prerequisite | Audit recorded; DEP-01…05 OPEN |
| R — candidate review delivery | Build/test/UI/workflow/desktop/integrity conclusions separated; working review entry and reproducible launch instructions | Historical R09 review retained; next delivery applies current rule; launch recovery/lifecycle in §14–15; R08 incident remains recorded |
| A — full Settings/Layers V1 acceptance | All applicable approved rules actually implemented and verified; remaining deviations explicitly decided by user | OPEN; cannot be inferred from P/B/R |

A candidate may be presented with an honest `NEEDS_CHANGES` or `DEPENDENCY_OPEN`
conclusion. That completes a report deliverable only, not gateA or a claim that the
whole UI matches. A checkbox records its named action; it never grants acceptance.

## 3. Files and responsibilities

| Files | Responsibility / allowed edits |
| --- | --- |
| `src/ui/dialogs/LayerDialogs.cpp`, `.h` | Actual editor/Assign controls, text/field/footer rendering and transactional dialog wiring |
| `src/ui/LayerContextWidget.cpp`, `.h` | Context text/disclosure/scrollbar presentation and refresh state |
| `src/ui/PartsListWidget.cpp`, `LibraryCheckBox.h`, `NestingResultsWidget.cpp` | Missing/misaligned Library/Results controls, thumbnail/demand context and interaction states; retain native input/model roles; no font tuning |
| `src/ui/MainWindow.cpp`, `LayerReviewFixture.h`, `LayerReviewScene.cpp`, `LayoutDiagnostics.cpp` | Explicit capture-only contexts, actual geometry/layout diagnostics; no fake engine outputs |
| `src/core/project_layers.cpp`, `.h`; `src/ui/DocumentController.cpp`, `.h` | Only demonstrated in-scope behavior regressions; preserve identity/epoch/generation and atomic commits |
| `tests/test_project_layers.cpp`, `test_layer_ui.cpp`; `tests/CMakeLists.txt` | Meaningful behavior regression tests; do not add tests asserting paint constants |
| `tools/qt_desktop.py`, `tools/tests/test_qt_desktop.py` | Exact fixed build selector isolation for a new candidate, if needed |
| New `debug_output/qt-sl-closure-*` and `docs/reviews/qt-sl-closure-*` | Unique raw runs, images, pair viewer, findings and manifests; historical outputs never overwritten |
| Plan18/coverage, CURRENT/status and master/roadmap addenda | One active execution cursor; history and selected baseline kept intact |

## 4. Milestones and execution cursor

### M0 — reconcile sources and establish the task contract

- [x] Read R06 findings, selected SPEC/contract/mapping and current model/UI tests.
- [x] Pin current binaries and relevant source files in planning intake; no app input.
- [x] Create this plan and the 17-state/A24 coverage ledger; record existing evidence
  as existing, not a fresh test or image inspection.
- [x] Reconcile mutable roadmap/master/current/status without modifying frozen
  packages or old verification reports. Validate after the documentation edits.

### M1 — audit and fix dialog controls/layout/workflow

**Read:** R06 pairs and exact `qa/screens-r02/{editor,engrave,invalid,assign,no-selection}.png`
inside the frozen package. **Edit:** `LayerDialogs.cpp` and scoped artwork/resources
only when a measured difference warrants it. Current object names include `layerName`,
`layerColor`, `layerIntent`, `layerFeed`, `layerPower`, `layerPierce`, `layerApply`,
`layerCancel`, `assignSelected`, `assignAll`, `assignFilter`, `assignTarget`,
`assignApply`, `assignCancel`, `dialogHeader` and `dialogFooter`.

- [x] Open the exact approved images and R06 actuals; record each remaining delta
  with native pixel bounds, font/line box, palette, state, cause and target widget.
- [x] Preserve dirty R05/R06 processes. Reserve a sibling candidate output name
  such as `laser-tube-cam-ui-r07`; never relink an executable still running.
- [x] Before desktop input on that candidate, add its **fixed** helper selector
  with RED/GREEN isolation/CLI/path tests. Reject both older-build snapshots and
  foreign paths. No wildcard executable scope or arbitrary Windows input API.
- [x] Re-audit field/footer/checkbox/radio/disclosure completeness, placement and
  selected/disabled/error behavior. Fix structural/workflow defects; skip font
  tuning and accept similar meaningful icons. Do not redesign groups or change
  approved labels/capability semantics. Historical cosmetic work above is retained.
- [x] Build/capture the affected actual states; open native-size pairs, log findings,
  then proceed to the next measured issue without another routine approval request.
- [x] For a behavior regression discovered during visual work, add a failing named
  test to the existing UI/core suite before changing its behavior.

**Exit:** complete controls, usable layout and matching workflow in these five
supported dialog contexts, with capture and interaction evidence. Font differences
and allowed similar icons are ACCEPTED_COSMETIC. Missing images remain UNVERIFIED;
other unresolved defects remain explicit rather than becoming a whole-state PASS.

### M2 — context/shell and complete supported-state captures

**Edit:** `LayerContextWidget.cpp`, `PartsListWidget.cpp`, `NestingResultsWidget.cpp`
only where the measured issue is owned; capture fixture code only to reproduce
controller states. R06 thumbnail/demand correction is the regression starting point.

- [x] Audit/fix missing disclosure/scrollbar/context/footer/shell controls,
  thumbnail/demand/Results layout and interaction states; retain expanded/collapsed
  state across refresh. Do not spend iterations on font/glyph raster differences.
- [x] Reproduce part and result diagnostic contexts with the shared pA/pB,
  c1/c2/c3, rA/rB/rC fixture; compare exact `workspace.png`. Keep the closed-rB
  supplementary rendering labeled separately from exact approved PNG authority.
- [x] Add fresh final-candidate captures for metadata, all/filter, mixed, suggestions,
  intent, empty and result-inspection states. Update coverage one state at a time.
  Existing `layers-empty` opens an editor; it is not the approved plain empty
  workspace. Add a distinct capture-only empty-workspace context if needed.
- [x] Verify the stale fixture has selected locked rA, A+B stale/C fresh, correct
  part/content revisions and unchanged locks/order/placements before comparing it.
- [x] Inspect full1366×768 clients, dialogs and regional pairs. Inspect actual OCCT
  clients/framebuffers separately from the schematic. Different scene/capability/
  status context stays declared; do not mask controls or fake saved/solver events.

**Exit:** every supported state has an explicit visual result and original images;
imports/dirty boundaries remain visible in the ledger until their producer exists.

### M3 — close local behavior gaps and classify external dependencies

**Read/tests:** `test_project_layers.cpp`, `test_layer_ui.cpp`, `test_import_options.cpp`;
**source:** `project_layers.*`, `DocumentController.*`, `import_options.h`.

- [x] Walk all A01…A24 in the companion ledger. Existing tests prove their actual
  assertions only: flag toggles do not prove import mapping, fixture results do
  not prove production adapters, and Generate is not Save.
- [x] Check catalogue transaction/no-op/cancel,1…40Unicode-name validation/color,
  unset versus0, invalid numeric strings, protected roles, intent clearing,
  unused-layer edits and deduplicated per-part revision/stale reasons.
- [x] Check Assign selected/all/filter/Mixed counts, zero matches/changed0,
  pA/c1 versus pB/c1, duplicate refs, stale epoch/unknown target/generation/context/
  selection changes, busy/result/no-part rejection and view-only swatches.
- [x] For a missing local guard, add a focused RED test with unchanged before/after
  project state, implement minimally and rerun the named suite. Do not mirror style
  constants or rewrite existing ownership as a speculative refactor.
- [x] Record dependency rows for Create/default, import mapping/atomic append,
  result adapters/stale Nest/export/playback and dirty snapshot/New/Open. Each row
  names the missing producer, demonstrated limit, relevant master D/S/I/Q task,
  blocked acceptance IDs and next decision. Do not claim those rules completed.
- [x] Keep real preview unavailable until the assigned-layer W/mm/min/ms adapter
  is verified. Model storage of valid suggestions is not processing capability.

**Exit:** supported local behavior green with named evidence; fullV1 gaps stay OPEN
and routed into master tasks, without starting unrelated engine/persistence work.

### M4 — final binary verification and desktop workflow

- [x] Freeze product-source edits for a candidate; build Debug/MachineOFF, record
  exact path/SHA256 and confirm all captures/run receipts use that hash.
- [x] Run the relevant existing CTests once after the successful build; rerun only
  for new changes, failures or justified concerns. Use the actual discovered count.
- [x] Launch/select only the exact candidate; fresh list/capture/view before every
  input. Follow the desktop guide and current Computer Use skill. Pillow/GDI stays
  the working route; its success does not fix native screenshot timeout.
- [x] On an isolated agent QA fixture, verify editor8/validation/row switch/Cancel/
  protected Engrave; Select/Sort/Escape; Library checks versus actual selection;
  Assign Selected0/Selected1/All/filter/target8/no-op/disabledApply/pendingCancel;
  ApplyL1→L2/Craft0→1; reopen/postApply no-op/Cancel. Use supported single inputs.
- [x] Cover stale/locked/result branches through real app-owned interactions/tests
  when the desktop lacks production producers; explicitly label that evidence.
- [x] Open every selected actual PNG. Preserve failed receipts and refresh after
  an unknown input outcome; never replay blindly. Do not close dirty apps or save
  over user files. Record final part/demand/results/selection/layer/revision/modal.

**Exit:** final-hash supported behavior, usable captures and fresh visual review
are recorded separately. A new product hash invalidates inherited final-binary claims.

### M5 — consolidate one review delivery and checkpoint

- [x] Publish one new review folder: `REVIEW.html`, `FINDINGS.md`, `EVIDENCE.json`,
  `DESKTOP.html`, `DESKTOP-EVIDENCE.json`, comparisons and final coverage/gap ledger.
- [x] Inline review the actual source diff, native input/accessibility and capability
  guards. No agents; no delegation inferred from Full Access.
- [x] Verify hashes/local links/approved integrity; browser-load the review entry,
  comparisons and desktop viewer; open its screenshots. Do not treat link/hash
  checks as visual approval.
- [x] Update `OPEN-QT-REVIEW.html`, CURRENT/status and this ledger to the exact
  candidate, final app observation and remaining gates. Keep old reviews unchanged.
- [x] Report supported scope, actual test/manual results, unresolved states and
  implementation acceptance plainly. GateA remains OPEN while required flows are
  missing or visible differences need a user design decision.

## 5. Verified command forms and expected results

These are execution instructions, **not commands run in this planning turn**.
Use the present local SDK/cache; no downloads or system configuration changes.

```powershell
$slCmake = 'C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
$slCtest = 'C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/ctest.exe'
& $slCmake -S . -B out/build/windows-cam -DBUILD_MACHINE_MODE=OFF -DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r07
& $slCmake --build out/build/windows-cam --config Debug --target laser-tube-cam-ui core_tests layer_ui_tests --parallel 2
& $slCtest --test-dir out/build/windows-cam -C Debug --output-on-failure -R '^(ImportOptions|LayerAssign|LayerUi|PipelineState|ProjectLayers|SelectionManager|TubeInfoFormat)\.'
& 'C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe' -m unittest discover -s tools/tests -p '*desktop.py' -v
& 'C:/Program Files/nodejs/node.exe' docs/skills/inspire/scripts/inspire.mjs verify --project .
```

Expected: configure/build/test exit0; MachineOFF preserved; the tests' actual count
and complete stdout/stderr retained under a unique raw run. Initial R06 reports
60CTest/33helper tests; new counts may differ after meaningful additions.
Do not use PowerShellTee/stderr alone as a test-exit oracle; preserve the subprocess
exit code. No product build is required for this documentation-only plan delivery.

Capture entry points currently bind exact paths: `tools/capture-qt-workspace.py`
targets r02; `debug_output/qt-shell-r06/capture-r06.py` targets r06. Do not use either
to claim r07 evidence. Create a new fixed candidate runner or tested selector, use
unique attempts and pin `RUN.json` hashes. Capture states use `LTC_UI_REVIEW_STATE`;
schematic mode stays restricted to the two diagnostic workspaces. For metadata/
all/mixed/suggestions/intent/engrave/invalid/assign/no-selection/result/stale, the
existing `MainWindow::seedLayerReviewFixture` branch must be checked before reuse.

Use `tools/verify-qt-layer-fidelity.py` on each final manifest; the positional
argument is the actual new manifest path. It verifies hashes/links, not image review.
Use `tools/ui-review-browser.mjs` for the local review wrapper; native app input
continues through the guarded desktop route.

## 6. Autonomous loop, progress and stopping rules

1. Read cursor/registry/coverage; take the first uncompleted supported task.
2. Observe and measure; make one justified local change; run relevant verification.
3. Fix regressions before progressing; update evidence and continue without asking
   the user to approve each build, screenshot or known approved-scope correction.
4. Keep concise commentary during work (at least every 60 seconds) and checkpoint at
   milestone boundaries, before compaction/provider change or interruption.

Font-only differences and semantically equivalent similar icons are accepted under
the current user rule; do not start or continue cosmetic probe loops for them.
For remaining structural/workflow defects, after two attempted fixes of the same symptom without improvement, use systematic
debugging and change the diagnosis/measurement. After three measured local variants
without reducing a renderer residual, retain the finding and investigate another
supported region; do not repeat the same cosmetic loop indefinitely. This is a
diagnostic escalation rule, not permission to mark the residual PASS or the milestone
complete. Finish independent work while a real dependency awaits a decision.

Pause dependent work only for a missing product decision/new design, inaccessible
required tool/source, destructive action, or a dependency that cannot be resolved
inside this scope. Report the concrete blocker, failed evidence and available
alternatives. A session/resource interruption gets an exact checkpoint; elapsed time
or a filled checklist does not constitute completion. Full Access does not authorize
changing approved bytes, Windows security or processing a real machine.

At planning intake the runtime reports `danger-full-access`/approval`never`; future
sessions must check their actual permissions. Historical auto-review refusals remain
historical evidence and are not a reason to retry dirty app closure. App state is
last known from R06desktop26 at2026-11-12T01:10:55.188749+07:00; no fresh app observation
was made for this plan. Preserve both prior apps; observe before later input.

## 7. Evidence requirements and resume

Each executed milestone records baseline/state/reference hash, source/binary hash,
configuration, viewport/DPR/fixture/context, before/after PNGs opened, named tests/
actions, outcome, unresolved findings and actual app/file side effects. Keep visual
FAIL/UNVERIFIED/CONTEXT_MISMATCH/PASS distinct from build/behavior/integrity/engine.

Resume remaining **F02/F03/F04 visual corrections**; exact R07 desktop GDI follow-up
is recorded in §10, with text/result matrix still partial. A new product
hash requires new verification. M1/M2 visual findings are not closed. Do not reopen B01–B07
or request the existing R02 approval again. Product completion remains evidence-based;
Reports/advanced Craft are not automatic next actions from this plan.

## 8. Planning verification — 2026-11-12

[Documentation verification](../../../debug_output/settings-layers-longtask-plan-20261112/VERIFICATION.json)
records the final scoped links/hashes and raw logs. First verification exited 0:
7 documents, all 17 state IDs/exact PNG paths match frozen REVIEW_DATA, A01…A24 and
DEP-01…DEP-05 are unique and complete. All 24 protected intake files, including
registry, source/tests/helper and both binaries, retained their hashes.

Fresh read-only gates: 10 selected baselines / 1407 artifacts; historical R06
normalized manifest 134 hashes / 38 links and desktop manifest 67 hashes / 38 links;
all exited 0. These verify integrity only. No product build/test, new screenshot
inspection, browser/app observation or desktop input was performed for this plan.
Final report is refreshed after this verification note/checkpoint edit. Gate P is
complete; M1–M5 execution and full V1 acceptance remain open.

## 9. Execution checkpoint — R07, 2026-11-12

User approved executing M1–M5 inline/no agents. [R07 findings](../../reviews/qt-sl-closure-r07/FINDINGS.md)
and [coverage](settings-layers-v1-coverage.md) record actual results. M1 fields/control
measurements and M2 context/empty changes implemented; residual F01…F07 stay open,
including Intent missing scrollbar and empty Results text/column widths. M3 fixed
two demonstrated name-validation bugs and empty-context visibility after RED tests;
classified all dependencies. No full visual/engine acceptance.

Candidate Debug/MachineOFF SHA256c2f1062e…; buildexit0,68/68CTests,35/35helpertests.
18actual clients1366×768/DPR1/14exact pairs/2OCCT framebuffers opened. Same-hash/model/
viewport audit passed, protected old binaries unchanged. Product/source freeze pinned.

M4 desktop BLOCKED: sky.launch_app exact R07 returned “Computer Use was not approved
to use laser-tube-cam-ui-r07”; fresh fixed-r07 list[]. No alternative launch attempted,
no new desktop input/PNG. M5 review/checkpoint delivered with blocker; final desktop
viewer is an explicit pending report, not QA evidence. Plan18 remains IN_PROGRESS.
Next: open exact R07 via permitted route, fresh observe/QA; fix F02/F03/F04 and remaining
edges in current approved scope, new hash gets new verification. Do not relink a
running executable. No new design/engine/persistence approval inferred.

Final report verification: [FINAL-GATES](../../../debug_output/qt-sl-closure-r07-20261112/FINAL-GATES-CHECKPOINT.json),
normalized manifest195hashes/60links, blocked desktop manifest3hashes/60links/0states,
10selected baselines/1407artifacts. These are integrity/link receipts, not desktop,
visual or engine PASS. Browser3pages/18images/noerrors and3screenshots opened;
complete final source diff reviewed inline, including the last2tests. CURRENT/status/
master/roadmap/guide now route to exact R07 rather than the intermediate build.

## 10. GDI desktop follow-up — 2026-11-12

User opened exact R07; [desktop follow-up](../../reviews/qt-sl-r07-gdi01/REVIEW.html)
records37actual PNGs opened/36guardedreceipts. Selected0/1/All/filter0/1/8targets/
pendingCancel/ApplyL1→L2/Craft0→1/reopen/no-op/disabledApply/Librarychecks/Selectall/
SortEscape verified on hashc2f1062e…. No source edits/build/tests rerun;sourcefreeze
unchanged. Native text access still denied; desktop editor text validation/staging
and real stale/locked/multipart result flows remain UNVERIFIED. M4 matrix partial,
not a full behavior/visual/V1 PASS. Historical §9 launch blocker is preserved.
App left open dirty QAtriangleL2/Craft1; lastPNG39 at02:54:45+07. No later input.
Continue visualF02/F03/F04/edges under existing authorization; use a sibling output
for any new build because R07 is running. New hash needs new verification.

## 11. R08 visual correction checkpoint — 2026-11-12

R08 is a side-by-side output of the same Qt target (`laser-tube-cam-ui`) using
`LTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r08`; it is not a separate project or HTML
implementation. R07 remains preserved and was not relinked. Candidate SHA256 is
`7a87bfa1bddd4728a0b8f59463d14aadd9f216d53577978728112bc4ec6f6938`.

- F02 corrected with a real `QScrollArea` and native vertical scrollbar shown for
  the Intent-change state; the layer catalogue and footer stay fixed. A focused
  scroll/Cancel test was RED, then GREEN.
- F03 corrected with a native empty Results label and the measured empty-state
  column widths.
- F04 corrected by appending `— will be stale` when affected result count is nonzero.
- R08 app-owned Intent, empty-workspace and suggestions images were opened at
  1366×768/DPR1; receipts/layout files are under
  `debug_output/qt-workspace-r02/r08-*` and the manifest is
  `debug_output/qt-sl-fidelity-r08-20261112/R08-CHECKPOINT.json`.
- Verification: build exit0; scoped CTest59/59 PASS; helper36/36 PASS. R08 GDI
  desktop QA is NOT_RUN because the exact R08 window is not open; the open R07
  session remains the prior evidence. Strict visual F01/F05/F06/F07, desktop M4,
  dependencies and full V1/engine acceptance remain OPEN.

## 12. R09 regression/timeout correction — 2026-11-12

Latest [review](../../reviews/qt-sl-r09/REVIEW.html),
[findings](../../reviews/qt-sl-r09/FINDINGS.md),
[manifest](../../reviews/qt-sl-r09/EVIDENCE.json). Same Qt target, sibling output
`laser-tube-cam-ui-r09.exe`, Debug/MachineOFF, SHA256
`966f849e15bcd051d690d8aa25ddccd64653400f702e6096ce9916b625f99359`.

R08 scroll-container background/font/badge regressions corrected after actual
image/typography inspection. F02 real scrollbar/field sizing, F03 empty Results
label/columns and F04 stale suffix retained and verified in final R09 images.
Capture timeout traced to typed Qt slot receiving modelReset after derived Results
lifetime ended; actual GDI Debug assertion opened, regression RED then GREEN after
disconnect in destructor. Native Computer Use screenshot timeout remains separate.

Buildexit0; scopedCTest60/60; helper37/37;14sequential final-hash captures exit0
in5.6–11.8seconds.14native-size exact-reference pairs,14actual full clients and1OCCT
framebuffer opened. Browser2pages/28images/nooverflow/noJSerrors;3PNGs opened.
Strict visual F01/F05 residuals and full workspace CONTEXT_MISMATCH remain.
Three approved unsupported states and DEP-01…05/fullV1/engine remain OPEN.

R08 provenance corrected in new report: suggestions was intermediatehash, final
Intent/empty wrote images before timeout; old `ctest-final.log` is not test evidence.
Build ordering error in this turn overwrote original R08 executable; incident
recorded, no old R08 byte-preservation claim. R02/R06/R07 hashes unchanged. Subsequent
R09 builds wait configure completion and assert exact TargetName. Approved/prepared
and historical review/evidence bytes are unchanged.

M4 final-hash desktop NOT_RUN: fresh native inventory/fixed-r09 GDI list found no
Qt; exact `sky.launch_app` denied “Computer Use was not approved to use
laser-tube-cam-ui-r09”. No alternative interactive launch/input. User questioned
why manual opening was needed; explained native tool refusal versus diagnostic
capture launches. Once exact R09 is available through an allowed route, fresh
GDI list/capture/view and repeat editor/Assign/revision matrix. No new design or
engine approval is requested. M1/M2/M4/full acceptance remain incomplete; M5 is
an honest candidate delivery, not a PASS. No pending build/test/capture jobs.

Latest follow-up: exact native R09 launch retried at 2026-11-12T08:34:59+07:00
after explicit user steering; same tool denial, no further reason returned.
Fresh fixed-r09 GDI list is empty; no desktop input. Launch authorization is
already present. [Retry receipt](../../../debug_output/qt-sl-fidelity-r09-20261112/NATIVE-LAUNCH-RETRY.json),
[final integrity verification](../../../debug_output/qt-sl-fidelity-r09-20261112/FINAL-VERIFICATION.json).
Source/binary unchanged; desktop and visual/dependency gates remain open.

## 13. Native launch diagnosis - 2026-11-12

[Diagnosis](../../../debug_output/qt-launch-diagnosis-20261112/DIAGNOSIS.md),
[evidence](../../../debug_output/qt-launch-diagnosis-20261112/EVIDENCE.json).
Current runtime/session permission identity matched. Original Qt/R02/R06 are
allowed, R09 is absent; R06 had a successful native interactive launch. The newest
exact R09 launch was rejected at 08:43:13+07 and the user saw no prompt. App approval
is the identified blocker; missing-prompt reason remains UNVERIFIED. No permission
edit/alternative launch/product rebuild. Pending client Computer use settings
observation, then same-path native launch and fresh final-hash GDI matrix. M4 and
implementation acceptance stay OPEN; source freeze remains in force.

Client follow-up: user started ChatGPT after reboot; native inventory confirms
OpenAI.Codex26.1103.7773.0 running. Same-path retry at08:49:25+07 still denied.
User reports no Computer use settings entry. Next controlled test asks the user to
temporarily use Ask for approval instead of Full access, then one native retry;
approval_policy=never is only a missing-prompt hypothesis, not confirmed cause.
[Receipt](../../../debug_output/qt-launch-diagnosis-20261112/CLIENT-FOLLOWUP.json).
No self-granted access, alternate launch or source edits.

Latest recovery checkpoint: user reports Ask for approval selected. The intended
launch test failed during kernel-asset bootstrap before code execution. One JS
reset and fresh initialization, then the official cua_repl read-only entry, still
returned os error3. No further native launch/input occurred; mode hypothesis remains
INCONCLUSIVE. [Runtime receipt](../../../debug_output/qt-launch-diagnosis-20261112/RUNTIME-FAILURE.json).
Next recovery attempt: user reloads the VS Code window/tool host and retains the
selected interactive approval mode, then fresh initialization/same-path R09 launch.
No Windows reboot, permission-file edits or alternate launch. M4 remains incomplete.

## 14. R09 native launch recovery — 2026-11-12

User requested exact R09 retry after mode change and VS Code reload. The supported
`sky.launch_app` returned at08:57:36.209+07. Fresh native and unsandboxed fixed-r09
GDI inventories confirm the main window PID22384/HWND1050190, title`laser_asking`.
Binary remains SHA256`966f849e15bcd051d690d8aa25ddccd64653400f702e6096ce9916b625f99359`.
[Receipt](../../../debug_output/qt-r09-desktop-recovery-20261112/RECOVERY.json) and
[fresh PNG](../../../debug_output/qt-r09-desktop-recovery-20261112/02-confirm-main.png).

The actual fresh GDI PNG was opened: empty/clean workspace, no project/part/
selection/results/modal; preview unavailable. Full-window1382x744 includes native
frame; client viewport/DPR not measured. Zero desktop inputs after launch; capture
activates the main window. Console not automated. App left running. No source,
build/test, permission/security/provider changes or alternative launch. The native
screenshot timeout was not retested. Recovery followed both mode change and reload;
individual causality and original missing-prompt cause remain UNVERIFIED.

M4 launch selection is now verified for R09; final-hash editor/Assign/revision
matrix remains NOT_RUN. Fresh list/capture/view before input, then continue M4 and
measured F01/F05 corrections. Strict visual/full-workspace/dependency/engine gates
remain OPEN. No further manual app launch request is needed for this observation.

Full access follow-up: exact native launch returned immediately at09:07:23.509+07
under danger-full-access/approval never, without an approval block. New instance
PID21668/HWND919876 confirmed by native/GDI lists and an opened actual PNG; hash
remains966f849e.... Prior PID22384 instance preserved. No source/build/security/
permission edits or desktop inputs; desktop behavior matrix still NOT_RUN.
[Test receipt](../../../debug_output/qt-r09-full-access-20261112/RESULT.json).
This verifies existing R09 in this session, not future executable identities.

## 15. Process lifecycle rule and Full access retest — 2026-11-12

User requested closing processes after use. The rule is recorded in project
AGENTS.md and the Qt desktop guide: inventory/reuse, track exact test PID, close
unused clean agent-created instances, prefer graceful exit, wait/verify, preserve
unsaved data and record any reason to keep an app open.

Exact Full access native launch returned at09:19:56.414+07 without an approval block,
creating PID18676/HWND788794. Its exact-hash GDI image was opened; clean test process
then stopped with an exact guard. Earlier PID21668 exited after Alt+F4; an immediate
window list was stale, and the later Stop-Process was not reached because the PID
was already absent. Initial PID22384 was freshly captured/viewed clean and closed
normally by native Alt+F4 at09:23:19.515+07. After a two-second wait, process count0
and GDI list[] confirm **no R09 remains running**.
[Lifecycle receipt](../../../debug_output/qt-r09-full-access-20261112/RETEST.json).

Native screenshot was retried and failed `FrameArrived timed out`; GDI remains
usable. No product source/build/test/security changes. M4 behavior QA stays NOT_RUN,
visual/context/dependency/engine gates OPEN. Resume with fresh inventory and exact
launch; close unused test processes afterwards. Prior open-app notes are historical.

## 16. Supported-slice QA/review delivery — 2026-11-12

[Current review](../../reviews/qt-sl-r09-ui-workflow/REVIEW.html),
[findings](../../reviews/qt-sl-r09-ui-workflow/FINDINGS.md),
[desktop](../../reviews/qt-sl-r09-ui-workflow/DESKTOP.html).
M1/M2 structural/state audit:11dialog regions and Library/Results hierarchy checked;
no demonstrated new controls/layout defect;fonts/icons ACCEPTED_COSMETIC.
M4:54GDI PNGs/45guarded receipts/6native keyboard/text inputs;editor validation/
staging/Cancel/roles/no-op,AssignSelected0/1/All/filter/target8/no-op/Cancel/Apply/
Craft0→1/reopen,Librarychecks/viewL4/metadata/Craft unchanged;LibrarySort/Escape
verified on clean supplemental empty app. Detailed limits are in desktop report.
M5:new report/17states/desktop viewer delivered;manifest274files/124links,
10approved baselines,3browser pages/82images all checked;3rendered PNGs opened.
No product-source edits/build/tests rerun in this QA-only pass;prior exact-hash
buildexit0/CTest60/60/helper37/37 remain prior evidence.10freeze entries match.
Both QAprocesses closed gracefully;final inventory0. Native screenshot not retested.

GateV:11dialog regional controls/layout/states verified;full workspace context OPEN.
GateB:supported editor/Assign behavior verified with named desktop/test boundaries.
GateR:review delivery ready. GateD identifies missing producers;DEP-01…05 remain OPEN.
GateA fullV1/engine remains OPEN.3missing states(import/import-blocked/dirty) are not
waived or implemented by this report. No original approval or master checklist changed.
Next dependency priority is foundation/import bridge(DEP-01/02),through a separate
scoped plan. Do not treat this as authorization to start Reports/advancedCraft or I/O.
