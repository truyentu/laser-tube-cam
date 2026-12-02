# Part library / Create / Import continuation

> Execute inline with executing-plans; no agents, commits or worktrees.

Goal: continue the authorized Settings/Layers long task beyond the R09 supported-slice audit. Implement DEP-01/02 against selected R02 and B07, preserving approved packages.

Architecture: extend TubeDocument with per-part source worksets keyed by the existing LayerPart IDs. LayerProject remains the sole catalogue/binding/revision owner. The existing active TubeDocument fields are the engine workset; switching sources restores source data and invalidates derived preview caches, without content edits. Library rows emit stable IDs independent of sort order. No parallel CamProject model or disk schema.

Authority: APPROVALS selects TK-LAYERS-008-SL-R02-P1 (CONTRACT §3, A05/06/19/20), TK-PART-001-B07-R01-P1 (TK-F02/03/04/13/14) and TK-IMPORT-001-B02-R01-P1. User explicitly requested continued full-task implementation on 2026-11-12. Font differences ignored; equivalent icons permitted.

Delta: enable real multipart rows/demand/current-part selection, append imports/Create rather than replacing Library, expose approved staged Circle wizard and mapping states. Keep ribbon/panels/Results columns and catalogue unchanged. Real OCCT geometry differs from schematic target and must be assessed separately.

- [x] M1 RED: import twice must preserve first ID/binding/epoch/results, append exactly once and invalidate old drafts; failure must preserve state. Add active-part and sorted-row identity/demand regression tests.
- [x] M1 implement source workset storage, atomic append, active ID switching, demand 0..9999, per-current-part selection and binding access. Preserve unrelated sources and result locks/order; append marks existing results stale once.
- [x] M1 build/test controller and actual candidate; verify two source rows, switching, Assign and no automatic stages.
- [x] M2 implement staged Circle chooser/diameter/parameters with Back/Cancel/validation, real preparation only, L1 defaults independent of view. Unsupported end geometry remains explicit capability failure rather than silent flattening.
- [x] M2 verify wizard controls/layout against exact selected B07 PNGs, invalid/Cancel and atomic append on actual Qt.
- [x] M3 inspect reader provenance; preserve source keys/contour membership before mapping, structural mixed-layer rejection even OFF, unknown-key acknowledgment, invalid-target atomic failure and capability-aware UI.
- [x] M3 exercise import and import-blocked R02 states, mapping ON/OFF/Cancel/append/assignment defaults and no automatic Craft/Nest/Sort.
- [x] Final build + focused regression suites + exact executable/hash + app-owned captures; close QA processes when unused and update CURRENT/status with actual remaining dependencies.
- [ ] Native GDI desktop QA on R11 — blocked by Computer Use executable approval denial; do not bypass security.

## M4 — in-memory snapshot / New coordinator (DEP-03 continuation)

