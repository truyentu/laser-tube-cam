# Plan22 T02 — basic workflow coverage reconciliation

**Latest final disposition:** [R40 final coverage](../../reviews/qt-workflow-v1/COVERAGE-FINAL.md)
and [hashed evidence](../../reviews/qt-workflow-v1/EVIDENCE.json) supersede the
implementation dispositions below. This T02 reconciliation is retained as the
versioned source/widget/test/baseline mapping, not the final acceptance verdict.

Updated: 2026-11-13 09:42 +07:00  
Status: **T02 CLOSED / M1 PARTIAL**  
Authority: `docs/APPROVALS.md` → selected frozen baselines. This ledger is an
evidence index, not an approval registry. It does not modify approved bytes.

## Reconciliation result

The old Settings/Layers ledger stopped at R09 and labelled DEP-01…05 as open.
R11–R32 subsequently delivered bounded parts/import, session snapshot, result
guards, length-only Nest, manual placement, shared-section stock and result-owned
viewport. T02 therefore changes the disposition of those bounded slices to
`BOUNDED_VERIFIED` or `PARTIAL`; it does not claim full V1, native OEM parity,
production geometry, disk LTCP or a new design approval.

Status vocabulary used here:

- `BOUNDED_VERIFIED`: implementation/test and/or app-owned evidence exists for the
  stated bounded behavior; final integrated fixture or native parity may still be open.
- `PARTIAL`: some controls/branches are evidenced, but the approved function or
  context is not complete enough for closure.
- `OPEN_UI_OR_INTENT`: the control/destination or its committed metadata behavior
  is missing/disabled and is routed to a concrete plan22 task.
- `DEPENDENCY_OPEN`: a producer/format/geometry capability is intentionally absent;
  a disabled control is not treated as destination coverage.
- `CONTEXT_MISMATCH`: evidence exists, but fixture/renderer/context differs from
  the selected approved target, so no full-state visual PASS is inferred.
- `RECHECK`: the selected function is approved, but R11–R32 did not provide a
  traceable current receipt for the exact function; it is routed to a task.

## Selected baseline manifest pins

| Screen | Baseline | Registry manifest SHA256 |
|---|---|---|
| TK-IMPORT-001 | TK-IMPORT-001-B02-R01-P1 | `7E073EDDFC7CD83F17711E42A5849872E17032C333F1A20DA4EECFD46BC6BFF8` |
| TK-PROFILES-002 | TK-PROFILES-002-B02-R01-P1 | `EEDF910F5999B68DD2A569A44901AFCB516DD1E108E9AB0E9E32D4088688A4B0` |
| TK-CRAFT-003 | TK-CRAFT-003-B03-R01-P1 | `1119F184563C663FBFC566EFC971889743625FAF026849BD8B3ADB305C0F0957` |
| TK-NEST-004 | TK-NEST-004-B04-R02-P1 | `74C220F4C9876A5F86A7D2DF4A70370DF3DF22B91D34092E766D3C5C0D19CB77` |
| TK-SORT-005 | TK-SORT-005-B05-R02-P1 | `DA25513895ACA9560B3EB18E6AA3915E3605498C27D5B1A418D43C5AF28A9B27` |
| TK-FILES-006 | TK-FILES-006-B06-R02-P1 | `FD79874B950F5F11096D21EB416D91B4FA06D05F496777E7A65228877216F539` |
| TK-MAIN-001 | TK-MAIN-001-B07-R01-P1 | `AF5BE421E7949E0DB157AAD694A544551743A7B045EFC3DC4169FDB44E6E59F4` |
| TK-PART-001 | TK-PART-001-B07-R01-P1 | `A06BBB02B0099910036560A5F6D7413B547771999DCADEC125553DC752095B37` |
| TK-FLOW-007 | TK-FLOW-007-B07-R01-P1 | `744BF74C2B8664AA2D768D6410D65458FF53A9591D357334BBD271DCBDF5A10B` |
| TK-LAYERS-008 | TK-LAYERS-008-SL-R02-P1 | `2266DB5FA5D11F031C61AE48F4723055C0325EC06C31E42077C1BF1220C0F010` |

## All 60 approved function IDs

Corrected during T03: function titles below are copied from each selected
`BASELINE.json`, rather than inferred from UI names or numeric ID order.
Prior T02 descriptions mis-associated several IDs (including F13, S01/S02 and
the E/W groups); these mutable mappings are now corrected. Approval bytes are
unchanged. Evidence below is reused historical evidence, not a new final-hash run.

