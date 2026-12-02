# PC-09 — overlapping Current/All and Nest/Selected

Updated: 2026-11-17, Asia/Bangkok. E1 behavior survey; `E1_NATIVE_PARTIAL`.

## Question and bounded result

Does enabling **Currently displayed / all + Nest list / Selected** on the same
checked nest produce an extra visible Split compared with Current/All alone?

**OBSERVED:** no extra visible segmentation or serial labels in this fixture.
Both submissions add three dividers to each of six holes. The three placement
geometry crops are pixel-identical between the control and overlapping scopes;
the label/start-marker crop is also identical. Labels end at10/20/30 in both.
One Undo restores the six whole holes after each submission.

**OPEN:** internal deduplication, number/order of producer invocations,
coincident duplicate geometry, topology/IDs and actual CAM cut repetition.
Raster equality and one Undo cannot prove any of these. This result is limited
to the tested scope pair, checked unlocked nest, fixture and parameters.

## Sources and controlled setup

- Manual: [TubeKit.pdf](../../raytools/TubeKit.pdf), physical/printed57–58,
  section6. Text/full PNGs inspected earlier in this session and reopened at
  closeout. SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  **MANUAL:** select application scope and segmentation parameters; C-type
  common-edge strategy; prior process may be lost. Overlapping-scope deduplication
  is not defined in these pages.
