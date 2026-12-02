# Fixed held-Ctrl survey gesture — design and execution plan

2026-11-18, Asia/Bangkok. Survey tooling only.

The prepared handoff described Ctrl held for one second, one left click, then
another second before release. The user replied “bạn ko tự làm dc à,tự check đi”
and “TIẾP TỤC”: carry out that exact gesture autonomously. This supersedes the
earlier packet-only constraint for this specific prepared gesture. It does not
authorize arbitrary durations, keys, repetitions, other apps or CAM changes.

## Design

Keep the existing instantaneous modifier-click unchanged. Add a separate
`held-ctrl-click` command: exact TubeKit executable and EmpowerTubekit canvas,
one Ctrl-down, fixed 1-second settling, one left click, fixed 1-second settling,
Ctrl-up in finally. No configurable duration/modifier/button or popup support.
Retain snapshot hash/freshness/PID/HWND/title/bounds/foreground/hit/visibility,
cursor and pre-existing held-key checks. Recheck target, cursor and other held
keys immediately before the click while allowing only our injected Ctrl.
Record whether Ctrl is down before click and up after release. Release Ctrl
even when the target changes or clicking fails; never replay the click.

Alternatives considered: current packet is already nondiscriminating; repeating
it adds no information. User handoff was declined. Fixed held gesture directly
tests the timing hypothesis without a general keyboard interface.

## Plan — execute locally and sequentially

- [x] Add pure tests for timing/order, target changes, pre-held/foreign keys,
  partial mouse send and release on exception, fixed main-window scope and
  receipt one-attempt dispatch. Watch RED before helper implementation.
- [x] Implement the fixed command in tools/tubekit_desktop.py; run full helper
  policy suite GREEN. Back up pre-edit helper/tests in the current raw run.
- [x] Fresh scratch: matched ordinary vs held-Ctrl on same end contour point;
  exit and inspect independent fragment selections. If reversal is unresolved,
  one held-Ctrl on the verified split boundary is the finite second case.
- [x] Capture actual outcomes and Undo only identified scratch mutations;
  restore display/preferences and original two Parts. Update cards, matrix,
  current queue/status/checkpoint with observed evidence and remaining limits.

Self-review: no placeholder, configurable hold or external application support;
release-on-error and one-attempt boundaries explicit. No LaserTubeCam feature,
build/CTest, hardware or persistence acceptance is part of this change.

Execution result:39 tests OK; three live held gestures recorded. A third
fragment-interior pick checks a distinct contour-pick interpretation after the
matched baseline/boundary probes. Neither original behavior question is closed;
see R03 queue and native report. No git commit was created.
