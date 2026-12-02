# PC-10-G01 — Replace as line: length / centerline

2026-11-18, Asia/Bangkok. **MEASURED_NATIVE / RECORDED_BOUNDED**.
User-authorized native behavior survey; no implementation or algorithm selected.
[Behavior card](../behavior-survey/PC-10-replace-as-line.md) ·
[fixture](../fixtures/PC-10-narrow-hole-fixture.md) ·
[original finite protocol](../behavior-survey/E1-REMAINING-GAPS-POST-PC11-20261118.md).

## Result and scope

**OBSERVED, at TubeKit's displayed numeric precision:** the selected rectangular
hole measures **10 × 0.20 mm** before conversion. One Replace as line submission
at **Maximum width = 0.201 mm** produces an open line whose measured endpoints
are **(280,120) and (280,130) mm** in native 2D coordinates. Its measured length
is **10 mm**. The line lies halfway between the original long sides at X279.9
and X280.1; each endpoint coincides with the midpoint of an original short edge.
One Undo restores the closed rectangle and all four measured corner coordinates.

This answers G01 on this imported, axis-aligned fixture. It does not establish a
universal centerline rule, kernel-level equality, cutting direction, classifier
tolerance or behavior for rotated/rounded/cross-face inputs. No pixel-derived
dimensions or source nominal length were used to answer the geometry question.

## Source, fixture and measurement method

- Manual: [physical/printed page58 text](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-058.txt)
  and [full PNG](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-058.png)
  reopened in this run. §7 describes narrow rectangular hole → single line and
  Maximum width; it does not specify exact length/endpoints/centerline.
  Original [TubeKit.pdf](../../raytools/TubeKit.pdf) SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
- Fresh original [pc10-narrow-wide.step](../../../debug_output/tubekit-b02/fixtures/pc10-narrow-wide.step),
  SHA256 `AB7D4B02D44840E47D48FE0B80AFF9ABCC804FC1E181C1E1ECFB9BFCED18F1E8`.
  Add from file Auto previews Flat steel; **tube extension X** recognizes
  **Rectangular80×80/R0/t2/L200 mm**. Accepted fresh scratch copy, not a retained
  converted copy. H-wide alone selected; unselected H-narrow is a visual control.
  Library and result checks OFF; no result rows.
- Native **2D editing → Measure** provides coordinates, Length and X/Y direction
  deltas. The STEP longitudinal +X is not the native 2D X axis: here the hole's
  long dimension is along native 2D Y. Readback is in mm; internal precision and
  general frame mapping remain OPEN.
- Snap protocol refinement: Automatic adsorption setting was inspected, then
  Cancelled without edits. Object snap ON, capture distance8, endpoint/midpoint/
  node/intersection checked, nearest unchecked. Original and restored vertices
  show **node** tooltips; the new open-line start shows **endpoint**. The second
  endpoint pick completes Measure and removes the transient tooltip; the log
  records its coordinate. This is native object-snap vertex/endpoint readback,
  **not Endpoint-only mode**. No mid-edge or raster-length estimate substitutes
  for the four original corners.

## Numeric evidence

| State | Native snapped pair, mm | Length, mm | ΔX / ΔY, mm | Evidence |
|---|---|---:|---|---|
| Before, near width A→B | (280.1,120) → (279.9,120) | 0.2 | −0.2 / 0 | [15](../../../debug_output/pc10-g01-geometry-20261118/15-corner-a.png), [16](../../../debug_output/pc10-g01-geometry-20261118/16-corner-b-width.png) |
| Before, long side B→C | (279.9,120) → (279.9,130) | 10 | 0 / 10 | [18](../../../debug_output/pc10-g01-geometry-20261118/18-corner-b-again.png), [19](../../../debug_output/pc10-g01-geometry-20261118/19-corner-c-long-side.png) |
| Before, far width C→D | (279.9,130) → (280.1,130) | 0.2 | 0.2 / 0 | [21](../../../debug_output/pc10-g01-geometry-20261118/21-corner-c-again.png), [22](../../../debug_output/pc10-g01-geometry-20261118/22-corner-d-far-width.png) |
| Before, reference | (0,0) → (320,200) | 377.3592 | 320 / 200 | [30](../../../debug_output/pc10-g01-geometry-20261118/30-reference-start.png), [31](../../../debug_output/pc10-g01-geometry-20261118/31-before-reference.png) |
| After, actual line | (280,120) → (280,130) | 10 | 0 / 10 | [39 endpoint](../../../debug_output/pc10-g01-geometry-20261118/39-output-start.png), [42 length](../../../debug_output/pc10-g01-geometry-20261118/42-output-length.png) |
| After, same reference | (0,0) → (320,200) | 377.3592 | 320 / 200 | [44](../../../debug_output/pc10-g01-geometry-20261118/44-after-reference-start.png), [45](../../../debug_output/pc10-g01-geometry-20261118/45-after-reference.png) |
| Undo, near A→B | (280.1,120) → (279.9,120) | 0.2 | −0.2 / 0 | [54](../../../debug_output/pc10-g01-geometry-20261118/54-undo-corner-a.png), [55](../../../debug_output/pc10-g01-geometry-20261118/55-undo-near-width.png) |
| Undo, far C→D | (279.9,130) → (280.1,130) | 0.2 | 0.2 / 0 | [57](../../../debug_output/pc10-g01-geometry-20261118/57-undo-corner-c.png), [58](../../../debug_output/pc10-g01-geometry-20261118/58-undo-far-width.png) |

