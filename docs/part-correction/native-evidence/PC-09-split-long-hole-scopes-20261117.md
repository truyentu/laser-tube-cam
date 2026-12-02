# PC-09 — Split long hole — application-scope behavior

Date: 2026-11-17, Asia/Bangkok. Track: PC-R01-E1 native behavior survey.
This is a bounded scope slice; it does not select an algorithm, OCCT operation,
producer contract, CAM mapping, or persistence policy.

## Sources and fixture

- Manual: `docs/raytools/TubeKit.pdf`, physical/printed pages 57–58, section 6.
  Text and the rendered page images `TK-PC-MANUAL-pdf-057.png` and
  `TK-PC-MANUAL-pdf-058.png` were opened. PDF SHA256:
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  The manual describes the three application-scope rows (`currently displayed`,
  `part list`, `nest list`), each with `selected/all`, and the process-loss
  warning; it does not state the exact cross-part/nest enumeration algorithm.
- Native app: `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, existing PID 19852,
  main HWND 134390, title `EmpowerTubekit`, client 1364×726. Native screenshot
  transport remained UNVERIFIED; the already-authorized exact-app Pillow/GDI
  fallback supplied the inspected frames.
- Fixture: `debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-equal-ratio-135-145-20261117.step`,
  imported with Tube extension `Z`, recognized as rectangular tube 80×80/R0,
  thickness2, length200. The fixture has the two long holes used in prior PC-09
  evidence: H135 and H145. Equal parts40 mm, tolerance0.01 mm were retained.
- Scope run folder: [`debug_output/pc09-scope-20261117`](../../../debug_output/pc09-scope-20261117/).
  It contains 69 PNGs (including the inherited intake/derived crops), 65 PNG
  sidecars and 59 action receipts. The new continuation is frames 10–66;
  every result frame cited below was opened after capture.

## Dialog defaults and controls — OBSERVED

`Curve tool → Split long hole` opens `Long hole segmentation`. The form exposes
three independent scope checkboxes, each with a `Selected`/`all` combo:

| Scope row | Tested state | Form/result evidence |
|---|---|---|
| Currently displayed | Selected, then all | `21-split-dialog.png`, `28-current-all-set.png` |
| Part list | Selected, then all | `34-part-selected-set.png`, `44-part-all-set.png` |
| Nest list | Selected, then all | `55-nest-selected-set.png`, `61-nest-all-set.png` |

The successful cases kept `equal parts`, segment length40 mm and tolerance0.01
mm. The warning remained visible: “This feature may lose the previously set
process, please use it with caution!”

## Scope matrix — OBSERVED

| Case | How the target was selected | Visible result | Reversal |
|---|---|---|---|
| Currently displayed / Selected | H135 alone selected in Bottom view; Part/Nest rows unchecked | Only H135 changed. Its visible start labels became the four-part pattern 3–6; H145 stayed whole. | `22-current-selected-after.png`; one Undo `23-current-selected-undo.png` restores the single H135 contour. |
| Currently displayed / All | Same displayed part, H135 selected, then `Currently displayed=all` | Both displayed long holes changed. The label set expanded from the baseline 1–4 to a 1–10 pattern; H135 and H145 both show replacement portions. Exact per-hole count/topology is not asserted from this 3D raster. | `29-current-all-after.png`; Undo `30-current-all-undo.png`. |
| Part list / Selected | The scratch part checkbox in the left part tree was checked; `part list=Selected`, current/nest rows off | The selected part’s H135 and H145 both split, with the same visible 1–10 pattern as Current/All. A geometry-only selection with no checked part-tree row produced a no-op/`Cancel` (`35-part-selected-after.png`), showing that this scope reads the part-list selection, not the contour selection. | `39-part-selected-after.png`; Undo `40-part-selected-undo.png`. |
| Part list / All | Same scratch part list context; `part list=all`, current/nest rows off | The scratch part’s H135 and H145 both split, again with the 1–10 pattern. Other visible library parts had no eligible long hole in this fixture, so no additional change was observed. | `45-part-all-after.png`; Undo `46-part-all-undo.png`. |
| Nest list / Selected | Scratch part was placed in a new in-memory nesting result (`Part only` auto-nest); its result-row checkbox was checked; `nest list=Selected` | The selected nesting result’s rectangular tube split; both H135 and H145 changed and the replacement labels were visible across the nested tube. Existing Circle D100 result remained unchanged. | `56-nest-selected-after.png`; Undo `57-nest-selected-undo.png`. |
| Nest list / All | Same scratch nest plus the pre-existing Circle D100 result; `nest list=all` | Same visible split as Nest/Selected. The other result contains no qualifying long hole, so no additional geometry delta was expected or seen. | `62-nest-all-after.png`; Undo `63-nest-all-undo.png`. |

### Additional OBSERVED guard

With `Part list=Selected` checked but no part-tree checkbox selected, Confirm
closed with a `Cancel` log and no geometry mutation (`35-part-selected-after.png`).
This separates part-list membership from the currently dotted H135 contour.

## MANUAL versus OBSERVED versus INFERRED

- **MANUAL:** the feature is intended to divide a long Y-direction hole into
  several portions using C-type common-edge cutting; page 58 shows the three
  scope rows and the final short-remainder merge rule.
- **OBSERVED:** scope rows are independent checkboxes; Selected/All values are
  remembered between dialog openings; Current/Selected is contour/display based;
  Part-list scope requires a checked part-tree row; Nest-list scope can target a
  checked nesting-result row; each successful mutation is one Undo action.
- **INFERRED (bounded):** in this fixture, `Current/All`, `Part/Selected`,
  `Part/All`, `Nest/Selected` and `Nest/All` all enumerate the qualifying long
  holes within the chosen container and apply the same segmentation producer.
  The 1–10 label pattern is a visible topology/start-label change, not a stable
  internal ID readback.
- **OPEN:** differentiation between Part `Selected` versus `All` with two or
  more independently eligible rectangular parts; differentiation between Nest
  `Selected` versus `All` with two nests containing eligible holes; mixed
  checked scopes; hidden/locked/result-only items; process inheritance and
  Result/CAM invalidation for batch scope; Save/Open persistence.

## Cleanup and process inventory

The scratch nesting result was undone (`64-auto-nest-undo.png`) and the scratch
STEP import was undone (`65-import-undo.png`). No Save/Export was performed.
Final inspected frame `66-final-restored.png` returns to the original Circle D100
Nest_Nest1 result, second result row active, with the scratch absent. Final PNG
SHA256: `7D082F580E54E438C4401B0CA9BB8AB9FE275D248036CA4034665FE016E47C2F`.

Process inventory after cleanup: TubeKit PID19852 remains user-owned/open;
LaserTubeCam R51 PID22856 remains user-owned/open and untouched. No production
source, build, test, Qt capability, approval package, or LaserTubeCam runtime
was changed.

## Key image hashes

Selected frame hashes (SHA256) are preserved in the sidecars. The most useful
anchors are:

```text
21-split-dialog.png          AC006057240683405A7D88C7233BC520C090D42C92E348D0DD90489A9A2267FA
22-current-selected-after.png EB8D4306F4E42D2406DBBBEDFF0A85708DC99A8D54B8AE8AC62FA5567530D8B7
29-current-all-after.png     DF8984BBE16537539205370244C9CE54C6A21B2A7E5CFF558DBF01DC3F9D33A9
39-part-selected-after.png   D77D30AE535D4950D73734643A9C8F591CF83528A5DCDE6912F13C737AEF8241
45-part-all-after.png        6FEDFA790A2D68032A4577F352DC6BC8661A4F7ACD6B6C5FE6D2435B99BAAE48
56-nest-selected-after.png   5E408857A6FE18639824CFF28A8FA6BB692105D600938D3434061E97AD9B7539
62-nest-all-after.png        51A25E91CD298668BB57694847FC0482F7279278A830DEB64B59E47902B0161B
66-final-restored.png        7D082F580E54E438C4401B0CA9BB8AB9FE275D248036CA4034665FE016E47C2F
```

Survey status remains `E1_NATIVE_PARTIAL`; application scope is now boundedly
observed, while cross-container differentiation and internal/CAM/persistence
behavior remain OPEN.
