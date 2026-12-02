# Settings/Layers V1 — historical R07/R09 coverage ledger

**Current status2026-11-13:** use [Qt capability status](../../QT_CAPABILITY_STATUS.md)
and [R40 final coverage](../../reviews/qt-workflow-v1/COVERAGE-FINAL.md).
Plan22 reconciled later implementation/tests/desktop evidence. R07/R09 pending
rows and the older “current/next” statements below retain historical context;
they do not override the latest final dispositions or approval registry.

Updated: 2026-11-12, final-binary supported UI/workflow QA VERIFIED with explicit limits.
Latest supplement below selects [current review](../../reviews/qt-sl-r09-ui-workflow/REVIEW.html);
older R07/R09 pending/strict-font rows are historical. Execution authority:
[plan18](18-settings-layers-v1-closure.md). Approval authority:
[registry](../../APPROVALS.md), TK-LAYERS-008-SL-R02-P1. This ledger records evidence
coverage and gaps; it grants no new approval or acceptance.

**Current acceptance rule:** [UI fidelity](../../ui-inspire/UI-FIDELITY.md), user
decision2026-11-12. Prioritize complete buttons/controls/screens, approved layout
and workflow. Font differences are ignored; similar meaningful icons are allowed.
Record these portions as ACCEPTED_COSMETIC; no new font probes/tuning. Missing UI,
clipping/overlap, wrong states and workflow still require fixes. Historical strict
visual findings below are retained; the policy update alone grants no state PASS.

## Evidence basis and status meaning

Current execution: [R09 findings](../../reviews/qt-sl-r09/FINDINGS.md) and
[14state final-hash manifest](../../reviews/qt-sl-r09/EVIDENCE.json). Buildexit0,
scopedCTest60/60,helper37/37;14pairs/14fullclients/1OCCT framebuffer opened.
R08 field regressions and capture teardown assertion fixed. Font-only portions of
F01/F05 are now ACCEPTED_COSMETIC; structural/workflow portions need re-audit.
Workspace CONTEXT_MISMATCH remains. Exact R09 native launch/GDI capture/close now
verified under Full access; final-binary editor/Assign desktop QA NOT_RUN.
[Lifecycle receipt](../../../debug_output/qt-r09-full-access-20261112/RETEST.json).
FullV1/engine/DEP-01…05 OPEN. Latest state disposition is in the R09 section below.

Prior execution: [R07 findings](../../reviews/qt-sl-closure-r07/FINDINGS.md),
[14state+4supplemental manifest](../../reviews/qt-sl-closure-r07/EVIDENCE.json),
[desktop blocker](../../reviews/qt-sl-closure-r07/DESKTOP.html),
[68/68 CTests](../../../debug_output/qt-sl-closure-r07-20261112/candidate01-tests.log).
SHA256c2f1062e…;35/35 helper tests.18actual clients/14exact pairs/2OCCT framebuffers
opened. Strict visual FAIL. Historical launch blocker is superseded for GDI desktop access by the follow-up below.
Below R06 evidence remains history; each state now has a current R07 disposition.


[R06 manifest](../../reviews/qt-shell-r06/EVIDENCE.json),
[findings](../../reviews/qt-shell-r06/FINDINGS.md),
[desktop](../../reviews/qt-shell-r06/DESKTOP-EVIDENCE.json) and
[gates](../../../debug_output/qt-shell-r06/FINAL-GATES-R06.json) are existing evidence,
not new runs in this planning turn. R06 hash57167c49…; 60/60 relevant CTests and 33/33 helper
tests were reported in that run. Images are not reclassified as freshly inspected.

- `EXISTING_EVIDENCE`: a prior run or inspected test source covers the named portion;
  exact coverage and final-hash repetition still follow plan18.
- `NEEDS_FINAL_CAPTURE`: no matching normalized image in R06 final matrix.
- `PARTIAL`: only a portion of the accepted rule is currently evidenced.
- `DEPENDENCY_OPEN`: a required producer/flow is absent or not established.
- Visual results use UI-FIDELITY's FAIL/UNVERIFIED/CONTEXT_MISMATCH/PASS separately.
  No state below is given a new visualPASS by this documentation audit.

