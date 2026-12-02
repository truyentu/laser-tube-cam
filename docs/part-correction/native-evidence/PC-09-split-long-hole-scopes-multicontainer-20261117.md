# PC-09 — Split long hole — multiple Part/Nest containers

Date: 2026-11-17, Asia/Bangkok. Track: PC-R01-E1 native behavior survey.
This completes the bounded Selected/All differentiation across distinct parts
and distinct nesting results. PC-09 overall remains `E1_NATIVE_PARTIAL`.
No algorithm, OCCT operation or producer contract was selected.

## Sources and fixture identity

- **MANUAL:** [TubeKit.pdf](../../raytools/TubeKit.pdf), physical/printed57–58,
  section6; text and both full rendered pages reopened. PDF SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  Page58 shows Current/Part/Nest scope rows with Selected/All. The manual does
  not define cross-container identity, linked-instance propagation or exact
  enumeration. The numerical example on that page is not a default contract.
- Native: `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, existing user PID19852,
  main HWND134390, title `EmpowerTubekit`, captured rectangle1364×726.
  Installed build was not rechecked. Native screenshot transport remains
  `UNVERIFIED` from the bounded recovery earlier in this session. The authorized
  exact-app foreground Pillow/GDI fallback supplied the inspected PNGs.
- A: `debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-equal-ratio-135-145-20261117.step`,
  imported with Tube extension **Z**; recognized80×80/R0/t2/L200 rectangular
  tube. Two nominal10 mm-wide holes H135/H145. STEP SHA256
  `F809252C302C4FCEB79AC2A1474BA416405C1EEA8D5DEF966197D19ECBC56868`.
- C: `debug_output/tubekit-b02/fixtures/pc09-long-holes-v2.step`, imported
  with Tube extension **X**; recognized80×80/R0/t2/L200 rectangular tube,
  native name `pc09-long-holes-v2`. STEP SHA256
  `5A808523FEF4A0BD134804043EAE12F107765D3EBE3F2F09A9F9502BF26945CF`.
  Its visibly different hole positions and name distinguish it from A and
  earlier duplicate imports. This is a scope marker, not a new length proof.
- Every definitive split below used Equal parts40 mm/tolerance0.01 mm and
  only the named scope checkbox enabled. The process-loss warning stayed visible.

## Part list — OBSERVED

Raw [multi-part run](../../../debug_output/pc09-scope-multicontainer-20261117/):
153 PNGs,149 capture sidecars,123 action receipts, including exploratory and
derived frames. Closeout reopened nine selected anchors; it does not claim
every exploratory frame as independently reviewed or every attempt as a
successful split. Earlier duplicate-A imports were ambiguous; the distinct-C
controls and final fresh two-import All proof below are the conclusion anchors.

| Case | Checked / displayed | Visible result | Evidence |
|---|---|---|---|
| Part / Selected, C included in checks | C checked, another scratch row also checked; C displayed | C's two whole holes become portions with starts2–4 and5–8 | `118-dialog-c-selected.png`, `119-c-part-selected-after.png` |
| Part / Selected, C excluded | Only A checked; C remains displayed | C stays whole with starts2,3; command ends Cancel. A already shows the expanded label pattern when displayed next, so this is **not** a fresh successful A-only split proof | `125-dialog-a-selected.png`, `126-a-selected-current-c-after.png`, `127-display-a-after-selected.png` |
| Part / All, fresh imports | Only A checked; distinct C displayed and unchecked | C changes from whole holes to starts2–4 and5–8 despite being unchecked | `150-check-a-current-c.png`, `154-part-all-dialog-set.png`, `155-part-all-current-c-after.png` |

**OBSERVED conclusion:** Part/Selected follows part-tree checks rather than
merely the displayed part. Part/All reaches an unchecked eligible part in the
library. The checked-C positive control, excluded-C negative control and
fresh-All positive control separate eligibility from checkbox membership.
Do not generalize this into exact behavior for every library row/profile.

All scratch splits/imports were undone; frame158 restores the original Circle
D100 Result. This was the entry state for the separate multi-nest continuation.

## Nest list — OBSERVED

Raw [multi-nest continuation](../../../debug_output/pc09-scope-multinest-20261117/):
48 PNGs/48 sidecars, all48 images opened;47 action receipts. One action opened
Auto nesting para but its expected after-title was wrong (`Auto nest`), so
after-capture failed. Fresh inventory found `Auto nesting para`; frame07 was
captured and inspected without repeating the click. The other46 action
receipts have after-images. No GUI app/process was launched.

Preparation: import C/X, check C, Auto nest Part only with stock6000 mm,
interval2/tail0. Temporarily lock scratch C, import A/Z, uncheck C/check A,
Auto nest Part only again, then unlock C. Both scratch results are unlocked
for Split; the pre-existing locked Circle result stays present. Auto nest
temporarily replaces the other unlocked original results; the final Undo
sequence restores them. Nest C is the second result row; Nest A is the third.
Both share the same native result title, so row position, source preparation
and distinct hole placement are needed for identity. Clicking a result row
activates it and resets its view; checkbox membership remains independent.

| Case | Controlled context | Visible result | Evidence |
|---|---|---|---|
| Before | Only Nest C checkbox checked; Nest A active/displayed in Top view | A has two whole holes, starts2,3 | `23-check-c-nest.png`, `28-a-top-before.png` |
| Nest / Selected | Same checks/display; Current and Part scope off | A stays whole; selecting C afterward shows both of C's holes segmented, starts2–4/5–8 | `34-nest-selected-dialog.png`, `35-selected-a-unchanged.png`, `36-selected-c-changed.png` |
| Undo | One Undo | Restores the pre-command A context with whole holes | `37-undo-selected.png` |
| Nest / All | Only C still checked; A active/displayed; Current and Part scope off | A now splits, starts2–5/6–9 and end10. C also shows the segmented pattern when activated | `41-nest-all-set.png`, `42-all-a-changed.png`, `43-all-c-changed.png` |
| Undo | One Undo | A's two whole holes return | `44-undo-all.png` |

**OBSERVED conclusion:** Nest/Selected targets the checked result container,
even when another eligible nest is active. Nest/All reaches both eligible
scratch results, including the unchecked active A result. Result-row active
highlight and checkbox are separate inputs to the workflow.

## Interpretation and remaining gaps

- **OBSERVED:** bounded Part and Nest Selected/All distinctions above; batch
  scope operates on qualifying holes throughout the targeted container rather
  than only a currently dotted contour. Successful mutations are reversible.
- **INFERRED:** Selected/All chooses container membership before applying the
  same segmentation behavior. Internal IDs, enumeration order, deduplication
  and atomicity across mixed eligible/ineligible containers were not read back.
- **OPEN:** combined Current+Part+Nest scopes; hidden/locked eligible objects;
  repeated instances of the **same source part** across nests; whether a nest
  edit propagates to its source part or other linked placements; batch process/
  layer/provenance mapping, cache/Result/CAM invalidation and Save/Open.
- **OPEN (other PC-09 slices):** complete outer spans/global frame, internal
  shared topology/open-closed flags/CAM no-repeat, and general numeric policy.
  These are not prerequisites for recording this bounded scope result.

Recommended next bounded **behavior** survey: source part versus nested-instance
propagation using the same source part in two results. Algorithms/producer/TDD
remain a separate later phase.

## Final cleanup and process state

Multi-nest Undo sequence:44 Split All,45 Auto nest A,46 Add A,47 Auto nest C,
48 Add C. The earlier Selected split was already undone at37. Scratch lock,
imports and nests are absent in final48; original Circle D100 Result L302/X1
and all three original result rows are visible, second row active, first row
locked, result checkboxes unchecked, no modal. Next Undo is the older
`Contour vector edit`: **do not Undo further**. No input after frame48.
Timestamp:2026-11-17 18:10:16 Asia/Bangkok. SHA256
`D1998D7BC3DB090ED34D7CA1C01EE386FA1392544E25DFA3E7A05CA07803B645`.

Visible restoration does not mean identical log/history/focus or disk state.
Last submitted Split form remembers Nest/All only, Equal40/tolerance0.01;
entry form had Part/All only. Future form memory and disk persistence were
not rechecked. No Save/Export. TubeKit19852 and untouched LaserTubeCam R51
PID22856 remain user-owned/open for ongoing survey. No GUI process created
or closed; no production source/build/test/LaserTubeCam QA, Qt capability,
approval or prepared-package change.

Selected images/hash/receipt checks are recorded in
[`DOC-QA-r01.json`](../../../debug_output/pc09-scope-multinest-20261117/DOC-QA-r01.json).
Hashes/guard success do not substitute for visual inspection. Foreground fallback
success does not validate minimized/occluded/other-DPI/native capture behavior.
