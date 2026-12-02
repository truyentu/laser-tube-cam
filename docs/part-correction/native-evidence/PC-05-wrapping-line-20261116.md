# PC-05 — Drawing wrapping line — native behavior matrix (E1)

Date: 2026-11-16, Asia/Bangkok  
Scope: TubeKit Part correction behavior survey; no Qt implementation acceptance.

## Evidence boundary

- Manual: physical/printed page **55**, [E-PC-055](../../ui-reference/tubekit/PART-CORRECTION-R01-source/evidence/E-PC-055.md). Extracted text and full-page PNG were opened.
- PDF: `docs/raytools/TubeKit.pdf`, SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`. Edition/app-build match remains unknown.
- App: `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, user-owned PID `19852`, HWND `134390`, title `EmpowerTubekit`, outer bounds `[6,0,1370,726]`.
- Transport: authorized exact-app `Pillow.ImageGrab.screen` fallback, PNG size `1364×726`. Native CUA screenshot remains `UNVERIFIED`; this PC-05 slice did not retry native capture. Exact client viewport, monitor/DPI and other-monitor behavior were not measured.
- Run: [raw captures and action receipts](../../../debug_output/part-correction-behavior-pc05-20261116/). Referenced images were opened; JSON helper status alone is not visual verification.
- Fixture: [PC-05 fixture](../fixtures/PC-05-wrapping-line-fixture.md), reusing the in-memory PC-03 irregular section after rotation.

## MANUAL

Page 55 says Drawing wrapping line draws a **toolpath on the tube surface**;
choose it from Curve tool to draw manually on the part. Escape or right-click
is used to exit the function.

The page does **not** specify two-point picking, Shift direction, a shortest
path, seam handling, numeric length, transaction granularity or Undo. Those
must remain app observations or open questions.

## OBSERVED sequence

Coordinates below are historical image pixels, not model coordinates or replay
instructions. Every sent input used a fresh inspected snapshot and one attempt.

| Step | Single action and actual result | Evidence PNG |
|---|---|---|
| 1 | Open Curve tool. Menu includes Drawing wrapping line. | `01-curve-menu.png` |
| 2 | Choose Drawing wrapping line. No modal; log shows `Command: Drawing wrapping line`, `Tip: press "shift" to change wrapping direction`; tooltip asks `Specify starting point of wrapping line`. | `02-wrap-mode-open.png` |
| 3 | Click background `(700,350)`. Still requests starting point; no completed line. | `03-start-point.png`, `04-before-valid-start.png` |
| 4 | Click face `(850,350)`. Tooltip changes to `Please specify end of wrapping line, press "shift" to change wrapping direction`; yellow preview visible. | `05-valid-start.png` |
| 5 | Attempt endpoint `(1000,300)`. Helper refuses **before input**: `Another window owns foreground or action point`. Tooltip overlap is a transport/hit-target issue, not a TubeKit geometry rejection. Fresh captures do not replay that input. | `05-valid-start.png.json.action.json`, `05b-valid-start-fresh.png`, `05c-valid-start-after-tooltip.png` |
| 6 | Click background `(1050,450)`. Still requests endpoint; no completed line. | `06-end-point.png` |
| 7 | Escape. Mode exits, log `Cancel draw wrapping line`; no line from that incomplete pair. | `07-escape-after-end.png` |
| 8 | Reopen Curve tool, then choose Drawing wrapping line (separate guarded actions). | `09-menu-rightclick.png`, `11-wrap-mode.png` |
| 9 | Click face `(800,400)`. Endpoint state/preview appears. | `12-valid-start.png` |
| 10 | Click face `(950,320)`. Green line and ordinal `3` appear; tooltip resets to starting point. No Finish/Confirm action is needed for this result. | `13-valid-end.png` |
| 11 | Right-click `(720,420)`. Context menu opens with `Cancel draw wrapping line` and `Zoom`; right-click alone has not exited. | `14-rightclick-exit-retains-line.png` |
| 12 | Choose `Cancel draw wrapping line`. Mode exits; completed green line remains. Filename of step 11 is historical and must not be read as proof of exit. | `15-cancel-mode-retains-line.png`, `16-resume.png` |
| 13 | Undo. Green line disappears; log `Undo: Drawing wrapping line`. | `17-undo-line.png` |
| 14 | Open Curve tool. | `18-curve-menu.png` |
| 15 | Choose Drawing wrapping line. Starting-point state. | `19-crossface-mode.png` |
| 16 | Click dark upper side face `(850,290)`. Endpoint state/preview. | `20-crossface-start.png` |
| 17 | Click adjacent light side face `(950,380)`. Completed green path bends at their visible common edge; ordinal `3`; resets to starting-point state. | `21-crossface-end.png` |
| 18 | Click light side face `(750,440)` for another line. Endpoint state; previous path remains. | `22-second-line-start.png` |
| 19 | Click light side face `(850,350)`. Another result with ordinal `4`; both completed results remain. Visible pieces extend toward other face boundaries rather than showing only the direct screen-space chord. | `23-two-lines.png` |
| 20 | Click light side face `(900,415)` to start a third line. Endpoint preview appears, no third completed ordinal. | `24-third-line-pending.png` |
| 21 | Escape. Pending preview and drawing mode disappear; the two completed results remain. | `25-escape-retains-completed.png` |
| 22 | Undo. Only the second completed result disappears; cross-face path remains. | `26-undo-second.png` |
| 23 | Undo again. Remaining PC-05 path disappears; original two end markers remain. | `27-undo-first-clean.png` |
| 24 | Capture/inventory only. No modal or drawing mode; no PC-05 line remains visible. | `28-final-clean.png` |