## All 17 approved states

The table in this section preserves R07 history. The R09 supplement below selects
current evidence without transferring old desktop verification to the new hash.

Reference root: `docs/approved/TK-LAYERS-008/SL-R02-P1/`.
Reference paths below are relative to that frozen root. Do not regenerate them.

| State | Exact reference PNG | Prior R07 evidence / remaining gap |
| --- | --- | --- |
| SL-workspace | qa/screens-r02/workspace.png | R07 final01-workspace: actual client/exact pair opened; FAIL; F01/F05 glyph/control edges. Normalized fixture; separate GDI QA-triangle coverage below. |
| SL-empty | qa/extra-r02/empty.png | R07 final01-empty: actual client/exact pair opened; FAIL; F03 missing empty-results text/column widths. Normalized fixture; separate GDI QA-triangle coverage below. |
| SL-editor | qa/screens-r02/editor.png | R07 final01-editor: actual client/exact pair opened; FAIL; F01/F05 glyph/control edges. Normalized fixture; separate GDI QA-triangle coverage below. |
| SL-metadata | qa/screens-r02/metadata.png | R07 final01-metadata: actual client/exact pair opened; FAIL; F01/F05 glyph/control edges. Normalized fixture; separate GDI QA-triangle coverage below. |
| SL-invalid | qa/screens-r02/invalid.png | R07 final01-invalid: actual client/exact pair opened; FAIL; F01/F05 glyph/control edges. Normalized fixture; separate GDI QA-triangle coverage below. |
| SL-assign | qa/screens-r02/assign.png | R07 final01-assign: actual client/exact pair opened; FAIL; F01/F05 glyph/control edges. Normalized fixture; separate GDI QA-triangle coverage below. |
| SL-all | qa/screens-r02/all.png | R07 final01-all: actual client/exact pair opened; FAIL; F01/F05 glyph/control edges. Normalized fixture; separate GDI QA-triangle coverage below. |
| SL-mixed | qa/screens-r02/mixed.png | R07 final01-mixed: actual client/exact pair opened; FAIL; F01/F05 glyph/control edges. Normalized fixture; separate GDI QA-triangle coverage below. |
| SL-no-selection | qa/screens-r02/no-selection.png | R07 final01-no-selection: actual client/exact pair opened; FAIL; F01/F05 glyph/control edges. Normalized fixture; separate GDI QA-triangle coverage below. |
| SL-suggestions | qa/screens-r02/suggestions.png | R07 final01-suggestions: actual client/exact pair opened; FAIL; F04 stale impact suffix. Normalized fixture; separate GDI QA-triangle coverage below. |
| SL-intent | qa/screens-r02/intent.png | R07 final01-intent: actual client/exact pair opened; FAIL; F02 missing scrollbar/field width. Normalized fixture; separate GDI QA-triangle coverage below. |
| SL-engrave | qa/screens-r02/engrave.png | R07 final01-engrave: actual client/exact pair opened; FAIL; F01/F05 glyph/control edges. Normalized fixture; separate GDI QA-triangle coverage below. |
| SL-result | qa/screens-r02/result.png | R07 final01-result: actual client/exact pair opened; FAIL; F01/F05 glyph/control edges. Normalized fixture; separate GDI QA-triangle coverage below. |
| SL-stale | qa/screens-r02/stale.png | R07 final01-stale: actual client/exact pair opened; CONTEXT_MISMATCH; selected lockedrA/A+Bstale/Cfresh verified; full OCCT/status/log differ. Normalized fixture; separate GDI QA-triangle coverage below. |
| SL-import | qa/screens-r02/import.png | DEPENDENCY_OPEN: complete source→target mapping dialog/reader and atomic multipart append not established. |
| SL-import-blocked | qa/screens-r02/import-blocked.png | DEPENDENCY_OPEN: mixed-segment source mapping/acknowledgment structural pipeline not established. |
| SL-dirty | qa/screens-r02/dirty.png | DEPENDENCY_OPEN: dirty destination/snapshot/New/Open coordinator not implemented by the layer slice. |


