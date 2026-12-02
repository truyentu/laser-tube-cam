# PC-12 — Auto anti-collision — native behavior evidence

Date: 2026-11-16, Asia/Bangkok. Track: E1 behavior survey only.

## Sources, target and transport

- Manual physical/printed page60, §2.5.3.1, E-PC-060, TXT/full PNG opened.
  PDF `docs/raytools/TubeKit.pdf` SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  PNG `docs/ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-060.png`
  SHA256 `39A1B77FAB17CBD9358BB24F34BD47768ACFDE783CA0B94B035378A647C5A112`.
- Target `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID19852, main HWND134390,
  EmpowerTubekit, visible/not minimized, outer bounds[6,0,1370,726], PNG1364×726.
  Client size/monitor/DPI/build not remeasured. Each modal has its own pinned
  identity/bounds in the sidecar. Modal HWNDs were not reconstructed from memory.
- Native CUA inventory/AX works. getApp by name was rejected; returned-window
  binding worked. Screenshot timed out initial + retry + one fresh attempt
  after reset/inventory. Native capture remains UNVERIFIED. AX Raise failed
  with coordinate input geometry unavailable; no native click/key sent.
- Authorized exact-app `tools/tubekit_desktop.py` used for all actual inputs.
  First baseline capture refused occlusion; subsequent fresh capture worked.
  No input was sent from the failed capture. No security/configuration change.
- Raw run `debug_output/part-correction-pc12-20261116/`:
  **30 PNGs opened, 29 fallback receipts/29 inputs sent**. Three sent inputs
  had failed expected after-captures; each recovered by inventory + capture
  of the actual modal, without replay. All 30 PNGs are explicitly visually
  inspected here; sidecars' NOT_RECORDED field is the helper default.

## Manual findings

Auto modify changes selected graphics' contour vectors. Follow height normally
1 mm; deviation distance controls earlier swing near an R corner. Head choice
comes from User parameter config → check before cutting → Cutting head config.
Two scopes: current/all section groups. The image also shows allowance1 mm,
deviation20 mm and head BC.BM03E.1002; exact allowance semantics and correction
math are not explained. Native button says Auto correct.

## One-action sequence

All filenames below are relative to the raw run. Each transition is one guarded
input based on the preceding fresh inspected PNG. Capture-only recoveries do
not repeat the action.

| PNG | Action | Inspected result |
|---|---|---|
| `00-baseline.png` | Fresh capture | Purple current PC-10 R0 Part; unchecked rows/no selected contour/modal; vector display off |
| `01-collision-menu.png` | Open Toolpath anti-collision | Auto and Manual vector menu entries |
| `02-auto-empty.png` | Choose Auto | Head BC.BM03E.1002, Follow1 mm, allowance1 mm, deviation20 mm, Current scope, Auto correct enabled |
| `03-empty-auto.png` | Auto correct | Form closes;21:03:53 Command: Auto anti-collision + Complete; no visible contour delta |
| `04-display-menu.png` | Open Display | Normal vector unchecked |
| `05-vectors-after-auto.png` | Toggle Normal vector | Green vector marks at contour corners/side paths |
| `06-end-selected.png` | Pick near end | Whole rectangle dotted; ordinal1 magenta |
| `07-selected-menu.png` | Open collision menu | Selection retained |
| `08-auto-selected.png` | Choose Auto | Same defaults/current scope |
| `09-deviation-list.png` | Click deviation arrow | Calculator popup within form;20 selected |
| `10-keypad-escape.png` | Escape | Calculator remains open; value changes20→0 |
| `11-keypad-dismiss.png` | Click head label outside popup | Calculator closes; deviation0 displayed; not submitted |
| `12-cancel-edited-form.png` | Form X | Form closes; no new Auto command; selected contour retained |
| `13-reopen-menu.png` | Open collision menu | Selection retained |
| `14-reopened-defaults.png` | Choose Auto | Deviation20 mm again; Current scope |
| `15-selected-auto.png` | Auto correct | Form closes;21:06:33 Command + Complete; no established visible vector/contour delta |
| `16-scope-menu.png` | Open collision menu | Selection retained |
| `17-scope-form.png` | Choose Auto | Current scope/defaults |
| `18-all-radio.png` | Select All section group | All checked/Current unchecked; Auto not pressed |
| `19-escape-stays-form.png` | Escape from18, then fresh capture only | Main after-capture refused occlusion; inventory finds form still open; same All/defaults; no replay |
| `20-scope-close.png` | Form X | Main returns; no Auto invocation |
| `21-settings-menu.png` | Open gear menu | User para config visible |
| `22-user-config.png` | Choose User para config, then fresh capture only | Expected title User parameter config was absent; inventory found User para config; Metric visible; no replay |
| `23-precut-check.png` | Select Pre-cut check tab | Checked cutting-head interference option; Cutting head config button |
| `24-head-config.png` | Cutting head config, then fresh capture only | Expected title Cutting head config absent; actual Cutting head para; head table and simulation-only warning; no replay |
| `25-head-cancel.png` | Cancel head form | Back to Pre-cut check; no head edits |
| `26-config-cancel.png` | Cancel parent config | Main returns |
| `27-deselect.png` | Click background | No selected contour |
| `28-disable-vector-menu.png` | Open Display | Normal vector checked |
| `29-final.png` | Toggle Normal vector off | Original current Part/group; no checked rows/contour/modal/menu/mode |

AX before the first Auto and after15 reports top UndoRotate section; after15
Can't Redo is disabled. PC-11 showed these tooltips can be stale. They do not
prove exact no-op; no Undo of an unrelated older operation was attempted.

## Head dependency evidence

Frame24 title Cutting head para: highlighted BC.BM03E.1002; schematic plus nine
Bottom dia. / Top dia. / Height rows. Transcription is in the
[fixture/context](../fixtures/PC-12-auto-anti-collision-fixture.md).
An Associate 3D files area has Select/Clear. Exact warning:

> Attention: The 3D model and its display for simulation purposes are not intended for interference detection!

This establishes a separation between simulation 3D display and detection
input. It does not prove which primitives, sweep or solver use the size table.
No head row/checkbox/dimension/3D association or configuration was changed.

## Outcome and limits

UI/configuration/defaults, current/all radio, two submissions, Close and unusual
Escape behavior are observed. Both submissions use current group and unchecked
library rows; second uses a selected R0 end and visible vectors. Command + Complete
is an acknowledgement, not correction or clearance evidence. No proven qualifying
collision was available in this retained R0 fixture. Successful correction,
numeric boundaries, actual selection/all scope, metadata/Result/CAM, Undo/Redo
and persistence remain OPEN. No new Part, import, save/export or file deletion.

Final frame29 at2026-11-16 21:10:59 Asia/Bangkok, SHA256
`8c702f308e026b463e89184abf0945ed7449dc41c82b8362b9344cb27f4193ec`.
No GUI input after final frame. CUA completion summary recorded immediately
after viewing it. Both user-owned processes reconfirmed near final capture:
TubeKit PID19852 and untouched LaserTubeCam R51 PID22856. No GUI launched or
closed; retained for the next requested survey. No running job. UI visibility
restored; logs/library focus changed, exact memory/disk restoration unproven.

No production source/build/test, LaserTubeCam QA, approval/capability or
approved/prepared package change. Next **PC-13 Manual modify contour vector**;
PC-09 stays OPEN. See [behavior card](../behavior-survey/PC-12-auto-anti-collision.md)
and [checkpoint](../../ui-inspire/CHECKPOINT-PC-R01-E1-PC12.md).

Read-only evidence QA: `debug_output/part-correction-pc12-20261116/verify-documents.py`;
[verification report](../../../debug_output/part-correction-pc12-20261116/VERIFICATION.json).
Hash/receipt/link checks verify evidence integrity, not an algorithm/producer.
