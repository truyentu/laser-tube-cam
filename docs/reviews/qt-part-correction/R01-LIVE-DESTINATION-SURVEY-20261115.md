# Part correction R01 — live destination survey

Date: 2026-11-15, Asia/Bangkok  
Scope: `TK-PART-CORRECTION-013` / `PC-R01-P1`  
Status: **OBSERVED survey; no approval or implementation authorization**

This report extends the [live function-gap review](R01-LIVE-FUNCTION-GAP-20261115.md)
with read-only destination captures from the user-owned TubeKit process. The
prepared PC-R01 package remains `REVIEW_READY / NOT_REVIEWED`; no approved bytes
or Qt source were changed.

## Evidence and transport boundary

- TubeKit: `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID `19852`, HWND `134390`,
  outer rect `(6,0)-(1370,726)`.
- Qt R51 was not mutated in this survey. Existing comparison evidence remains
  `debug_output/part-correction-r01-live-20261115/laser-r51-current.png` and
  the executable SHA256 in the companion report.
- Native Computer Use remains **UNVERIFIED** after the documented timeout and
  one reset. These images use the already authorized exact-executable
  Pillow/GDI fallback; every action used a fresh image, one input, and an
  inspected after-frame.
- New evidence is under
  `debug_output/part-correction-r01-live-20261115/`. Key SHA256 values:

| Evidence | What it shows | SHA256 |
| --- | --- | --- |
| `draw-text-modal-2.png` | Native `Insert wrapping text` form | `A5A2585F760941FA7E6ABDC1F7AE1146DF619BB62D85D4C8E10E58D9BB1BB130` |
| `split-hole-modal.png` | Native `Long hole segmentation` form | `85D88426F27F7708F8BBC8A5939AAF313A722812232199DFE3112493856124DD` |
| `auto-collision-modal.png` | Native `Auto anti-collision` form | `42AD0811D93B59FF2C3D76850B6DD74A18AF74C8A36A18B5730054A4E9DEE3F8` |
| `manual-vector-modal.png` | Native `Edit contour vector` editor | `FFBF12F3004FD9E874663C4595EA8B08EDF0861CB68C046243D6D59605CFD040` |
| `curve-segment-after.png` | Curve-segment selection mode and instruction | `9AB2D1E9EB280B3F204C31AFB277A0357FF48294B59A7942FD48288F07A96DCA` |
| `curve-segment-right-exit.png` | Context menu with `Cancel curve segment` | `7EE05D7668A6391438F33C7A4237576E79026A6F8E7C62C78F4C5CED31DD0709` |
| `rotate-section-deselected.png` | Section labels 1–6 and floating rotate palette | `9ADE1AB307563A86FF48C045C26DAB9303AAFFA5A6ECBD92312170F0CCC227DC` |
| `rotate-section-palette.png` | Exact palette surface (`Form_ManualOperateNestPart`) | `4CE5547B3544237409927B00333FE15F1FEBCB3AD26917F27218EE01BACEEEF6` |
| `rotate-section-undo.png` | Undo after the exploratory palette action | `B41F608C9F77D1ADE44EA2FAD418FB49D541472511226A4665E598DEE9307E38` |
| `tubekit-final-restored.png` | Final live state after Undo, no modal/palette | `E756EA6558227CA4CB6A58C87DC5EA1ABD881800FF659154BB044F1AF3E3826B` |

The cancel/close after-frames for the four dialogs return to the same live
TubeKit context hash `8A5CE614F27183838F8BCECC8BF6198F9790CE67F94AB2E45813CF71A9AD243A`.

## OBSERVED — native TubeKit destinations

### Curve tools

- **Draw text** opens `Insert wrapping text` (the title is the live label even
  though the menu label is `Draw text`). The form has Font, Text, Height,
  Layer, `Rotate 90°`, `Disrupt text (when bridging)`, a black preview, and
  `Confirm` / `Cancel`. This directly exposes the controls described by manual
  p.54; the live default is Font `宋体`, Text `文字`, Height `20 mm`, Layer `1`.
  The survey pressed `Cancel` and captured the restored main frame.
- **Split long hole** opens `Long hole segmentation`. It has scope selectors
  for Currently displayed / part list / Nest list, `equal parts` versus
  `max length`, Segment length `20 mm`, Tolerance `0.1 mm`, a warning that
  previously set process may be lost, and `Confirm` / `Cancel`. The survey
  pressed `Cancel`.
- **Curve segment** does not open a form immediately. It enters a selection
  mode with the instruction “Please select the contour setting curve
  segmentation, hold down the ctrl key to reverse it”. A right-click context
  menu exposes `Cancel curve segment` and `Zoom`; that cancel path was used.
- **Quick set special toolpath** also returned to the main frame after menu
  selection in this fixture; no modal was observed. The producer/selection
  contract remains open.

### Collision

- **Auto anti-collision** opens a form with Cutting head `BC.BM03E.1002`,
  Follow height `1`, Cutting head allowance `1 mm`, Deviation distance
  `20 mm`, radio scope `Current section group` / `All section group`, and an
  `Auto correct` action. The live form has no visible Cancel button; the
  survey closed it with the window close control without running correction.
- **Manual modify contour vector** opens `Edit contour vector`. The editor
  shows a circular contour with blue/green envelopes and draggable nodes. The
  right panel contains Cutting head `BC.BM03E.1002`, Follow height `1 mm`,
  Cutting head allowance `1 mm`; the manual-adjust text states left-drag to
  move, Shift+left to add, Shift+right to delete. `Interference detection`,
  `Restore default`, `Confirm`, and `Cancel` are visible. The survey pressed
  `Cancel`.

### Section correction

- The Section menu is live as `R corner adjust.`, `Mirror`, `Rotate section`,
  `Re-rotate`. R-corner and Mirror did not expose a destination form in this
  Circle fixture; they remained selection-dependent after the menu action.
- **Rotate section** enters a section-selection workflow. After selecting a
  section, TubeKit zoomed to the full tube, labelled sections `1`–`6`, and
  created the top-level palette window `Form_ManualOperateNestPart` with
  left/right arrows, a red X, counter-clockwise/clockwise rotate icons, and a
  re-rotate icon. The palette is a separate native surface, so a future Qt
  implementation must model it as an owned state/dialog rather than a menu
  label alone.
- During this survey, an exploratory click on the palette red-X icon changed
  the live sample from `L404 / Un-nested:0` to `L302 / Un-nested:1`. The top
  toolbar Undo restored `L404 / Un-nested:0`; `rotate-section-undo.png` and
  `tubekit-final-restored.png` show the restored data and the log records
  `Undo: Manually delete layout parts`. This is evidence for the need for
  staged Cancel/no-op and atomic transaction guards; it is not a successful
  rotation acceptance.

## MANUAL

Manual pages 51–62 and the corresponding source PNGs were opened in the prior
source study. They describe the same visible fields and workflows: R-corner
effect-only adjustment (p.51), mirror/rotate/re-rotate with section selector
and angle controls (pp.52–53), text settings and placement (p.54), wrapping /
segment / merge (pp.55–56), break / long-hole split / replace-as-line
(pp.57–58), special zero-radius four-cut path (p.59), auto collision (p.60),
and contour-vector editing with detection/default/Confirm/Cancel (pp.61–62).

## INFERRED — LaserTubeCam gaps exposed by the live destinations

The Qt R51 shell has the three top-level controls, but its current fixture is a
source-part context with no selected Result and `CAM scene unavailable until
Apply`. The live destinations show that parity requires more than enabling a
button:

1. Each ribbon control needs a real `QMenu` with the exact live entries and
   context-aware enablement.
2. Destination states need owned forms/palettes, explicit selection mode,
   native Confirm/Cancel or close semantics, and stale/context guards.
3. PC-14 must stage edits and commit once. The Rotate section observation shows
   why a command icon cannot be treated as a harmless no-op: an intermediate
   action changed the sample and required Undo.
4. Dialog controls must bind to producers: text outlines/surface placement,
   long-hole segmentation, curve topology, special toolpath generation,
   head-envelope collision correction, and contour-vector interpolation.

## PROPOSED — inspiration handoff to LaserTubeCam

Use the live grouping and destination contracts as the implementation target
after exact-package approval:

- Section menu → section picker state → R-corner/Mirror/Rotate/Re-rotate
  destination with preview, Confirm/Cancel and one atomic commit.
- Curve menu → form or selection state matching each native destination. Keep
  Draw text and Long hole segmentation as explicit forms; implement Curve
  segment and other path edits as selection modes with a visible Cancel path.
- Collision menu → Auto anti-collision form and Edit contour vector editor;
  keep detection/default/Confirm/Cancel and current/all-group scope visible.
- Preserve the live context rule: Result/scene availability controls enablement;
  locked or stale Results block commit and invalidate dependent CAM caches.

## APPROVED / OPEN

- **APPROVED:** no new Part correction approval. Existing View R51 approval is
  unchanged.
- **OPEN:** exact PC-R01-P1 design approval/freeze; Qt menu/dialog binding;
  geometry, topology, surface, vector, collision and persistence producers;
  native Computer Use transport; OEM edition/build match; and hardware or
  Machine acceptance.
- Manual p.59 `Make curve independent` remains a manual/live discrepancy:
  it was not added to the live eight-entry Curve scope.

No Qt code, build, CTest, approved package, prepared snapshot, or user-owned
process was changed by this survey. TubeKit PID `19852` and LaserTubeCam PID
`22856` remain open for the next approved review step.
