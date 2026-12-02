# PC-09 — Currently displayed / Selected on one placement

Updated: 2026-11-17, Asia/Bangkok. E1 behavior survey; PC-09 remains PARTIAL.

## Question and bounded result

Select one hole of one of three placements from the same source, then run
**Currently displayed / Selected only**. Does Split propagate to the other copies?

**OBSERVED:** only the selected left H135 of the upper placement P1 gains
three internal dividers. Its companion H145 and both holes of P2/P3 remain
visibly whole. Serial labels on later contours/placements are renumbered;
that display change is not evidence that those holes were split.
One Undo restores P1's whole hole. No claim about internal IDs, sharing,
metadata equality, exact vectors, machine output or disk persistence.

## Sources and setup

- Manual: [TubeKit.pdf](../../raytools/TubeKit.pdf), physical/printed57–58,
  section6, text and full PNGs reopened in this continuation. SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  **MANUAL:** split long tube-surface holes with C-type common-edge paths;
  select application scope, segmentation type/length/tolerance; previous
  process may be lost. It does not define same-source placement propagation.
- User-owned `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID19852, main HWND134390,
  title `EmpowerTubekit`, visible/nonminimized, rect[6,0,1370,726], PNG1364×726.
  Build/edition match, client mapping and DPI parity were not rechecked.
- One import of
  `debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-equal-ratio-135-145-20261117.step`,
  SHA256 `F809252C302C4FCEB79AC2A1474BA416405C1EEA8D5DEF966197D19ECBC56868`.
  Tube extension Z; recognized rectangular80×80/R0/t2/L200; nominal10 mm-wide
  H135/H145. Imported once in the interrupted first stage; resume08 confirmed
  the quantity editor still1, no scratch nest yet. No duplicate import.
- Quantity set once to3; checked scratch source; Auto nest **Part only**,
  stock6000/count999/interval2/tail0, utilization/free rotation/disable rotations
  and C-edge boxes OFF. Result **Count1 / Part number3 / L604 X1**, remnant5396,
  unlocked. All result-row checks OFF throughout this Current-scope test.
- P1/P2/P3 mean upper/middle/lower screen positions in inspection view15.
  P3 slot orientation is reversed by Auto placement; no controlled transform
  or pose matrix is established. View-menu Top view logs `Bottom view`.
- Selected only P1 left H135; dotted contour visible in16. Submitted form22:
  **Currently displayed=Selected ON; Part list OFF; Nest list OFF**;
  equal parts40 mm, tolerance0.01 mm. Source checkbox remains checked but its
  Part scope is OFF; checked source does not establish participation here.
- Raw [run](../../../debug_output/pc09-placement-current-selected-20261117/).

## Evidence and interpretation

| Stage | Evidence | OBSERVED |
|---|---|---|
| Import/resume | [06](../../../debug_output/pc09-placement-current-selected-20261117/06-import.png), [08](../../../debug_output/pc09-placement-current-selected-20261117/08-resume-quantity-editor.png), [10](../../../debug_output/pc09-placement-current-selected-20261117/10-quantity-three.png), [11](../../../debug_output/pc09-placement-current-selected-20261117/11-source-checked.png) | One recognized source; quantity1→3, committed3/3 |
| Nest preparation | [12](../../../debug_output/pc09-placement-current-selected-20261117/12-nest-form-fresh.png), [13](../../../debug_output/pc09-placement-current-selected-20261117/13-three-placement-nest.png), [15](../../../debug_output/pc09-placement-current-selected-20261117/15-nest-before.png) | One unlocked result with three placements; six whole holes; no result checked |
| Selection/form | [16](../../../debug_output/pc09-placement-current-selected-20261117/16-one-hole-selected.png), [22](../../../debug_output/pc09-placement-current-selected-20261117/22-current-selected-only.png) | Only P1 left hole dotted; Current/Selected only40/0.01 |
| Confirm/deselect | [23](../../../debug_output/pc09-placement-current-selected-20261117/23-one-hole-split.png), [24](../../../debug_output/pc09-placement-current-selected-20261117/24-result-deselected.png) | Only chosen hole gains dividers/starts; later labels change; command log shows Split without Cancel |
| Remove label/marker occlusion | [27](../../../debug_output/pc09-placement-current-selected-20261117/27-result-labels-off.png), [29](../../../debug_output/pc09-placement-current-selected-20261117/29-result-geometry-only.png) | Serial number OFF, then Path starting OFF: three dividers visible only on P1 left; the other five holes whole |
| One Undo | [30](../../../debug_output/pc09-placement-current-selected-20261117/30-undo-split-geometry-only.png), [32](../../../debug_output/pc09-placement-current-selected-20261117/32-fresh-after-occlusion.png), [36](../../../debug_output/pc09-placement-current-selected-20261117/36-labels-restored.png) | One `Undo: Split long rectangular holes`; P1 restored.32 deselected whole hole;36 restores both display options and original labels |
| Enlarged geometry comparison | [39a](../../../debug_output/pc09-placement-current-selected-20261117/39a-derived-geometry-comparison.png) |32 Undo-whole versus29 Split, same display options; P1 changes, companion/P2/P3 retain whole outlines |

Derived39a uses32/29 boxes(790,180,850,296), (790,296,850,438),
(790,438,850,580), nearest-neighbor150×426 panels. The first panel has a
different vertical crop height; it is for within-placement comparison only,
not length comparison across placements. Derived24a uses15/24, boxes
(790,155,876,296), (790,296,876,438), (790,438,876,580),129×426 panels;
labels overlap there, so39a is the clearer geometry evidence. These are image
crops, not new app executions or metric/vector measurements.

**INFERRED (bounded):** Current/Selected follows the selected contour of a
placement in the displayed nest, rather than automatically applying to every
copy of its source. The contrast with [Nest/Selected](PC-09-split-long-hole-multiplacement-20261117.md)
is selection granularity: that prior test processed all six holes in the checked
nest. It does not reveal an internal deep-copy/copy-on-write implementation.

## Transport, recovery and inspected artifacts

- Native capture timed out initially, after fresh inventory/activate retry,
  and after one runtime reset/fresh inventory attempt: **native UNVERIFIED**.
  Native inventory/AX read work; authorized exact-app foreground Pillow fallback
  supplies the inspected images. No security/provider/skill changes.
- One AX `set_value` on the fresh observed quantity editor09, value3, timed out:
  **UNKNOWN_NO_REPLAY**. No repeated edit. Fresh10 shows3/3;11 commits it;
 13 proves actual three placements. [AX receipt](../../../debug_output/pc09-placement-current-selected-20261117/09-quantity-ax-action.json).
- 32 guarded fallback receipts:30 immediate after-images and two sent-input
  after-capture failures. Source11 opened the nest dialog but expected title
  `Auto nest` was wrong; fresh inventory/capture12 identified `Auto nesting para`,
  without replay. Source30 background click sent, then after-capture refused
  occlusion; fresh inventory/activate/capture32 proved deselection, without replay.
  No31 image exists. A helper failure after input does not mean input failed.
- 37 app PNG/sidecars and two derived PNGs all opened in this continuation,
  including reopening the inherited01–07 frames. First stage01–07 and resumed
 08 onward remain in one run; this is one Split success case, not37 scenarios.
- [DOC-QA](../../../debug_output/pc09-placement-current-selected-20261117/DOC-QA-r01.json)
  records hashes, sidecar/receipt/link validation and visual-inspection list.
  Hash/link checks do not prove vector parity or native capture acceptance.

## Cleanup and final state

Undo30 Split, restore Serial number/Path starting at34/36, Undo37 Auto nest,
Undo38 single import. Fresh capture-only [39](../../../debug_output/pc09-placement-current-selected-20261117/39-final-clean.png)
at **21:56:41 Asia/Bangkok**: original Circle D100 L302/X1, three original
results, second active, first locked, checks OFF, scratch absent, no modal.
SHA256 `7FE37C31A79FE851B18E1E32C92AD5D1153E84493443A33D7BD2369188318A1F`.
**No app input after38. Cleanup is already done; do not repeat Undo.**
The next Undo shown by38 is older `Contour vector edit`; do not Undo further.
Log/focus/Undo–Redo history changed; no claim of full internal history restoration.

Last submitted Split form Current/Selected only40/0.01; entry Nest/Selected only
with Current value All,40/0.01. No Save/Export/disk/form-persistence claim.
TubeKit19852 and untouched LaserTubeCam R51 PID22856 remain user-owned/open
for continuing survey. No GUI launch/close, production source/build/test/new
LaserTubeCam QA, Qt capability upgrade or approval/prepared-byte change.
Long-hole producer remains unavailable.

## Remaining work

This one-placement Current/Selected slice is observed; **PC-09 remains PARTIAL**.
Next proposed bounded control: **Currently displayed / All** on a three-placement
nest with result checks OFF; verify whether all six holes participate. Not started.
Controlled transforms, combined/hidden scopes, other Lock contexts, complete
geometry/numeric rules, internal process/provenance/CAM/persistence and error
atomicity remain OPEN. Algorithms/OCCT/producers/TDD remain deferred.