### GDI desktop follow-up on the same R07 hash

[Report](../../reviews/qt-sl-r07-gdi01/FINDINGS.md) and
[37images/36receipts](../../reviews/qt-sl-r07-gdi01/EVIDENCE.json): editor8/L8protected/
Cancel/nochangesdisabled;Selected0/1/All/filterCutoff0/Hole1/8targets/pendingCancel;
Librarychecksoff/on/Selectall1/SortEscape;ApplyL1→L2/Craft0→1/reopen/no-op/disabledApply.
Native text access remains denied; desktop text validation/editor row staging and real
stale/locked/multipart results remain UNVERIFIED. No source edits/new tests here.
This is an actual QAtriangle fixture, separate from normalized pA/pB/R02 contexts.
GDI success does not grant strict visual/fullM4/V1/engine acceptance.

## A01…A24 contract trace

The authoritative expected outcomes remain in
[frozen CONTRACT §8](../../approved/TK-LAYERS-008/SL-R02-P1/CONTRACT.md).
The middle column preserves prior evidence/source coverage; the right column records actual R07 tests/captures and their limits. Core file:
`tests/test_project_layers.cpp`; Qt/controller: `tests/test_layer_ui.cpp`.

| Acceptance | Evidence source / precise limit | Next verification / owner |
| --- | --- | --- |
| A01 catalogue8/roles/clean | ProjectLayers.StableEightAndProtectedIntents; R06 editor/empty desktop | R07: StableEightAndProtectedIntents PASS; capture swatch exclusivity guards PASS; current producer/clean semantics still scoped. |
| A02 metadata Apply | ProjectLayers.MetadataOnlyAndNoOpKeepCraftAndResults; LayerUi.InvalidApplyStaysOpenAndValidMetadataCommitsOnce | R07: MetadataOnlyAndNoOpKeepCraftAndResults + InvalidColorIntentAndRawControlsNeverPartiallyCommit PASS; metadata capture inspected; desktop pending. |
| A03 invalid catalogue | InvalidLaterRowRejectsWholeCatalogue; UI invalid-name case | R07: NameLengthUsesTrimmedUnicodeCodepoints/MalformedUtf8NamesRejectWholeTransaction RED→GREEN; invalid colors/intent/raw controls atomic PASS. Invalid screenshot inspected. |
| A04 drafts/Cancel/no-op | LayerUi.RowSwitchAndCancelDiscardWholeDraft; core no-op | R07: RowSwitchAndCancelDiscardWholeDraft/MetadataOnlyAndNoOpKeepCraftAndResults PASS; desktop Cancel/Escape pending. |
| A05 view versus Create default | EmptySelectionDuplicateRefsAndViewAreHarmless; busy-view test; syncLayerTopology binds recognized contours L1 | R07: View-only swatches diagnostic checks PASS; complete Create/default multipart producer DEP-01 OPEN. |
| A06 selected identity/stale | MixedCountsFilterNoOpAndScopedIdentity; foreign-ref atomic test; final-hash L1→L2 desktop | R07: MixedCountsFilterNoOpAndScopedIdentity and stale final fixture checks PASS; production multipart bridge DEP-01 OPEN; desktop pending. |
| A07 all/filter/count scope | Core Mixed/filter test; LayerUi.AllHoleFilterAndChangedContextCannotCommit | R07: AllHoleFilterAndChangedContextCannotCommit + MixedCountsFilterNoOpAndScopedIdentity PASS; final all/Hole capture1match/1change/L3 inspected; desktop pending. |
| A08 empty/no-op | EmptySelectionDuplicateRefsAndViewAreHarmless; AssignUsesCapturedSelectionAndSameTargetIsNoOp | R07: EmptyFilterAndMissingPartCannotMutateProject PASS; final no-selection capture0/0/None/disabled Apply inspected; disabled desktop click pending. |
| A09 result/no-part | LayerUi.ResultContextHasPlacementOrderAndNoSourceSelectionOrBindings; controller canAssignLayers | R07: ResultContextHasPlacementOrderAndNoSourceSelectionOrBindings + missing-part guards PASS; exact result capture usesrA/1placement; desktop pending. |
| A10 Mixed atomic/Cancel | LayerAssign.MixedCountsFilterNoOpAndScopedIdentity | R07: MixedCountsFilterNoOpAndScopedIdentity PASS; final Mixed3/changed2 capture inspected; GDI pending Assign Cancel verified on one-contour fixture; Mixed3 remains app-owned/core evidence. |
| A11 unknown/stale/context | ForeignStaleUnknownAndResultContextsAreAtomic; ContextAndBusyRejectWithoutMutation; UI changed-selection guard | R07: CapturedGenerationRevisionAndContextRejectAtomically + ForeignStaleUnknownAndResultContextsAreAtomic PASS; reject leaves project unchanged. |
| A12 intent affected/dedup | IntentClearsSuggestionsAndProtectedEngraveHasNoPierce; core setLayerIntent; multi-part suggestion-edit test | R07: CombinedMetadataIntentSuggestionsDeduplicateReasons + IntentClearsSuggestionsAndProtectedEngraveHasNoPierce PASS; intent fixture2parts/3results/1locked; visualF02/F04 OPEN. |
| A13 unused suggestions | ProjectLayers.UnusedLayerAndOptionalNumbers | R07: UnusedLayerAndOptionalNumbers + numeric unused-layer no part/result bump PASS; production flow not inferred. |
| A14 unset/no fallback | UnusedLayerAndOptionalNumbers; LayerUi.PartContextUsesSelectedLayerReadinessAndStableIdentity | R07: Unset/explicit0/readiness tests PASS; assigned-layer capability remains unavailable; DEP-04 OPEN. |
| A15 numeric/explicit0 | UnusedLayerAndOptionalNumbers tests feed invalid strings, explicit0 and Engrave pierce | R07: EveryNumericFieldRejectsMalformedInputAtomically PASS for feed/power/time; Cut explicit0 valid and unset distinct. |
| A16 Engrave readiness | ProtectedEngrave UI and previewReady false | R07: Protected Engrave UI/core tests PASS; engrave final capture inspected. Real preview adapter DEP-04 OPEN. |
| A17 suggestion stale | ProcessEditsDeduplicatePartRevisionsAndRetainSnapshots | R07: ProcessEditsDeduplicatePartRevisionsAndRetainSnapshots + combined reason test PASS; production result generation/adapters DEP-05 OPEN. |
| A18 cancel/invalid revisions | RowSwitchAndCancelDiscardWholeDraft; InvalidLaterRowRejectsWholeCatalogue; R06 Assign pendingCancel | R07: Cancel/invalid UI tests and core atomic snapshots PASS; GDI Selected0/1/All/filter0/1/L2Apply/Craft0→1/reopen/no-op/disabledApply/pendingCancel verified; editor text staging remains unverified. |
| A19 recognized/mapped import | ImportOptions.IdentifyMarkingLayer is a flag test; LayerUi.ImportRecognizesWithoutGeneratingAndPreservesCatalogue uses legacy single-document DXF replacement | R07: DEPENDENCY_OPEN DEP-01/02: legacy import/flag tests do not prove mapping/acknowledgment/atomic append. |
| A20 mixed/invalid import | ImportOptions has only identifyMarkingLayer bool; syncLayerTopology maps recognized inventory toL1 | R07: DEPENDENCY_OPEN DEP-02: complete mapping/mixed-segment producer/UI missing in inspected layer slice. |
| A21 locked/stale guards | Model retains locks/order/stale; R06 selected-stale fixture; result actions disabled truthfully | R07: Core snapshots/locks/order/stale preserved and final selected lockedrA fixture verified; production Nest/export/playback chain DEP-05 OPEN. |
| A22 multi-row revisions | ProcessEditsDeduplicatePartRevisionsAndRetainSnapshots | R07: CombinedMetadataIntentSuggestionsDeduplicateReasons PASS: content+1/per-partCraft+1 and exact intent+suggestion reason union; unrelated result unchanged. |
| A23 snapshot round-trip | No project snapshot/persistence test in the current layer UI/core test slice | R07: DEPENDENCY_OPEN DEP-03: no complete snapshot/load/persistence evidence; Generate is not Save. |
| A24 dirty destination | BusyGuardsAndGenerateIsNotSave proves Generate stays dirty only | R07: DEPENDENCY_OPEN DEP-03: dirty destination/New/Open coordinator missing; mm/deg/en-US inspected in final dialogs. |

