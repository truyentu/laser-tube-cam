# Owned-modal capture — runtime amendment

**APPROVED / IMPLEMENTED / HELPER59_PASS / ORDINARY_SCENE_PASS; invalid-scene verification remains OPEN.** User decision: “Duyệt amendment capture-only (khuyên dùng)”. This approves the bounded read-only recognition below, TDD and the planned live check. Original capture-only approval also persists; neither approval proves live capture or native behavior.

## Actual finding

R154 helper: 53/53 tests PASS, but ordinary Lead scene refused correctly. TubeKit renders each custom modal with a separate untitled shadow HWND owned directly by the modal. For the clean Check lead message: modal51513654 class `WindowsForms10.Window.8.app.0.134c08f_r8_ad1`, shadow56034892 class `WindowsForms10.Window.0.app.0.134c08f_r8_ad1`, same exact exe/PID18940, owner shadow→modal→main16779300, shadow bounds exactly modal bounds expanded8px. Both modal and shadow have empty titles, so title-only selection is ambiguous. A normal Open dialog instead exceeds main bounds and is correctly refused. No invalid lead or producer has been created.

Raw diagnostics: `debug_output/gp-high-value-residual-r154-20261123/005-scene-diagnostic.json`, `017-clean-message-inventory.json`, `019-scene-classes.json`. The current clean message says “All lead checks passed!”; native AX evidence019.

## Recommended bounded change

1. Add optional `--modal-hwnd` to capture-only selection. The supplied handle must have been returned by fresh inventory; still require matching exact title (including empty), executable/PID, enabled/foreground, owner chain and bounds. This does not add handle-based input.
2. Permit at most one **verified modal decoration**, rather than any third window: same fixed exe/PID, empty title, direct owner=modal, matching WinForms class family (modal Window.8, decoration Window.0 with identical runtime suffix), exactly8px expansion, contained in main; require layered + no-activate styles, pin the complete style value, and verify it from actual modal observations before acceptance. The existing main decoration reads `0x08080000` (WS_EX_NOACTIVATE + WS_EX_LAYERED), without WS_EX_TRANSPARENT; modal decoration style has not yet been read. Do not claim style-based transparency or accept a decoration hit. No independent or foreign popup is permitted.
3. Pin decoration identity/owner/class/styles/rectangle before and after ImageGrab. Every sampled point must still hit only main or modal; decoration must not accept a sample hit. Ordinary main/input capture guards and capture-only schema refusal remain unchanged. No activation/input/move/resize in this command.
4. TDD new positive/negative cases first; full suite, ordinary clean-message live scene, then the one planned invalid Check lead trial. No product/installed app/security/export/delete change.

Alternative: retain original exact two-window gate and leave Check lead red-image evidence OPEN. Another generic capture retry has no new basis.

**Review:** This extends read-only evidence recognition for observed modal chrome, not interaction authority. Original two-surface implementation remains fail-closed until decision. Design approval, policy PASS, live capture PASS and behavior closure remain separate.

Runtime follow-up: the clean message was captured separately using the existing R19 native-listed-modal adapter pattern (all ordinary identity/foreground/hit guards retained), image021, then Confirm022 dismissed it. No invalid Lead or own geometry unit; workspace is unobstructed again. This modal-only image does not satisfy the requested main+modal red-color evidence.

## R155 execution

Approved amendment implemented with six new TDD tests (26 RED subcases);59/59 full tests PASS. Actual ordinary Lead shadow has exstyle0x08080020/class/owner/8px bounds verified in scene003. Untitled invalid message is confirmed by native AX and modal-only images, but its combined scene is refused because foreign Computer Use overlays remain above main, including after one runtime reset. No overlay exception or new input. All3 own producers undone; recipe6 reopened. No pending decision. [Report](../native-evidence/GP-HIGH-VALUE-RESIDUAL-R155-20261123.md)
