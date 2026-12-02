# PC-09 — Split original source after nesting

Updated: 2026-11-17, Asia/Bangkok. E1 behavior survey only; PC-09 PARTIAL.

## Question and bounded result

Does a Part-list-only Split on the original library part update nests already
created from that same source?

**OBSERVED: no visible propagation in this controlled case.** The source gains
dividers and expanded starts. Opening each of two existing unlocked nests shows
two whole holes. Opening the source again retains Split. One Undo restores its
whole holes. This is visible session behavior, not an internal copy-policy or
saved-state contract.

## Sources and controlled setup

- Manual: [TubeKit.pdf](../../raytools/TubeKit.pdf), SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  Physical/printed57–58 section6, text/full PNGs reopened. MANUAL: long OEM-Y
  hole segmentation, C-type common-edge, scopes, length/tolerance and process-loss
  warning. It does not define shared-source propagation.
- User-owned `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID19852/main HWND134390,
  `EmpowerTubekit`, visible/nonminimized, rect[6,0,1370,726], PNG1364×726.
  Fresh native inventory/fallback identity checks; installed build/edition
  match not rechecked.
- Fixture: `debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-equal-ratio-135-145-20261117.step`,
  SHA256 `F809252C302C4FCEB79AC2A1474BA416405C1EEA8D5DEF966197D19ECBC56868`.
  Imported **once**, Tube extension **Z**, recognized rectangular80×80/R0/t2/L200,
  nominal10 mm-wide H135/H145.
- Source total1 → Auto nest **Part only**, stock6000/interval2/tail0 → N1.
  Temporarily lock N1; same source total1→2; Auto nest again → N2; unlock N1.
  Each scratch nest has one placement; both unlocked and result checks off.
  Identical nest names are distinguished by creation sequence and second/third
  result rows, not title alone.
- Split: **Part list / Selected only**; Currently displayed OFF, Nest list OFF.
  Only scratch source checked in Library. **equal parts40 mm / tolerance0.01 mm**.
  No direct contour selection required.
- Raw [run folder](../../../debug_output/pc09-source-to-nests-20261117/).
  View menu Top view logs `Bottom view`; no coordinate transform inferred.

## Inspected before/after

| State | Evidence | OBSERVED |
|---|---|---|
| Import / prepared nests | [06](../../../debug_output/pc09-source-to-nests-20261117/06-import.png), [18](../../../debug_output/pc09-source-to-nests-20261117/18-two-nests.png), [19](../../../debug_output/pc09-source-to-nests-20261117/19-unlock-n1.png) | Recognized source; N1/N2 one placement each, both unlocked |
| N1 / N2 before | [21](../../../debug_output/pc09-source-to-nests-20261117/21-n1-before.png), [24](../../../debug_output/pc09-source-to-nests-20261117/24-n2-before.png) | Two whole holes in each nest |
| Source before / submitted form | [30](../../../debug_output/pc09-source-to-nests-20261117/30-source-before.png), [36](../../../debug_output/pc09-source-to-nests-20261117/36-part-selected-set.png) | Source filename active, whole holes; Part/Selected only40/0.01 |
| Source after Confirm | [37](../../../debug_output/pc09-source-to-nests-20261117/37-source-split.png) | Three internal dividers per hole, starts2–9/end10; log `Command: Split long rectangular holes` |
| N1 after source Split | [38](../../../debug_output/pc09-source-to-nests-20261117/38-n1-after-activate.png) | Second result active; whole holes, starts2/3/end4, no dividers |
| N2 after source Split | [39](../../../debug_output/pc09-source-to-nests-20261117/39-n2-after-activate.png) | Third result active; whole holes, starts2/3/end4, no dividers |
| Actual source revisit | [42](../../../debug_output/pc09-source-to-nests-20261117/42-source-actual.png) | Source filename active again, Split retained |
| Undo Split | [43](../../../debug_output/pc09-source-to-nests-20261117/43-undo-split.png) | Source whole holes restored; log `Undo: Split long rectangular holes` |

**Selection differs from activation.** Frame27 opens a name editor,28 activates
the source. Frames40/41 select the library row but retain N2 viewport/header;
they are not source-revisit proof. Fresh41 → guarded thumbnail double-click →42
establishes actual revisit. No name edit submitted. Raster labels/dividers do
not establish internal path IDs, vector equality or serialized topology.

**INFERRED:** existing nest path representations can remain independent of a
source-only edit here. The separate [nest→source/other-nest run](PC-09-split-long-hole-same-source-20261117.md)
and this run record bounded visible non-propagation in both directions.
Deep copy/copy-on-write, shared immutable data, ownership IDs and invalidation
policy remain unproven.

## Transport and recovery

Native capture remains **UNVERIFIED** after earlier bounded retry/reset
recovery in this session; no new retry loop. Native inventory works. Evidence
uses the authorized exact-app foreground Pillow screen fallback with fresh
identity/hash/bounds/foreground/hit/freshness/held-key/single-attempt guards.
Client/DPI parity and occluded/minimized/other-monitor cases remain unverified.

46 PNG/sidecars opened across this run;42 guarded receipts:41 immediate
after-images and one foreground refusal **before input** at11. Fresh native
inventory/capture13 preceded the next action;12 does not exist. No stale replay.

One AX quantity edit from fresh15 timed out: `wait for accessibility set value:
timed out waiting on channel`. Receipt16 is **UNKNOWN_NO_REPLAY**, not AX
success. Fresh16 shows remainder1/total2;26 shows0/2 after N2. No repeated edit.

[DOC-QA](../../../debug_output/pc09-source-to-nests-20261117/DOC-QA-r01.json)
records image review, sidecar/receipt hashes, source hashes, recovery and final
inventories. Hash checks do not substitute for visual review/native parity.

## Cleanup and final app

Undo43 Split;44 N2 Auto nest;45 N1 Auto nest;46 single import. **Cleanup already
done; do not repeat.** Next Undo at46 is older `Contour vector edit`:
**do not Undo further**.

Capture-only [47](../../../debug_output/pc09-source-to-nests-20261117/47-final-clean.png),
**2026-11-17 19:57:05 Asia/Bangkok**, restores original Circle D100 L302/X1,
three original results, second active, first locked, checks off, scratch absent,
no modal. SHA256
`8E7E38B8939D6121472EC202CB1514669684A198F50FBD2F9A8AA6AB8B95B702`.
**No input after46**; later work capture/inventory/docs only. Log/library focus/
Undo–Redo history changed; identical internal history is not claimed.
Last submitted form Part/Selected only40/0.01; entry Nest/All only40/0.01.
No Save/Export, future form/disk-persistence claim.

TubeKit19852 and untouched LaserTubeCam R51 PID22856 retained user-owned/open
for continuing survey. No GUI launch/close, production source/build/test/new
LaserTubeCam QA, Qt capability upgrade or approval/prepared-byte change.
Long-hole producer remains unavailable.

## Remaining scope

This source→existing nests slice is recorded; **PC-09 remains PARTIAL**.
Next recommended bounded E1: multiple placements of one source in one nest —
does Nest/Selected Split process every placement? Not started. Transformed
placements, combined scopes, hidden eligibility/other Lock contexts, complete
geometry/global frame, general numeric policy, internal process/layer/provenance/
CAM/persistence remain OPEN. Algorithm/OCCT/producer/TDD is a later phase.