Full authoritative log text: [before AX31](../../../debug_output/pc10-g01-geometry-20261118/31-before-all-measurements-ax.json),
[after AX45](../../../debug_output/pc10-g01-geometry-20261118/45-after-all-measurements-ax.json),
[Undo AX58](../../../debug_output/pc10-g01-geometry-20261118/58-undo-measurements-ax.json).
The unchanged reference supports comparison in the same displayed frame.
Arithmetic from these native readbacks: (279.9+280.1)/2 =280, each offset0.1;
the Y extent remains120…130. Endpoint order in this measurement is the operator's
pick order; it does not prove stored cut direction.

## Single conversion, Undo and cleanup

1. [Selected H-wide33](../../../debug_output/pc10-g01-geometry-20261118/33-wide-selected.png)
   is dotted; H-narrow remains solid/unselected. [Dialog35](../../../debug_output/pc10-g01-geometry-20261118/35-replace-dialog.png)
   already remembers0.201 mm; no parameter edit was needed.
2. **Confirm exactly once** → [result36](../../../debug_output/pc10-g01-geometry-20261118/36-replace-once.png),
   log **(11/18 16:54:25) Command: Replace as line**, no trailing Cancel/warning.
   Marker3 and the open line are visible; unselected control has no visible change.
   Native2D37/39/42 measures the actual output.
3. Close measurement-only2D via title X; no Save/Complete geometry. **One Undo**
   → [47](../../../debug_output/pc10-g01-geometry-20261118/47-undo-replace.png),
   **(11/18 16:57:26) Undo: Replace as line**. Reopen2D, inspect closed rectangle
   [52](../../../debug_output/pc10-g01-geometry-20261118/52-undo-zoom.png), then
   recover A/B/C/D numerically as above. No byte/topology restoration claim.
4. Close measurement-only2D, then Undo **only the identified new scratch import**
   → [60](../../../debug_output/pc10-g01-geometry-20261118/60-undo-fresh-import.png),
   **(11/18 17:00:52) Undo: Add from file**. The two older R0/R5 Parts remain.
   [Cleanup AX](../../../debug_output/pc10-g01-geometry-20261118/60-cleanup-ax.json)
   names next Undo **Add standard part**: do not Undo further.

No second conversion, Redo, Save/Export, source edit, build/test, LaserTubeCam QA
or hardware operation. Settings unchanged; wizard not opened.

## Transport, recovery and evidence integrity

User TubeKit `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID22932, main528096.
Native screenshot route remains **UNVERIFIED** from bounded earlier recovery;
not retried here. Fresh native AX/list and native scroll worked. Existing
app-scoped guarded fallback input/capture used current observations, one action
then fresh capture/view. No helper/security changes.

- **60 new raw native-app PNGs**, each opened, plus manual58 text/full PNG.
  Sidecar `model_visual_inspection: NOT_RECORDED` is helper metadata; this report
  records the model's actual viewing separately. PNG hashes/identity/dimensions,
  receipts, source hashes, links and protected bytes checked in [DOC-QA](../../../debug_output/pc10-g01-geometry-20261118/DOC-QA.json).
- 46 fallback receipts:44 include after-images; two recovery cases below.
  12 native scroll calls change zoom only, each freshly observed/captured/viewed.
- After Adsorption click08, capture guessed title `Adsorption setting` failed:
  receipt says **SENT_NOT_YET_VERIFIED**. Fresh inventory found actual
  **Automatic adsorption setting**; [recovery09](../../../debug_output/pc10-g01-geometry-20261118/09-snap-settings-recovered.png)
  inspected it, then Cancel10. No replay of the opening click.
- Second line-end attempt from39 was **refused before input** by foreground/
  hit-test guard; same-app measurement tooltip covered the attempted point.
  Fresh observe/capture41, then one adjacent unobstructed pick snapped the
  endpoint in42. No image40; no replay of the old point or Replace command.

## Final observed app boundary

[Final61 PNG](../../../debug_output/pc10-g01-geometry-20261118/61-final.png) +
[sidecar](../../../debug_output/pc10-g01-geometry-20261118/61-final.png.json),
**18-Nov17:01:16.728+07:00**, SHA256
`993C153165852DD8702AE8F7C767A93292E87C220EC02EA49B52850B1BB82D42`.
Bounds[2,42,1366,768], PNG1364×726, Pillow.ImageGrab.screen.
R5 current, end labels1/2, no dotted selection; two older unsaved R0/R5 Parts,
all checks OFF, no results/modal/menu/2D/pending mode. No input after cleanup60;
61 is read-only confirmation. [Window inventory](../../../debug_output/pc10-g01-geometry-20261118/60-window-inventory.json)
has main only. [Process inventory](../../../debug_output/pc10-g01-geometry-20261118/61-process-inventory.json)
retains user TubeKit22932 and untouched LaserTubeCam R51 PID22856. No agent-created
GUI process, launch or app close; user apps kept for ongoing survey and unsaved work.
Read-only [post-documentation inventory62](../../../debug_output/pc10-g01-geometry-20261118/62-docs-final-process-inventory.json)
again confirms these same two app processes; no further app input/capture.

Maximum width0.201 retained unchanged; adsorption settings unchanged. Wizard
80/80/R5/L200/t2/bothZ0 is inherited, not reopened/remeasured in this run.
Fresh runtime/inventory/capture/view required before any future app input.

## Remaining and proposed next

G01 length/centerline/visible four-corner Undo slice **RECORDED_BOUNDED**.
General orientation/shape/tolerance, metadata/provenance/layers/process/CAM,
internal topology, Redo and disk persistence remain OPEN. Qt-G07/producers and
Part correction `NOT_REVIEWED` approval status unchanged.

Next **PROPOSED only**: prepare a finite PC-12 unchecked-All protocol with two
qualified eligible collisions/positive controls. No further native task started;
no automatic algorithm/OCCT/TDD/code phase.
