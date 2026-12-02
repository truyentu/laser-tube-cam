# R49 — Merge/Pseudo completion verification

2026-11-15. Final R49 producer/consumer verification recorded in [review/evidence](R49-REVIEW.md).
Authority remains VW-R01-P1 and
the approved MP-01…06 engineering contract. New Manual Merge authoring UI is not
approved or inserted into the product. Part correction remains deferred.

## Findings fixed in this continuation

- The apparent intermittent worker race was a dangling test reference: atomic
  Merge replaces the project. The test now owns its pre-commit placements.
  Changing only that ownership passed 100 repetitions. The speculative worker
  destructor change was reverted to the existing quit/wait + finished/deleteLater.
- Select Pseudo had query support and enabled state but no QAction connection.
  Actual-button and Advanced tests now exercise qualified Result selection,
  three-member groups, an unmerged occurrence, rotation, size/layer composition,
  Keep/Clear, Cancel, no-match, late context and byte invariance.
- Structural edits could split Merge groups. Individual placement edits on a
  grouped Result now reject with a reason until Merge is undone.
- Validation checked joins but missed invalid outer boundaries. Every member
  now requires exactly one closed axial start and end cutoff. The controller
  independently checks actual supported straight-end source geometry and
  revalidates the detached draft before commit.
- Runtime Result sources are per occurrence; portable Result sources are unique.
  Their conversion now preserves repeated-source placement identity. The error
  string is evaluated after validation, avoiding an invalidated c_str argument.
- Grouped LTCP projects declare required `result-merge/1.0`; unknown versions
  and grouped metadata missing that declaration reject. Ungrouped old projects
  remain readable. Historical stale groups can persist as nonselectable metadata.
- Undo/Redo now fence generation/revision, preserve the project filename and
  advance content revision once per operation. Subsequent unrelated edits or a
  different document reject stale history. Redo is a new dirty authoring change;
  a subsequent Save acknowledges that revision.

## Evidence collected so far

- `debug_output/view-pseudo-owned-snapshot-repeat100.log`: ownership-only
  diagnostic passed 100 repeats before removing temporary instrumentation.
- `debug_output/view-pseudo-binding-red-tests.log`,
  `view-pseudo-safety-red-tests.log`, `view-pseudo-disk-red-tests.log`,
  `view-pseudo-history-red-tests.log`: reproduced failures before their fixes.
- `debug_output/view-pseudo-binding-green-tests.log`: earlier candidate 7/7;
  `view-pseudo-safety-green-tests.log`: core producer/codec 9/9.
- `debug_output/view-pseudo-r49-baseline-integrity.log`: selected baselines pass.

## Final verification and inline review

- Final all-target Debug build exit0; serial CTest714/714; repeat100/100;
  helper60/60; selected baseline14/14. No tolerance or frozen bytes were changed.
- Result Fit regression first reproduced entry points below the placement strip
  in `view-pseudo-r49-fit-red-tests.log`. The source and Result camera now fit the
  usable region above placement/playback. The final full suite includes the new
  `ResultFitKeepsActualEntryPointsAbovePlacementAndPlaybackOverlays` regression.
- 29 final states opened at1366×768/DPR1; 14 approved pairs +15 supplementary actual
  images. Qualified Pseudo UI, Fit and captions inspected; cosmetic exceptions retained.
- Live Select all6→Pseudo2 and Advanced Confirm/Cancel preserve selection/authoring;
  saved fixture hash equals serialized before/after. Owned PID22720 normally closed,
  exact process/window exit verified; user TubeKit/R46 retained.
- Capture harness used source `selectedFeatureIds` for Result. Its assertion was
  corrected to the independent Result selectionScope; actual test/desktop/image
  evidence remains separate. No product edit or binary change was needed.
- Reviewed producer membership/stamps, atomic token commit, historical stale IO,
  required-capability dispatch, repeated source identity and grouped export guard
  inline under the user's no-agent instruction. No unresolved blocking finding in
  the bounded producer/consumer scope was found. This is not an independent review.

SHA256 `81BB685EF485E0D629DA849C99C1C98D65BBA47DD3CE478567330538F239ADBA`.
New Manual Merge authoring UI and OEM/native/full-workspace/user acceptance remain
OPEN. Earlier R48 image/test evidence retains its original hashes and limits.
