# PC-09 — Split long hole — rectangular-tube precision return-pass

Date: 2026-11-16 → 2026-11-17, Asia/Bangkok. Track: E1 behavior survey.
This report supersedes the classifier/axial-remainder interpretations in the
[earlier return-pass](PC-09-split-long-hole-returnpass-20261116.md), whose raw
observations remain historical evidence. No algorithm or producer is designed here.

## Source and transport

- User-owned TubeKit: `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID19852,
  main HWND134390, title `EmpowerTubekit`, bounds `[6,0,1370,726]`;
  main image1364×726. Modal identities were inventoried afresh.
- Manual: `docs/raytools/TubeKit.pdf`, SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  Physical/printed pages57–58, section6: text and both full page PNGs were read/opened.
  Edition-to-installed-build match remains unknown.
- Native screenshot transport: UNVERIFIED after initial timeout, bounded retry,
  one runtime reset and fresh failed attempt. AX inventory/field edits worked.
- Live capture/input: previously authorized exact-TubeKit
  `tools/tubekit_desktop.py`, Pillow.ImageGrab.screen and guarded single actions.
  Every input source and successful after-frame was opened.
- Raw run: [part-correction-pc09-precision-r01](../../../debug_output/part-correction-pc09-precision-r01/).
  [Evidence index](../../../debug_output/part-correction-pc09-precision-r01/EVIDENCE-INDEX.json)
  lists75 PNGs, of which74 were opened; the unused filename-dialog crop
  `05-open-path-z-long-bottom.png` was not opened and is excluded from evidence.
  There are61 fallback action receipts:60 with captured after-frames and one
  sent action with failed after-capture, recovered below. AX edits are separate.

## Fixture and the import-axis finding

Existing scratch source:
`debug_output/part-correction-returnpass-20261116/pc09-fixture-z/create-v2.tcl`.
It makes a rectangular shell80×80×200 mm along source Z, wall2 mm, with holes:

| Name | Nominal fixture coordinates | Axial span | Transverse width |
|---|---|---:|---:|
| H120 | X[-5,5], side at Y40, Z[40,160] | 120 mm | 10 mm |
| H125 | X[15,25], side at Y40, Z[40,165] | 125 mm | 10 mm |

Imported existing file:
`debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-long-v2-returnpass.step`,
SHA256 `C046000D4B862D1F03A4768287822271448F97F7A9DF9A430A1D71CBE2085F80`.
No fixture generator or production source was changed in this run.

**OBSERVED:** Auto preview labels this same file `Flat steel Width200` (`06`).
Choosing **Tube extension Z** changes preview to
`Rectangular tube Width80 X Height80 X R0` (`07`). After import the native
header reads80×80/R0/thickness2/length200 mm (`08`, `09`). This establishes a
supported rectangular-tube successful case without changing the STEP bytes.
It does not establish TubeKit's complete eligibility classifier.

**Correction to earlier interpretation:** Flat steel classification alone did
not prove why every earlier attempt no-oped: that context also produced splits
at5 mm. The prior9.9/9.8 mm pair must not be treated as an axial120/125 mm
remainder experiment; the wrong import frame was not isolated. This run supplies
the correctly recognized axial experiment. Do not use old labels as causality.

The selected face view was obtained through View; the native log says
**Bottom view**. Filename `11-top-view.png` is a naming error, not proof of Top view.

## Controlled matrix

All cases use Currently displayed / Selected; Part list and Nest list remain
unchecked. Only the named hole is selected, and the other hole remains visibly
unchanged. All case mutations were undone before the following case.
Baseline has four numbered path/start labels: two ends and two holes.

| Case | Hole / mode / segment / tolerance | Directly observed result | Form → result |
|---|---|---|---|
| D1 | H120 / equal parts /60 /0.1 mm | One central divider; two independently selectable segments; labels4→5 | `15` → `16`, independent picks`17`,`18` |
| E1 | H125 / equal parts /60 /4.9 mm | Two segments, one divider near midpoint; labels4→5 | `26` → `27` |
| E2 | H125 / equal parts /60 /5.0 mm | Same visible count and divider placement as E1 | `31` → `32`; reopening`35` shows committed5 mm |
| E3 | H125 / equal parts /60 /5.1 mm | Same visible count and divider placement as E1/E2 | `36` → `37` |
| M1 | H125 / max length /60 /4.9 mm | Three segments; two dividers, including one near the end; labels4→6 | `42` → `43` |
| M2 | H125 / max length /60 /5.0 mm | Two segments; short terminal segment no longer separate; labels4→5 | `47` → `48`; reopening`51` shows5 mm |
| M3 | H125 / max length /60 /5.1 mm | Two segments, same visible divider as M2; lower segment independently selectable | `52` → `53`,`57` |

For each submitted case the native log records
`Command: Split long rectangular holes` without an immediate `Cancel`.
The visual changes, rather than the command log alone, establish success.

**OBSERVED placement:** on this fixed view, H125 equal cases place the divider
at roughly image y372; Max cases place the first divider near y367, with M1
also near y494 before the lower end near y504. These are raster locations,
not native coordinate measurements. The difference is visible at unchanged scale.

**INFERRED nominal lengths:** the images and fixture dimensions are consistent
with H120 Equal=60+60, H125 Equal=62.5+62.5, M1=60+60+5 and M2/M3=60+65.
Those decimal segment lengths were not read back as exact native vector lengths.
In particular, Equal is not demonstrated to make60 mm pieces plus a remainder.
Its general count/rounding rule remains OPEN.

**OBSERVED boundary:** with nominal remainder `125−2×60=5 mm`, M1 retains three
segments at tolerance4.9, whereas M2/M3 have two at5.0/5.1.
Thus this fixture shows an **inclusive-looking nominal5 mm threshold**.
**MANUAL:** page58 says remainder *smaller than* tolerance merges into the
preceding segment. Preserve that distinction; the native comparison epsilon,
rounding and exact numerical comparator remain OPEN.

## Selection, history and 2D inspection

- H120 fragments selected independently (`17`,`18`), while H125 stayed whole.
- One native Undo restored H120 (`19`); one Redo restored its split (`20`);
  another Undo restored the original (`21`). Each later split was also undone once.
- H125 lower fragment selected independently after M3 (`57`).
- 2D editing opened with developed geometry and path direction arrows (`59`).
  One fragment selected separately (`60`). No geometry/process edit was made.
- Main Measure captured an arbitrary picked point `(25,59.0712,-40)` (`55`),
  then was cancelled (`56`). It is not an endpoint measurement.
- 2D Measure used start `(94.8811,165.2423)` and end `(95,100)`, displaying
  `Length:65.2424`, X0.1189, Y−65.2423 (`62`,`63`). The start was not snapped to
  an exact feature endpoint; this approximate result is excluded from precision
  assertions. A second Escape returned from Measure (`64`).
- Process Settings popup was inspected (`65`,`66`); it exposes commands, not a
  readback of per-span provenance/process. No process was assigned or cleared.
  Closing the editor through X returned to main (`67`) without a new edit entry.

**MANUAL:** the cutting strategy uses C-type common-edge paths.
**OBSERVED:** dividers, start markers, independent selection and direction arrows.
**OPEN:** exact shared-edge ownership, open/closed path sequence, endpoint ordering,
coordinate-frame transform, exact gap/overlap and per-span process representation.
A raster divider does not prove whether an edge is cut once or twice.

Process-loss warning is visible in every form. Actual loss/retention was not
tested with a controlled preassigned process. IDs, layers, Result/CAM invalidation
and Save/Open persistence were not read back; all remain OPEN. No export/save
or proprietary-file inspection was performed. The unchanged Result table is
not evidence of unchanged internal caches.

## Recovery and cleanup

One stale baseline action was refused before input; fresh`02` was used instead.
The 2D-edit click from`57` was SENT, but its main-window after-capture was refused
as occluded. Fresh window inventory found the actual `2D editing` modal;
capture`59` established the result without replaying the click. No guard/helper,
Windows security or installed-app configuration was changed.

The M3 split was undone (`68`). The form was returned to its actual entry values
**equal parts /9.8 mm /0.1 mm** (`73`, matching`14`), then Cancelled (`74`).
This is an in-form restoration; no subsequent reopen or restart was used to
claim parameter disk persistence. Finally one Undo removed the scratch import
(`75`, log `Undo: Add from file`) and returned to the original displayed Result
`Circle D100 Thickness2_Nest_Nest1`, Circle D100 L302 X1, second Result row active.
Do not Undo further into the user's preceding `Contour vector edit` history.
The visible scene is restored; log, library focus and Undo/Redo history changed.

Final inspected image: `75-undo-scratch-import.png`, at about00:17:15 on17Nov,
SHA256 `C88EDF14D1A62F525FF4B313B4D84DFE0DB5958D1B75889C03B5AA7FFB2913AE`.
No input followed. Read-only final inventory found only the TubeKit main window;
user-owned LaserTubeCam R51 PID22856/HWND43519580 (`laser_asking *`) remained
untouched. No GUI process was launched/closed or left as agent-owned QA.

No Qt/source/build/CTest/producer or LaserTubeCam runtime QA was performed.
Registry and immutable approved/prepared packages are unchanged. This is a
bounded behavior milestone, not full PC-09 closure or implementation acceptance.
Next ordered behavior return-pass: **PC-12 successful Auto anti-collision case**.
PC-09 exact coordinates/C-edge/process/persistence remain listed follow-ups.