### TK-IMPORT-001 / TK-IMPORT-001-B02-R01-P1

| ID | Exact approved function | Evidence / implementation boundary | Disposition | Owner |
|---|---|---|---|---|
| TK-I01 | Open Import and choose file | R11 import entry; exact B02 file/preview audit required | PARTIAL | T05 |
| TK-I02 | Recognize section and extrusion direction | R11 mapping is not section/extrusion recognition; exact reader branch audit required | RECHECK / DEPENDENCY_OPEN | T05 |
| TK-I03 | Import options | R11 layer mapping differs from B02 options; inspect exact options | RECHECK | T05 |
| TK-I04 | Commit recognized import | R11 atomic source append and mapping/controller tests | BOUNDED_VERIFIED; exact B02 commit recheck | T05 |
| TK-I05 | Preview visibility and Cancel | R11 Cancel guards; B02 preview visibility requires audit | PARTIAL | T05 |

### TK-PROFILES-002 / TK-PROFILES-002-B02-R01-P1

| ID | Exact approved function | Evidence / implementation boundary | Disposition | Owner |
|---|---|---|---|---|
| TK-P21 | Choose standard profile | Circle chooser R11; other B02 profile forms not proved | PARTIAL | T05 |
| TK-P22 | Section input and radius | Circle dimensions R11; square/rectangle/ellipse/stadium forms unverified | PARTIAL / DEPENDENCY_OPEN | T05 |
| TK-P23 | Tube and end-surface input | R11 Circle parameters; nonzero angled ends/other profiles require capability audit | PARTIAL | T05 |
| TK-P24 | Create additional standard part | R11 append preserves source identity; only Circle path verified | PARTIAL | T05 |
| TK-P25 | Wizard Back, Cancel and current part | R11 Circle Back/Cancel/controller tests; remaining profiles unverified | PARTIAL | T05 |

### TK-CRAFT-003 / TK-CRAFT-003-B03-R01-P1

| ID | Exact approved function | Evidence / implementation boundary | Disposition | Owner |
|---|---|---|---|---|
| TK-C01 | Contour selection and current-part scope | Existing selection APIs; no Basic Craft destination receipt | PARTIAL | T07 |
| TK-C02 | Place starting point | Ribbon disabled; actual picked-point placement absent | OPEN_UI_OR_INTENT / DEPENDENCY_OPEN | T07 |
| TK-C03 | Batch starting points | Selected B03 batch dialog has no Qt receipt | OPEN_UI_OR_INTENT | T07 |
| TK-C04 | Lead-in and lead-out | Selected B03 Lead dialog has no Qt receipt | OPEN_UI_OR_INTENT | T07 |
| TK-C05 | Lead position and application filters | Selected B03 Lead filters/position have no Qt receipt | OPEN_UI_OR_INTENT | T07 |
| TK-C06 | Kerf compensation | B03 kerf/B07 per-part Compensation owner not implemented | OPEN_UI_OR_INTENT | T07 |
| TK-C07 | Place microjoint | Direct microjoint picked-point placement absent | OPEN_UI_OR_INTENT / DEPENDENCY_OPEN | T07 |
| TK-C08 | Batch microjoint count or interval | B03 count/interval destination absent | OPEN_UI_OR_INTENT | T07 |
| TK-C09 | Microjoint type and path-length filters | B03 microjoint type/path-length filters absent | OPEN_UI_OR_INTENT | T07 |
| TK-C10 | Apply / Cancel / tool exit boundaries | No Craft transaction/exit receipt; Layers transactions are separate | OPEN_UI_OR_INTENT | T07 |

### TK-NEST-004 / TK-NEST-004-B04-R02-P1

| ID | Exact approved function | Evidence / implementation boundary | Disposition | Owner |
|---|---|---|---|---|
| TK-N01 | Part demand and Nest scope | R23-R31 demand/All-Checked/shared-section scope | BOUNDED_VERIFIED | T08 |
| TK-N02 | Stock length, availability, gap and reserved tail | R29/R31 per-section stock/availability/gap/tail tests | BOUNDED_VERIFIED; length-only | T08 |
| TK-N03 | Confirm Auto Nest fixture | R31 bounded Auto producer/atomic locked retention | BOUNDED_VERIFIED; geometry open | T08 |
| TK-N04 | Create manual stock | R30/R31 Manual stock Cancel/Confirm and shared section | BOUNDED_VERIFIED | T08 |
| TK-N05 | Place and adjust a fixture placement | R31/R32 Place/body menu/Earlier-Later-Remove; rotation separate | BOUNDED_VERIFIED for supported branches | T08 |
| TK-N06 | Result selection, repeats and rebuild locks | R31/R32 current/checks/locks/rebuild; repeats final fixture T08 | BOUNDED_VERIFIED; F-D recheck | T04/T08 |

