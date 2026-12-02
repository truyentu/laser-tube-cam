# Plan22 — inline code review

Final continuation reviewed `MainWindow::openResultSortMenu`,
`MainWindow::updateStatus` and the timer regression on R40
`e90c55ea2f2c93a28a136dd2d911992dfc26cfee3e6b15c312bcba55ca599948`.
The menu heading is a registered QWidgetAction, so actual mouse hit regions are
included in Qt layout. Clean real-library status is checked before the legacy
import fallback; dirty, diagnostic-fixture and empty branches remain distinct.
The timer regression observes first progress and bounded completion rather than
assuming ticks during a wall-clock sleep. Product timer behavior was unchanged
by that test correction. Final6 CTest289/289, helper51/51 and10 baselines passed;
exact logs and final desktop boundaries are in the final evidence manifest.

2026-11-13. Reviewed inline as requested; no agents, commit or worktree.
This is not an independent reviewer sign-off. Final a05 desktop gate is now
closed for the bounded chain: [receipt](FINAL-DESKTOP.md). Real mouse Manual,
source Craft provenance, dirty/stale separation and pinned old/current snapshots
were observed on the final hash; process19684 closed normally and exit verified.
Full workspace/native screenshot/production gates remain separate as recorded
in the final evidence manifest. No product edit or rebuild followed this QA.

## Reviewed boundaries

- `MainWindow`: ordinal result review uses prepareResultPlayback rather than the
  geometric toolpath availability gate. Selection follows committed result order;
  scope/context/generation reset transient progress. Playback sets busy, preserves
  Stop position, supports pause/speed/seek/completion/restart, and changes no source,
  placement or committed order. Seek shortcuts now respect disabled controls.
- Manual picks are unique stable placement-contour IDs. Staging captures the live
  token/order; Finish appends untouched original IDs and controller validates the
  permutation. Cancel/Escape/no-op and changed context preserve project content.
  Busy is released before controller commit; the token intentionally treats busy
  as a guard rather than persistent content. Library/Results/ribbon editing is
  effectively disabled while staging or playing.
- `TubeViewerWidget`: result-contour hits emit result identity/local mapping;
  result bodies retain the separate placement menu path. Review color/ordinal
  overlays do not manufacture geometric toolpaths or source contour points.
- `BasicCraftDialogs`: source-owned Craft transaction/model unchanged by the final
  Compensation layout correction. B07 form ordering supersedes the earlier B03
  Compensation region; all controls retain their existing IDs, filter semantics
  and controller validation. Scope control fits text without altering font.
- `DocumentController::buildResultExportSummary`: resolve current/selected/all
  through core guards first; then report result-owned stock/placements/repeats and
  unique source IDs/revisions/epoch/Compensation intent. Absent provenance remains
  unavailable. Reading current source intent is permitted only after freshness
  checks; it is explicitly not a captured geometric toolpath or file serializer.
- `ProjectSessionFlow`: Dirty Open copies destination/name before Save overwrites
  the retained slot, and copies them into the Open closure. Snapshot restore still
  validates atomically and resets transient context/generation. Cancel clears all
  pending intent. Current saved snapshot and requested Open target remain distinct.
- Exact R40 helper allowlist retains executable isolation and single-attempt
  snapshot guards. Capture-only workflow fixture uses real Circle/stock/controller
  commands, with optional schematic rendering clearly identified. No injected
  solver result, production codec, machine input or security setting is involved.

## Regression evidence

Recorded REDs: five initial workflow failures, Dirty Open restoring the wrong
destination, and End bypassing disabled seek. The current focused suite includes
real Create→Layers/Craft→Nest→Manual/review→Export→snapshot/stale/restore controller/
MainWindow integration. Pure helper tests prove policy, not successful live input.
Exact final commands/counts/hashes are supplied in EVIDENCE.json after QA finishes.

## Remaining risks/gates

Real arbitrary-solid/collision Nest, direct Craft point picking, lead/offset/joint
geometry, geometric Y/Face and timed path simulation, assigned-layer physical
preview, proprietary/native import coverage and disk LTCP/restart persistence are
outside this bounded implementation. Profile envelopes, ordinal playback, intent
metadata and in-memory snapshots cannot establish those capabilities. Reports and
advanced authoring still require their own source/review/approval workflow.

No known additional code defect was found by this focused review. This statement
does not waive open UI findings, unviewed images or the continuous desktop gate.
