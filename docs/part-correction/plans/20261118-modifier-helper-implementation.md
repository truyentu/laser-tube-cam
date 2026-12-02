# TubeKit modifier-click implementation plan

> **For agentic workers:** Execute inline using executing-plans, with TDD and evidence checkpoints. No agents requested. Steps below track the approved survey-tool scope.

**Goal:** Deliver exactly one guarded Shift/Ctrl + left/right click for PC-13 → PC-06 → PC-05 native behavior probes.

**Architecture:** Add `modifier-click` to the existing exact-TubeKit helper. Reuse snapshot/hash/age/identity/foreground/hit/held-input/one-attempt checks. Send one four-event packet; derive releases from the entire inserted prefix and record cleanup without replay.

**Tech stack:** Existing Python 3.13/ctypes/Win32/Pillow; unittest. No install or LaserTubeCam source changes.

Approval: user replies “Duyệt thiết kế mở rộng helper (khuyên dùng)” and “Duyệt helper Shift/Ctrl để tự khảo sát tiếp”, received 2026-11-18. Primary design: [modifier input](../behavior-survey/MODIFIER-INPUT-DESIGN-20261118.md). Dedicated command follows this design; the earlier optional-click-argument proposal is historical.

Workspace: existing user-selected root contains active scratch evidence required by the helper's path policy. `git` is unavailable on PATH; no Git worktree/branch/commit claimed. Keep changes bounded to the two existing helper/test files and new mutable survey docs, with pre-edit copies under debug_output. No security/configuration/install changes.

## Files and responsibilities

- `tools/tubekit_desktop.py`: packet, prefix cleanup, modified-click policy/CLI/receipts.
- `tools/tests/test_tubekit_desktop.py`: data-only packet and injected Win32-boundary tests, never real input.
- `tools/TUBEKIT_DESKTOP.md`: bounded command, outcomes and limitations.
- `debug_output/pc-modifier-helper-20261118/`: before copies, RED/GREEN logs and API references.
- Native evidence/cards/matrix/CURRENT/status: separately record actual observed gestures and remaining gates.

## 1. Baseline and packet TDD

- [x] Read the approved design, current checkpoint, helper and policy suite; run baseline: 23 tests pass.
- [ ] Read Microsoft SendInput/KEYBDINPUT/MOUSEINPUT descriptions before changing Win32 behavior.
- [ ] Save pre-edit helper/test copies without overwrite.
- [ ] Add failing tests for `modified_click_events(modifier, button)`: exactly `(key-down, mouse-down, mouse-up, key-up)`, Shift=0x10, Ctrl=0x11, left=2/4, right=8/16; reject all other names/combinations/buttons.
- [ ] Run the full suite and preserve RED output for the missing behavior.
- [ ] Implement `modified_click_events` with the existing INPUT layout and GuardError.

## 2. Prefix cleanup and target TDD

- [ ] Add failing tests for every inserted prefix (0–3) of each four-event packet. Cleanup order is mouse-up then modifier-up for prefix2; modifier-up for prefix1/3; none for prefix0. Never resend a down event.
- [ ] Cover cleanup short-write reporting, complete packets, held-key refusal, and unchanged mouse/Unicode cleanup behavior.
- [ ] Add failing target tests: accept only EmpowerTubekit/Edit contour vector, no popup or double-click; reuse reference/action rejection for stale, changed, foreign, hidden, out-of-bounds sources.
- [ ] Implement prefix tracking in `Windows.send`, one release batch on incomplete send, result detail attached to GuardError and action receipt.
- [ ] Integrate optional internal modifier into Windows.click; verify modified key/button release after complete input. Existing plain-click CLI unchanged.

## 3. CLI and receipt TDD

- [ ] Add `modifier-click --modifier shift|ctrl --button left|right` with required reviewed snapshot/coordinates/after capture; other commands do not accept modifier.
- [ ] Test actual `act` dispatch with a fake OS boundary: correct modifier/button/point, source consumed once, receipt persists failure/cleanup, no second input after a consumed source. Use a temporary directory under debug_output; fake capture is not native evidence.
- [ ] Run the entire helper policy suite and syntax/help checks; save GREEN output. Inspect changes against the exact approved limits.
- [ ] Document command and partial-send behavior. Do not call policy PASS live gesture success.

## 4. Native survey after GREEN

- [ ] Fresh runtime inventory and exact-app foreground capture/view; retain user TubeKit and LaserTubeCam; launch no new GUI unless required.
- [ ] PC-13: scratch fixture → editor; count visible nodes; one Shift-left → inspect count/shape; Shift-right on that node → inspect; test Cancel and Confirm/reopen/reversal using identified scratch commands only.
- [ ] PC-06: same baseline, ordinary split versus Ctrl split; compare fragment arrows/direction, exit/Undo and restore scratch.
- [ ] PC-05: matched endpoints with/without Shift; inspect preview and committed route; exit/Undo and restore scratch.
- [ ] PC-12-G05 is independent: use a pristine qualified collision fixture before comparing Deviation. Record any fixture gate explicitly; no blind radius sweep.
- [ ] Update behavior cards/matrix/remaining summary/checkpoint/CURRENT/PROJECT_STATUS/QT_CAPABILITY_STATUS with actual evidence and process lifetime. No target approval or producer acceptance upgrade.
