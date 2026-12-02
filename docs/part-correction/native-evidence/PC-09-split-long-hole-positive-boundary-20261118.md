# PC-09-G02 — Positive boundary/count

2026-11-18, Asia/Bangkok. **7/7 planned probes RECORDED BOUNDED.**
PC-09 core behavior gates C01–C05 are recorded in the finite scope defined by
the [summary](../behavior-survey/PC-09-BEHAVIOR-SUMMARY.md). Overall status
remains `E1_NATIVE_PARTIAL`: P2 extensions and later algorithm/data/CAM questions
are OPEN; no producer, Qt capability or implementation acceptance upgrade.

## Source and controlled context

- **MANUAL:** TubeKit.pdf physical/printed57–58, section6, text and both full
  PNGs reopened. It describes smaller cutting portions, C-type common-edge,
  Segment length, remainder/tolerance merging and possible process loss. It
  does not supply the full count formula or these positive-boundary results.
  Manual SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  Full pages: [57](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-057.png),
  [58](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-058.png).
- **OBSERVED app:** existing user-owned `C:/RayToolSoftWare/TubeKit/TubeKit.exe`,
  PID19852, main HWND134390, title `EmpowerTubekit`. Build/edition match not
  rechecked. Main1364×726, client1362×725, DPI96; final identity/foreground/
  monitor/modal audit is linked below.
- Existing fixture `debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-equal-ratio-135-145-20261117.step`,
  SHA256 `F809252C302C4FCEB79AC2A1474BA416405C1EEA8D5DEF966197D19ECBC56868`.
  Import Tube extension Z; native header rectangular80×80/R0/t2/L200.
  H135/H145 names refer to nominal fixture lengths, not newly measured native
  outer spans. No new fixture or CAD algorithm was generated.
- One whole H135 selected, Current/Selected only, Part/Nest OFF; result/library
  checkboxes OFF. H145 stays whole as the unselected control. Tolerance stays
  **0.01 mm** for all seven probes and the final Max40 control.
- Each successful Split starts from whole geometry and is undone before the
  next probe. Four no-op submissions are not followed by Undo.

## Seven probes

Each value was entered with supported `sky.set_value`, observed while focused,
then one Tab and a fresh inspected PNG. The displayed length after Tab equals
the requested value in all seven cases; 44.9/45.1 are not rounded to integers.
"Effective" means the displayed value after blur, not an internal numeric API
readback. Confirm is visually enabled; no validation/error modal appears.

Counts below refer to **visible portions/internal dividers and start labels**.
This run does not reselect every output path or prove internal topology.
Independent selection and C/U ownership remain sourced separately in earlier
PC-09 slices. Do not count renumbered end labels as extra hole subdivisions.

| Probe | Mode | Effective length (mm) | Entered → after Tab | After Confirm | Portions / dividers | Reversal |
|---|---|---:|---|---|---|---|
| G02-01 | Equal | 44.9 | [17](../../../debug_output/pc09-g02-boundary-20261118/17-equal-44p9-entered.png) → [18](../../../debug_output/pc09-g02-boundary-20261118/18-equal-44p9-effective.png) | [19](../../../debug_output/pc09-g02-boundary-20261118/19-equal-44p9-result.png) | 4 / 3; H135 labels3–6 | One [Undo20](../../../debug_output/pc09-g02-boundary-20261118/20-equal-44p9-undo.png) restores whole hole |
| G02-02 | Equal | 45 | [23](../../../debug_output/pc09-g02-boundary-20261118/23-equal-45-entered.png) → [24](../../../debug_output/pc09-g02-boundary-20261118/24-equal-45-effective.png) | [25](../../../debug_output/pc09-g02-boundary-20261118/25-equal-45-result.png) | 3 / 2; H135 labels3–5 | One [Undo26](../../../debug_output/pc09-g02-boundary-20261118/26-equal-45-undo.png) restores whole hole |
| G02-03 | Equal | 45.1 | [29](../../../debug_output/pc09-g02-boundary-20261118/29-equal-45p1-entered.png) → [30](../../../debug_output/pc09-g02-boundary-20261118/30-equal-45p1-effective.png) | [31](../../../debug_output/pc09-g02-boundary-20261118/31-equal-45p1-result.png) | 3 / 2; H135 labels3–5 | One [Undo32](../../../debug_output/pc09-g02-boundary-20261118/32-equal-45p1-undo.png) restores whole hole |
| G02-04 | Equal | 135 | [35](../../../debug_output/pc09-g02-boundary-20261118/35-equal-135-entered.png) → [36](../../../debug_output/pc09-g02-boundary-20261118/36-equal-135-effective.png) | [37](../../../debug_output/pc09-g02-boundary-20261118/37-equal-135-result.png) | 1 / 0, whole selected outline | Visible no-op; Command then Cancel log; no Undo |
| G02-05 | Equal | 136 | [40](../../../debug_output/pc09-g02-boundary-20261118/40-equal-136-entered.png) → [41](../../../debug_output/pc09-g02-boundary-20261118/41-equal-136-effective.png) | [42](../../../debug_output/pc09-g02-boundary-20261118/42-equal-136-result.png) | 1 / 0, whole selected outline | Visible no-op; Command then Cancel log; no Undo |
| G02-06 | Max | 135 | [46](../../../debug_output/pc09-g02-boundary-20261118/46-max-135-entered.png) → [47](../../../debug_output/pc09-g02-boundary-20261118/47-max-135-effective.png) | [48](../../../debug_output/pc09-g02-boundary-20261118/48-max-135-result.png) | 1 / 0, whole selected outline | Visible no-op; Command then Cancel log; no Undo |
| G02-07 | Max | 136 | [51](../../../debug_output/pc09-g02-boundary-20261118/51-max-136-entered.png) → [52](../../../debug_output/pc09-g02-boundary-20261118/52-max-136-effective.png) | [53](../../../debug_output/pc09-g02-boundary-20261118/53-max-136-result.png) | 1 / 0, whole selected outline | Visible no-op; Command then Cancel log; no Undo |