## Dependency routing and acceptance boundary

The existing [master plan](../2026-11-10-qt-cam-workflow.md) keeps the broader D/S/I/Q
tasks. Do not tick their checklists from this ledger. Current controller
`replaceLayerSource` replaces the legacy single source; `syncLayerTopology` rebuilds
epoch-scoped inventory and maps it toL1. The model has a binding/revision registry,
not a production multipart geometry library. Native OEM parity remains a source gap.

| Gap | Missing implementation / blocked gate | Destination |
| --- | --- | --- |
| DEP-01 | Complete current-part/library/result bridge and Create append; A05/A06/A19/A21 | D1/D2 + S2 + Q2/Q3 |
| DEP-02 | Reader mapping, mixed-segment validation, fallback acknowledgment; A19/A20 and2import screens | S2 + I3 + Q2 |
| DEP-03 | Deep-copy snapshot, dirty destination coordinator, project disk round-trip; A23/A24/SL-dirty | D4 + I2–I4 + Q5; technicalG0 before disk extension |
| DEP-04 | Assigned-layer W/mm/min/ms geometric preview and verified producers | S2/S3, engine acceptance, ADR-002 normal/arc for production exchange |
| DEP-05 | Actual result Nest/export/playback stale/lock behavior | S3/S4 + I3 + Q3/Q4/Q5 |

