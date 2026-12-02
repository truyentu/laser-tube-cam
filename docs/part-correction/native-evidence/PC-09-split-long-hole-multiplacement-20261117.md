# PC-09 — Same source, three placements in one nest

Updated:2026-11-17, Asia/Bangkok. E1 behavior survey; PC-09 remains PARTIAL.

## Question and bounded result

Does Nest list / Selected Split affect every placement of one source in the
checked nest, and can one Undo restore all of them?

**OBSERVED: all three placements change, and one Undo restores all three.**
Each placement starts with two whole holes. A single Nest/Selected-only
Equal40/tol0.01 Confirm adds dividers/expanded starts to both holes of each
placement. One Undo removes the visible segmentation from all six holes.
The visible segmentation pattern is similar across placements; exact geometry,
topology, internal sharing and failure atomicity are not established.

## Sources and setup

- Manual: [TubeKit.pdf](../../raytools/TubeKit.pdf), SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  Physical/printed57–58 section6, text/full PNGs reopened. MANUAL describes
  segmentation/C-common-edge, length/tolerance, scopes and process-loss warning.
  It does not explicitly define same-source placement enumeration.
- User-owned `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID19852/main HWND134390,
  `EmpowerTubekit`, visible/nonminimized, rect[6,0,1370,726], PNG1364×726.
  Fresh native inventory and exact-app fallback identity checks. Build/edition
  match not rechecked; LaserTubeCam R51 PID22856 untouched.
- Same fixture imported **once**, Tube extension **Z**:
  `debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-equal-ratio-135-145-20261117.step`,
  SHA256 `F809252C302C4FCEB79AC2A1474BA416405C1EEA8D5DEF966197D19ECBC56868`.
  Recognized rectangular80×80/R0/t2/L200, nominal10 mm-wide H135/H145.
- Source quantity1→3 before Auto nest. **Part only**, stock6000, count999,
  interval2, tail0; Utilization prior, Free rotate, Disable Z rotate,
  Disable Y rotate and both C-edge checkboxes OFF.
- Actual result: **Count1 / Part number3 / L604 X1**, stock6000, remnant5396.
  One unlocked scratch result, only that result checked. P1/P2/P3 refer to
  upper/middle/lower screen positions in the fixed inspection view.
- Auto placement leaves P3's slot pair reversed relative to P1/P2 in that view.
  Pose matrices were not read; this is not a controlled Y/Z rotation test.
- Final Split form: **Nest list / Selected only**; Currently displayed OFF,
  Part list OFF; equal parts **40 mm**, tolerance **0.01 mm**. Source library
  checkbox stays checked but its Part scope is off. No contour selected.
- Raw [run](../../../debug_output/pc09-multiplacement-20261117/).
  View menu Top view logs `Bottom view`; no frame transform inferred.

## Evidence

| Stage | Evidence | OBSERVED |
|---|---|---|
| Recognized source / quantity | [06](../../../debug_output/pc09-multiplacement-20261117/06-import.png), [08](../../../debug_output/pc09-multiplacement-20261117/08-quantity-after.png), [09](../../../debug_output/pc09-multiplacement-20261117/09-source-checked.png) | Source accepted; total3, then committed3/3 |
| Auto form / actual nest | [10](../../../debug_output/pc09-multiplacement-20261117/10-nest-form.png), [11](../../../debug_output/pc09-multiplacement-20261117/11-three-placement-nest.png) | Part only; one result with three placements, L604 |
| Before Split | [13](../../../debug_output/pc09-multiplacement-20261117/13-nest-before.png), [14](../../../debug_output/pc09-multiplacement-20261117/14-nest-checked.png) | Two whole holes in P1/P2/P3; only scratch result checked; Lock off |
| Submitted form | [20](../../../debug_output/pc09-multiplacement-20261117/20-nest-selected-form.png) | Nest/Selected only40/0.01; other scopes off |
| After one Confirm | [21](../../../debug_output/pc09-multiplacement-20261117/21-split-three-placements.png), [22](../../../debug_output/pc09-multiplacement-20261117/22-pre-undo.png) | All six holes show segmentation/expanded starts; terminal labels10/20/30 versus4/8/12 before; log `Command: Split long rectangular holes` |
| Enlarged comparison | [21a](../../../debug_output/pc09-multiplacement-20261117/21a-derived-placement-comparison.png) | Before/after crops for each of three placements; derived from14/21, not another app execution |
| One Undo | [23](../../../debug_output/pc09-multiplacement-20261117/23-undo-all-placement-splits.png) | All six holes whole again, original label pattern restored; log `Undo: Split long rectangular holes`; nest still Count1/Part number3 |

Derived21a uses source boxes(790,155,876,296), (790,296,876,438),
(790,438,876,580), nearest-neighbor enlargement to258×426 each. Labels overlap
at the native scale. Similar visible patterns do not prove exact vector
equality, complete independent-fragment counts, metadata or internal IDs.

**INFERRED:** Nest/Selected enumerates eligible holes across placements of the
checked result, rather than limiting the operation to one visible placement.
One command's Undo groups these visible changes in the tested success case;
partial-error rollback/internal atomicity remains OPEN.

## Transport and recovery

26 app PNG/sidecars plus one derived comparison were opened.22 guarded
fallback receipts all have immediate after-images; no fallback refusal.
Native screenshots remain **UNVERIFIED** after bounded recovery earlier in
the session; native inventory works. Authorized exact-app foreground Pillow
capture/input guards used. Client/DPI parity, minimized/occluded/other monitors
unverified.

One fresh AX quantity edit07→08 timed out with `wait for accessibility set
value: timed out waiting on channel`; action receipt records
**UNKNOWN_NO_REPLAY**. Fresh08 shows3/3,09 commits it and11 proves three actual
placements. Native inventory refreshed after the timeout. No repeated edit.
Manual and fixture hashes, image/receipt hashes and doc links are recorded in
[DOC-QA](../../../debug_output/pc09-multiplacement-20261117/DOC-QA-r01.json).

## Cleanup and final application

Undo23 Split,24 Auto nest,25 single import; cleanup already done, **do not
repeat it**. Next Undo at25 is older `Contour vector edit`: do not Undo further.
Capture-only [26](../../../debug_output/pc09-multiplacement-20261117/26-final-clean.png)
at **21:07:48 Asia/Bangkok** restores original Circle D100 L302/X1, three
original results, second active, first locked, checks off, scratch absent,
no modal. SHA256
`4FBA0A7D65CD5E650FC4483EC78939CCD802D7476884669A7B2BFC2B6E8C34E8`.
**No input after25**; later work capture/inventory/docs only. Log/library focus/
Undo–Redo history changed; internal history restoration not claimed.

Last submitted form Nest/Selected only40/0.01; entry Part/Selected only40/0.01.
No Save/Export/future form/disk-persistence claim. TubeKit19852 and untouched
R51 PID22856 remain user-owned/open for continuing survey; no GUI launch/close.
No production source/build/test/new LaserTubeCam QA, Qt capability upgrade,
registry approval or approved/prepared-byte change. Long-hole producer unavailable.

## Remaining scope

This three-placement Nest/Selected slice is recorded; **PC-09 PARTIAL**.
Next recommended bounded E1: select one hole on one placement and use
Currently displayed / Selected; check the other hole and other placements.
Not started. Controlled transforms, combined/hidden scopes, other Lock contexts,
complete geometry/general numeric policy, internal process/provenance/CAM/
persistence and error atomicity OPEN. Algorithm/OCCT/producer/TDD deferred.
