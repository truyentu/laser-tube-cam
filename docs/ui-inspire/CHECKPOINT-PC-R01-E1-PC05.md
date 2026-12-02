# UI Inspire checkpoint — Part correction E1 / PC-05 Drawing wrapping line

Updated: 2026-11-16, Asia/Bangkok  
Scope/track: `TK-PART-CORRECTION-013` · `PC-R01-P1` · `E1/PC-05`  
Phase: **bounded native behavior card ready; geometry/producer still open**

## Latest user request

Continue PC-05 Drawing wrapping line in the ordered TubeKit Part correction
survey, using manual and live app before algorithm/producer implementation.

## Completed

- Read manual physical/printed page 55 text and opened the full PNG.
- Reused user TubeKit PID `19852`/HWND `134390` through the authorized exact-app
  Pillow/GDI fallback; native screenshot remains `UNVERIFIED`.
- Observed direct picking mode, two-point success, background misses, preview,
  automatic reset after each completed pair, cross-face visible bend, repeated
  line creation, context-menu exit, Escape and per-line Undo.
- Recorded that context Cancel/Escape retain completed lines, while Escape
  removes an incomplete pair. Right-click opens an exit menu in this context.
- Removed all three completed PC-05 scratch lines by verified Undo; no modal
  or drawing mode remains. No file was saved/exported.
- Wrote [native matrix](../part-correction/native-evidence/PC-05-wrapping-line-20261116.md),
  [behavior card](../part-correction/behavior-survey/PC-05-wrapping-line.md) and
  [fixture](../part-correction/fixtures/PC-05-wrapping-line-fixture.md).

## Open gates and target delta

- Shift direction is an observed live instruction, **not an exercised branch**;
  the fallback has no Shift/general keyboard API. No transport was added.
- Exact surface coordinates, developed interpolation, seam/winding/route,
  round-tube and same-point/on-edge behavior remain OPEN. A later same-face
  pair has separated visible pieces, so shortest-route semantics are unproven.
- Provenance, process/layer ownership, Result/CAM invalidation, Redo and
  Save/Open remain OPEN.
- Native immediate per-pair mutation/retained results differs from treating
  the target Finish/Cancel shell as a whole-session transaction. Reconcile
  before producer design; preserve immutable packages and registry decisions.

No Qt/source code, build, automated test, approved/prepared package or hardware
state changed. There was a fresh **TubeKit app** survey; no fresh LaserTubeCam
app/test run. No Qt capability is upgraded.

Evidence/docs integrity: 31 PNG hashes/identities, 24 receipts, two source
hashes and 30 selected local links checked with zero errors; see
[validation report](../../debug_output/part-correction-behavior-pc05-20261116/PC05-DOCS-EVIDENCE-VALIDATION.json).
This check is not an automated producer test or geometry verification.

## Final app/process state

Final capture: `debug_output/part-correction-behavior-pc05-20261116/28-final-clean.png`,
SHA256 `B60D79F2DAADA71F2BC0E73477AD24C0B2A876464A083553144F14DAC762B10F`,
captured `2026-11-16 14:35:53` Asia/Bangkok. TubeKit title `EmpowerTubekit`,
outer bounds `[6,0,1370,726]`, image `1364×726`; current scratch part
`pc03-pentagonal-irregular` / `Free-shaped tube5`, no PC-05 line/modal/pending
preview. No input after this capture.

Final inventory: user TubeKit PID `19852` and user R51 PID `22856` retained;
R51 untouched. No process launched/closed. Keep TubeKit for the next survey.

## Resume

1. Read current status/cursor; take fresh exact-app list/capture/view before input.
2. Next ordered function is **PC-06 — Curve segment**. Inspect page 55 and a
   known existing curve fixture; record split picking, successful fragments,
   Cancel/no-op and Undo. PC-06 has not started in this slice.
3. Keep PC-05 Shift/seam/geometry/metadata gaps in the E1 backlog; resolve
   before writing its typed producer contract or choosing OCCT operations.
4. Do not replay historical pixel coordinates/receipts or edit approved bytes.
