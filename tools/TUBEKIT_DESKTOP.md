# TubeKit desktop fallback

Current B05 extension (2026-11-10): `click --button right` supports one guarded right-click, with the same snapshot/hash/freshness/foreground/hit/held-modifier checks as left click. Default is left; popup-click stays left.16 pure tests PASS (two new tests failed before implementation), including matching-button release after partial SendInput. Actual Manual sort right-click opens a menu; choose **End sort** to finish. Native Computer Use indexed right-click still reports coordinate geometry unavailable; this fallback does not fix native screenshots. [B05 evidence](../docs/ui-reference/tubekit/B05-R02-source/SOURCE-STUDY.md). Microsoft reference: [MOUSEINPUT](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-mouseinput).

User authorized GDI/Pillow + Win32 fallback on 2026-11-09. Scope is fixed to `C:/RayToolSoftWare/TubeKit/TubeKit.exe`. This does not repair the native Computer Use screenshot API.

Latest R02 intake: created one unsaved in-memory Circle D100 through the real two-page wizard, observed contour/background selection, Add-menu popup-click and Back/Cancel. [Source study](../docs/ui-reference/tubekit/B01-R02-source/SOURCE-STUDY.md) includes the actual evidence and limitations. Initial acceptance described later in this file is historical. Numeric keypad input is still unverified because its popup extends outside the captured source window; do not bypass that refusal.

Runtime currently available: `C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe` (Python 3.13.9, Pillow 13.0.0). Run from project root. Desktop access requires the authorized unsandboxed execution route in this environment; this does not require UAC elevation. The diagnostic Python process and TubeKit were both measured at Medium integrity.

```text
python tools/tubekit_desktop.py list
python tools/tubekit_desktop.py capture --title "Standard part" --out debug_output/NEW-UNIQUE-NAME.png
```

Open the actual PNG using the image-viewing tool. Derive native image coordinates only after inspecting it. Then, within 120 seconds:

```text
python tools/tubekit_desktop.py click --snapshot debug_output/NEW-UNIQUE-NAME.png.json --x X --y Y --reviewed --after-out debug_output/NEW-AFTER-NAME.png
```

`--reviewed` attests that the caller actually viewed the source image; it is not user design approval and the helper cannot independently prove visual inspection. Each snapshot supports one input attempt only. A receipt is written beside the snapshot. After each input open the resulting PNG; `CAPTURED_AFTER_INPUT_VISUAL_CHECK_REQUIRED` is not a claim that the intended transition finished. If it shows repainting/partial content, take a new capture without repeating the input. The first Circle after-frame was partial; a later capture verified the diameter page.

Commands are limited to list, capture, single click, guarded popup-click, Escape and scoped filename entry described below. B02 live-tested Escape on the Open file-type dropdown. No arbitrary typing, terminal commands, app selection, install/security actions or machine operations are supported. Output and snapshot paths must resolve under debug_output. Old outputs are never overwritten. Capture receipts include image hash, process/window/title/bounds and timestamps. Inputs refuse stale/changed sources, foreign foreground or hit windows, out-of-bounds points, altered source images and held mouse/modifier keys.

R02 source intake adds `popup-click` for the observed Add menu, which has no Win32 root-owner link to the main window. Capture now pins visible untitled input surfaces from the exact same executable/PID, entirely contained in the source window rectangle. Popup input requires the same main foreground and exact live/pinned popup identity/bounds plus a point inside that popup. Ordinary `click` retains its original root-window check. Never treat every window with a similar name as an allowed popup. Optional `--after-title` selects the expected resulting TubeKit window for capture (e.g. `Standard part` after Add or `EmpowerTubekit` after final Next/Cancel). These titles still resolve through the exact executable scope.

```text
python tools/tubekit_desktop.py popup-click --snapshot debug_output/FRESH-MENU.png.json --x X --y Y --reviewed --after-title "Standard part" --after-out debug_output/NEW-CHOOSER.png
```

12 pure tests pass, including rejection of changed/foreign/unpinned popup identities. Live Add-menu popup-click successfully opened a fresh Standard part chooser in the R02 intake. See debug_output/tubekit-circle-r02/21-pinned-menu.png.json.action.json.

Default `--method screen` captures the foreground target rectangle using Pillow's Windows screen path, with identity/geometry and sampled occlusion checks. Those checks are not a complete per-pixel occlusion proof; inspect every image. `--method window` was tried but returned 509×316 against 511×348 window bounds and was rejected. Client-area mapping for that path is not implemented. Other DPI/monitors, minimized windows and main-window edge clipping are not verified.

Verified acceptance: real chooser PNG → click Circle → actual `Circular tube dia.: 100 mm` page → click Back → chooser PNG. No source part created/saved. Source/verification notes: [LIVE-FALLBACK-20261109.md](../docs/ui-reference/tubekit/LIVE-FALLBACK-20261109.md).

