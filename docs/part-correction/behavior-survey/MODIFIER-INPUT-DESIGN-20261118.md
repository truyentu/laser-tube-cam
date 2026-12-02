# TubeKit survey — bounded Shift/Ctrl mouse support

## Later scoped extension

User subsequently directed the agent to perform the prepared held-Ctrl gesture
instead of handing it back. [Fixed held design/plan](HELD-CTRL-DESIGN-PLAN-20261118.md)
adds exactly1s/Ctrl-left/1s in a separate command/TDD39 tests OK. Earlier packet
approval and no-hold scope below remain historical facts, not a current pending
approval. No general duration/keyboard/app expansion was added.

2026-11-18. **APPROVED / IMPLEMENTED / BOUNDED_LIVE_RECORDED**.
Scope is survey tooling only; no LaserTubeCam producer/algorithm/Qt changes.

User replies: “Duyệt thiết kế mở rộng helper (khuyên dùng)” and
“Duyệt helper Shift/Ctrl để tự khảo sát tiếp”. Approval covers option1 below.
Helper/tests changed through TDD; full unique suite32 tests OK, fresh rerun
`debug_output/pc-modifier-helper-20261118/GREEN-RESUME.txt`.
[Native result](../native-evidence/PC-modifier-return-pass-20261118.md):
PC-13 Shift add/delete and PC-05 alternate route RECORDED_BOUNDED; PC-06 Ctrl
packets delivered but semantics unresolved. PC-12 natural Deviation still
fixture-gated. Earlier proposed wording below describes the approved design,
not an outstanding permission request. No approval extends to hold durations,
other executables or LaserTubeCam implementation.

## Purpose and alternatives

PC-05 Shift direction, PC-06 Ctrl reverse and PC-13 Shift-left add / Shift-right
delete have manual/UI instructions, but current Sky/CUA mouse APIs cannot hold
a keyboard modifier across a click. A completed press_key chord is not an
equivalent gesture. Existing helper refuses already-held modifiers.

1. Recommended: extend existing exact-TubeKit guarded helper with one bounded
   modified-click. Agent can complete repeatable before/after/Undo surveys.
   Cost: small tested change to tools/tubekit_desktop.py and its policy suite.
2. User performs the few modifier gestures while agent prepares each context,
   captures and records results. No tool change, but needs coordinated handoff.
3. Keep these branches OPEN and finish only the bounded baseline report.
   No extra tool work; does not satisfy complete branch observation.

## Proposed design

- Add a dedicated modified-click command. Exactly one modifier: Shift or Ctrl;
  exactly one left/right mouse click. No arbitrary keys/chords, hold duration,
  drag, repeat, double-click, terminal input or other executable support.
- Permit only the exact existing TubeKit.exe, an observed EmpowerTubekit or
  Edit contour vector window, and a caller-inspected viewport/canvas point.
  Add no global service, OS setting, permission or installed skill changes.
- Preserve all current source-image SHA256, PID/HWND/title/bounds, freshness,
  foreground/hit, visibility, already-held-key/button and single-attempt guards.
  Stale/occluded/foreign targets fail before any input. Never relax a guard to
  obtain a survey result.
- One bounded packet: modifier down → mouse down/up → modifier up. Track the
  inserted prefix if SendInput is partial; release every modifier/button
  actually injected and still held, without replaying the click. Capture and
  inspect the after-state; ambiguous result stops mutation until reobserved.
- Receipt records modifier/button/point, input outcome, cleanup and after-image.
  Pure tests do not count as live TubeKit gesture evidence.

## Verification and survey sequence after approval

First TDD: fail tests for valid/invalid modifier packets, every partial-send
prefix and release order, target/title/point rejection, stale/foreign/held keys
and one-attempt behavior; implement minimally; run the full existing helper
policy suite. Read the existing Microsoft SendInput/KEYBDINPUT/MOUSEINPUT
references and confirm installed interfaces before implementation.

Then scratch fixtures only: PC-13 Shift-left adds a node / Shift-right removes
it, before/after counts, Cancel/Confirm/reopen/reversal; PC-06 controlled Ctrl
split versus ordinary split on identical baseline, fragment direction and
Undo; PC-05 matched two-point route with/without Shift, preview/result/exit/Undo.
Every action requires a fresh inspected image. Do not infer a gesture worked
from the API returning successfully. Restore scratch geometry/preferences.

PC-12-G05 natural Deviation still needs a separate qualified pristine collision
fixture. This helper change does not resolve that fixture gate or authorize a
radius sweep, solver implementation, Save/Export or machine action.

## Review outcome

User selected option1 explicitly. The bounded helper has been implemented and
tested; live gestures are recorded separately from pure tests. The ongoing
survey request authorizes routine observation/evidence/docs without repeated
approval. Product design/producer acceptance and all-branch completion remain
separate; see the two unresolved questions in the linked native report.
