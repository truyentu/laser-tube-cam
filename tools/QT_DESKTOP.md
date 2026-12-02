# Qt desktop QA — Pillow/GDI fallback

Latest R47 View final A09: SHA256
`816378FA6DA28E4EF6330D4475B311893BEF3D588C704C4AAC86B6E0A6686CFA`,
CTest681/681,14approved pairs+5supplemental actual states and10final desktop PNGs
verified. [Final desktop](../docs/reviews/qt-view/DESKTOP.md). Fixed selector
`--review-build r47` accepts only the project R47 sibling and its own fresh
snapshots. Dark Select/Display popup titles remain exact `Select` / `Display`.
Owned QA PID25492 closed normally and process/window exit verified; retained
userR46PID16104 and TubeKit19852 untouched. Reobserve identities before input.
Native screenshot transport remains UNVERIFIED after first/retry/one-reset;
native inventory/Close and existing guarded Pillow/GDI worked. No guard/security
change. Historical receipts below belong to their stated binaries.

Latest R46 final verification: SHA256
`7C983CD51AA001217A89D38CFA6174E1ADB4EC8A23935B2206401877094E7DCE`,
CTest663/663,18 normalized R02 pairs and23 inspected desktop PNGs.
[Final desktop](../docs/reviews/qt-craft-viewport/DESKTOP.md). Both owned QA
PIDs17696/26124 closed normally/verified gone; user TubeKit19852 untouched.
The compact Display QMenu has its own native title `Display`: inventory/capture
that exact returned surface rather than assuming a main-window popup pin. Native
init still os error3; this does not change any fallback guard or security setting.

Plan28 R02 final QA: `--review-build r46` binds only the fixed project sibling
`laser-tube-cam-ui-r46.exe`. R45/foreign-path snapshots cannot authorize R46
input. Diagnostic `cv-error` opens the real Microjoint form with a prior valid
F02-B scene and rejected count1.5; `cv-error-dismissed` also clicks actual Cancel.
These are app-owned diagnostic actions, separate from guarded live desktop input.
Read the R02 QA result for the verified final hash and open gates; selector
availability alone is not evidence of a successful build or test.

Plan28 Craft viewport: `--review-build r45` selects only the fixed project
`out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r45.exe`. Earlier snapshots do
not authorize R45 input. Read `docs/reviews/qt-craft-viewport/` for final-binary
hash, actual-source fixtures, inspected images and remaining context limits.
`LTC_UI_CV_DESKTOP_DIR` is an opt-in agent QA seed/receipt directory under
`debug_output`; it saves an editable fixture before interaction and records
current content/Craft revisions, scene and serialized project hash after signals.
It does not automate user input or enable normal-startup fixtures. Native
initialization on the 2026-11-14 resume again returned `failed to write kernel
assets` / `os error 3`; native remains UNVERIFIED. Existing exact-app GDI guards,
observe→one action→inspect loop and process lifetime rules remain mandatory.

Plan27 G4: `--review-build r44` selects only
`out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r44.exe`. R43/foreign paths and
old snapshots cannot authorize R44 input. Runtime currently available:
`C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe` (Pillow13).
Read the current G4 review/checkpoint for the exact final executable hash and
verified states; selector availability alone does not establish desktop QA.
CUA initialization returned `failed to write kernel assets` on 2026-11-14 even
after one reset. Native UNVERIFIED for that session; no security/provider change.
Existing capture/input guards and the process lifecycle below still apply.

Plan24 Reports: `--review-build r41` selects only the fixed project sibling
`laser-tube-cam-ui-r41.exe`; earlier snapshots cannot authorize R41 input. Reports
owns a frameless `Nesting report` window and notices have exact action titles
(e.g. `Export pdf file`, `Quotation config`). Inventory again after every modal;
do not assume that the main title/handle is still the active target. Read the
current [Reports review](../docs/reviews/qt-reports-v1/CODE-REVIEW.md) for scope;
normalized captures and full desktop mutation evidence remain separate.

R30 continuation: `--review-build r30` binds only the fixed sibling
`laser-tube-cam-ui-r30.exe`. R29 snapshots remain invalid for R30 input.

