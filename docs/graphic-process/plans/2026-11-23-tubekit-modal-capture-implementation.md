# TubeKit owned-modal capture Implementation Plan

> Execute sequentially with executing-plans and TDD. No agents; user authorized execution of the reviewed capture-only design.

**Goal:** Capture one verified TubeKit main + owned modal scene without activation or input, so Check lead error coloring can be inspected.

**Architecture:** Add a separate observation command to the existing exact-executable helper. Enumerate top-level windows in Z order, inspect only visible overlapping surfaces above the main, verify bounded same-process owner chains and sampled hits, then recheck after ImageGrab. Scene metadata is rejected by every input validation path.

**Tech Stack:** Existing Python, ctypes Win32, Pillow, unittest; no dependencies/install or product edits.

## Files

- Modify `tools/tubekit_desktop.py`: read-only owner/surface inventory, scene validation/capture, CLI, input-schema refusal.
- Modify `tools/tests/test_tubekit_desktop.py`: pure policy and mocked capture tests; no live Windows input.
- Modify `tools/TUBEKIT_DESKTOP.md`: command, guards, capture-only limitation and actual verification.
- Evidence: `debug_output/gp-high-value-residual-r154-20261123/`.

## Execution

- [x] Write tests before helper code. Positive owned scene; reject wrong exe/PID, ambiguous main/modal, unrelated/cyclic/foreign owners, invalid visibility/enabled/foreground, third overlapping surfaces, foreign hit, before/after identity/rect/owner/foreground changes, dimensions/blank/output/path errors. Assert activation/input never called. Scene loader and direct input validators must refuse scene schema.
- [x] Run `C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe -m unittest discover -s tools/tests -p test_tubekit_desktop.py -v`; save RED showing missing scene feature while existing tests pass.
- [x] Implement minimal separate `capture-owned-modal --title MAIN --modal-title MODAL --out NEW.png`; retain existing input/capture guards. Read official GetWindow/GW_OWNER and EnumWindows contracts before adding ctypes declarations. Save GREEN/full suite.
- [x] Review changes directly, inspect CLI help, record helper/test hashes.
- [ ] Fresh exact-app inventory/baseline; open ordinary owned dialog, capture scene, open actual PNG and metadata, dismiss normally, verify no history/data edit.
- [ ] If live gate passes: one invalid Lead + valid control setup, deselect and Check lead once; capture main+modal and inspect actual error color. Undo each known new unit separately; protected lower history and old Results retained.
- [ ] Update evidence/cards/register/handoff/checkpoint/CURRENT/status/Qt, preserving exact residual counts. Arc anchor remains OPEN unless a genuinely different qualified native reference can be established; no replay of normalized source-seam trials.

**Acceptance:** Policy/full suite PASS, actual ordinary-modal capture inspected, no input/activation from scene command, and explicit separation of tool verification from behavior closure. No commit or worktree migration of this existing mutable research workspace.

## R154 actual result

53/53 helper tests PASS; live combined-scene gate not passed. Original design approved/implemented; runtime amendment remains pending. No invalid setup; no Arc trial. [Report](../native-evidence/GP-HIGH-VALUE-RESIDUAL-R154-20261123.md)