All five remain OPEN after the R07 source audit; this audit does not certify that every broader
file is absent, only that the current layer slice/evidence does not establish them.
Resolve with a scoped implementation decision and new evidence; do not silently
accept them as permanent visual exclusions. Full Settings/Layers V1 gate stays OPEN.

## Update rule

After each executed milestone, replace the relevant row's prior-evidence description
with the new exact build/run/state/test reference and result. Keep final failure/
context/capability distinctions, all17 rows and all24 acceptance IDs. Never copy an
old pass count or an HTML model test into current native Qt acceptance.

Current R07 plan/ledger/routing integrity checks are recorded in
[FINAL-GATES](../../../debug_output/qt-sl-closure-r07-20261112/FINAL-GATES-CHECKPOINT.json).
[Planning verification](../../../debug_output/settings-layers-longtask-plan-20261112/VERIFICATION.json)
is the historical pre-execution document check; its protected source hashes are
not expected to match authorized R07 changes. Neither report grants acceptance.


## R09 current evidence supplement - 2026-11-12

Same Qt target, binary SHA256 `966f849e...`; [manifest](../../reviews/qt-sl-r09/EVIDENCE.json)
and [findings](../../reviews/qt-sl-r09/FINDINGS.md). Buildexit0/scopedCTest60/60/
helper37/37;14pairs+14fullclients+1OCCTframebuffer opened. All14capture processes
exit0; Results lifetime regression RED to GREEN. No full visual/desktop/engine PASS.
R08 original executable was overwritten in a recorded build-ordering incident;
old evidence remains, R02/R06/R07 hashes unchanged. Selected baseline unchanged.

