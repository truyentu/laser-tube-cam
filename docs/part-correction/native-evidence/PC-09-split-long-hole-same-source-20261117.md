# PC-09 — Split long hole — same source part in two nests

Date:2026-11-17, Asia/Bangkok. Track: PC-R01-E1 native behavior survey.
Requested bounded propagation check complete; PC-09 remains `E1_NATIVE_PARTIAL`.
No algorithm or producer contract is selected.

## Sources and controlled preparation

- **MANUAL:** [TubeKit.pdf](../../raytools/TubeKit.pdf), physical/printed57–58,
  section6. Text and both full PNGs reopened. PDF SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  The manual shows scopes but does not define shared-source propagation.
- Native: user `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID19852/main134390,
  `EmpowerTubekit`, visible/non-minimized rectangle `[6,0,1370,726]`,1364×726
  image. Installed build/client rectangle/DPI not independently remeasured.
- Exactly **one** scratch import of
  `debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-equal-ratio-135-145-20261117.step`,
  Tube extension Z, recognized80×80/R0/t2/L200. STEP SHA256
  `F809252C302C4FCEB79AC2A1474BA416405C1EEA8D5DEF966197D19ECBC56868`.
- Source initially total1. Check only that source, Auto nest Part only,
  stock6000/interval2/tail0 → **N1**, result row2 after the original locked
  Circle result. Temporarily lock N1. Increase **the same source row** total1→2;
  remainder becomes1. Auto nest Part only again → **N2**, result row3.
  Unlock N1 before Split. Both test results contain one placement and are
  unlocked. No second import/source duplication. Frame32 shows one source0/2.
- Both result names are identical. Identity follows creation sequence, stable
  rows and active/check states, not title alone. Internal IDs were not read.

## OBSERVED result

All42 run PNGs were opened. The menu item labeled Top view produced log
`Bottom view`; filenames21/24 are action labels, not frame-transform evidence.

| Context / action | Visible outcome | Evidence |
|---|---|---|
| N1 before | Two whole holes, starts2/3/end4; row2 active | [21](../../../debug_output/pc09-same-source-20261117/21-n1-top-before.png) |
| N2 before | Same whole holes; only row3 checked and active | [24](../../../debug_output/pc09-same-source-20261117/24-n2-before.png) |
| Split parameters | **Nest list/Selected only**; Current/Part off; Equal40/tol0.01 mm | [28](../../../debug_output/pc09-same-source-20261117/28-nest-selected-set.png) |
| Target N2 after | Both holes segmented; starts2–5/6–9/end10 | [29](../../../debug_output/pc09-same-source-20261117/29-n2-split.png) |
| Other nest N1 after | Activate row2: whole holes, starts2/3/end4 | [30](../../../debug_output/pc09-same-source-20261117/30-activate-n1-after.png) |
| Source after | Actual filename header, no Nest suffix/stock tail; both holes whole | [34](../../../debug_output/pc09-same-source-20261117/34-open-source.png), [36](../../../debug_output/pc09-same-source-20261117/36-source-whole.png) |
| Revisit N2 | Split remains after inspecting N1 and source | [37](../../../debug_output/pc09-same-source-20261117/37-n2-revisit.png) |
| One Undo | Log Undo: Split long rectangular holes; N2 whole again | [38](../../../debug_output/pc09-same-source-20261117/38-undo-split.png) |

**OBSERVED:** this Nest/Selected Split changes only checked N2. It does **not
visibly propagate** to the library source or N1 using that same source. The
source checkbox stays checked but Part scope is off. Context switching retains
N2's change; one Undo removes it.

**INFERRED:** the edited processing-path representation is isolated at the
target nest/placement boundary for this command. This does not prove deep
copy, copy-on-write, pointer identity or a particular internal data model.

**OPEN:** reverse source→existing nests, several instances in one nest,
transformed placements, combined scopes/deduplication, locked/hidden eligible
targets, internal process/layer/provenance mapping, CAM/cache invalidation and
Save/Open. Earlier geometry/numeric gaps remain. Do not generalize this case.

## Transport, attempts and evidence integrity

[Raw run](../../../debug_output/pc09-same-source-20261117/):42 PNGs/42 sidecars,
all42 opened;39 guarded fallback receipts, each with an after-image. Native
capture timed out initially, after one fresh inventory/activate retry, and
after one reset/fresh-inventory retry: native screenshot **UNVERIFIED**.
Authorized exact-app foreground Pillow/GDI worked. Other DPI/monitor,
minimized/occluded capture behavior is unvalidated.

One native AX `set_value` on the observed quantity editor, value2, timed out.
No replay. Fresh fallback16 shows remainder1/total2;32 shows0/2 after N2.
This is an applied value with failed native acknowledgement, not AX success.
Thumbnail double-click33 selected the row but retained the Nest header;
only34/36 prove source activation. Name-cell double click did not change text.
[DOC-QA](../../../debug_output/pc09-same-source-20261117/DOC-QA-r01.json) records
hashes/receipt links and an explicit image-review list separately. Guards and
hash checks do not substitute for visual inspection or behavior evidence.

## Cleanup and final state

Undo38 Split;39 Auto nest N2;40 Auto nest N1;41 single scratch import,
including temporary total2. N1's temporary lock was removed at19. Final42
restores original Circle D100 Result L302/X1,3 original rows, second active,
first locked, result checks off, scratch absent, no modal. Log/history/focus
are not identical to entry. Next Undo is older Contour vector edit:
**do not Undo further or replay cleanup**.

Final [42-final-restored.png](../../../debug_output/pc09-same-source-20261117/42-final-restored.png),
2026-11-17 18:45:40 Asia/Bangkok. SHA256
`B47F71A5C07601459E90D70ADEDC56920D53E461DD52AAC8DD0C4151BC403715`.
No input after41;42 capture-only. Last Split form Nest/Selected only,40/0.01;
entry Nest/All only. Future form/disk persistence untested. No Save/Export.
TubeKit19852 and untouched LaserTubeCam R51 PID22856 remain user-owned/open
for ongoing survey; no GUI process created or closed.

No production source/build/test/LaserTubeCam runtime QA, Qt capability,
registry/approved/prepared change. E1 active; algorithm/OCCT/producer/TDD deferred.
Recommended next bounded slice: checked **locked eligible nest** versus unlocked
control, to determine whether Split respects Nest Lock. Not started here.