- [x] Add `DocumentSnapshot` deep-copy capture/restore around the authoritative `TubeDocument`; restore clears selection/result context/playback, resets active view to L1, restores current PartId and dirty marker, and rejects busy late restore.
- [x] Add `newProject(discardChanges)` guard. Dirty state requires an explicit discard decision; New clears Library/LayerProject/results/selection and returns to clean L1. Disk Save/Open remains disabled until a versioned LTCP contract is approved.
- [x] Verify focused snapshot/New tests and full CTest on R12; capture the real empty workspace after the new build. Native desktop input remains unavailable for R12 because the executable has not been approved by Computer Use.
- [ ] M5: harden snapshot replacement (monotonic live generation, structural validation before mutation, selected source loading and derived-cache invalidation). Three regression tests reproduced real failures before the fix; focused 5/5 now pass.
- [ ] M6: implement approved B06/B07 session-memory Save/Open and R02 dirty Save/Discard/Cancel coordinator. Invalid name and Cancel preserve the live document; canceling Save clears pending destination. No disk serializer/schema is needed for this approved memory-only scope. Disk LTCP remains behind the separate G0 contract.
- [ ] M6: build/test actual Qt; capture dirty/save/invalid/open/restored states and inspect against selected R02/B06. Native desktop acceptance remains separate.
- [ ] M7: correct multipart Library demand summary/reentrant signals and active-part viewport colors. Rebuild final candidate, run relevant regressions, capture actual source context.
- [x] DEP-04 boundary slice: add assigned-layer-only resolver for W/mm/min/ms, Engrave no-pierce, mixed-layer rejection and explicit engine capability. Legacy global/default ProcessParams remain blocked; resolver tests pass 2/2. This is a capability gate, not engine acceptance or geometric preview output.
- [x] DEP-05 guard slice: add read-only `checkResultAction` for Nest/Sort/Export/Playback and expose it through `DocumentController`. Stale results block every action; locked results block replacement/reorder without unlocking; missing parts and empty order/placements reject. Test 1/1 and full CTest pass. No result mutation or legacy pipeline relabeling.
- [ ] DEP-05 operations: implement bounded result/Nest/export/playback commands and wire the truthful disabled/action states. Keep this separate from legacy `PipelineRunner` and disk LTCP/G0. Do not claim full V1 from this partial receipt.

## M10 — R23 bounded Auto Nest producer and UI

- [x] Add `NestRequest`/`buildAutoNest` as a bounded length-only producer. Validate positive stock, non-negative gap, reserved tail smaller than stock, non-empty scope and source contour availability. Replace unlocked results atomically, retain locked rows, increment one content revision and leave machine/geometry acceptance out of scope.
- [x] Add B04-shaped `NestDialog` wired to the Nest ribbon action. All/Checked scope, editable section stock length, spacing, reserved tail, Confirm/Cancel and invalid-tail error are visible in the reviewed shell. Invalid Confirm preserves the model; app-owned diagnostic fixture supplies explicit part names/profile lengths.
- [x] R23 full build and CTest **217/217**; binary SHA256 `506cf0a8cd2801e44d211a5a19fd81a52fa1f05c9df84964df2103bc4994d235`; captures `r23-nest-dialog2` and `r23-nest-invalid2` opened, child exits 0.
- [ ] Per-section stock policy, insufficient-capacity UI, manual stock/placement, geometric Nest and production engine capabilities remain OPEN. This producer is not OEM solver acceptance.

## M11 — R24 bounded Manual Sort and result-only playback

- [x] Enable only Manual sort from the result menu. `ManualSortDialog` stages a result-owned contour permutation with Move up/Move down, Finish and Cancel; stale/locked/busy guards remain authoritative. Y-axis and face strategies stay disabled until geometry/placement identity is available.
- [x] Configure result context playback from `prepareResultPlayback` as an ordinal review-only timer/seek strip. It does not invoke `AnimationController` machine paths or claim geometric timing/kinematics; Stop retains the current ordinal position.
- [x] R24 build/test/capture verified: full CTest **218/218**, binary SHA256 `97edbc7f4c31147de853a01a8e9d5737ee88225196649487d9da9bbb36b42686`, viewed `r24-sort-menu`, `r24-manual-sort` and `r24-result-playback` captures, child exits 0.
- [ ] Manual placement stock, per-section stock semantics, Y/face strategies, full result producers, normal/arc engine capability and disk LTCP/G0 remain OPEN.

## M12 — R25 bounded manual stock / placement continuation