| Approved state(s) | Current evidence/disposition |
| --- | --- |
| SL-workspace, SL-empty | Final-hash exact pairs; schematic diagnostic overlay. Empty Results label/columns now present; capability/status/edge mismatch remains. Full-state CONTEXT_MISMATCH. |
| SL-editor, SL-metadata, SL-invalid, SL-suggestions, SL-intent, SL-engrave, SL-result | Final-hash actual dialog crop/exact R02 pairs. R08 background/raster/badge regression fixed; real scrollbar and stale suffix verified. F01/F05 residual NEEDS_CHANGES; whole backdrop/context not accepted. |
| SL-assign, SL-all, SL-mixed, SL-no-selection | Final-hash actual dialogs/exact pairs; inspected matching/change/before/filter/target/disabled state. Existing supported test suite PASS; final-hash desktop NOT_RUN. |
| SL-stale | Final-hash real OCCT full client; selected lockedrA/A+Bstale/Cfresh inspected; missing schematic result-strip/status/capability context. CONTEXT_MISMATCH, not production result acceptance. |
| SL-import, SL-import-blocked, SL-dirty | DEPENDENCY_OPEN, no new final-hash capture or producer completion; previous dependency audit retained. |

A01-A24 rules and DEP-01 through DEP-05 keep their previous scope; R09 tests add Results teardown
coverage rather than a new model contract. R07 desktop evidence is historical for
that hash only. The original R09 launch denial is historical; exact R09 native
launch/GDI capture/close recovered under Full access. Editor/Assign/no-op/Cancel/
Apply/revision matrix is still pending. Inventory before launching, observe/view
before input, close unused test processes afterwards; no typing/launch helper API added.

## Current UI/workflow reassessment rule — 2026-11-12

The original R09 state/finding results above are historical strict visual results.
For the next report, split F01/F05 into their actual components. Font-only differences
and semantically equivalent similar icons are ACCEPTED_COSMETIC by user decision;
do not spend iterations fixing them. Missing buttons/screens, panel/group/column
layout differences, inaccessible/clipped controls, wrong selection/disabled/error
states and workflow deviations remain in scope. New captures/interactions are
needed to conclude UI/workflow acceptance. Approved source bytes and old evidence
remain unchanged; dependency/engine acceptance does not follow from cosmetic waivers.

## Latest R09 UI/workflow verification — 2026-11-12

[Manifest17states](../../reviews/qt-sl-r09-ui-workflow/EVIDENCE.json),
[desktop54PNGs](../../reviews/qt-sl-r09-ui-workflow/DESKTOP.html),
[regional findings](../../reviews/qt-sl-r09-ui-workflow/FINDINGS.md).
Same966f849e… binary;no product-source/build/test changes;10freeze entries match.
Fresh desktop45receipts(44after-PNG/1recovered failure),6native inputs;all images viewed.
14prior pinned pairs reopened;fonts/icons ACCEPTED_COSMETIC. Individual dialog PASS
means controls/layout/states in region only,not complete backdrop/native/engine acceptance.

| State | Latest disposition |
| --- | --- |
| SL-workspace | Shell/Library/Results structural scope verified;full-state CONTEXT_MISMATCH(capability/status). |
| SL-empty | Empty message/7columns/context structure verified;full-state CONTEXT_MISMATCH. |
| SL-editor | Dialog controls/layout PASS;fresh desktop8roles/no-op/Cancel. |
| SL-metadata | Dialog region PASS;fresh NameApply/reopen/Craftunchanged. |
| SL-invalid | Dialog region PASS;fresh Nameempty/Apply/reject/error/focus. |
| SL-assign | Dialog region PASS;fresh Selected0/1/Apply/Craft0→1/reopen. |
| SL-all | Dialog region PASS;fresh All1/filter0/1/counts/pendingCancel;deep behavior via prior same-hash tests. |
| SL-mixed | Dialog region PASS;Mixed3/change2 remains app-owned fixture/core/UI tests,not multipart desktop. |
| SL-no-selection | Dialog region PASS;fresh Selected0/disabledApply. |
| SL-suggestions | Dialog region PASS;readiness/2parts/3results/1locked/stale copy present;engine OPEN. |
| SL-intent | Dialog region PASS;scrollbar/clear notice/disabledPierce/stale counts present;behavior prior same-hash tests. |
| SL-engrave | Dialog region PASS;fresh L8protected/Piercedisabled/unset. |
| SL-result | Editor dialog region PASS;result context stays app-owned fixture;production adapterOPEN. |
| SL-stale | Rows/locks/freshness structural scope verified;full-state CONTEXT_MISMATCH(realOCCT/capability/status). |
| SL-import | DEPENDENCY_OPEN DEP-01/02;legacyQA DXF is not mapping/multipartOpen. |
| SL-import-blocked | DEPENDENCY_OPEN DEP-02;no actual mixed-segment mapping producer. |
| SL-dirty | DEPENDENCY_OPEN DEP-03;no complete dirty/snapshot destination flow. |

