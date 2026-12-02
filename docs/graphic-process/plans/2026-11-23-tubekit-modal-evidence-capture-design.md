# TubeKit owned-modal evidence capture — approved design

23-Nov-2026, Asia/Bangkok. **DESIGN_APPROVED / HELPER_POLICY_PASS / LIVE_SCENE_NOT_PASSED.**

User decision (current session): “Duyệt capture-only để tiếp tục tự khảo sát (khuyên dùng)”. This explicitly approves the single capture-only helper exception below, including TDD and bounded live verification. It does not approve product implementation or prove native behavior parity. Historical proposal wording below describes the reviewed scope.

Purpose: unblock `GP-02-CHECK-RED-MANUAL` in the [high-value plan](2026-11-23-gp-high-value-survey-r01.md). This document does not authorize implementation or mark the behavior gap closed. The current plan excludes helper changes; accepting this design would authorize this single bounded exception.


## Current execution — R155 approved runtime amendment

[Runtime amendment](2026-11-23-tubekit-modal-capture-runtime-amendment.md) is APPROVED and implemented.59/59 tests PASS; ordinary Lead scene003 PASS. Invalid combined scene remains OPEN due foreign overlay, without guard weakening. Historical R154 pending-decision text below is superseded by this current record. [R155 report](../native-evidence/GP-HIGH-VALUE-RESIDUAL-R155-20261123.md).

## Evidence and choices

R153 native CUA screenshot of the returned TubeKit main window timed out. The existing helper `capture --method window` refused `(1362,725)` against native rectangle `(1364,726)`. Its screen method works for unobstructed windows, but refuses a main-window sample covered by a modal. No new invalid lead was created in R153.

1. **Recommended: add one read-only owned-modal scene capture.** Capture the existing main rectangle with its currently visible, independently identified modal. This requires a narrow helper change and TDD, but lets the agent collect the missing evidence autonomously.
2. Keep current tools and leave the gap OPEN until the native capture provider works or a supported nonmodal invalid state is found. No additional input or software changes, but the current repeated capture routes provide no new evidence.

## Scope and interface

Add a separate `capture-owned-modal` command to `tools/tubekit_desktop.py`; arguments name the main title, modal title and new output under `debug_output/`. The only allowed executable remains `C:/RayToolSoftWare/TubeKit/TubeKit.exe`.

The command is observation only: no `SendInput`, keyboard/mouse event, window move/resize, foreground activation, Save, export or security/provider change. It captures only an already foreground modal with a visible owner main window. Existing capture and action commands retain their behavior.

## Identity and occlusion checks

- Inventory and require one exact main and one exact modal with different HWNDs, identical allowed executable and PID, visible and not minimized. Pin their titles, rectangles and identities before capture.
- Verify the modal's Win32 owner chain reaches the pinned main, with bounded traversal, cycle/missing-owner refusal, and no intervening foreign executable/PID. Main is disabled by the modal; modal is foreground.
- Require the modal rectangle to be contained inside the main rectangle. Refuse duplicate matching titles, an unrelated same-process window, a foreign foreground, or an unverified owner relationship.
- Inspect the visible top-level surfaces intersecting the main rectangle. Permit only the main and verified modal; refuse a third overlapping surface, foreign hit or unexpected popup. Keep sampled hit checks at main corners/center and modal corners/center. This does not claim a complete per-pixel occlusion proof; the model must inspect the actual PNG.
- Capture the main rectangle by the existing Pillow screen method, then recheck main/modal identities, owner chain, foreground and intersecting surfaces. Any change refuses the evidence.
- Retain existing dimension, nonblank, new-file and path restrictions. Do not repair mismatched images by cropping/scaling.

## Evidence, action isolation and errors

Write PNG and JSON sidecar with timestamp, method, both exact identities/rectangles, owner chain, foreground, visible surfaces, image dimensions and SHA-256. Mark the result `capture_only` with a distinct scene schema. Existing action loaders must explicitly reject this scene schema, even if the PNG hash is valid; there is no route from a scene capture to click/type.

On ambiguity or a failed recheck, return an explicit refusal and send no input. Never overwrite an existing artifact or fallback to a less constrained capture. Unit/policy PASS is separate from live capture and from the missing red-marking behavior evidence.

## Verification and bounded live use after approval

TDD before helper implementation: passing owned-modal identity case; reject wrong executable/PID, unrelated owner, owner cycle, hidden/minimized/disabled-modal, ambiguous titles, foreign foreground, third overlapping surface, changed rectangle/owner/foreground, bad image dimensions, existing output, and scene-snapshot input attempts. Assert the capture path never invokes activation or input APIs. Run the existing helper policy suite and new tests; record RED then GREEN.

First live gate: observe one ordinary existing TubeKit-owned dialog and main scene; capture, inspect actual PNG/sidecar, dismiss normally, confirm no data/history mutation. Only then perform one bounded Check lead invalid setup on the established source, with a valid control and deselected targets, and one modal-time scene capture. If the modal hides all relevant leads or red is not visible, retain OPEN rather than treating a successful capture as behavior completion. Manual correction/recheck evidence from the prior run is retained; avoid repeating unrelated geometry tests. Undo every newly created known unit separately and preserve protected lower history and existing Results.

Files permitted after design approval: helper, its focused policy tests, desktop guide, new research evidence and mutable research status/checkpoints. No LaserTubeCam, approved/prepared package, installed TubeKit or system configuration edits. No agents, new dependency, export/opaque-file parsing or hardware operation.

## Self-review

The proposed command observes an explicitly verified same-application modal scene; it does not disable the ordinary occlusion guard or extend input authority. Exact-app owner verification, before/after rechecks and action-schema rejection are required acceptance conditions. Implementation has not started; no new capture claim is made by this design.

## R154 execution result

Original approved helper implemented;53/53 policy tests PASS. Actual third modal shadow and untitled message ambiguity prevent live combined capture. No guard relaxed; no invalid Lead recreated. [Runtime amendment awaiting decision](2026-11-23-tubekit-modal-capture-runtime-amendment.md). Original design approval persists; amendment is not yet approved/implemented. [Report](../native-evidence/GP-HIGH-VALUE-RESIDUAL-R154-20261123.md)