- [x] Add producer-owned `ManualStockDialog`: staged stock length, spacing and reserved tail; Confirm appends one empty stock and Cancel/invalid input preserve the live project.
- [x] Add result-context `Place part` action with controller guards for one checked source, fresh/unlocked result, remaining demand and capacity. Placement updates the result atomically and leaves requested demand unchanged.
- [x] Fix the result-context button layout after the new action exposed clipping: Export current result and Sort current keep their labels, while Place part occupies a second row. Regression test covers the non-overlapping rows.
- [x] R25 configure/build/capture verified: full CTest **219/219**, SHA256 `70bdc3e144637ddfce8efa8bd16733d5be5db36c35f9adb2a85a5cef2a9d784c`, captures `r25-manual-stock` and `r25-manual-place` viewed, children exit 0.
- [x] R26 is the final candidate after correcting the diagnostic Nest assertion to match the bounded producer. Full CTest remains **219/219**, SHA256 `ae8b0b7545eeec4f0002da871aab5806318e902967ad7314db05cf21b8cd3edf`; shell checker passes for both R26 capture states and [R26 review](../../reviews/qt-part-bridge-r26/REVIEW.md) records the evidence.
- [x] R27 byte-pins the last tested build after the timestamp-bearing binary changed on a verification rebuild. SHA256 `39b43cc1b8a2546131bf6630f3750df5a5dcd26a506507b56f9070a06ff42888`; captures and fresh-copy shell checks are recorded in [R27 review](../../reviews/qt-part-bridge-r27/REVIEW.md). No rebuild occurred after pinning.
- [ ] Native desktop QA, per-section stock semantics, placement move/remove/rotation, geometric Nest, Y/face Sort, full result producers, normal/arc engine capability and disk LTCP/G0 remain OPEN.

## M13 — R28 audit → R29 stock and placement fidelity correction (active)

Exact authority: B04 `screens/nest.png`, `nest-selected.png`, `nest-invalid.png`,
`nest-insufficient.png`, `manual-stock.png`, `placement-menu.png` and TK-N01…N06;
B07/R02 remain shell authority. On resume the old Nest/Manual stock dialogs were
found to omit approved fieldsets/options and use different arrangements. Correct
those controls/layouts in this milestone; earlier regional PASS claims do not
establish those missing controls. Do not freeze a new design.

- [x] Per-source stock lengths and availability with atomic invalid/insufficient
  rejection; retain locked demand once and separate full/partial stock patterns.
- [x] Restore Applied to, stock table, Tail placement, Nest parameters, Common-line
  groups and Confirm/Cancel geometry from B04. Unsupported geometric options stay
  visible/capability-disabled, with an explicit tooltip; rotation remains deferred.
- [x] Use producer-owned stable placement IDs and an interactive Pn strip opening
  the approved three-action Earlier/Later/Remove menu. Closing it is a no-op;
  invalid/stale/locked/busy edits are atomic. No unapproved rotation/editor dialog.
- [x] R29 build, focused/full tests, actual final-binary captures and regional
  side-by-side inspection, exact hashes, process cleanup and updated checkpoint.

R28 audit: build exit0 / CTest230/230, but nine viewed captures found real visual
defects; see [audit](../../reviews/qt-part-bridge-r28/REVIEW.md). R29 fixes inherited
QSS borders, duplicate stock cell text, three-card Library height, profile/demand
captions, current result selection and hidden Pn children. Tests reproduce demand,
strip visibility and Manual stock current-context errors before fixes. R29 build
exit0, hash `0189a30e7cce163b4f549513978ae084b9feaf44a19ef988f9345e3d9a899cb8`,
CTest233/233; all nine captures inspected and scoped GDI placement QA recorded in
[R29 review](../../reviews/qt-part-bridge-r29/REVIEW.md). GoogleTest discovery timeout30 only
accommodates Qt startup under build load; test assertions/timeouts are unchanged.

Remaining distinctions: stock rows and empty-stock source anchors currently use
PartId; shared stock grouping and same-profile insertion across distinct source
IDs are still OPEN. Rotation is metadata-only in core and deferred in UI. Native
move/remove/rotation outcomes remain OPEN; target actions follow approved B04.

### M13 follow-up — R30 result-context presentation

- [x] Restore the B04 Current context stock accounting lines from the current
  result only; absent/invalid stock stays explicitly unavailable.