Policy checks (no real input): `python -m unittest discover -s tools/tests -p test_tubekit_desktop.py -v`.


## Current owned-modal capture — R155 / 2026-11-23

The [runtime amendment](../docs/graphic-process/plans/2026-11-23-tubekit-modal-capture-runtime-amendment.md) is APPROVED and implemented. Optional --modal-hwnd pins an actual freshly native-listed untitled modal; exact title (including empty), exe/PID, enabled/foreground, owner chain and bounds checks still apply. At most one direct-owned same-process modal shadow is accepted: matching WindowsForms10.Window.8→Window.0 runtime suffix, exact8px expansion contained in main, WS_EX_LAYERED|WS_EX_NOACTIVATE bits, complete chrome/identity pinned before/after. Sampled hits must be main/modal, never shadow. No foreign surface exemption. The command remains capture-only and never activates or supplies an input snapshot.59/59 tests PASS; ordinary Lead scene003 is live PASS, but invalid-message scene was refused due foreign Computer Use overlays. One runtime reset did not release them. Do not recreate invalid leads until supported overlay lifecycle ends and an ordinary scene gate passes in a clean inventory. Existing native-listed ModalCaptureView adapter can capture the modal alone for normal Cancel; it does not prove underlying colors. [R155 report](../docs/graphic-process/native-evidence/GP-HIGH-VALUE-RESIDUAL-R155-20261123.md). Historical pending-amendment guidance below is superseded; original and amendment approvals persist.

## B02 filename entry

`filename --snapshot FRESH.png.json --path EXISTING_FIXTURE_OR_DIRECTORY --reviewed --after-out NEW.png` sets only the pinned filename Edit of the exact TubeKit Open dialog (class Edit, control ID1148, same executable/PID/root/bounds). It accepts existing CAD files (.step/.stp/.eedf) or directories confined to debug_output/tubekit-b02/fixtures. A bounded WM_SETTEXT followed by WM_GETTEXT readback does not press Open. It retains snapshot/foreground/hit/modifier/one-attempt guards. A fresh capture must include the control identity. 14 tests PASS; two missing-feature tests failed first. Live entry of the fixture directory, navigation, STEP selection/preview, successful append and later Cancel were visually checked. Three-second bounded settling reduces repaint-only captures but cannot guarantee a complete frame; keep inspecting every PNG.

Read implementation references: [SendMessageTimeoutW](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendmessagetimeoutw), [EnumChildWindows](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-enumchildwindows), [WM_SETTEXT](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-settext). No fallback security setting or installed-app file was changed.

