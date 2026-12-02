# Proposed local capture/control fallback

Status: FALLBACK_VERIFIED — user replied “ok,đồng ý” to the scoped GDI/Pillow + Win32 alternative on 2026-11-09. Helper implemented, 10 tests PASS, real chooser → Circle → Back captured and visually verified. This is a working alternative to the failing native plugin capture, not a repair of that plugin. See [live evidence](ui-reference/tubekit/LIVE-FALLBACK-20261109.md) and [diagnosis](research-computer-use-capture-recovery-2026-11-09.md).

## Concrete scope for user instruction

Use a local helper limited to `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, written under `tools/` with evidence under `debug_output/`. Use the existing Python/Pillow runtime and documented Windows APIs; inspect Microsoft API documentation before authoring API calls. No new installation, driver/registry/security/permission change or helper-protocol reverse engineering.

1. Capture-only probe: resolve exactly one currently returned TubeKit window, verify process identity and visibility, obtain its current bounds and save a new PNG using an alternative Windows capture path (GDI/Pillow). Inspect that PNG and confirm actual readable TubeKit pixels. Missing/blank/stale results fail the probe. Do not derive actions from stale or guessed coordinates.
2. Only if capture works, implement bounded window-targeted mouse/keyboard control through documented Win32 APIs. Recheck exact process/window/foreground before each input; refuse input outside its current rectangle or when another dialog/app owns focus. Fresh capture before action and verify state after action. No terminal, authentication, security UI or real-machine operations.
3. Acceptance case: observe actual Standard Part chooser, open Circle, capture/read the next screen and compare with accessibility/manual. Do not create/save parts merely to test connectivity. Record the precise supported and unsupported operations.
4. Keep source evidence and target HTML proposals separate. New source observations can inform a later B01 revision; immutable P2 review packages remain unchanged, NOT_REVIEWED.

Success requires a real source PNG inspected by the agent and one verified reversible app transition. A script exit code alone is insufficient. Failure stops the adapter input loop and records the error. No claim that the original Computer Use screenshot API is fixed.

This technology differs from the installed Computer Use skill's documented API-only workflow; the explicit user authorization above permits the alternative. No change to installed skills or global permissions is proposed.

## Implementation steps

- [x] Tests for exact executable, unique target, stale/future/changed window, bounds, image hash, foreign foreground/hit, output scope and native INPUT ABI. Initial missing helper tests failed, then passed after implementation.
- [x] Added `tools/tubekit_desktop.py`; output/input scope fixed as planned. [Usage](../tools/TUBEKIT_DESKTOP.md).
- [x] Captured/opened actual chooser PNG before input. HWND method returned 509×316 vs full window 511×348 and was rejected. Foreground GDI screen-bbox capture passed and is default.
- [x] Added guarded single click and Escape-only operation with same-window/fresh-source checks and single-use receipts. Escape implemented but not live-tested; click verified.
- [x] Single-click Circle opened actual diameter page (`100 mm` observed); clicked visible Back and verified chooser. No part created/saved.
- [x] Saved raw sources/receipts and actual viewing record, ran final tests/syntax and P2 integrity check; updated checkpoint. P2 remains NOT_REVIEWED.

No Git commit/worktree is part of this bounded helper change: the current workspace has no available Git command from earlier environment checks. No agents are delegated.