- [x] Present generated contour order as compact ordinals from producer placement
  contour identity, keeping the command IDs/order/revisions unchanged. Existing
  short diagnostic contour IDs retain their meaning.
- [x] Missing-stock/reversed-producer regression checks RED→GREEN; sequential R30
  build exit0, CTest235/235, policy41/41, five viewed normalized captures and shell
  checks. Exact hash420588a8…; [R30 review](../../reviews/qt-part-bridge-r30/REVIEW.md).
- [x] R30 scoped desktop smoke/cleanup: initial prelaunch interrupted by physical
  Escape; resumed2026-11-13 on same pinned hash.17 GDI PNGs viewed; Manual stock
  Cancel/Confirm/current, Place/excess demand, P1 Close, Remove/reinsert and Current
  context verified. Agent PID8060 closed/exit verified. See R30 DESKTOP.md.

This is a correction of approved presentation, not a new design or solver scope.

### Shared-section follow-up — source audit complete, contract next

User authorized R30 closure then native shared-stock survey on2026-11-13.
No further product implementation in this source-only continuation.

- [x] Read manual text/full images63–65; test native same-section L100/L200,
  different-section D80, Auto/manual sharing, disabled mismatch, Cancel, locked
  insertion and Auto retention.49 PNGs opened; coverage/evidence validators PASS.
  Source: `docs/ui-reference/tubekit/shared-stock-20261113/`.
- [x] Audit per-PartId rows/policies, per-source Auto patterns, manual PartId
  equality and blanket lock guard. Selected B04 permits manual locked-row edits;
  native insertion now observed. Preserve R02/B07 stale retained-lock rejection.
- [x] Finalize bounded implementation contract/control delta map: section key
  independent of source identity/length, shared availability, per-source demand,
  mixed patterns, lock/manual exception and atomic failures. Full compatibility
  and multiple stock-length pool semantics are bounded in plan20, not OEM proof.
- [x] Implement/test actual Qt; verify final binary and actual-vs-approved regions
  with same context, then close QA processes. Fonts ignored/equivalent icons accepted.

Before large builds, check disk (latest C: about0.19GB free); no overlapping builds
or deleting artifacts without specific authorization.

Continuation contract/execution: [plan20](20-shared-section-stock.md); user explicitly
authorized direct Qt edits. R31 bounded shared-section implementation/QA is closed:
CTest246/246, helper42/42, normalized regional review and scoped desktop smoke;
full workspace/result3D and production engine remain OPEN. See CURRENT and
[R31 review](../../reviews/qt-shared-section-r31/REVIEW.md).

## M8 historical continuation

- R20 exact binary SHA256 `54fd974b2183b4aa006198a3ca0cf5c9186d74cd5cc25be6ce5d2d949ff2f178` verified on disk. LastTest.log records 208 passed/0 failed (12:43); old LastTestsFailed.log is from 08:16, not this run.
- Three actual R20 app-owned captures opened: empty, schematic fresh rB result, stale locked rA. Each child exited 0; no native desktop input. Fresh result Export opens a generic message box and Sort current commits immediately: incomplete approved B06/B05 workflow.
- Authority/mapping: B06 `export-current` 620×400 centered at (373,184), `export-invalid` 620×440, B07 `export-preview` 820×524 at (273,122). Preserve title31/header96, scope/name/summary/error/footer and Build preview/Done/Cancel. Context Export and File menu route to the same staged dialog. Current versus checked result IDs stay independent. No serializer or implicit Nest.
- [x] RED: empty result Sort incorrectly succeeds; Results checkbox lacks user-checkability. Logs `r21-empty-sort-red.log`, `r21-checks-red.log` under `debug_output/qt-part-bridge-r10/`.
- [x] Implement staged Export name/scope/validation/read-only preview, Cancel/context-generation guards, and checked IDs from actual Results.
- [x] Replace context's implicit Sort with explicit strategy selection; unsupported geometric/manual modes remain capability-gated until implemented. Never describe a lexical ID reorder as geometric Y optimization.
- [x] R21 build exit0; full CTest212/212; nine actual app-owned images opened, all children exit0. Receipt `debug_output/qt-part-bridge-r10/R21-RECEIPT.json`. Dialog controls/layout region verified; full state CONTEXT_MISMATCH. Stock data / real producers / manual Sort / playback / native desktop remain open.
- [ ] Update CURRENT/status and evidence with all remaining DEP-04/05 and full-workspace gates; continue authorized work after this internal checkpoint.