Implementation references read before coding: [Pillow ImageGrab](https://pillow.readthedocs.io/en/stable/reference/ImageGrab.html), Microsoft [GetWindowRect](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getwindowrect), [QueryFullProcessImageNameW](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-queryfullprocessimagenamew), [SetForegroundWindow](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setforegroundwindow), [SendInput](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendinput) and linked INPUT/MOUSEINPUT/KEYBDINPUT definitions. No external helper protocol, package installation or Windows settings were used.

## B06 guarded export filename —2026-11-10

`export-filename --snapshot FRESH.png.json --path NEW.epf --reviewed --after-title "Save As" --after-out NEW.png` accepts only NEW .epf/.eedf paths with an existing parent under `debug_output/tubekit-b06-live-r02/files`. Existing destinations and other extensions/paths are refused. It does not press Save. After viewing the entered filename, Save separately, then verify the actual output path, hash and native log. Never infer file location from filename text alone.

Modern Save As uses Edit1001 nested in ComboBox0, unlike custom Open Edit1148. Both control/root identities and bounds are pinned. Export additionally requires observed and current GUI-thread filename focus. It selects existing text with EM_SETSEL and sends Unicode key down/up pairs; no general key/chord API is exposed. Partial SendInput releases the actual last inserted event without replay. New B06 Open support only accepts an existing .eedf in that scratch directory; no B06 reimport was performed.

**Actual defect and side effect:** WM_SETTEXT displayed/read back the new path but failed to update modern Save As internal binding. First Save created `C:/Users/admin/Documents/Circle D100 Thickness2_Nest_Nest1.epf` (39948bytes, SHA2561220C19913842CE5FE5FD93ABBC556B792CA8B80329EFD8707E969B600813120). User informed; original preserved, never delete/move/overwrite it without authorization. Exact copy `files/unexpected-documents-current.epf` is diagnostic evidence. Subsequent guarded physical typing saved native-current-keyboard.epf and native-all-package.epf in scratch, verified by actual files and success log. The initial screenshot is not evidence of successful intended scratch export.

Fresh pure suite22 tests PASS. Actual source source18–20 and42–44 verifies focus/typing/Save after fix. Clipped Parts export format dropdown extends below source window; do not weaken bounds to reach .eedf. Escape/Cancel used. Native right-click now uses `click --button right`, matching-button release and the same snapshot/foreground/hit guards. Full B06 findings: [handoff](../docs/HANDOFF-B06-RESUME.md), [dossier](../docs/ui-reference/tubekit/B06-R02-source/SOURCE-STUDY.md).

Official references inspected: [GetGUIThreadInfo](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getguithreadinfo), [GUITHREADINFO](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-guithreadinfo), [KEYBDINPUT](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-keybdinput), [EM_SETSEL](https://learn.microsoft.com/en-us/windows/win32/controls/em-setsel). No UAC/security/OS setting changed. Native screenshot/geometry failure remains unresolved.

## B07 bounded double-left —2026-11-10

`click --button double-left` sends one bounded same-point left down/up/down/up packet for the observed part-thumbnail activation. It uses the same exact-executable/PID, foreground/hit, fresh120second snapshot/hash/bounds, held-key and single-attempt guards. Default remains left; popup-click stays left. Partial SendInput releases the actual last held button, never replays input.23pure tests PASS after missing-feature RED. Source08 confirms double-click switches result→part (single click03 only highlights card), matching manualPDF5; source25 returns current result. No general typing/key API or scope widening. Reference: [WM_LBUTTONDBLCLK](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-lbuttondblclk).

Quota interruption before Cancel22 performed no input. After user continuation, fresh list/capture23 and separate Cancel24 succeeded; final25 stopped/no modal. Use fresh observation after resuming; do not reuse historical HWND/PID/frame. B07 performed no source create/Compensation Apply/Nest/save/export. [B07 resume](../docs/HANDOFF-B07-RESUME.md).

## PC-06 fixed held-Ctrl survey gesture —2026-11-18

User directed autonomous completion of the prepared Ctrl hold/click handoff.
`held-ctrl-click --snapshot FRESH.png.json --x X --y Y --reviewed --after-out NEW.png`
is restricted to EmpowerTubekit main canvas/exact existing executable and all
snapshot/hash/identity/foreground/hit/freshness/visibility/cursor guards. It
refuses pre-held keys; sends Ctrl-down, waits exactly1 second, rechecks target,
cursor/foreign keys and Ctrl-down state, sends one left click, waits exactly1
second, releases only its Ctrl in finally and verifies key/button up. No
duration/modifier/button option, repeat/drag/popup/general keyboard API.
Partial mouse input releases its injected button; error paths release Ctrl
without replay. Release failure is recorded, never treated as success.
TDD7 new failing tests before implementation,39/39 full suite OK. Live three
gestures confirm Ctrl DOWN/up; boundary no visible effect, unsplit/interior
picks split. Prompt reverse meaning stays unresolved. [Design/results](../docs/part-correction/behavior-survey/HELD-CTRL-DESIGN-PLAN-20261118.md).

## Owned-modal scene capture — 2026-11-23 R154

User approved the [capture-only design](../docs/graphic-process/plans/2026-11-23-tubekit-modal-evidence-capture-design.md): “Duyệt capture-only để tiếp tục tự khảo sát (khuyên dùng)”.

`capture-owned-modal --title EmpowerTubekit --modal-title Lead --out debug_output/NEW.png`
is a separate observation command. It never activates, moves/resizes, clicks or sends keys. It requires exact exe/PID, distinct visible main/modal, disabled main, enabled foreground modal, bounded same-process GW_OWNER chain, modal contained in main, and only those two overlapping top-level surfaces above the main. Main/modal sampled hit checks and the full state are repeated after Pillow ImageGrab. Output is a new PNG + sidecar with identities, owners, surfaces, samples, timestamp, dimensions, variance and SHA256. Schema `tubekit-owned-modal-scene-v1` / `capture_only:true` is refused by snapshot loading and direct action validation; scene images never authorize input. Existing capture/input guards are unchanged.

**Actual verification:** 11 new policy/capture tests failed before implementation (31 failing subcases); 39 old tests passed. After implementation and three additional integration checks, full suite53/53 PASS. No live main+modal capture succeeded: Lead has a separately owned shadow (third surface); Open exceeds main bounds. Clean Check lead message is untitled, with another untitled shadow, and native modal capture still times out. These are explicit refusals, not capture PASS or red-color behavior evidence.

[Runtime amendment](../docs/graphic-process/plans/2026-11-23-tubekit-modal-capture-runtime-amendment.md) is proposed and awaits a separate decision for pinned native-listed modal HWND and strictly verified modal decoration. Do not weaken third-surface/title guards or create invalid leads before the live gate passes. A modal-only recovery used the existing R19 `ModalCaptureView` adapter pattern with freshly returned native identity and unchanged ordinary capture checks; it captured “All lead checks passed!” and was dismissed normally. It does not capture underlying leads. [R154 evidence](../debug_output/gp-high-value-residual-r154-20261123/).