**OBSERVED:** H145 keeps its whole outline and label2 in every result. Three
mutation results change H135's geometry and downstream end numbering; each
Undo restores selected whole H135 and the original numbering. No-op results
keep both whole holes and the original numbering.

[Derived comparison62](../../../debug_output/pc09-g02-boundary-20261118/62-derived-count-comparison.png)
contains exact crops from the eight result frames, including the control.
It is a derived comparison, not another native run or measurement.
Read-only crop comparison confirms H145 pixels identical in all eight results,
and Equal45/45.1 hole crops identical. Comparisons of whole/no-op/Undo frames
against13 differ in H135's label3 box only (color/focus presentation); no
whole-crop equality or internal geometry identity is claimed.

## Positive control and cleanup

After all four no-ops, [form55](../../../debug_output/pc09-g02-boundary-20261118/55-control-reopen.png)
retains Max136/0.01 and Current/Selected only. Replace length with40, Tab:
[effective57](../../../debug_output/pc09-g02-boundary-20261118/57-control-effective.png).
[Confirm58](../../../debug_output/pc09-g02-boundary-20261118/58-control-result.png)
gives three dividers/four visible portions only on H135, H145 whole. One
[Undo59](../../../debug_output/pc09-g02-boundary-20261118/59-control-undo.png)
restores whole geometry; the next-Undo tooltip is **Add from file**. This
control distinguishes no-op length cases from a lost selection/scope condition.

[Undo60](../../../debug_output/pc09-g02-boundary-20261118/60-import-undo.png)
removes only the scratch import and restores the original Circle D100 result;
tooltip becomes **Contour vector edit**. Cleanup is complete: **do not Undo
further**. No input after60. [Final61](../../../debug_output/pc09-g02-boundary-20261118/61-final.png),
2026-11-18 00:49:34+07:00: Circle D100 L302/X1, three results/second active,
first locked, all checks OFF, scratch absent, no modal. SHA256
`2D9F8574CA6118905ABBA9470856081C0499B16E30D4314D1F8AB9E2B9D5110D`.
Last confirmed parameters are Max40/0.01, same entry mode/values as15; they
were not reopened after cleanup. No disk-persistence claim.

## Interpretation boundaries

**OBSERVED:** at fixed tolerance0.01, the near-integer triplet produces
4/3/3 visible portions; lengths equal to and greater than the nominal135 mm
hole leave it whole in both modes. These seven cases close the planned G02
slice and C04. Together with G01, the finite PC-09 core gates are recorded.

**INFERRED:** the triplet is compatible with a ceiling-like nominal count near
ratio3. It does not prove a universal `ceil(L/segment)` rule, the exact native
length/epsilon or all tolerance interactions. Earlier H125/60 at tolerance4.9–5.1
has different count behavior; preserve those separate observations.

**OPEN:** G03–G06 Save/Open, additional geometry/frame/eligibility/scope/process;
R01–R05 global numeric policy, topology/IDs/provenance, internal dedup/cache and
actual CAM cut order/no-repeat. No OCCT operation, producer contract or code
was chosen. Next proposed step is an E1 cross-function coverage review to pick
the remaining behavior gaps; it has not started. No automatic new PC-09 scope
permutations or algorithm/TDD phase.

## Transport, accounting and retained apps

Native screenshot capture failed three times including one reset/reinitialize:
`window capture timed out: timed out waiting on channel`. Native capture remains
**UNVERIFIED**. Fresh native inventory/AX and supported field/key input worked;
the authorized exact-TubeKit Pillow/Win32 helper supplied the actual images.

61 raw PNG/sidecar pairs opened: inherited intake01–04 reopened;57 resumed
frames05–61. One derived comparison62 also opened.41 guarded helper receipts:
40 immediate after-images, one sent-input after-capture failure at14. The menu
click succeeded; `--after-title` incorrectly expected `Split long hole`. Fresh
inventory found **Long hole segmentation**, fresh capture15 recovered the
outcome; no click replay.16 native numeric actions: eight set_value/eight Tab;
these remain in the session transcript, not fabricated fallback receipts.
Some immediate AX after-Tab text lagged; inspected PNGs establish displayed
effective values and focus. No unknown mutation was repeated.

View setup also separates UI labels/logs: selecting the visible Bottom view
row08 led to Top view log09 and a face without holes. Fresh menu11's Top view
row led to Bottom view log12 and the two holes. Filename09/10 is not a frame
measurement; use the actual image/log12 for the probe context.

[OBSERVATIONS](../../../debug_output/pc09-g02-boundary-20261118/OBSERVATIONS.json),
[final identity audit](../../../debug_output/pc09-g02-boundary-20261118/FINAL-INVENTORY.json),
[DOC-QA](../../../debug_output/pc09-g02-boundary-20261118/DOC-QA.json).
Read-only final audit confirms TubeKit19852/main134390/foreground/DPI96/no
modal. Existing TubeKit and untouched user-owned LaserTubeCam R51 PID22856
remain open for the user's subsequent work; no processes launched/closed.
No Save/Export, production source/build/test, new LaserTubeCam QA or changes to
approved/prepared packages. Part correction target remains NOT_REVIEWED.
Documentation QA also records one unrelated missing historical Settings/Layers
artifact link in PROJECT_STATUS; new G02 links resolve. It is retained as a
historical documentation gap and does not affect these observed app probes.
