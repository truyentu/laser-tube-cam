# PC-12 — Auto anti-collision — successful controlled vector correction

Date: 2026-11-17, Asia/Bangkok. Track: E1 behavior survey only.
**Result: a persisted, manually distorted contour vector reports interference;
Auto visibly repairs it; detection then reports `No interference`.** One-step
Undo restores interference and Redo restores the corrected state. This closes
the requested successful-behavior slice, not the full collision survey or a
LaserTubeCam producer acceptance gate.

## Source, target and transport

- Manual: `docs/raytools/TubeKit.pdf`, SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`,
  physical/printed page60, §2.5.3.1. Text and full page PNG were reopened.
  Manual states contour-vector modification, Follow normally1 mm, earlier
  swing near R corners through deviation distance, and current/all groups.
  Exact allowance geometry and solver are not specified.
- Freshly inventoried user TubeKit: `C:/RayToolSoftWare/TubeKit/TubeKit.exe`,
  PID19852, main HWND134390, title `EmpowerTubekit`, bounds `[6,0,1370,726]`,
  image1364×726. Editor image791×652, bounds `[287,38,1078,690]`.
  Native client area/monitor/DPI were not remeasured; installed-build/manual
  edition match remains unknown.
- Native screenshot remains **UNVERIFIED**. One additional editor screenshot
  attempt timed out; the previous bounded recovery had already been exhausted.
  No security/runtime/helper-guard change or repeated capture loop was used.
- Authorized exact-app Pillow/GDI helper supplied the fresh inspected PNGs and
  guarded clicks. CUA supplied fresh AX, one numeric `setValue` and one plain
  node drag. The drag is **not** a guarded fallback drag and uses no modifier.
- Raw run: [part-correction-pc12-success-r01](../../../debug_output/part-correction-pc12-success-r01/).
  [Evidence index](../../../debug_output/part-correction-pc12-success-r01/EVIDENCE-INDEX.json):
  **40 PNGs, all40 opened and rehashed;33 fallback receipts**, comprising30
  captured after-frames and3 sent inputs whose after-capture failed, recovered
  without replay. Two CUA mutations are listed separately in the index.

## Reproducible qualifying fixture

Created an unsaved scratch part through native **Add standard part → Rectangle**:

| Parameter | Displayed value |
|---|---|
| Long side, short side | 90 mm,50 mm |
| Chamfer r | 5 mm |
| Length, thickness | 200 mm,2 mm |
| Left/right end | Z selected,0° |
| Native classification | Rectangular tube Width90 X Height50 X R5 |
| Head | BC.BM03E.1002 |
| Editor Follow / allowance | 1 mm /1 mm during the controlled comparison |
| Auto deviation / scope | 20 mm / Current section group |
| Selection | Near end ordinal1 selected; library rows unchecked |

The new editor initially displayed allowance0 mm; it was explicitly set to1 mm
before detection. This is a generated in-memory fixture, with no STEP or saved
native-file hash. Wizard inputs, fresh header and raw frames03–05 identify it.
Ordinal1 is a UI label, not a proven persistent source ID.

The default rectangular vector reports `No interference` (12). One CUA drag of
the upper-right green vector node from image coordinate `(420,233)` toward
`(380,270)` creates an inward/sloping boundary (13). The resulting node appears
near `(394,264)`; these are raster coordinates, not model millimetres. Detection
rotates the canvas, draws a head envelope and a red span, and reports
`Interference: check contour vector` (15). Confirm commits the edit (16).
Reopening the same selected end retains the distorted vector **and the red
interference result** (19). Cancel closes this readback without restoring default.

## Before → Auto → after → Undo/Redo

All image links below are actual TubeKit captures, not HTML/solver fixtures.

| Stage | Input and directly inspected result | Evidence |
|---|---|---|
| Default | Detection with Follow1/allowance1 → green `No interference` | [12](../../../debug_output/part-correction-pc12-success-r01/12-default-detection-settled.png) |
| Controlled bad vector | Plain node drag makes a sloping/pinched upper-right vector boundary | [13](../../../debug_output/part-correction-pc12-success-r01/13-inward-node.png) |
| Before collision | Detection → red contour span, head envelope, `Interference: check contour vector` | [15](../../../debug_output/part-correction-pc12-success-r01/15-before-collision.png) |
| Persisted before | Confirm, then reopen same end; distorted vector and interference remain | [16](../../../debug_output/part-correction-pc12-success-r01/16-confirm-collision-vector.png), [19](../../../debug_output/part-correction-pc12-success-r01/19-before-reopened-recovered.png) |
| Auto input | BC.BM03E.1002; Follow1,allowance1,deviation20 mm; Current section group | [22](../../../debug_output/part-correction-pc12-success-r01/22-auto-parameters.png) |
| Auto command | One Auto correct; form closes; log `Command: Auto anti-collision` + `Complete` | [23](../../../debug_output/part-correction-pc12-success-r01/23-auto-applied.png) |
| Changed vector | Reopen same end; inward distortion is gone, blue outer vector boundary is regular again | [25](../../../debug_output/part-correction-pc12-success-r01/25-auto-vector-after.png) |
| After detection | Explicitly run Interference detection → green `No interference` | [26](../../../debug_output/part-correction-pc12-success-r01/26-after-detection.png) |
| Undo | Cancel editor; one Undo; log says `Undo: Contour vector edit`; reopen shows displaced node/polyline; detection reports interference again | [29](../../../debug_output/part-correction-pc12-success-r01/29-undo-recovered.png), [32](../../../debug_output/part-correction-pc12-success-r01/32-undo-collision-settled.png), [33](../../../debug_output/part-correction-pc12-success-r01/33-undo-detection.png) |
| Redo | Cancel; one Redo; log says `Redo: Contour vector edit`; reopen shows regular sampled vectors and `No interference` | [35](../../../debug_output/part-correction-pc12-success-r01/35-redo-auto.png), [38](../../../debug_output/part-correction-pc12-success-r01/38-redo-vector-recovered.png) |

No Restore default was clicked anywhere in this run. Between persisted-before19
and after25 the only vector-changing submission was **Auto correct**. The log
alone is not the success proof: visible vector change and fresh detection26
provide that proof. Undo/Redo add bounded reversibility evidence.

**History caveat:** Auto's reversal is labelled `Contour vector edit`, not
`Auto anti-collision`. After Undo the editor shows a sparse straight-segment
representation instead of the earlier dense vector samples; detection still
reports interference. Do not claim byte-identical restoration, an exact sampling
model or a clean OEM command-name contract from this run.

## Complete raw sequence and recovery boundaries

| Frames | One-action sequence / observation |
|---|---|
| 00–05 | Initial Circle Result → Add menu → standard chooser → Rectangle90/50/R5 → length200/t2/Z0° → scratch Part created |
| 06–08 | Select near end → collision menu → manual vector editor |
| 09–12 | AX allowance0→1; native screenshot timeout; fresh inventory/fallback10; detection11 → settled no-interference12 |
| 13–16 | Plain CUA drag → detection14 → settled collision15 → Confirm16 |
| 17→19 | Open menu; one Manual command sent, expected-modal after-capture18 failed; fresh inventory/capture19, no replay |
| 20–23 | Cancel readback → menu → Auto form → one Auto correct |
| 24–27 | Menu → editor corrected vector → explicit detection → Cancel |
| 27→29 | One Undo sent; after-capture28 refused occlusion; fresh inventory/capture29 verifies Undo log; no replay |
| 30–34 | Menu → editor after Undo → settled view → detection interference → Cancel |
| 35→38 | Redo → menu; Manual command sent, after-capture37 found no visible editor yet; fresh inventory/capture38, no replay |
| 39–42 | Cancel → Undo Auto → Undo controlled manual edit → Undo scratch Add; original Result returns |

There are no PNGs18/28/37. Their absence is recorded as failed after-capture,
not silently counted as viewed evidence. Three corresponding input receipts
say `SENT_NOT_YET_VERIFIED`; subsequent fresh frames resolve the outcomes.

## Interpretation and remaining questions

**OBSERVED:** a controlled manual vector distortion on the selected end of an
R5 rectangular Part is persisted in-session, reports interference, is visibly
repaired by Auto with1/1/20 mm/current-group, and then reports no interference.
Undo/Redo reverse that tested result. The stock/header remains90×50/R5/t2/L200;
this is not measured BRep identity or a solid-edit test.

**INFERRED:** Auto recomputes/replaces vector data sufficiently to remove this
local distortion. The corrected appearance resembles the default vector. This
single fixture cannot distinguish a general recomputation from collision-local
optimization or prove how deviation controls early swing.

**OPEN:** a naturally colliding, unedited R-corner fixture; deviation-distance
comparison; exact orientation/clearance/sampling/interpolation; head envelope
and sweep solver; numeric limits and allowance semantics; mixed/selected/all
scope; missing/invalid head; metadata/layer/process/provenance; Result/CAM
invalidation; Save/Open persistence. The native detector's `No interference`
is an app result for this case, not independent solver or hardware validation.

The earlier [no-visible-delta survey](PC-12-auto-anti-collision-20261116.md) and
[allowance50 failure](PC-12-auto-anti-collision-returnpass-20261116.md) remain
historical evidence. Do not replace those observations with this successful case.
No algorithm, OCCT choice, producer contract, TDD or production code was created.

## Cleanup and final app state

After Redo readback, Cancel closed the editor. Exactly three bounded Undo inputs
then reversed Auto, the controlled manual vector edit and **Add standard part**.
Final42 shows the original `Circle D100 Thickness2_Nest_Nest1` Result,
Circle D100/L302/X1, second Result row active, scratch90×50 group absent.
No modal/menu/mode remains; an Undo tooltip is visible in the capture.
Normal-vector display was never toggled in this run and remains off.

Final image [42](../../../debug_output/part-correction-pc12-success-r01/42-cleanup-undo-scratch.png),
SHA256 `4353CDC84C6CC6A7241A083C5BA96275DF3338D02DF13665FCF24FB7A4351FAF`.
No app input followed this image. Read-only inventory reconfirmed TubeKit
PID19852/HWND134390 and untouched user LaserTubeCam R51 PID22856/HWND43519580,
title `laser_asking *`. Both are retained user-owned/open; no GUI process was
launched or closed, and there is no agent QA process to clean up.

Visible scene restoration is established; logs/library focus/Undo-Redo history
changed. Do not Undo again into the user's preceding `Contour vector edit`
history. Follow/allowance were last verified1 mm, deviation20 mm; no final
original-context parameter reopen or disk-persistence claim. No Save/Export,
production source/build/CTest/LaserTubeCam QA, approval or immutable-package
change, controller or hardware operation occurred.

**Next survey slice: PC-01 nonzero nominal-R behavior**, then the remaining
behavior backlog. PC-12 broader parameter/scope cases remain explicit follow-ups;
this successful-behavior milestone does not start the producer phase.