R29 continuation: `--review-build r29` binds only the project sibling
`laser-tube-cam-ui-r29.exe`; r28 remains separately selectable. All existing snapshot/foreground/identity/one-attempt
guards remain required. Historical process observations below are not current inventory.

User authorized this route on 2026-11-11 to continue Settings/Layers V1 QA.
Default executable: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe`.
Explicit `--review-build r06` selects only the fixed sibling `laser-tube-cam-ui-r06.exe`;
`--review-build r07` selects only `laser-tube-cam-ui-r07.exe` for plan18.
`--review-build r08` selects only `laser-tube-cam-ui-r08.exe` for the next plan18 correction.
`--review-build r09` selects only `laser-tube-cam-ui-r09.exe` for the corrected plan18 candidate.
`--review-build r02` retains the default. One invocation allows exactly one build,
and old-build snapshots or foreign paths are rejected. R05 remains running with
unsaved QA state; do not close it or relink its executable for R06 QA.
Fresh plan18 inventory returned no Qt target; the running-app statements below are
historical observations. Re-observe before input and preserve any existing dirty apps.
This is a desktop observation/input helper, independent of Qt product rendering.
It does not repair the native Computer Use screenshot timeout.

Implementation: [qt_desktop.py](qt_desktop.py). It loads the existing TubeKit guard
backend into an isolated Python module and binds its executable scope locally.
The original TubeKit helper is unchanged. No TubeKit or hardware input is allowed.

## Process lifecycle

User requested this rule on 2026-11-12. Inventory before launch; reuse an appropriate
instance unless a new process is necessary for the test. Record the executable/PID
of each test-created process. After verification, close clean agent-created instances
that are no longer needed, including ones retained from earlier turns. Keep an app
open only for an active next step or an explicit user request, recording the reason.
Preserve unsaved data and apps outside this task; never discard implicitly.

Prefer a supported Close/Alt+F4 on a freshly observed exact target. Wait briefly
and verify process exit and window disappearance; a successful input return or an
immediate stale inventory is not proof. Re-observe unknown outcomes before any
retry. Do not kill processes broadly by name. Forced termination requires an exact
live PID/executable and verified clean QA state. This guide does not add a process
termination command to the GDI helper.

R09 Full access lifecycle retest: [receipt](../debug_output/qt-r09-full-access-20261112/RETEST.json).
Native launch and GDI capture worked; test PID18676 was closed after inspection.
Earlier test PID21668 and initial PID22384 were also closed; final R09 inventory
is empty. PID22384 exited normally after Alt+F4 and a two-second wait. Native
screenshot was retried and still reported `FrameArrived timed out`; GDI remains
the working capture route. Fresh inventory required at every later resume.

## Observe → view → one input → view

Run from the project root with the available Python/Pillow runtime. In the current
environment desktop calls require the approved unsandboxed execution route, without
UAC elevation or Windows security changes. Check capabilities again after resume.

```text
python tools/qt_desktop.py --review-build r06 list
python tools/qt_desktop.py --review-build r06 capture --title "Project layers" --out debug_output/NEW/01-editor.png
```

Open the actual PNG with an image-viewing tool. Derive coordinates in native image
pixels, then perform one action within 120 seconds using a fresh, unused snapshot:

```text
python tools/qt_desktop.py --review-build r06 click --snapshot debug_output/NEW/01-editor.png.json --x X --y Y --reviewed --after-title "Project layers" --after-out debug_output/NEW/02-after.png
```

`X/Y` and output paths are placeholders, not replayable instructions. Open the
after-image before any next input. `--reviewed` attests image inspection, not user
design approval. Each snapshot permits one input attempt. Keep failed receipts.
If after-capture fails, input may already have happened: fresh list/capture/view,
never blindly replay. Dirty main title is `laser_asking *`; other actual titles
include `Project layers`, `Assign contour layer` and `Open DXF File`.

Commands: `list`, `capture`, `click` (left/right), `popup-click`, `escape`.
No general typing/keys, launch, resize, process termination, filename or export API.
Supported Computer Use `sky.type_text`/`press_key` can complement this helper after
fresh returned-window selection and observed edit focus. Literal text only; inspect
the next GDI image before pressing Open/Apply. Do not construct a fake modal Window.

Qt menus and combo popups are titled `Laser Tube CAM`; untitled windows can be
shadows. Capture pins same-executable/PID popup identity/bounds. `popup-click`
requires a live match and a point inside that saved surface, fully inside the
captured window. Ordinary click keeps the original root-window hit guard.

When two dialogs have the same title, list first. Capture-only `--hwnd N` selects
one exact returned handle while retaining executable/title/visibility/identity
checks. It does not add a handle-based input API. Do not reuse handles after resume.

## Guards and limits

- Outputs/snapshots remain under `debug_output`; existing PNGs/sidecars are refused.
- Input validates freshness, image hash, window/PID/path/title/bounds, foreground,
  hit target, held modifiers/buttons and one-attempt receipts; partial input releases
  the actual held key/button without replay.
- Capture activates the exact target and uses Pillow.ImageGrab.screen. Five sampled
  occlusion hit tests before/after are not a per-pixel occlusion proof. View every PNG.
- Native frame is included. Maximized window bounds can extend beyond the desktop;
  black exterior pixels are not a measured client viewport. Do not resize evidence
  or claim 1366×768/DPR1 from a full-window capture.
- Desktop QA complements normalized app-owned captures. Full-state fidelity still
  requires equal viewport/DPR/fixture/state; layout, behavior and engine acceptance
  remain separate.

## Verified run and fixture

Latest final-binary QA: [R06 desktop](../docs/reviews/qt-shell-r06/DESKTOP.html),
22actualPNGs/19guardedreceipts/1literalfilenameinput, r06 SHA256
`57167c493e33879402be8cc065fe64c4f5bec88ed0c3b5b86e5b0083c3c27ebc`.
Editor8/Cancel; QA DXF; Library checks off/on; Select all→1selection;
Selected1/All1/L1no-op/8targets; ApplyL1→L2/Craft0→1; reopen BeforeL2/pendingL1
Cancel retains L2/Craft1. All successful PNGs opened. AfterPNG17 rejected small
Process popup; fresh list/main18 pinned popup without replay/guard changes. For
small Process popup, capture the main title including its pinned input surface.
Sort/Escape, Selected0/filter/stale/locked/postApply no-op/disabled-click not repeated.
R06 left open at2026-11-12T01:10:55.188749+07:00; no input after26; QAtriangleL2/
Craft1/1selected. Dirty R05 untouched, still running separately. Fresh observe and
explicit build selector before input. Native screenshot timeout NOT_FIXED.
[Findings](../docs/reviews/qt-shell-r06/FINDINGS.md): strict visual FAIL, engine OPEN.

Prior final-binary Settings/Layers QA: [R04 desktop](../docs/reviews/qt-layers-context-r04/DESKTOP.html),
20 actual PNGs / 18 guarded receipts / 1 literal filename input, SHA256
`a2981a5c6b73525498a94ce3b5128ab59398e1ef5cdde39a992835f83522dc07`.
Editor Cancel; QA DXF; identity collapse; Selected0/All1/L1 no-op/8 targets;
Apply L1→L2/Craft0→1; collapse persists through refresh; reopen BeforeL2 and
Cancel pendingL1 retain L2/Craft1. All successful PNGs opened. Missing afterPNG13
from small Process popup: fresh list/main14 pins popup; popup15 recovers without replay.
Positive-selected/filter/stale/locked and post-Apply no-op/disabled-click not repeated.
App left open at 2026-11-11T23:16:25.834292+07:00, QAtriangle L2/Craft1, identity
expanded, no modal/job. No input after24; fresh observe before input. Native screenshot
timeout NOT_FIXED. [Findings](../docs/reviews/qt-layers-context-r04/FINDINGS.md) separate
normalized fixture data, visual residuals and engine limits.

Prior final-binary Settings/Layers QA: [contextr03 desktop](../docs/reviews/qt-layers-context-r03/DESKTOP.html),
19actualPNGs/16guardedreceipts/2literalfilenameinputs, executable SHA256
`0c9cf0ec1b64e9b0ced75fbb64afebd3ccb89c84fb4e0172b4499f5e88c4b305`.
EditorCancel;QAlegacyDXF;identitycollapse;Selected0/All1/8targets/L1no-op;
ApplyL1→L2/Craft0→1;collapse persists through refresh;identityreopens.
MissingafterPNG11: Windows rejected slash-form filename;freshlist/notice12/dismiss13/
Windowsbackslashpath14/Open15 recovered. No guard/security/ACL change or blind replay.
Not repeated:pendingAssignCancel/postApplyreopen/disabledclick/positiveSelected/filter/
stale/lockeddesktopbranches. App remains open atQAtriangleL2/Craft1/identityexpanded,
22:20:04.359611Asia/Bangkok;noinputafterdesktop23. Freshobserve before nextinput.
Normalized diagnostic fixture and remaining strict visual/engine gates are separate.

Prior final-binary Settings/Layers QA: [contextr02 desktop](../docs/reviews/qt-layers-context-r02/DESKTOP.html),
30actualPNGs/26guardedreceipts/2nativekeyboardactions, executable SHA256
`d811fea9e872c5b433e47ff34aa7587d5ce768552e244558ed10a57d1c67caff`.
Editor/L8/Cancel;Selected0/All1/8targets/pendingCancel;ApplyL1→L2/Craft0→1;
reopenBeforeL2/no-op/disabledApply/identicalclick/finalCancel verified.
Missing05afterCtrl+O/11smallpopupcapture retained; fresh observations recovered through
FilelegacyDXF and pinned popup. App left running atQAtriangleL2/Craft1,20:12:17.861214
Asia/Bangkok; fresh observe before input. Normalized fixture-data parity is separate
from remaining strict visual/production/engine gates.

Prior final-binary Settings/Layers QA: [r08 findings](../docs/reviews/qt-layers-desktop-r08/FINDINGS.md),
35 PNGs/33 guarded receipts/1native text input, executable SHA256
`37b6b86b3bb090de5b23cf72874dec9b1721b1b22bfa38f7603f3e149cedc9b5`.
Editor Name staging/Cancel/reopen/protectedL8, Selected0/All,8targets,pendingCancel,
ApplyL1→L2/Craft0→1,reopen/no-op/disabledclick/finalCancel verified.
Missing after-image10 and STEP→Cancel→legacyDXF recovery retained; no blind replay.
Positive-selected/filter/stale/locked desktop paths were not repeated in this smoke.
Preceding [r07](../docs/reviews/qt-layers-desktop-r07/FINDINGS.md) is historical hash18dc evidence.
App left running with QA fixtureL2/Craft1; fresh-observe before input.
[Implementation review entry](../OPEN-QT-REVIEW.html). This does not close strict
visual/full-workspace acceptance or native screenshot timeout.

[Desktop findings](../docs/reviews/qt-layers-desktop-r01/FINDINGS.md) record real editor
validation/Cancel, protected Engrave, DXF import, Assign L1→L2, Craft revision 0→1,
reopen/no-op and final Cancel. Original PNGs and action receipts are retained.

The integration-test triangle DXF was readable only by CodexSandboxOffline, due to
its temporary fixture ACL. Native Open correctly reported permission denied.
A new same-byte fixture was created as the desktop user, without changing the
original file or ACL: `debug_output/qt-layers-desktop-r01/triangle-host-readable.dxf`.
137 bytes; SHA256 `2a0395ee3fd154ad2a8bf9761baafcd981be7053dae5cf9dfbf9238cf9acefaa`.
It imports one closed contour. This is QA geometry, not a machine recipe.

Data-only tests (no desktop input):

```text
python -m unittest discover -s tools/tests -p "*desktop.py" -v
```

Latest run: 33 tests PASS (10 Qt scope/selection/build-isolation/CLI guards and
23 existing TubeKit tests). Three new build-selector/isolation tests failed before
the minimal implementation; final verified subprocess exit0. Logs under
debug_output/qt-shell-r06/HELPER-RED.log and HELPER-VERIFIED.log.
