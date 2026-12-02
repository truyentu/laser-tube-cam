# PC-08 — Break up the curve — native behavior matrix (E1)

Date: 2026-11-16, Asia/Bangkok. Scope: TubeKit Part correction only.

## Source, transport and fixture

- Manual physical/printed page **57**, section **5 — 打散曲线**. Text and full
  [`TK-PC-MANUAL-pdf-057.png`](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-057.png)
  opened. Original `docs/raytools/TubeKit.pdf` SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`;
  manual/build match unknown; About not rechecked.
- User executable `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID `19852`, main
  HWND `134390`, `EmpowerTubekit`, visible/non-minimized, bounds
  `[6,0,1370,726]`; main PNG `1364×726`. Exact client/DPI/monitor unmeasured.
- Authorized exact-app `Pillow.ImageGrab.screen` fallback, with fresh hash/
  identity/foreground/hit/age/one-attempt guards. Native screenshots remain
  **UNVERIFIED** after initial timeout, retry and one JS reset/fresh attempt.
- [Fixture definition](../fixtures/PC-08-break-curve-fixture.md): generated
  sharp L/U/I-shaped solids 80×60, nominal thickness4, length200 mm. Native L
  and U recognition observed; I fixture becomes Free-shaped, not I steel.
- [Raw run](../../../debug_output/part-correction-behavior-pc08-20261116/):
  **54 PNGs opened, 50 guarded fallback attempts** (49 normal after-captures,
  one sent input followed by after-capture refusal), plus **one native Escape**
  during AX-only recovery. PNGs `00`–`16` are the interrupted lead-in, reopened
  here; fresh continuation starts with capture `17`. Each available PNG was
  actually viewed; sidecar `NOT_RECORDED` is not a model-viewing attestation.

## MANUAL

For angle steel, channel steel and I steel and similar plate/profile stock,
Break up the curve divides a cutoff toolpath into several independent
toolpaths. These can then be edited with Curve segment and Merge connecting
line. The page's example shows two original start numbers becoming four
across both ends. This is an example, not a universal output-count formula.

The section gives no numeric parameter, exact junction coordinate, trimming
rule, layer/process remapping or algorithm. L/U counts below come from live
fixtures, not a formula stated in the manual.

## OBSERVED action ledger

One action per row except explicitly capture-only/recovery rows. Pixel values
are historical screenshot locations, never geometry mm or replay instructions.

| PNG | Action and actual after-state |
|---|---|
| `00-before` | Baseline capture: current irregular Part, ordinals 1/2. |
| `01-curve-menu` | Open Curve tool: Break up the curve present. |
| `02-break-entry` | Invoke with no selected curve on irregular Part: command + Cancel; no geometry change visible. |
| `03-irregular-contour-selected` | Select near end: entire near contour highlighted. |
| `04-irregular-break-menu` | Open Curve tool. |
| `05-irregular-break-result` | Invoke: command + Cancel, original selected contour and starts retained. |
| `06-add-menu` | Open Add for fixture preparation. |
| `07-profile-chooser` | Choose Add standard part: five closed-profile choices; no L/U/I entry in this chooser. |
| `08-chooser-cancel` | Cancel chooser; original Part retained. This is **not** a PC-08 Cancel branch. |
| `09-before-import` | Capture only; original irregular Part now shown smaller/high in viewport. Cause of earlier camera change not established by this continuation. |
| `10-import-baseline` | Capture only before import. |
| `11-add-file-menu` | Open Add menu. |
| `12-open-L` | Choose Add from file: Open dialog. |
| `13-L-auto-preview` | Select L STEP: Auto recognizes Angle steel Width80/Height60. |
| `14-L-imported` | Open: imported Angle steel thickness4/length200; two original end paths, two subspans each. |
| `15-L-near-selected` | Click near vertical leg: both near subspans selected as one contour. |
| `16-L-menu` | Open Curve tool; interrupted before choosing Break. |
| `17-resume-menu` | Fresh capture on resume; L near contour/menu still present. |
| `18-L-break-result` | Choose Break: near start1 → starts1/2; far2 →3 with two subspans retained. No parameter dialog/picker. |
| `19-L-deselect` | Background clear: two near green paths, starts1/2; far3. |
| `20-L-single-leg` | Click lower near leg `(643,532)`: only that leg highlighted/start2 colored. |
| `21-L-repeat-menu` | Open Curve tool with this single output leg selected. |
| `22-L-repeat-noop` | Invoke Break again: command + Cancel; no extra start/path. |
| `23-L-undo` | One Undo restores original near two-subspan path and far ordinal2; log Undo: Break up the curve. No-op did not require a separate Undo. |
| `24-L-none-selected` | Background clear. |
| `25-L-none-menu` | Open Curve tool with none selected. |
| `26-L-none-noop` | Invoke: command + Cancel; original paths/starts retained. |
| `27-U-add-menu` | Open Add. |
| `28-U-open` | Choose Add from file. |
| `29-U-preview` | Select U STEP: Auto recognizes U steel Width80/Left height60/Right height60. |
| `30-U-imported` | Open: thickness4/length200; near one path/three subspans, far one path/three subspans. |
| `31-U-near-selected` | Click near leg `(573,419)`: all three near subspans highlighted. |
| `32-U-menu` | Open Curve tool. |
| `33-U-break` | Choose Break: near starts1/2/3; far ordinal4 retains three subspans. |
| `34-U-clear` | Background clear. |
| `35-U-web-only` | Click web `(645,404)`: only web highlighted/start3 colored. |
| `36-U-segment-menu` | Open Curve tool. |
| `37-U-segment-mode` | Choose PC-06 Curve segment; picking instruction visible. |
| **No PNG `38`** | Click web `(645,404)` **sent**; after-capture refuses occlusion. Source receipt records SENT_NOT_YET_VERIFIED. Do not call this an input refused before sending. |
| **No PNG `39`–`41`** | Fresh list/screen captures refuse occlusion; native read-only AX/activation works; window capture rejects 1362×725 vs expected1364×726. No click replay. |
| `42-U-after-recovery-escape` | Fresh native AX target → one native Escape; fallback capture works. Near starts1/2/3/**4**, far5: the previous split succeeded and survives exit. |
| `43-U-undo-subsplit` | Undo once: removes web subdivision, near1/2/3, far4; log Undo: Curve segment. |
| `44-U-undo-break` | Undo once: original one near path/three subspans and far2 restored; log Undo: Break up the curve. |
| `45-U-undo-import` | Undo U import: L current again, original paths1/2. |
| `46-I-add-menu` | Open Add. |
| `47-I-open` | Choose Add from file. |
| `48-I-preview` | Select I-shaped STEP under Auto: `Extrusion direction not recognized. Please select manually!` |
| `49-I-X-preview` | Select X: preview Free-shaped tube Width80/Height60, full I outline. |
| `50-I-imported-free-shaped` | Open: Free-shaped tube7 Width80/Height60/**Thickness0**/Length200. |
| `51-I-contour-selected` | Select near outline: full near contour highlighted. |
| `52-I-menu` | Open Curve tool. |
| `53-I-free-noop` | Choose Break: command + Cancel, no extra start. This is a Free-shaped no-match, **not** a recognized I-steel result. |
| `54-I-undo-import` | Undo scratch I-shaped import: original L restored. No Break mutation to undo. |
| `55-L-undo-import` | Undo scratch L import: original irregular Part and starts1/2 restored; next Undo tooltip Rotate section. |
| `56-restored-part-context` | Double-left original thumbnail: remains current; camera remains small/high. |
| `57-final-clean` | Background clear: original green contours/start1/2, no selection/modal/active mode. No later input. |