| Acceptance | Fresh R09 evidence or remaining boundary |
| --- | --- |
| A01 | Fresh catalogue8/protected roles/emptyclean verified. |
| A02 | Fresh Name metadataApply/readback/Craft1unchanged;recolor/dedup freshness prior same-hash tests. |
| A03 | Fresh emptyName reject/error/focus/no commit;other invalid catalogue cases prior tests. |
| A04 | Fresh staging/rows/Cancel/reopen/no-op disabledclick verified. |
| A05 | Fresh viewL4 leavesassignmentL2/Craft1;Create mapping still DEP-01. |
| A06 | Fresh Selected1L1→L2/Craft0→1;cross-part/resultstale remain prior tests+fixture/DEP-01. |
| A07 | Fresh All/filterCutoff0/Hole1/counts,pendingCancel;one-part QA fixture only. |
| A08 | Fresh Selected0/AllL1no-op/postApplyL2no-op/disabledApply verified. |
| A09 | Empty desktop context observed;result/no-part guards via prior tests/fixture;DEP-01. |
| A10 | Fresh pendingCancel one-contour verified;Mixed remains prior tests/diagnostic capture. |
| A11 | Prior same-hash atomic context/selection/epoch/generation tests;not re-exercised desktop. |
| A12 | Intent capture/stale counts inspected;prior dedup/clearing tests;production bridgeOPEN. |
| A13 | Prior unused-layer numeric/revision tests;not re-exercised desktop. |
| A14 | Fresh unset/no legacyfallback labels;actual preview adapter DEP-04. |
| A15 | Prior everyNumericField atomically rejects malformed input/zero semantics;not re-exercised desktop. |
| A16 | Fresh EngravePierce disabled/unset;real preview DEP-04. |
| A17 | Stale copy/counts inspected;prior core/UI stale tests;production results DEP-05. |
| A18 | Fresh editorinvalid/stagingCancel/no-op and AssignCancel/no-op/Craft revision verified. |
| A19 | DEPENDENCY_OPEN DEP-01/02;QA DXF import is legacy replacement only. |
| A20 | DEPENDENCY_OPEN DEP-02;mapping/mixed/ack producer missing. |
| A21 | Locked/stale rows inspected in diagnostic pair;prior model guards;production DEP-05. |
| A22 | Prior dedup union/content+1/perpartCraft+1 tests;not production multipartdesktop. |
| A23 | DEPENDENCY_OPEN DEP-03;snapshot/diskroundtrip not implemented by this slice. |
| A24 | DEPENDENCY_OPEN DEP-03;clean/dirty labels observed are not destinationSave/Open flow. |

M1/M2 supported audit andM4/M5 verification/report delivered. FullV1/gateA/engine and
DEP-01…05 remain OPEN;master task checklists unchanged. Fresh integrity274files/
124links,10selectedbaselines,browser3pages/82images/noerrors/nooverflow verified;
both testprocesses closed and final inventory0. Next priority DEP-01/02 under a
separate scoped foundation/import plan. No Reports/advancedCraft or new approval.