### TK-SORT-005 / TK-SORT-005-B05-R02-P1

| ID | Exact approved function | Evidence / implementation boundary | Disposition | Owner |
|---|---|---|---|---|
| TK-S01 | Sort along Y | Y strategy present but no geometric producer | DEPENDENCY_OPEN | T09 |
| TK-S02 | Sort by face | Face strategy present but no geometric producer | DEPENDENCY_OPEN | T09 |
| TK-S03 | Manual sequence | R24 staged Manual order/Finish/Cancel tests and capture | BOUNDED_VERIFIED | T09 |
| TK-S04 | Simulation selected/all and controls | R24 result-only ordinal review playback; no kinematics | PARTIAL | T09 |
| TK-S05 | Keep Nest, Sort and playback separate | R24 explicit order/review separation; final timeline pending | BOUNDED_VERIFIED in bounded scope | T09/T11 |

### TK-FILES-006 / TK-FILES-006-B06-R02-P1

| ID | Exact approved function | Evidence / implementation boundary | Disposition | Owner |
|---|---|---|---|---|
| TK-E01 | New/Open dirty boundary | R12/R19 session New/Open dirty coordinator | PARTIAL; disk persistence G0 OPEN | T11 |
| TK-E02 | Retain/open review snapshot | R12/R19 in-process deep-copy retained snapshot | BOUNDED_VERIFIED in session; restart separate | T11 |
| TK-E03 | Export current/checked/all results | R21/R22 Current/Selected/All preview scopes | BOUNDED_VERIFIED; preview only | T10 |
| TK-E04 | Review export boundary and format meaning | R21/R22 read-only review summary, no file written | BOUNDED_VERIFIED; codec/LTCP OPEN | T10 |
| TK-E05 | Dialog Apply/Cancel and filename validation | R21/R19 filename/Cancel/invalid guard tests | BOUNDED_VERIFIED in session/preview | T10/T11 |

### TK-MAIN-001 / TK-MAIN-001-B07-R01-P1

| ID | Exact approved function | Evidence / implementation boundary | Disposition | Owner |
|---|---|---|---|---|
| TK-F01 | Open Add menu / Standard Part | R11 Add/StandardPart entry; final menu layout audit T04 | BOUNDED_VERIFIED | T04/T05 |
| TK-F05 | Library checkbox and current part | R11/R31 source current/check identity; refresh/sort tests | BOUNDED_VERIFIED | T04 |
| TK-F06 | Select / clear contour | Existing contour selection; final source/result clear audit pending | RECHECK | T04 |
| TK-F07 | Requested part quantity | R11/R31 stable demand and unplaced accounting | BOUNDED_VERIFIED | T04/T05 |
| TK-F08 | Display overlays | MainWindow Display menu; exact B07 overlays audit pending | RECHECK | T04 |
| TK-F09 | Preview view preset | MainWindow View menu; exact B07 view preset audit pending | RECHECK | T04 |
| TK-F10 | Active preview layer | R09 layer strip exclusive/view-only guards | BOUNDED_VERIFIED; final multipart recheck | T04/T06 |
| TK-F11 | New review document with dirty boundary | R12/R19 session dirty New coordinator | PARTIAL; session only | T11 |
| TK-F12 | Deferred scope notice | Capability notices exist; exact destination list audit pending | RECHECK | T04/T07 |

### TK-PART-001 / TK-PART-001-B07-R01-P1

| ID | Exact approved function | Evidence / implementation boundary | Disposition | Owner |
|---|---|---|---|---|
| TK-F02 | Choose standard profile | R11 Circle chooser; other B02 profiles remain separate | BOUNDED_VERIFIED for Circle | T05 |
| TK-F03 | Wizard Back / Cancel / close | R11 staged Back/Cancel/close tests | BOUNDED_VERIFIED | T05 |
| TK-F04 | Create local standard part | R11 real Circle append/provenance/controller tests | BOUNDED_VERIFIED | T05 |
| TK-F13 | Circle diameter step | R11 Circle diameter and invalid branch | BOUNDED_VERIFIED | T05 |
| TK-F14 | Tube and end-surface parameters | R11 wall/length/end-axis fields; nonzero end geometry capability open | PARTIAL | T05 |