## M9 — result-owned stock accounting and Results adapter (active)

- [ ] RED tests: validate optional producer-owned stock (repeats/length/gap/tail/used span; mm), summary exposes exact data, Results renders authoritative result IDs and keeps checks by ID across insert/refresh/remove.
- [ ] Store optional `ResultStock` on existing LayerResult; keep unknown data absent. Validate at action/snapshot boundaries; remnant derives from stock minus used span and includes reserved tail. No second model, solver or disk schema.
- [ ] Populate only diagnostic fixture stock with explicitly transcribed values; table/context/export must read the same result-owned record. Do not calculate real Nest output from fixture geometry.
- [ ] Wire real lock/unlock with stopped/no-op/revision guard; stale unlock must remain possible; checks and current row stay independent. Preserve sources/Craft/order/placements.
- [ ] Build R22, relevant tests + final captures/compare, close agent-created processes, refresh checkpoint/evidence. Manual Sort, result-only playback, Nest producer and DEP-04 engine remain separately open.

Verification commands use the installed Visual Studio CMake executable and existing windows-cam build directory. Configure output name r11 before the first app build, preserving r09. Test target layer_ui_tests links real pipeline/import; source-only operations must not generate downstream outputs. Evidence under debug_output/qt-part-bridge-r10. No hardware, serializer or format/version claims.


## Execution receipt ? 2026-11-12

- R11 configure/build completed exit 0 with `laser-tube-cam-ui-r11.exe`, SHA256 `FB86F73BD8857B979119B5EF06E3B2FB7222335D5AB5147E5B72CF693E8899E9`; R09/R10 preserved.
- CTest on the updated source passed 191/191. Focused UI/controller suite passed 16/16; helper suite passed 15/15; mapping core suite passed 2/2; import suite passed after mixed-segment guard.
- App-owned captures (all viewed): `debug_output/qt-workspace-r02/r11-circle-chooser/`, `r11-circle-diameter/`, `r11-circle-parameters/`, `r11-circle-created/`, `r11-import-mapping/`, `r11-import-blocked/`. These use real Qt widgets/controller and exact source fixtures; they are regional implementation evidence, not frozen approval.
- Native Computer Use launch of R10 was denied because the executable was not approved; no R11 desktop launch was attempted. GDI/native desktop acceptance is UNVERIFIED for R11.
- Remaining: DEP-03 snapshot/dirty/persistence, DEP-04 assigned-layer preview adapter, DEP-05 production results/Nest/export/playback, real source capability verification and strict full-workspace context.

## M4 receipt ? R12

- R12 configure/build exit 0, `laser-tube-cam-ui-r12.exe`, SHA256 `647AE032AA8CEFB2237A7DCC0835016E35A10248A1260D4AEAC8328DC37AC90D`; prior binaries preserved.
- Full CTest exit 0: **193/193**. Snapshot/New focused tests passed; full UI/controller suite is included in CTest.
- App-owned `debug_output/qt-workspace-r02/r12-new-empty/client.png` opened. No R12 process remains.
- Native Computer Use launch remains unverified/blocked by executable approval denial; no security or provider changes.

- R13 build exit 0 after adding app-owned New workflow diagnostic; `r13-new-after-circle/client.png` opened and shows empty Library/Results, no source part, active L1. No R13 process remains.
