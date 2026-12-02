# PC-09 — Currently displayed / All across three placements

Updated: 2026-11-17, Asia/Bangkok. E1 behavior survey; PC-09 remains PARTIAL.

## Question and bounded result

With three placements from the same source in one displayed nest, all result
checkboxes OFF and no contour selected, does **Currently displayed / All only**
process all six qualifying holes?

**OBSERVED:** yes in this fixture. Each of the six holes gains three internal
dividers. One Undo restores all six whole outlines. Serial number and Path
starting are OFF for the before/Split/Undo comparison, so these are geometry
changes rather than label renumbering or extra start markers.

This closes the proposed three-placement Current/All control. It does not
establish exact vectors, internal topology/IDs, sharing, process-field remap,
general eligibility, CAM output or disk persistence.

## Sources and controlled setup

- Manual: [TubeKit.pdf](../../raytools/TubeKit.pdf), physical/printed57–58,
  section6; text and full PNGs reopened in this continuation. SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  **MANUAL:** split long surface holes into C-type common-edge cutting portions;
  select application scope, segmentation type/length/tolerance; prior process
  may be lost. Manual does not specify placement enumeration or propagation.
- User-owned `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID19852, main HWND134390,
  title `EmpowerTubekit`, visible/nonminimized, rect[6,0,1370,726], PNG1364×726.
  Installed build/edition match, client mapping and DPI parity not rechecked.
- Interrupted intake01–04 was already in Open with the fixture path filled.
  Fresh05 confirmed this state; no duplicate import. Selected Tube extension Z
  at06, then imported once at07;08 shows completed thumbnail/recognized
  rectangular80×80/R0/t2/L200.
- Fixture: `debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-equal-ratio-135-145-20261117.step`,
  SHA256 `F809252C302C4FCEB79AC2A1474BA416405C1EEA8D5DEF966197D19ECBC56868`.
  Nominal10 mm-wide H135/H145 pair.
- Quantity1→3, checked scratch source. Auto nest **Part only**, stock6000,
  count999, interval2, tail0; utilization/free/disable rotations and C-edge
  options OFF. One unlocked scratch result: Count1/Part number3/L604 X1,
  remnant5396. All result checkbox states remain OFF; active-row highlight
  is independent from the checkbox.
- View-menu Top view logs `Bottom view`. P1/P2/P3 designate upper/middle/lower
  positions in15; P3 pair is reversed by Auto placement. No controlled pose
  matrix or transform policy was measured.
- Form23: **Currently displayed=all ON; Part list OFF; Nest list OFF**;
  equal parts40 mm/tolerance0.01 mm. No contour selected. The source checkbox
  stays checked, but Part-list scope is OFF.
- Raw [run](../../../debug_output/pc09-current-all-boundary-20261117/).

## Inspected evidence

| Stage | Evidence | OBSERVED |
|---|---|---|
| Resume/import | [05](../../../debug_output/pc09-current-all-boundary-20261117/05-resume-open.png), [06](../../../debug_output/pc09-current-all-boundary-20261117/06-axis-z.png), [08](../../../debug_output/pc09-current-all-boundary-20261117/08-import-ready.png) | Path already filled; Z selected; one recognized source imported |
| Quantity/nest | [10](../../../debug_output/pc09-current-all-boundary-20261117/10-quantity-three.png), [11](../../../debug_output/pc09-current-all-boundary-20261117/11-source-checked.png), [12](../../../debug_output/pc09-current-all-boundary-20261117/12-nest-form-recovered.png), [13](../../../debug_output/pc09-current-all-boundary-20261117/13-three-placement-nest.png) | Committed3/3; Part only; three placements in one unlocked result; checks OFF |
| Geometry baseline | [15](../../../debug_output/pc09-current-all-boundary-20261117/15-six-whole-holes.png), [19](../../../debug_output/pc09-current-all-boundary-20261117/19-before-geometry-only.png) | All six holes whole;19 hides serial labels and start markers |
| Form/Confirm | [23](../../../debug_output/pc09-current-all-boundary-20261117/23-current-all-only.png), [24](../../../debug_output/pc09-current-all-boundary-20261117/24-all-six-split.png) | Current/All only40/0.01; every hole gains three dividers; Split log without Cancel |
| Single Undo | [25](../../../debug_output/pc09-current-all-boundary-20261117/25-one-undo-six-whole.png) | One Undo Split restores all six whole outlines under the same display options |
| Comparison | [33](../../../debug_output/pc09-current-all-boundary-20261117/33-derived-six-hole-comparison.png) | Enlarged crops of19/24/25 confirm each placement pair before/Split/Undo |
| Restore | [29](../../../debug_output/pc09-current-all-boundary-20261117/29-labels-restored.png), [30](../../../debug_output/pc09-current-all-boundary-20261117/30-undo-nest.png), [31](../../../debug_output/pc09-current-all-boundary-20261117/31-undo-import.png), [32](../../../debug_output/pc09-current-all-boundary-20261117/32-final.png) | Both display options restored; scratch Auto nest/import undone; original Circle result restored |

Derived33 uses19/24/25, boxes(794,180,849,291), (794,320,849,432),
(794,444,849,555), each resized165×333 with nearest-neighbor. This is an
inspection aid, not a new app execution or metric/vector measurement.

**INFERRED (bounded):** Current/All enumerates qualifying holes across the
placements of the displayed nest regardless of result-row checks. Compare
[Current/Selected](PC-09-split-long-hole-placement-current-selected-20261117.md)
(one selected hole only) and
[Nest/Selected](PC-09-split-long-hole-multiplacement-20261117.md)
(all six holes of the checked result). No internal copy/ownership model is proven.

## Transport and recovery

- Native capture timed out on initial capture, fresh inventory/activation retry,
  and one reset/reinitialize/fresh inventory attempt: **native UNVERIFIED**.
  Native inventory and AX reads work. Authorized exact-app foreground Pillow
  helper provides the inspected app images; no security/provider changes.
- AX quantity `set_value` once on the observed inner editor timed out:
  **UNKNOWN_NO_REPLAY**. Fresh10 shows3/3 and11 commits it;13 proves three
  placements. No repeated quantity edit.
- Auto nest button input was sent, but the requested after-title `Auto nest`
  was wrong. The receipt records failure after input. Fresh list identified
  actual `Auto nesting para`;12 captures it without repeating the click.
- 32 app PNG/sidecars and one derived PNG inspected, including intake01–04
  reopened at closeout.27 guarded receipts:26 immediate after-images and one
  sent-input after-title capture failure recovered at12. Counts/hashes/links:
  [DOC-QA](../../../debug_output/pc09-current-all-boundary-20261117/DOC-QA-r01.json).

## Final boundary

Undo25 Split; display options restored27/29; Undo30 Auto nest and31 import.
Final32 at22:49:47 Asia/Bangkok: original Circle D100 L302/X1, three original
results, second active, first locked, result checks OFF, scratch source/nest
absent, no modal. **No app input after31. Cleanup is done; next Undo is older
Contour vector edit: do not Undo further.** Final32 SHA256
`A8607A0C1BBC2A53F88C8BD6C8E19F4E8937D8CA0CC3613C4D5B4CD5FD2E9BE9`.

Last submitted form Current/All only40/0.01; entry Current/Selected only40/0.01.
Future form state/disk persistence not checked. No Save/Export, production
source/build/test/new LaserTubeCam QA, Qt capability upgrade, approval or
prepared-snapshot change. Long-hole producer remains unavailable.
TubeKit19852 and untouched user-owned R51 PID22856 retained open for the
ongoing survey. No GUI launch/close or new process created by this run.

## Remaining behavior questions

This bounded control is recorded; PC-09 overall remains PARTIAL. Combined or
hidden scopes, controlled transforms, other Lock contexts, geometry/general
numeric policy, internal process/provenance/CAM and Save/Open remain OPEN.
Next proposed bounded scope test: overlapping Current/All + Nest/Selected
against the same checked scratch nest, comparing with this single-scope result
and one Undo. This has not started; algorithm/OCCT/producer/TDD stays deferred.