### TK-FLOW-007 / TK-FLOW-007-B07-R01-P1

| ID | Exact approved function | Evidence / implementation boundary | Disposition | Owner |
|---|---|---|---|---|
| TK-W01 | Stable part / placement contour identity | R31/R32 result-owned stable IDs and placement contour provenance | BOUNDED_VERIFIED; final chain pending | T08/T11 |
| TK-W02 | Atomic Nest and eligible locked results | R31 atomic Auto/shared/locked-demand guards | BOUNDED_VERIFIED; Craft stale chain T07 | T08 |
| TK-W03 | Compensation ownership and stale propagation | B07 per-part Compensation/revision intent absent | OPEN_UI_OR_INTENT | T07 |
| TK-W04 | Snapshot retains Craft, stock and order | Session snapshot exists; missing Craft intent cannot round-trip yet | PARTIAL | T07/T11 |
| TK-W05 | Explicit stage handoff and readable export | R21-R32 explicit bounded stages/readable preview; Craft gap | PARTIAL | T07/T09/T10/T11 |
| TK-W06 | Append / Cancel across document contexts | R11/R19 append/Cancel/session guards; final integrated chain pending | BOUNDED_VERIFIED; final chain pending | T05/T11 |

### TK-LAYERS-008 / TK-LAYERS-008-SL-R02-P1

| ID | Exact approved function | Evidence / implementation boundary | Disposition | Owner |
|---|---|---|---|---|
| SL-01 | Edit project layers | R09 eight-layer editor/metadata-process transactions; multipart final recheck | BOUNDED_VERIFIED | T06 |
| SL-02 | Assign contour layer | R09 Selected/All/filter guards; final cross-part identity pending | BOUNDED_VERIFIED | T06 |
| SL-03 | Optional preview suggestions | R09 optional suggestion/readiness fields; real assigned preview producer absent | PARTIAL / DEPENDENCY_OPEN | T06/T07 |
| SL-04 | Settings ownership and view-only swatch | R09 fixed units/view-only swatch; session snapshot separate | BOUNDED_VERIFIED in bounded scope | T04/T06/T11 |

## All 17 approved Settings/Layers states

Reference root is frozen `docs/approved/TK-LAYERS-008/SL-R02-P1/`; exact PNG
paths are retained from the historical ledger. `REGIONAL_UI_VERIFIED` is a
regional result, not full-state visual approval.

| State | Frozen reference | Current R11–R32 reconciliation | Next owner |
|---|---|---|---|
| SL-workspace | `qa/screens-r02/workspace.png` | R09 shell verified; R29–R32 preserve shell; full fixture `CONTEXT_MISMATCH` | T04 |
| SL-empty | `qa/extra-r02/empty.png` | R09 empty Results structure; full context mismatch | T04 |
| SL-editor | `qa/screens-r02/editor.png` | R09 dialog controls/interaction regional PASS; multipart final-hash recheck pending | T06 |
| SL-metadata | `qa/screens-r02/metadata.png` | R09 Apply/reopen/Craft unchanged; T07 Craft boundary still open | T06/T07 |
| SL-invalid | `qa/screens-r02/invalid.png` | R09 invalid name/error/focus regional PASS | T06 |
| SL-assign | `qa/screens-r02/assign.png` | R09 Assign Selected/All/filter states; multipart final-hash recheck pending | T06 |
| SL-all | `qa/screens-r02/all.png` | R09 All/filter/counts/pending Cancel | T06 |
| SL-mixed | `qa/screens-r02/mixed.png` | R09 diagnostic mixed state; real multipart desktop context pending | T06 |
| SL-no-selection | `qa/screens-r02/no-selection.png` | R09 disabled Apply/no-op | T06 |
| SL-suggestions | `qa/screens-r02/suggestions.png` | R09 readiness/stale copy; assigned preview adapter remains capability-gated | T06 |
| SL-intent | `qa/screens-r02/intent.png` | R09 intent clear/scrollbar/disabled pierce; production preview OPEN | T06 |
| SL-engrave | `qa/screens-r02/engrave.png` | R09 L8 protected/disabled pierce/unset | T06 |
| SL-result | `qa/screens-r02/result.png` | R09 editor region; R32 result scene separate; full result fixture mismatch | T06/T08 |
| SL-stale | `qa/screens-r02/stale.png` | R09 stale/lock structure; R31/R32 bounded stale clearing; production result still separate | T08 |
| SL-import | `qa/screens-r02/import.png` | R11 mapping/append/cancel bounded evidence; final integrated chain pending | T05 |
| SL-import-blocked | `qa/screens-r02/import-blocked.png` | R11 mixed/invalid mapping guard bounded; capability boundary explicit | T05 |
| SL-dirty | `qa/screens-r02/dirty.png` | R12/R19 session dirty Save/Discard/Cancel; disk persistence remains OPEN | T11 |