`09-menu-rightclick.png` is a Curve-tool menu capture despite its historical
filename. Interpret images and receipts, not names.

## Geometry interpretation boundary

**OBSERVED:** one tested same-face pair creates a visible straight segment;
another pair on adjacent faces creates a visible bend at the common edge.
A subsequent same-face pair has visible pieces near separated boundaries.
Displayed envelope `77.274 × 53.302 × 200 mm`, thickness `1.273`, is unchanged.

**INFERRED:** the tool operates on a developed/surface route and may traverse
hidden faces. The separated visible pieces are consistent with a route around
the section; neither their hidden connectivity nor total length was measured.

**OPEN:** exact surface coordinates, seam/winding/default direction, whether
the developed path is straight, continuity, exact endpoints and length, round
tube behavior, on-edge/same-point picks, process/layer ownership and native
storage. Never infer shortest-path, geodesic or a single 3-D straight edge from
these screenshots. Ordinals `3/4` are display labels, not persistent IDs.

The Shift instruction itself is observed in the live UI. Pressing Shift and
its geometry effect were **not tested**: the authorized fallback exposes no
general keyboard/Shift action. No alternate input transport or helper change
was introduced for this branch.

## Exit, Undo and target delta

- A valid endpoint creates a retained result and restarts first-point picking.
- Escape cancels an incomplete pair and exits, retaining earlier completed lines.
- Right-click opens a menu; selecting its Cancel exits while retaining a completed line.
- Two completed lines in one mode session require two Undo actions to remove.
- This differs from interpreting the existing LaserTubeCam selection shell's
  Finish/Cancel as a whole-session staged transaction. Record it for future
  contract/UI reconciliation; do not edit frozen/prepared bytes or infer a new
  design approval.

Provenance, revision/epoch, Result/CAM invalidation, mixed/current-part scope,
Redo and Save/Open remain `OPEN`. No geometry export was performed.

## Evidence integrity and final process state

| PNG | SHA256 |
|---|---|
| `13-valid-end.png` | `8251E1A04BF7F19B80A1B30F81526E8C6D8AD19E2131484C980C355DE80F1D2E` |
| `21-crossface-end.png` | `3EF19EBBA62B326775EF3768F5F74FFE56A223D76B983E89F55F450D4BF289F7` |
| `25-escape-retains-completed.png` | `94FE36AE8DB5124B323E9F29D6EE77DA0A535728A886DF86512D094E772E3DE8` |
| `28-final-clean.png` | `B60D79F2DAADA71F2BC0E73477AD24C0B2A876464A083553144F14DAC762B10F` |

Final capture timestamp: `2026-11-16 14:35:53` Asia/Bangkok (sidecar Unix
`1794814553.5994482`). TubeKit PID `19852` remains user-owned/open for the next
survey. Retained user R51 PID `22856` also remains open and untouched. No
process was launched or closed in PC-05, no user file was saved/exported, and
all three completed PC-05 scratch lines were removed by verified Undo.

No source/Qt code, build, automated test, prepared/approved artifact or hardware
state changed. This milestone adds native behavior evidence only. Next function
in the authorized order: **PC-06 — Curve segment**.

Fresh [evidence/docs integrity check](../../../debug_output/part-correction-behavior-pc05-20261116/PC05-DOCS-EVIDENCE-VALIDATION.json)
verified 31 PNG hashes/identities, 24 action receipts (23 sent with after-capture,
one refused before input), two source hashes and 30 selected local links with
zero errors. This is structural integrity checking; it does not measure
geometry or replace visual inspection.
