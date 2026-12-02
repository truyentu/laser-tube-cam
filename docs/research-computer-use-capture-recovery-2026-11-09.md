# Computer Use capture/control recovery — 2026-11-09

Status: FALLBACK_VERIFIED; original native capture NOT_FIXED. After explicit user authorization, implemented a TubeKit-only GDI/Pillow + Win32 fallback. Actual chooser → Circle → Back was captured and visually verified. [Live evidence/results](ui-reference/tubekit/LIVE-FALLBACK-20261109.md), [usage](../tools/TUBEKIT_DESKTOP.md). No source part created/saved; no Windows security, app allow-lists, installed plugins or drivers changed. B01 remains NOT_REVIEWED. Historical native-path investigation follows.

## Latest result after user reopened host

User reported reopening the host. Fresh sky inventory succeeded, popup activation PASS, but screenshot still returned `window capture timed out: timed out waiting on channel`. The alternate cua_repl native transport now works (inventory and accessibility), superseding its earlier pipe-unavailable condition. Its TubeKit screenshot also times out.

A pre-existing Windows Paint was launched through the supported app API as a control. Its screenshot returns the same timeout, establishing failure on a second app without the earlier Explorer/Chrome approval ambiguity. This does not establish that every app fails or identify the exact driver/runtime cause.

Tried the supported-UI workaround Alt+Print on TubeKit → Paint Ctrl+V → F12. Keyboard opened Save As; a later Paint state showed Undo/selection enabled, but no image contents were viewed. Save As `setValue` failed with `element 5139 is not available in cached app state for mspaint.exe`; reobservation/Alt+n did not confirm filename focus. No path text was typed and no screenshot file was saved. Escape closed Save As, verified by a fresh app state. Paint remains open as Untitled to preserve its unverified contents. No Circle action was performed.

Evidence: [after-user-host-reopen.json](../debug_output/capture-recovery-20261109/after-user-host-reopen.json). This result supersedes the restart checkpoint below: do not request another identical host restart. The plugin's native capture remains NOT_FIXED. A scoped local capture/control adapter would use a different automation technology and requires explicit user instruction to override the computer-use-only workflow; a concrete proposal is [the fallback plan](plan-computer-use-fallback.md). No adapter was executed or installed.

## Reproduction and isolation

1. Reinitialized documented `@oai/sky` in node_repl and selected fresh windows returned by `list_windows`.
2. TubeKit Standard part accessibility read succeeds. Five profile choices and Cancel remain readable. Screenshot returns `window capture timed out: timed out waiting on channel`.
3. Tried Explorer and Chrome TubeKit.pdf as controls. Explorer activation and Chrome capture return `Computer Use app approval timed out`; Explorer additionally reports minimized. These are inconclusive controls, not proof of a system-wide capture failure. A local session record lists these apps as allowed, but this does not prove the current runtime approval state; no allow-list was changed.
4. Reset the JavaScript kernel, reimported sky. First list_windows timed out; retry succeeded. Rebound TubeKit main by returned app/id. Main capture still returned `FrameArrived timed out: timed out waiting on channel`.
5. Activated the returned Standard part window successfully; rebound the handle; capture still timed out. No screenshot was produced.
6. Subsequent text and inventory requests returned `Computer Use helper already has an active request`. Repeated lightweight inventory confirms the request/busy condition. There is no exposed supported helper restart operation. Do not guess or launch helper executables or use a custom protocol.

The keyboard-navigation experiment was not executed: the prerequisite focus observation failed with the busy-request error. No Circle transition or part creation succeeded. Previously known keyboard Tab support does not establish current recovered control.

## Read-only environment checks

- Windows 10 IoT Enterprise LTSC 2021 / 21H2 / build 19044.7807.
- Active console session 1. TubeKit and DWM both session 1, Responding=true.
- Current TubeKit PID 11636: Elevated=false, Limited, integrity Medium (RID8192). Explorer PID6484: Medium. The earlier elevation issue is not present in this instance.
- Intel HD Graphics 620, driver 26.20.100.7372, WMI Status=OK; 1366 × 768 reported. This is a health metadata observation, not proof that WGC works or that the driver is the cause.
- CaptureService_4f6a6: Running, Manual. No restart/change performed.
- No recent Display provider events were returned by the queried System log; that negative query does not exclude graphics faults.
- Alternate cua_repl previously reported native pipe unavailable (os error 2). It is a separate failed transport, not a working fallback.

Some read-only WMI/service/event checks required the authorized elevated execution route because sandbox WMI access was denied. No security setting or token was modified. Capture/control itself used only documented Computer Use APIs.

## Evidence

Under [debug_output/capture-recovery-20261109](../debug_output/capture-recovery-20261109):

- `before-reset.json`: source/control tests and exact errors.
- `after-reset.json`: main capture after JavaScript reset.
- `after-activation.json`: popup activation PASS, capture timeout.
- `health-after-capture.json`: subsequent lightweight inventory rejected as already active.

Times in raw JSON are UTC; this note uses the client date Asia/Bangkok. Native screenshot count during these attempts: zero.

## Next recovery checkpoint

User must fully quit/reopen the ChatGPT/Codex desktop host containing this conversation, then leave TubeKit visible and return to the thread. This is a proposed recovery step, not a verified fix. Read this checkpoint, initialize a fresh node_repl/sky connection and inventory; rebind the returned TubeKit windows. Test one screenshot before clicking Circle. If screenshot succeeds, inspect it and use only its current coordinates/ID or fresh accessibility indexes, then observe the next state. If the same errors recur, capture/control remains NOT_FIXED; prepare a support report from these bounded diagnostics rather than repeating captures or changing security/driver settings speculatively.

Official OpenAI documentation states that Windows Computer Use runs in the foreground, the target must be visible in the active desktop, and app approvals are separate from system permissions: [Computer Use](https://learn.chatgpt.com/docs/computer-use). Those requirements were checked where accessible; the page does not establish the cause or a specific cure for these timeout errors.

The installed computer-use skill [SKILL.md](C:/Users/admin/.codex/plugins/cache/openai-bundled/computer-use/26.1103.32239/skills/computer-use/SKILL.md) points to guidance that prohibits automating the ChatGPT host and launching/searching the helper executable or creating a custom protocol. Hence host restart is a user handoff, not an agent operation. Scope remains capture/control recovery; the interrupted PG1_aligned.stl request is not being executed here.