## Recovery boundary

The failed after-capture was caused by a same-PID untitled input surface over
the screen helper's center sample. A read-only diagnostic using the existing
helper's `hit`/`identity` methods returned root HWND `179374340`, PID19852,
TubeKit.exe, bounds `[651,352,1105,404]`. It was not treated as a foreign app
or used to relax guards. Its content was not visually inspected; an instruction
tooltip is an inference from the active PC-06 mode and bounds.

Screen capture stayed refused; window capture also refused size mismatch.
Recovery used a freshly returned native window/AX state and a single native
**Escape without a screenshot baseline** to exit the known picker. This is a
documented AX-only recovery exception; it is not part of the normal
screenshot-backed fallback loop. Fresh `42` was inspected before any further
geometry action. It establishes the earlier split's result; it does not repair
native screenshots. No helper/provider/security/installed-skill changes.

## Established behavior and remaining gates

**OBSERVED:** L near contour→2 independent paths; U near contour→3. Far end
remains a single path. Individual leg/web selection and one-step Undo of each
Break operation work. Output web accepts a subsequent PC-06 split, separately
undoable. Empty selection, already independent L leg, selected original
irregular contour and selected I-shaped **Free-shaped** contour no-op with
command/Cancel. No parameter form or staged Confirm was seen for Break.

**INFERRED:** profile/face ownership matters; this is not a generic explode
of every CAD edge. Counts match the two L legs / three U spans in these sharp
fixtures. Exact classification and cut boundary construction remain unknown.

**OPEN:** recognized I-steel success, other orientations/rounded corners,
angled/stepped cutoffs, interior holes, mixed/multi selection, selected Part
versus contour scopes, exact endpoints/lengths/junction trim or offset,
continuity/direction, actual source/layer/intersection-process IDs, CAM/Result
invalidation, Redo and Save/Open. Green display does not establish metadata.
No post-Break merge was exercised in this run.

LaserTubeCam source read only: `PartCorrectionFlow.cpp` keeps BreakCurve
unavailable (`curve topology producer is not implemented`); RibbonToolbar
has the menu action; MainWindow routes it to the generic PartCorrectionDialog.
That generic staged preview/Confirm differs from the observed direct native
command. Record this delta before implementation; no UI/package changed.

## Cleanup, verification and process inventory

All two PC-08 successes and the extra PC-06 split undone. All three scratch
imports removed through Undo; source STEP files preserved. Session log/history,
camera/library view and Redo history changed; no Save/export/disk round-trip.

Final PNG `57-final-clean.png`, SHA256
`80C98B18AD5B87987818FE726450BE834943C8C6ACEDC3AD764BD9543DF2ACF4`.
User TubeKit PID19852 and untouched LaserTubeCam R51 PID22856 remain open.
No GUI process launched/closed; scratch fixture helper existed from preparation.
No LaserTubeCam run, production source change, producer build/test, machine
operation or approval/package change. No Qt capability upgraded.

Artifact/hash/link checks:
[`PC08-DOCS-EVIDENCE-VALIDATION.json`](../../../debug_output/part-correction-behavior-pc08-20261116/PC08-DOCS-EVIDENCE-VALIDATION.json).
These are document/evidence integrity checks, not geometry acceptance.

Next ordered survey: **PC-09 — Split long hole**.
