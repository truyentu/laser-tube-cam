# G4 T11–T12 — inline implementation review

2026-11-14. Review executed inline, as Plan27 requires; no agent delegation.
Final source digests are recorded in EVIDENCE.json, rather than inferred from a
commit. No merge or hardware operation is part of this delivery.

| Boundary | Finding / verification |
| --- | --- |
| Source and qualified identity | Export captures the portable value project, resolves only selected result sources, builds actual CAM paths and validates assembled job/strict codec. Missing source curves reject with part-qualified error. Actual manual order is shown from qualified job entries. |
| Capability | Typed per-job validation replaces the unconditional guard only at the approved binding. `requireProductionJobCapabilities` and experimental writer remain unchanged and fenced. A caller boolean or review DTO cannot authorize a job. |
| Cache/ownership | Immutable request/cache/job values, generation/content/context/source/path/operation comparisons; runtime cache is absent from editable serialization. Rejected competing preview during write does not invalidate the owned snapshot. |
| Apply | Proposed intent and generated paths commit once. Failed, canceled or stale candidates preserve committed authoring/cache. No-op can rebuild derived data without increasing revision; no implicit Apply/Nest/Sort or legacy Generate in Export. |
| Destination | Trim/extension checks, normalized absolute path and filesystem-equivalent existing aliases reject the active editable project before atomic begin. A hard-link regression verifies alias identity. |
| Write / lifetime | Pre-write context checked after chooser and before begin. Detached job remains owned through commit. QPointer guards dialog/controller destruction and late receipts; no Save acknowledgment or replay of New/Open. |
| Busy | All four exit/write controls disabled, close/reject blocked while writing. Destruction cancels queued write; nested write/prepare rejected. |
| Atomicity / resources | JobFile validates/encodes before begin, QSaveFile direct fallback OFF, checked limits before allocations and consumer expansion. Failure preserves destination; actual Unicode disk tests, injected short-write/commit errors and codec rejects remain separate evidence. |
| Consumer | Analytic chart geometry retained; profile mapping and normals evaluated, placement translation/rotation applied once, repeats separate. Independent numeric tests and actual final-binary STEP/Rectangle/transformed-arc exports cover this boundary. |
| Workflow | File/ribbon/context use the staged export. Done/Cancel only close. Legacy G-code is a separately labeled route. No Generate/Prepare control added. |
| Presentation | Native-size approved modal bounds retained. Long receipts scroll inside the original48px region; byte count/path remain accessible. Already-dirty revision changes now notify the dialog immediately. Copy corrected to describe calculated Craft geometry. |

Review regressions were reproduced before fixes: missing qualified errors,
competing preview ownership, actual manual order, long receipt accessibility,
and immediate disable after already-dirty revision change. Logs are retained
under `debug_output/g4-t11-review-*` and `g4-t12-ui-review-red*`.

Known limits: direct contour-point placement remains unavailable; advanced
geometry, geometric Nest/collision, Y/Face Sort, timed simulation, downstream
machine support, native CUA transport and full-workspace parity are separate
gates. The desktop helper is scoped to the exact R44 executable; no UAC,
security, provider, credentials or installed-skill change was made.
