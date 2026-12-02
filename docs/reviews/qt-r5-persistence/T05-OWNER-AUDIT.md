# T05 — historical controller ownership audit

Pre-integration audit, retained for rationale. Controller/file ownership is now
connected for supported recipes; current results and remaining producer gaps are
in [T05 results](T05-CONTROLLER-RESULTS.md) and [R42 review](REVIEW.md).

Read after `T05-STORE-RESULTS.md`. This is a code audit/resume note, not a new
approval requirement or evidence of an already connected Qt workflow.

## Verified existing seams

- `DocumentController::captureSnapshot()` synchronizes the active workset into
  `LibraryPart`; the retained snapshot deep-copies `TubeDocument`. It currently
  carries no portable asset table/source import options or result input stamps.
- `appendSource` assigns checked part IDs, creates stable feature bindings and
  commits the Library and LayerProject together. The allocator cursor is private
  `nextPartId_`; restore currently searches for collisions rather than restoring
  a persisted cursor. Do not derive identity from a display row.
- STEP import retains a filesystem path and process-local shape handle, not an
  immutable source blob. DXF prepare retains contours/source keys, but likewise
  not source bytes. Capture exact bytes and options when accepting the import,
  or validate an explicit immutable source snapshot; Save must not quietly treat
  a later file at the path as the source.
- Standard Circle creation validates a real solid and then creates two analytic
  source-end rings. Reuse that producer for restore, not unrelated persisted or
  display fixtures. `PartDrawSpec` may contain holes even though the current
  standard Circle UI creates none.
- `restoreSnapshot` validates source/feature/binding/Craft/result structure before
  replacement and checks generation exhaustion. It is useful for a temporary
  geometry candidate, but assumes all restored profiles have a current runtime
  producer. Core's Ellipse/Stadium must never be coerced to Round to satisfy it.
- Legacy result `partIds` is a per-placement sequence; `CamResult.partIds` is a
  unique source set. Legacy order may be `placementId/localId` (and historical
  raw local IDs). Convert using the actual placement inventory, never ambiguous
  string splitting or current display row. Slash is valid in stable IDs.

## Integration invariants

1. Capture geometry/Craft/demand/epoch/contour stamps when a Nest/manual-result
   producer commits, including through review snapshots. Updating from current
   sources at Save would disguise stale provenance and is prohibited by G0.
2. Track process-relevant layer changes in a result's layer input revision.
   Approved Layers metadata-only edits need not stale results. Do not invalidate
   results merely because a display name/color changed.
3. `setFeatureEnabled` currently sets dirty without incrementing content revision
   and does not recognize no-op. Audit it and all mutation/derived completion
   paths before treating the old clock as the new Save fence. Generate/preview/
   export and session `.review.json` retention must not clean the real persisted
   document revision under G0.
4. Keep runtime generation independent from restored content clocks. A worker
   completion, pending dialog or Save acknowledgment from another generation
   must not replace or clean the new document. Selection is transient state and
   does not count as a content edit.
5. Preserve original stock section, old-epoch order and captured stamps for stale
   results. Fresh results must match restored geometry inventory. Engine mismatch
   makes runtime derivatives stale; it must not silently accept caches or run
   the full pipeline.
6. Parse/asset validation and geometry reconstruction must complete in a temporary
   candidate before live document, selection, context, destination or dirty state
   changes. The atomic store alone cannot establish controller atomicity.

B06 describes a session-memory `.review.json` flow. Approved G0/Plan25 authorize
real project persistence engineering; they do not change that frozen UI package.
Record necessary dialog label/filename/path deltas in a mutable UI map, preserve
layout/controls, then verify actual Qt against the selected target.
