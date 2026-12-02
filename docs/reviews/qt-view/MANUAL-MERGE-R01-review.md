# Manual Merge R01 — UI review handoff

**Status:** `WRITTEN_HANDOFF_ONLY / EXACT_PACKAGE_NOT_PREPARED / NOT_REVIEWED`  
**Authority:** inherit `VW-R01-P1`; technical behavior is the approved
MP-01…06 contract.  
**Implementation:** not inserted into Qt.

R49 audit correction: this document and its HTML companion list proposed controls;
they do not contain rendered target states, pinned images or a prepared snapshot.
They are not sufficient for exact UI approval. Source-to-target authoring/visual QA
and package preparation remain necessary before requesting the design decision.

## Review target

Review one narrow authoring surface for the existing Result context:

| Region | Target behavior |
| --- | --- |
| Entry | A Manual Merge command is visible only when a fresh Result has eligible contiguous placements. |
| Placement range | Stable placement occurrence IDs, stock order and selected range are visible; noncontiguous or already merged members are rejected before Apply. |
| Provenance | The dialog exposes the internal cutoff count and source-stamp guarded result; it does not edit source layer/color or create geometry. |
| Footer | Apply commits the detached producer token once; Cancel, close and rejected confirmation keep selection, project bytes and revision unchanged. |
| Result feedback | After Apply, qualified Pseudo refs are selectable; grouped export shows the explicit unsupported-capability reason. |

## Required states

`fresh-empty`, `fresh-eligible`, `range-selected`, `invalid-range`,
`stale-or-locked`, `already-merged`, `confirm-success`, `cancel`, `late-token`,
`undo-redo`. The shell, ribbon groups, Result columns and viewport remain the
approved baseline; only the new authoring surface is in scope.

## Acceptance gates

- Exact source-to-target mapping and selected baseline PNGs are recorded.
- Controls are complete and readable; clipping, missing states and hierarchy
  changes fail the review.
- Same-context Qt capture is opened beside the selected target. Font family,
  antialiasing and equivalent icons remain `ACCEPTED_COSMETIC`.
- Behavior tests cover the approved producer contract, persistence, undo/redo,
  stale/cancel and grouped-export boundary. This package does not claim native
  OEM algorithm parity, machine handling or hardware acceptance.

Until those gates pass, Manual Merge remains a review-only handoff and Part
correction remains deferred.
