# PC-09 — Split long hole — preassigned-process loss / remap

Date: 2026-11-17, Asia/Bangkok. Track: PC-R01-E1, native behavior survey.
This bounded slice is recorded; the complete PC-09 survey remains PARTIAL.
No algorithm, OCCT operation, producer, TDD or Qt implementation is selected.

## Finding

**OBSERVED:** selected H135 loses its visible 2 mm Microjoint gap and its
previous Lead/start geometry after Split; all four replacement portions are
green instead of the assigned yellow. Unselected H145 retains its visible
Lead and Microjoint gap. One Undo restores the yellow whole H135 and its
process marks; Redo reproduces the split/reset state.

This demonstrates loss rather than intact remapping of the tested process
effects. It does not prove that every process field is cleared or that green
corresponds to a particular internal layer ID. No native data serialization
or CAM execution was inspected.

## Sources and controlled case

- Manual: [TubeKit.pdf](../../raytools/TubeKit.pdf), physical/printed57–58,
  section6. Text and both full PNGs were opened again in this continuation.
  PDF SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  Page58's dialog warning says previously set process may be lost; it does
  not specify a field-by-field inheritance/remapping policy.
- Native executable: `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, existing
  PID19852, main HWND134390, title `EmpowerTubekit`, image1364×726,
  rect[6,0,1370,726], visible/not minimized. Build/About not rechecked.
- Same STEP as [C-edge study](PC-09-split-long-hole-cedge-20261117.md):
  `debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-equal-ratio-135-145-20261117.step`,
  SHA256 `F809252C302C4FCEB79AC2A1474BA416405C1EEA8D5DEF966197D19ECBC56868`.
  Recognized rectangular80×80/R0/t2/L200 with Tube extension Z.
- H135 is the left hole; H145 on the right is the unsplit control.
  Yellow was assigned to H135 through Set layer; H145 remains green.
- Lead form10/11: Line / 90° / 3 mm for both Lead and Lead-out;
  Apply to all graphic, Apply to hole checked, Apply to cutoff line unchecked;
  Change lead position of surface hole unchecked. These are submitted form
  settings, not an independent exact vector measurement of both lead branches.
- Microjoint size14:2 mm; Auto modify start point to microjoint unchecked.
  Manual placement on H135 right edge around y460 and H145 around y380.
  These are image locations, not native coordinates. The two resulting gaps
  are visible in25/34 and disappear individually during cleanup37/38.
- Split dialog30: equal parts40 mm, tolerance0.01 mm; Currently displayed /
  Selected checked; Part list and Nest list unchecked. Only H135 selected.
  Native warning: `This feature may lose the previously set process, please use it with caution!`

## Before / after / reversal — OBSERVED

Raw images/sidecars/receipts:
[pc09-process-20261117](../../../debug_output/pc09-process-20261117/).
Image numbers below refer only to this run. `49` is a derived crop, not input.

| Item | Before Split | After Split | Reversal / control |
|---|---|---|---|
| H135 Microjoint | Right-edge gap near image y460, set size2 mm | Original gap absent; selection32 crosses that location as part of bottom fragment3 | Undo33/34 restores gap; Redo35 removes it again |
| H135 Lead/start | Start square offset inward from right side at mid-height; short Lead mark visible, form3 mm | New start squares lie on replacement path vertices; old midpoint Lead/start configuration absent | Undo33/34 restores it; cleanup38→39 independently shows removing Set lead moves both holes' start squares back onto their right edges |
| H135 assigned layer color | Yellow, including unselected solid path25/34 | All replacement paths green31; selected fragment32 is dotted green | Undo34 returns yellow; Redo35 green; no internal layer-ID readback |
| H145 unsplit control | Green, Lead/start offset and right-edge Microjoint gap | Both visible process effects remain31/35 | Cleanup37 removes its Microjoint separately; cleanup39 removes Set lead |
| Serial/start labels | H1353, H1452, far cutoff4 | New H135 labels3–6, H1452, far cutoff7 | Undo restores former labels; numeric labels are not persistent topology IDs |

The tested split is selected-only within the current part. Retaining the H145
control excludes a whole-viewport display toggle as the explanation for H135's
lost gap/color/old Lead geometry. Display processing path remains enabled,
Rendering mode disabled, Highlight lead enabled throughout27–40.

### Inspected comparisons

- [Native before25](../../../debug_output/pc09-process-20261117/25-exit-microjoint.png)
  and [native split31](../../../debug_output/pc09-process-20261117/31-split-process-after.png).
- [Derived enlarged25a](../../../debug_output/pc09-process-20261117/25a-process-crop.png):
  both Microjoint gaps and offset Lead/start squares.
- [Derived comparison35a](../../../debug_output/pc09-process-20261117/35a-undo-vs-split-crop.png):
  left=native34 after Undo; right=native31 after Split, same crop/scale.
- [Derived comparison49](../../../debug_output/pc09-process-20261117/49-lead-set-vs-unset-crop.png):
  left=native38 with Set lead retained, right=native39 after Undo Set lead.
  It independently verifies a real visible Lead effect existed before splitting.

**INFERRED:** Split reconstructs replacement paths with reset/default-looking
process/color rather than mapping the original process locations to fragments.
The exact reconstruction mechanism, internal defaults and per-field data policy
are not observable from these screenshots.

## Action ledger and cleanup

| Captures | Observed result |
|---|---|
| 00–23 inherited intake | Import, yellow assignment, Lead submission and two Microjoint placements; menu23 left open. Only selected images were reopened in this continuation |
| 24→25 | Fresh resumed capture; Cancel microjoint exits the placement tool while retaining completed gaps |
| 26→27 | Processing path already checked; Highlight lead enabled |
| 28→31 | Select H135; Curve tool → Split long hole; inspect parameters; Confirm |
| 32 | Select bottom fragment at old H135 joint position |
| 33→34 | One Undo Split, then blank deselection; old processes/color restored |
| 35→36 | Redo Split reproduces reset; Undo Split restores old processes again |
| 37 | Undo Manual microjoint removes H145 gap; H135 gap remains |
| 38 | Undo Manual microjoint removes H135 gap; next Undo is Set lead |
| 39→40 | Undo Set lead, then Undo Set layer; next Undo is Add from file |
| 41 | Undo Add from file removes scratch import, original Circle Result returns; next Undo names older Contour vector edit — stop Undo |
| 42→47 | Restore Rendering mode on, Display processing path off, Highlight lead off |
| 48 | Fresh final capture, original Circle D100 Result L302/X1, second Result row active; scratch absent; no modal |

No Save/Export, no new Result/nesting/CAM calculation, and no production source,
build/test or LaserTubeCam runtime QA. No GUI process was launched or closed.
TubeKit19852 and existing LaserTubeCam R51 PID22856 remain user-owned/open for
ongoing survey; LaserTubeCam was untouched. Exact final inventory is recorded
in the run's QA manifest. Restoration is visible/session-scoped; log, history,
focus and parameter memory changed. Complete disk/internal-state equality is
not claimed. Lead's cutoff checkbox was unchecked for this scratch experiment;
no future-form/default persistence claim is made.

Final48 SHA256 `C5F22C36D848DDB5307229D8932F52D84A2CB1EA0EE4523A9F4C4F18B7FA49A0`,
captured2026-11-17 13:52:19 Asia/Bangkok. No input after48.

## Transport and evidence integrity

Native capture timed out; one retry and one reset/reinitialize/fresh capture
also failed. Native screenshots remain UNVERIFIED for this continuation.
Authorized exact-app foreground Pillow fallback supplied the inspected PNGs.
Other DPI/occlusion/minimized cases were not tested.

There are48 native PNG/sidecars,3 derived crops and45 fallback receipts:
44 have successful after-captures; inherited12's receipt says input sent but
after-capture refused due to apparent occlusion. No13 PNG exists;14 shows the
actual Microjoint size modal. This continuation did not replay that input.
All new actions24–47 have inspected after-images. Selected native images
actually reopened here, hashes, receipt consistency and document links are
listed in [DOC-QA-r02](../../../debug_output/pc09-process-20261117/DOC-QA-r02.json).
Hash verification is distinct from visual inspection.
The first audit is preserved: its historical full-status link scan included
query-string parsing errors and one missing old SL-R01 artifact. r02 correctly
parses local URLs and checks the current changed blocks; it does not repair or
claim verification of unrelated historical links. Final read-only inventory:
TubeKit main client1362×725, DPI96, monitor65537; foreground remains TubeKit.

## Remaining scope

- OPEN: actual internal layer IDs, source→fragment IDs/provenance and whether
  fields are deleted, detached, cached or replaced internally.
- OPEN: separate Lead-in versus Lead-out storage; other Lead types/angles;
  compensation, process differentiation, intersection processes, special
  toolpaths and other metadata; automatic regeneration after Split.
- OPEN: Result/CAM invalidation, mixed/multi-part/nest scopes, Max mode process
  behavior, Save/Open and persisted parameter state.
- Earlier geometry gaps remain: complete outer spans/global frame, internal
  open/closed/shared topology, actual CAM no-repeat/order and general numeric
  policy. New path directions here differ from the earlier C-edge run, which
  used no preassigned Lead/Microjoint. Do not merge their route observations
  into one invariant rule; the cause was not isolated.

Recommended next bounded E1 survey: PC-09 application-scope behavior,
Currently displayed versus Part list/Nest list. It is not started here.
Algorithms/producer design remain a separate later phase.
