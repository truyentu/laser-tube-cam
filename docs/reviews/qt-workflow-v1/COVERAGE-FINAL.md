# Plan22 — final bounded coverage

Final R40 SHA256 `e90c55ea2f2c93a28a136dd2d911992dfc26cfee3e6b15c312bcba55ca599948`. Registry remains the design authority.
All rows distinguish implemented UI/intent/session behavior from production geometry and disk capabilities.
Fresh final tests and screenshots: [manifest](EVIDENCE.json); live chain: [desktop](FINAL-DESKTOP.md).
Versioned T04/T05/T06/T07/T08 receipts supplement branch coverage; they are not relabelled as final-hash live runs.
Full workspace CONTEXT_MISMATCH; fonts/equivalent icons ACCEPTED_COSMETIC.

## 60 approved functions

| ID | Approved function | Final bounded disposition / boundary | Owner |
|---|---|---|---|
| TK-I01 | Open Import and choose file | BOUNDED_VERIFIED: Real file navigation/selection; T05 live STEP append and Cancel. | T05 |
| TK-I02 | Recognize section and extrusion direction | BOUNDED_VERIFIED: Section/axis controls and actual supported-reader recognition; arbitrary/native geometry OPEN. | T05 |
| TK-I03 | Import options | BOUNDED_VERIFIED: Options, marking acknowledgement and atomic mapping; no marking inferred from names. | T05 |
| TK-I04 | Commit recognized import | BOUNDED_VERIFIED: Real recognized STEP/DXF append with stable source identity; unsupported/mixed rejection atomic. | T05 |
| TK-I05 | Preview visibility and Cancel | BOUNDED_VERIFIED: Real STEP Preview OFF/ON and Cancel; T05 receipts plus final normalized states. | T05 |
| TK-P21 | Choose standard profile | BOUNDED_VERIFIED: Five profile chooser destinations present. | T05 |
| TK-P22 | Section input and radius | BOUNDED_VERIFIED: Section forms/validation staged; non-Circle producers OPEN. | T05 |
| TK-P23 | Tube and end-surface input | BOUNDED_VERIFIED: End forms/Back/Cancel staged; angled and non-Circle production geometry OPEN. | T05 |
| TK-P24 | Create additional standard part | BOUNDED_VERIFIED: Real Circle append supported; non-Circle Confirm explicitly unavailable. | T05 |
| TK-P25 | Wizard Back, Cancel and current part | BOUNDED_VERIFIED: Wizard Back/Cancel/current source preserved; no automatic downstream stage. | T05 |
| TK-C01 | Contour selection and current-part scope | BOUNDED_VERIFIED: Source-owned contour selection and context/token fences. | T07 |
| TK-C02 | Place starting point | UI_DESTINATION_VERIFIED / DEPENDENCY_OPEN: Starting-point destination/reason present; real picked-point producer OPEN. | T07 |
| TK-C03 | Batch starting points | BOUNDED_VERIFIED: Batch priorities/filter/Apply/Cancel intent; exact geometric starting-point producer OPEN. | T07 |
| TK-C04 | Lead-in and lead-out | BOUNDED_VERIFIED: Lead in/out and conditional radius intent; trajectory producer OPEN. | T07 |
| TK-C05 | Lead position and application filters | BOUNDED_VERIFIED: Position/current-source/filter metadata; exact geometric placement OPEN. | T07 |
| TK-C06 | Kerf compensation | BOUNDED_VERIFIED: Per-source Compensation intent/revision/stale; offset producer OPEN. | T07 |
| TK-C07 | Place microjoint | UI_DESTINATION_VERIFIED / DEPENDENCY_OPEN: Microjoint destination/reason present; real picked-point producer OPEN. | T07 |
| TK-C08 | Batch microjoint count or interval | BOUNDED_VERIFIED: Count/interval dialogs and atomic intent; joint geometry OPEN. | T07 |
| TK-C09 | Microjoint type and path-length filters | BOUNDED_VERIFIED: Type/path-length filters validated; pseudo-cutoff producer OPEN. | T07 |
| TK-C10 | Apply / Cancel / tool exit boundaries | BOUNDED_VERIFIED: Apply/Cancel/Escape/invalid/no-op/context atomicity and revision dedup. | T07 |
| TK-N01 | Part demand and Nest scope | BOUNDED_VERIFIED: Demand/current/checked scope distinct, stable PartId. | T08 |
| TK-N02 | Stock length, availability, gap and reserved tail | BOUNDED_VERIFIED: Result-owned stock/availability/gap/tail; one length per compatible section. | T08 |
| TK-N03 | Confirm Auto Nest fixture | BOUNDED_VERIFIED: Explicit atomic shared length-only Auto Nest; collision/arbitrary solids OPEN. | T08 |
| TK-N04 | Create manual stock | BOUNDED_VERIFIED: Manual stock Confirm/Cancel and independent result ownership. | T08 |
| TK-N05 | Place and adjust a fixture placement | BOUNDED_VERIFIED: Body/Pn placement menu, Earlier/Later/Remove/Place; rotation producer/UI remains separate. | T08 |
| TK-N06 | Result selection, repeats and rebuild locks | BOUNDED_VERIFIED: Current/checked/lock independent; repeats arithmetic verified in labelled diagnostic tests. | T04/T08 |
| TK-S01 | Sort along Y | UI_DESTINATION_VERIFIED / DEPENDENCY_OPEN: Y menu entry/reason retained; geometric Y producer unavailable. | T09 |
| TK-S02 | Sort by face | UI_DESTINATION_VERIFIED / DEPENDENCY_OPEN: Face form, validation and explicit unavailable result; geometric Face producer OPEN. | T09 |
| TK-S03 | Manual sequence | BOUNDED_VERIFIED: Real mouse Manual entry, inline unique picks, Finish and Cancel; stable permutation. | T09 |
| TK-S04 | Simulation selected/all and controls | BOUNDED_VERIFIED: Selected/all ordinal review, Play/Pause/Stop/1-2-4x/seek/restart; geometric timing OPEN. | T09 |
| TK-S05 | Keep Nest, Sort and playback separate | BOUNDED_VERIFIED: Explicit Nest, Manual order and review stages; no automatic chain. | T09/T11 |
| TK-E01 | New/Open dirty boundary | BOUNDED_VERIFIED: Dirty New/Open Save/Discard/Cancel in session; disk project persistence OPEN. | T11 |
| TK-E02 | Retain/open review snapshot | BOUNDED_VERIFIED: Deep-copy retained snapshot, pinned dirty-Open destination; restart persistence OPEN. | T11 |
| TK-E03 | Export current/checked/all results | BOUNDED_VERIFIED: Current/Selected/All result-owned preview scopes and accounting; no disk export. | T10 |
| TK-E04 | Review export boundary and format meaning | BOUNDED_VERIFIED: Read-only LTCP review summary, Craft provenance, unavailable fields truthful; codec/G0 OPEN. | T10 |
| TK-E05 | Dialog Apply/Cancel and filename validation | BOUNDED_VERIFIED: Basename validation, invalid/stale/empty rejection, Done/Cancel no mutation. | T10/T11 |
| TK-F01 | Open Add menu / Standard Part | BOUNDED_VERIFIED: Add menu/Standard part/Import and separate authoring notice. | T04/T05 |
| TK-F05 | Library checkbox and current part | BOUNDED_VERIFIED: Library current/check ownership and independent result checks. | T04 |
| TK-F06 | Select / clear contour | BOUNDED_VERIFIED: Source/result contour selection and clearing, stable identity. | T04 |
| TK-F07 | Requested part quantity | BOUNDED_VERIFIED: Demand0..9999; unplaced accounting/stale guards. | T04/T05 |
| TK-F08 | Display overlays | BOUNDED_VERIFIED: Display menu overlays and view-only transactions. | T04 |
| TK-F09 | Preview view preset | BOUNDED_VERIFIED: View preset menu; no project mutation. | T04 |
| TK-F10 | Active preview layer | BOUNDED_VERIFIED: Eight exclusive view-only swatches; no binding/default changes. | T04/T06 |
| TK-F11 | New review document with dirty boundary | BOUNDED_VERIFIED: Explicit dirty New boundary and clean empty session. | T11 |
| TK-F12 | Deferred scope notice | BOUNDED_VERIFIED: Deferred authoring destination explains capability and preserves context. | T04/T07 |
| TK-F02 | Choose standard profile | BOUNDED_VERIFIED: Circle chooser stages values; other profiles covered separately by B02 forms. | T05 |
| TK-F03 | Wizard Back / Cancel / close | BOUNDED_VERIFIED: Back/Cancel/close/invalid are atomic. | T05 |
| TK-F04 | Create local standard part | BOUNDED_VERIFIED: Real Circle source append preserves prior sources/results and does not chain. | T05 |
| TK-F13 | Circle diameter step | BOUNDED_VERIFIED: Diameter step with validation and preserved draft. | T05 |
| TK-F14 | Tube and end-surface parameters | BOUNDED_VERIFIED: Length/wall/axis/end fields; unsupported angled-end geometry explicitly gated. | T05 |
| TK-W01 | Stable part / placement contour identity | BOUNDED_VERIFIED: Source/placement/contour IDs distinct from visible order. | T08/T11 |
| TK-W02 | Atomic Nest and eligible locked results | BOUNDED_VERIFIED: Atomic compatible-section Nest, locked excess/stale guards. | T08 |
| TK-W03 | Compensation ownership and stale propagation | BOUNDED_VERIFIED: Real Assign/Craft revisions and source-owned Compensation stale propagation. | T07 |
| TK-W04 | Snapshot retains Craft, stock and order | BOUNDED_VERIFIED: Session snapshot preserves Craft/layers/bindings/stock/order/revisions/stale. | T07/T11 |
| TK-W05 | Explicit stage handoff and readable export | BOUNDED_VERIFIED: Continuous explicit authoring/Nest/Sort/review/export-preview chain; production producers OPEN. | T07/T09/T10/T11 |
| TK-W06 | Append / Cancel across document contexts | BOUNDED_VERIFIED: Append and Cancel retain prior contexts; dirty destination copied before Save. | T05/T11 |
| SL-01 | Edit project layers | BOUNDED_VERIFIED: Catalogue8, protected roles, optional fields, atomic editor/no-op/Cancel. | T06 |
| SL-02 | Assign contour layer | BOUNDED_VERIFIED: Current-source Selected/All/filter/counts/Mixed; cross-part/token fences. | T06 |
| SL-03 | Optional preview suggestions | BOUNDED_VERIFIED: Optional suggestion values/zero/unset/readiness fields; assigned physical preview producer OPEN. | T06/T07 |
| SL-04 | Settings ownership and view-only swatch | BOUNDED_VERIFIED: Fixed settings/view-only swatch and session ownership; disk persistence OPEN. | T04/T06/T11 |