- User-owned `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID19852, main HWND134390,
  `EmpowerTubekit`, visible/nonminimized; main rect[6,0,1370,726], PNG1364×726.
  App build/edition, client mapping and DPI parity not rechecked.
- One import of
  `debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-equal-ratio-135-145-20261117.step`,
  SHA256 `F809252C302C4FCEB79AC2A1474BA416405C1EEA8D5DEF966197D19ECBC56868`.
  Z extension; recognized rectangular80×80/R0/t2/L200; nominal10 mm-wide
  H135/H145 pair. Quantity3/3 committed once.
- Auto nest Part only, stock6000/count999/interval2/tail0; optimization,
  disable-rotation and C-edge boxes OFF. One unlocked scratch result,
  Count1/Part number3/L604 X1, remnant5396. Only this result checked.
- Same displayed nest, no contour selected, Part-list scope OFF in both cases.
  Equal parts40 mm, tolerance0.01 mm. Current/All ON in both; only the
  Nest/Selected checkbox changes from OFF in16 to ON in25.
- Top-view menu choice logs Bottom view; P1/P2/P3 are upper/middle/lower
  displayed placements. P3 hole order is reversed by Auto placement. No
  controlled transform policy is inferred.
- Raw [run](../../../debug_output/pc09-overlap-current-nest-20261117/).

## Inspected evidence

| Stage | Evidence | OBSERVED |
|---|---|---|
| Import/quantity | [06](../../../debug_output/pc09-overlap-current-nest-20261117/06-import.png), [08](../../../debug_output/pc09-overlap-current-nest-20261117/08-quantity-three.png), [09](../../../debug_output/pc09-overlap-current-nest-20261117/09-source-checked.png) | Recognized source; total3 committed; checked source |
| Nest/setup | [10](../../../debug_output/pc09-overlap-current-nest-20261117/10-nest-form.png), [11](../../../debug_output/pc09-overlap-current-nest-20261117/11-three-placement-nest.png), [12](../../../debug_output/pc09-overlap-current-nest-20261117/12-scratch-nest-checked.png), [14](../../../debug_output/pc09-overlap-current-nest-20261117/14-six-whole-holes.png) | Three placements/six whole holes; only scratch nest checked |
| Single-scope control | [16 form](../../../debug_output/pc09-overlap-current-nest-20261117/16-current-all-control-form.png), [17 labels](../../../debug_output/pc09-overlap-current-nest-20261117/17-current-all-control.png), [21 geometry](../../../debug_output/pc09-overlap-current-nest-20261117/21-control-geometry.png) | Current/All only; six holes each gain three dividers; labels end10/20/30 |
| Control Undo | [22](../../../debug_output/pc09-overlap-current-nest-20261117/22-control-undone-whole.png) | One Undo restores six whole holes; labels/start markers OFF |
| Overlap | [25 form](../../../debug_output/pc09-overlap-current-nest-20261117/25-overlap-form.png), [26 geometry](../../../debug_output/pc09-overlap-current-nest-20261117/26-overlap-geometry.png), [30 labels](../../../debug_output/pc09-overlap-current-nest-20261117/30-overlap-labels.png) | Current/All + Nest/Selected; same visible divider/label pattern |
| Overlap Undo | [31](../../../debug_output/pc09-overlap-current-nest-20261117/31-overlap-undone.png) | One Undo restores six whole holes; display options restored |
| Form restore | [33](../../../debug_output/pc09-overlap-current-nest-20261117/33-overlap-form-reopened.png), [34](../../../debug_output/pc09-overlap-current-nest-20261117/34-entry-form-restored.png), [35](../../../debug_output/pc09-overlap-current-nest-20261117/35-form-cancelled.png) | Overlap choices persisted on immediate session reopen; Nest unchecked to restore entry Current/All-only40/0.01, then Cancel |
| Cleanup | [36](../../../debug_output/pc09-overlap-current-nest-20261117/36-undo-nest.png), [37](../../../debug_output/pc09-overlap-current-nest-20261117/37-undo-import.png), [38 final](../../../debug_output/pc09-overlap-current-nest-20261117/38-final.png) | Scratch nest/import removed by Undo; original Circle context restored |
| Derived comparison | [39](../../../debug_output/pc09-overlap-current-nest-20261117/39-derived-control-overlap.png), [crop comparison](../../../debug_output/pc09-overlap-current-nest-20261117/crop-comparison.json) | Before22 / CurrentAll21 / overlap26, all three placement pairs; no extra visible subdivision |

Derived39 uses boxes[794,180,849,291], [794,320,849,432],
[794,444,849,555], resized165×333 with nearest-neighbor. Geometry equality
compares21/26 in these boxes; label/start-marker equality compares17/30 in
[790,180,878,581]. These are raster checks, not vector/topology measurements or
new app executions. **INFERRED:** this case is compatible with processing the
union of the scopes once, but also with other internal implementations that
yield the same image; no algorithm is established.

## Transport and verification

- Native capture remains **UNVERIFIED** after the earlier session's bounded
  initial/retry/reset failures. No native screenshot attempts in this overlap
  run. Inventory/AX were available; authorized exact-app foreground Pillow/Win32
  fallback supplied the inspected images. No security/provider changes.
- One AX quantity set_value on the fresh inner editor timed out:
  **UNKNOWN_NO_REPLAY**. Fresh08 shows3/3,09 commits it and11 proves three
  placements. The quantity edit was not repeated.
- All38 app PNG/sidecars and derived39 were opened.35 guarded fallback receipts,
  each with an immediate after-image; no fallback input/capture failures here.
  [DOC-QA](../../../debug_output/pc09-overlap-current-nest-20261117/DOC-QA-r01.json)
  verifies counts, hashes, crop equality and links. Hash verification is separate
  from visual inspection and does not turn native capture into PASS.

## Final boundary and remaining work

Undo22 control Split; Undo31 overlap Split. Path starting/Serial number restored
ON at28/30. Entry form restored at34, Cancel35; Undo36 Auto nest, Undo37 import.
Final38 at **2026-11-17 23:17:44 Asia/Bangkok**: original Circle D100 L302/X1,
three original results, second active, first locked, checks OFF, scratch absent,
no modal. SHA256
`447185E3B57006D7F913790E9FB72D650B2FBBC67D929E52BCA67F7EB687A160`.
**No app input after37. Cleanup is complete; next Undo is older Contour vector
edit: do not Undo further.** Restored visible context does not imply identical
internal history, library focus or log.

User-owned TubeKit19852 and untouched LaserTubeCam R51 PID22856 retained open
for the ongoing survey. No launch/close/new GUI process, Save/Export, production
source/build/test/new LaserTubeCam QA, Qt capability upgrade, approval or
approved/prepared-byte change. PC-09 remains PARTIAL; long-hole producer
unavailable; algorithm/OCCT/TDD deferred.

This bounded overlap case is recorded. Other combined/hidden scopes, controlled
transforms, other Lock contexts, complete geometry/global frame, numeric range,
internal process/provenance/CAM and Save/Open remain OPEN. Next proposed step:
consolidate the remaining PC-09 behavior gaps before selecting another bounded
survey case; no new native case has started.
