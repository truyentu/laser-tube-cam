# R43 — inline code review

Reviewed against Plan25/T05 and Plan26 on 2026-11-14. Review performed inline;
no agents/delegation, commit, worktree or merge. Final source pins are in EVIDENCE.

## Reviewed invariants

- Parametric restoration shares a real geometry producer with Circle creation,
  preserves end IDs1/2, checks stock section/recipe validity, and recognizes real
  through-hole contours. Rectangle widthZ/heightY matches the mapper/viewer.
- Embedded STEP bytes replay through the import adapter; measured thickness is
  propagated, axis hint applied after transfer, and regenerated profile checked.
  Unknown options/adapters cannot silently become a nominal Circle.
- DXF replay applies scale/CCW rotation/offsets/axial copies, deterministic IDs,
  finite checks and bounded point/contour capacity. Rectangular periodic mapping
  no longer performs unbounded subtraction loops.
- Save reconstructs and compares contour inventory/type/through/3D coordinates
  before atomic I/O. It keeps the preflight token, fences late completion, and
  cannot acknowledge an unsupported or changed source recipe as saved.
- Open builds an isolated validated document before replacement; unsupported
  profile/end/corner/marking/seam recipes preserve the live document/selection.
- Source viewport uses accepted STEP asset bytes/drawSpec, not original paths;
  the AIS shape outlives temporary reader/analyzer/file objects.
- No production job writer/toolpath/machine output or advanced-authoring UI was
  added. Existing G4 missing-capability fence remains.

## Findings and disposition

Implementation/testing exposed and corrected Rectangle's swapped solid frame,
silently ignored rectangular seam, Save of mismatched runtime geometry, and the
axis-hint reset during STEP transfer. The mixed-test stock-length rejection was
correct existing behavior; only the test fixture changed to stock200.

No unresolved blocking issue identified for the supported G3 matrix. Evidence:
full422/422 CTest (including14 G3 tests), helper54/54, baseline11/11 and final-binary
fresh/stale restart plus expected unsupported Open. Counts overlap as documented.

Limits: no independent-agent review; arbitrary CAD/Rectangle STEP recognition,
advanced-authoring geometry, full-workspace visual parity and G4 are not accepted
by this review. Unsupported-runtime branches fail explicitly; they do not become
supported merely because their fields exist in the codec.