## 17 Settings/Layers states

| State | Final capture | Regional UI | Whole workspace |
|---|---|---|---|
| SL-workspace | [shell-source](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-shell-source-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |
| SL-empty | [shell-empty](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-shell-empty-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |
| SL-editor | [sl-editor](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-sl-editor-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |
| SL-metadata | [sl-metadata](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-sl-metadata-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |
| SL-invalid | [sl-invalid](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-sl-invalid-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |
| SL-assign | [sl-assign](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-sl-assign-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |
| SL-all | [sl-all](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-sl-all-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |
| SL-mixed | [sl-mixed](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-sl-mixed-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |
| SL-no-selection | [sl-no-selection](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-sl-no-selection-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |
| SL-suggestions | [sl-suggestions](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-sl-suggestions-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |
| SL-intent | [sl-intent](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-sl-intent-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |
| SL-engrave | [sl-engrave](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-sl-engrave-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |
| SL-result | [sl-result](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-sl-result-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |
| SL-stale | [stale-result](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-stale-result-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |
| SL-import | [import-layer-map](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-import-layer-map-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |
| SL-import-blocked | [sl-import-blocked](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-sl-import-blocked-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |
| SL-dirty | [sl-dirty](../../../debug_output/qt-workspace-r02/workflow-r40-final-matrix-sl-dirty-a05/client.png) | VERIFIED | CONTEXT_MISMATCH |

## A01–A24

| Criteria | Final supported disposition |
|---|---|
| A01 | Catalogue8/protected L1/L8 tests; normalized editor/Engrave; live editor8/L8. VERIFIED supported rules. |
| A02 | MetadataOnlyAndNoOpKeepCraftAndResults; InvalidApplyStaysOpenAndValidMetadataCommitsOnce; real multipart integration metadata preserves freshness. VERIFIED. |
| A03 | Whole-catalogue validation, Unicode names, colors/intents and malformed numbers tests; invalid normalized state. VERIFIED. |
| A04 | RowSwitchAndCancelDiscardWholeDraft; live Name staged, row switch, Cancel/reopen and Escape; disabled No changes. VERIFIED. |
| A05 | Create/default binding and view-only tests; live Circle defaultL1/no automatic stages. VERIFIED supported Create. |
| A06 | Real controller A/B same section/localID1 regression; live STEP part-2 IDs1/2 changesL2/rev1, Circle part-1 IDs1/2 staysL1/rev0. VERIFIED. |
| A07 | AllHoleFilterAndChangedContextCannotCommit; normalized All/Hole; live Selected2 and All2 using actual imported holes. VERIFIED. |
| A08 | Empty/no-op tests; normalized no-selection0/0/None; live initial Selected2/L1 changed0/disabled Apply. VERIFIED. |
| A09 | Result/no-part tests; normalized empty/editor and result inspection. VERIFIED supported context guards. |
| A10 | MixedCountsFilterNoOpAndScopedIdentity; normalized Mixed3/changed2; live pending Assign Cancel retains bindings. Mixed-specific mutation remains controller/model evidence. |
| A11 | Generation/revision/context/selection/foreign/epoch/busy atomic tests plus new actual multipart context fence. VERIFIED. |
| A12 | Intent clearing/protected-role/dedup tests; normalized intent2parts/3results/1locked. Intent/revision VERIFIED; actual Engrave preview producer OPEN. |
| A13 | Unused L7 numeric/process edit in real multipart integration retains every source revision/freshness. VERIFIED. |
| A14 | AssignedLayerPreviewResolvesOnlyOneLayerAndNeverUsesLegacyDefaults; unset/explicit0 tests and screenshots. VERIFIED guard; preview capability OPEN. |
| A15 | EveryNumericFieldRejectsMalformedInputAtomically and optional0/unset tests. VERIFIED. |
| A16 | Engrave no-pierce/capability tests and disabled/unset native/normalized fields. UI/guard VERIFIED; real preview OPEN. |
| A17 | Real shared-result integration affected A/B stale, C unaffected; dedup per source. VERIFIED model/controller; no live shared-result generation inferred. |
| A18 | Live pendingL1 Assign Cancel preservesL2/revision1; editor Cancel restores original name; atomic invalid tests. VERIFIED. |
| A19 | T05 real STEP append/Cancel and DXF mapping regression suite; ON/OFF/mapping/unsupported-key acknowledgement tested without claiming live marking. VERIFIED bounded adapter; arbitrary/native marking OPEN. |
| A20 | Live mixed-segment Import disabled/Cancel; unknown target and unsupported reader atomic tests. VERIFIED rejection boundary. |
| A21 | Final stale playback/export rejection and supported lock/Nest/result guards verified; T08 receipts, final desktop and final CTest. Production geometry OPEN. |
| A22 | Combined metadata/intent/suggestions reason union and real A/B process edit dedup tests. VERIFIED. |
| A23 | Final deep-copy session snapshot retains catalogue/Craft/bindings/order/accounting; continuous desktop restore verified. Disk LTCP/restart persistence OPEN. |
| A24 | Fixed settings, dirty New Cancel and dirty Open Save pinned destination verified on final binary; discarded/new/open branches in tests and prior versioned desktop receipts. Disk persistence OPEN. |

## Remaining gates and next owner

| Gate | Owner / next action |
|---|---|
| Arbitrary CAD/angled/non-Circle recognition and producers | Future geometry plan: supported-asset contract, real fixtures, dedicated engine validation |
| Picked Craft point / Lead / Compensation / Microjoint geometry and assigned layer preview | Future Craft/preview producer plan; intent metadata is already bounded and tested |
| Geometric Nest/collision/rotation, material/multiple lengths | Future Nest engine plan; current stock producer is compatible-section length-only |
| Y/Face Sort and geometric trajectory/time simulation | Future Sort/simulation engine plan; ordinal review is separate |
| Disk project/restart persistence and production LTCP/G0 | Format/persistence plan with codec/version/assets/normal/arc/round-trip validation |
| Full-workspace native parity | Reproduce identical geometry/fixture/context and compare; regional UI evidence does not close it |
| Reports | Next source/manual/app survey and HTML review; no selected Reports approval yet |
| Advanced authoring/Craft | Later source/contract/review milestone after basic workflow closure |
