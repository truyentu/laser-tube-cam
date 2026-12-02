# PC-10 — Replace as line — native behavior matrix (E1)

Date: 2026-11-15/16, Asia/Bangkok  
Scope: TubeKit Part correction only. This is native evidence, not Qt
implementation acceptance.

Current follow-up: [2026-11-16 mixed-selection run](PC-10-replace-as-line-20261116-followup.md)
records fresh-fixture mixed success at 0.1 mm, wider-hole preservation,
both-hole results at 0.201 mm and Undo/import cleanup. Historical OPEN/next
items below describe this earlier batch; use the behavior card and follow-up
for the current survey cursor (PC-11 next, no producer design yet).

## Evidence boundary

- **Source/manual:** `docs/ui-reference/tubekit/PART-CORRECTION-R01-source/evidence/E-PC-058.md` and the opened full-page image `manual/TK-PC-MANUAL-pdf-058.png`.
- **Native app:** `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID `19852`, main HWND `134390`, title `EmpowerTubekit`, outer bounds `[6,0,1370,726]`, client image `1364x726`.
- **Transport:** user-authorized exact-app Pillow/GDI fallback. Native CUA capture timed out on the first attempt, retry and one reset; native transport remains `UNVERIFIED` for this run.
- **Run directory:** `debug_output/part-correction-pc10-e1-20261115/`.
- **Initial retained-context run:** no source/CAD fixture was created or imported;
  the workspace contained Circle D100/D80 and one rectangular 80x80x200 tube,
  but no visible narrow rectangular hole. The controlled fixture extension is
  documented below and is separate from that initial run.

The controlled fixture extension was run on 2026-11-16 in the same user-owned
TubeKit process. Its scratch artifacts are under
`debug_output/part-correction-behavior-pc10-20261116/` and the imported copy is
`debug_output/tubekit-b02/fixtures/pc10-narrow-wide.step` (SHA256
`AB7D4B02D44840E47D48FE0B80AFF9ABCC804FC1E181C1E1ECFB9BFCED18F1E8`). The
fixture is an 80 x 80 x 200 mm hollow rectangular tube with two top-face
through-holes: H-narrow (10 mm long, 0.05 mm short width) and H-wide (10 mm
long, 0.20 mm short width), created by the installed OCCT DRAWEXE only as a
diagnostic fixture. Two in-memory copies were imported; no file was saved or
exported.

## MANUAL

Printed/manual page 58 says that TubeKit can replace a narrow rectangular hole
with a single line. The user selects graphics, sets **Maximum width**, and
shapes narrower than that value become one line; other selected graphics are
unchanged. The stated motivation is to produce a one-cut path where the 3-D
file cannot store a single line. The manual does not define the width axis,
inclusive threshold rule, centerline provenance, layer/process migration or
commit/cache semantics.

## OBSERVED native sequence

| Step | Action and observed result | Evidence |
|---|---|---|
| 1 | Fresh main baseline. The live scene showed `Circle D100_MNest2`; the left source list contained Circle D100, Circle D80 and a rectangular 80x80x200 tube. No narrow rectangular hole was visible. | `baseline-01.png` (`d88521a56eceae256d5e50cec9d6fa1723ba2c2387dfac7a197a0bf9e646afe3`), `baseline-01.png.json` |
| 2 | Clicked the rectangular tube row. The row became selected; no feature geometry was added or edited. | `select-rect-02.png` (`5b2e2877ed6c2431052eac540d2423595cd10bbb9b959a43a57d042020195522`) |
| 3 | Opened **Curve tool**. The live menu exposed eight entries, including **Replace as line**. | `curve-menu-07.png` (`79b219e1f1757731d68804a7dc411f2ed4b2dd4d59f425098fa65dd01499f5ca`) |
| 4 | Chose **Replace as line**. The native modal title was `Form_ReplaceWithLine`; it contained a numeric **Maximum width** control defaulting to `0.1 mm`, plus Confirm/Cancel. | `replace-dialog-09.png` / `replace-dialog-14.png` (`b416492a985d48446bf04cad688f7219573922d244ea92ff8f8e259e18dff27f`) |
| 5 | Confirmed the unchanged default `0.1 mm` on the current no-hole context. The modal closed; the main frame showed no new line/hole feature. The native log appended `Command: Replace as line` followed by `Cancel`. | `replace-confirm-12.png` (`88c172fbd6ad3b090576d512d634d736dfe5d48ef2fd2ad4fc22595629c2417b`) |
| 6 | A fresh final main capture showed the same displayed scene and part/result counts. The only pixel delta versus step 5 was the cursor/blue focus glow: diff bbox `(621,301)-(747,424)`, mean absolute RGB delta `0.2003`. | `final-main-20.png` (`441bad4cd92d726662ad7b8c7756c91708dd1647e30443ac79352adb4cddfe22`) |

The width-combo inspection was intentionally not counted: the guarded click
encountered an occluded transient popup and the helper refused the after-frame.
Recovery re-inventoried the exact modal, confirmed through AX that the value was
still `0.1`, restored that value, and closed the unchanged dialog with normal
Alt+F4. No project mutation, save/export, machine command or hardware action
was sent.

## OBSERVED controlled fixture extension

| Run | Selection and input | After-frame / log result | Classification |
|---|---|---|---|
| F1 | Import `pc10-narrow-wide.step` with **Add from file**; select only the part row; run default `0.10 mm` | Frame unchanged. Log ends `Command: Replace as line` then `Cancel`. Evidence: `replace-confirm-default-15.png`. | `OBSERVED` no contour selected is a no-op |
| F2 | Click the H-wide contour in the 3-D view; run `0.199 mm` | Frame retains the original thin contour. Log ends `Command: Replace as line` then `Cancel`. Evidence: `replace-confirm-wide-0p199-41.png`. | `OBSERVED` below-threshold no-op |
| F3 | Same H-wide contour; run exact `0.200 mm` | Log records `Command: Replace as line` without a trailing `Cancel`; after-frame shows the selected contour as the line-like green result with marker `3`. Evidence: `replace-confirm-wide-0p2-45.png`. | `OBSERVED` successful branch at boundary |
| F4 | Click the H-narrow contour; run `0.200 mm` | Log records `Command: Replace as line` without a trailing `Cancel`; after-frame retains one line-like green result and marker `2`. Evidence: `replace-confirm-0p2-20.png`. | `OBSERVED` successful branch |
| F5 | Fresh second fixture, H-narrow contour; run `0.199 mm` | Log records `Command: Replace as line` without a trailing `Cancel`. Evidence: `replace-confirm-0p199-36.png`. | `OBSERVED` H-narrow qualifies below the wide boundary |

The viewport projection makes both holes appear as very thin green strokes, so
the raster after-frame does not establish exact line endpoints or source IDs.
The log distinction is nevertheless stable across the no-op and successful
runs: a no-match appends `Cancel`, while a matched conversion does not. The
fixture was selected by clicking a contour in the 3-D viewport; selecting only
the part row was insufficient.

## Classification

- **OBSERVED:** Curve menu label; modal title and controls; default `0.1 mm`;
  Confirm closes the modal on this context; no visible geometry change; native
  command log entry; unchanged displayed scene after the command. The fixture
  extension also observed contour-level selection, a no-op below 0.20 mm for
  H-wide, successful command logging at 0.20 mm, and successful H-narrow runs
  at 0.199/0.200 mm.
- **MANUAL:** selected narrow rectangular shapes below Maximum width become a
  single line; other selected shapes are unaffected; one-cut-path motivation.
- **INFERRED (candidate only):** the native threshold behaves inclusively for
  the tested H-wide boundary (`width <= Maximum width`), and the output is a
  centerline-like open line. The inclusive rule still needs a dimensional
  tolerance check because the imported STEP geometry was not read back from
  TubeKit's internal model.
- **OPEN:** exact line endpoints and direction; source-ID/provenance mapping;
  layer/process ownership; mixed-selection behavior; Result/CAM invalidation;
  save/reopen persistence; invalid input handling; native dimensional
  tolerance around the threshold.

## Producer consequence

The current LaserTubeCam source audit still reports no PC-10 producer or
`replace` case in `PartCorrectionFlow`; existing curve/DXF/CAM helpers are not
registered as correction producers. Therefore this run does **not** authorize
implementation from the menu label or no-op result.

## Next controlled experiment

The fixture and default/below/exact runs are now complete enough to write a
typed producer contract draft, but geometry extraction and persistence remain
open. Before coding, add one mixed-selection and save/reopen run, then measure
the produced line endpoints and source/layer/process mapping from a native
selection or export route. Keep the threshold policy provisional until that
measurement confirms TubeKit's dimensional tolerance.