## A01–A24 acceptance reconciliation

| Acceptance | Current disposition after R11–R32 | Evidence/owner |
|---|---|---|
| A01 | BOUNDED_VERIFIED | R09 catalogue8/protected roles; T06 final multipart check |
| A02 | BOUNDED_VERIFIED | R09 metadata Apply/reopen; T06 revision check |
| A03 | BOUNDED_VERIFIED | R09 invalid name/error plus core validation; T06 |
| A04 | BOUNDED_VERIFIED | R09 row staging/Cancel/no-op; T06 |
| A05 | PARTIAL | R09 view-only layer; R11 Create defaults; T05/T06 integrated check |
| A06 | PARTIAL | R09 Assign and R11 multipart identity; T06 final cross-part check |
| A07 | BOUNDED_VERIFIED | R09 All/filter/count fixture; T06 current-part fixture |
| A08 | BOUNDED_VERIFIED | R09 empty selection/disabled Apply/no-op; T06 |
| A09 | BOUNDED_VERIFIED | R09 empty/result guards; T06/T08 context recheck |
| A10 | PARTIAL | R09 diagnostic mixed; real multipart branch T06 |
| A11 | BOUNDED_VERIFIED | Existing generation/epoch/context tests; T06 receipt |
| A12 | PARTIAL / DEPENDENCY_OPEN | intent revision/stale tests; assigned producer T07/T06 |
| A13 | BOUNDED_VERIFIED | unused-layer numeric/revision tests; T06 |
| A14 | BOUNDED_VERIFIED | unset vs0/readiness tests; T06 |
| A15 | BOUNDED_VERIFIED | malformed/zero semantics tests; T06 |
| A16 | PARTIAL / DEPENDENCY_OPEN | Engrave UI guarded; real preview capability T07 |
| A17 | PARTIAL | stale reason/counter tests; producer chain T07/T08 |
| A18 | BOUNDED_VERIFIED | editor/Assign invalid/Cancel/no-op evidence; T06 final hash |
| A19 | BOUNDED_VERIFIED | R11 mapping/append and provenance guards; T05 final fixture |
| A20 | BOUNDED_VERIFIED | R11 mixed/invalid atomic mapping; T05 |
| A21 | BOUNDED_VERIFIED | R31/R32 lock/stale action guards; T08/T10 |
| A22 | BOUNDED_VERIFIED | dedup/content/Craft revision tests; T06/T07 |
| A23 | PARTIAL | R12/R19 deep-copy session snapshot; disk round-trip G0 OPEN; T11 |
| A24 | PARTIAL | R12/R19 dirty destination coordinator; disk Open/Save G0 OPEN; T11 |

## Dependency disposition and task routing

| Dependency | Bounded work now present | Remaining boundary | Plan22 owner |
|---|---|---|---|
| DEP-01 | R11 multipart source worksets, Create append, current IDs/demand | final integrated UI/fixture and profile function coverage | T05 |
| DEP-02 | R11 mapping/unknown/mixed structural guards | exact source capability/native parity | T05 |
| DEP-03 | R12/R19 deep-copy/session New/Save/Open coordinator | disk LTCP/G0 and restart persistence | T11 |
| DEP-04 | assigned-layer resolver/readiness guards | real W/mm/min/ms preview and normal/arc producer | T06/T07 |
| DEP-05 | R21–R32 bounded result/export/playback/Nest/manual/shared/viewport | full production result producers and geometric acceptance | T08–T10 |

## T02 exit and next step

T02 has indexed **10 baselines, 60 function IDs, 17 states and A01–A24**. Every
open item has a concrete owner T04–T11. R11–R32 receipts are retained and not
relabelled as a new final-hash run. M1 remains **PARTIAL** until the T03 source/fixture matrix is verified. Next: finish
T03, then T04/T05/T06 in the M2 order. Exact function semantics were corrected in
T03 against selected BASELINE.json files; no functions were silently dropped.
