# PC-07 — Merge connecting line — native behavior matrix (E1)

Date: 2026-11-16, Asia/Bangkok  
Scope: bounded TubeKit Part correction survey; no producer acceptance.

## Source, transport and fixture

- Manual physical/printed pages **55–56**, text and full PNGs opened:
  [E-PC-055](../../ui-reference/tubekit/PART-CORRECTION-R01-source/evidence/E-PC-055.md),
  [E-PC-056](../../ui-reference/tubekit/PART-CORRECTION-R01-source/evidence/E-PC-056.md).
- `docs/raytools/TubeKit.pdf`, SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`; revision/app-build match unknown.
- User TubeKit executable `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID `19852`, main HWND `134390`, title `EmpowerTubekit`, bounds `[6,0,1370,726]`, PNG `1364×726`.
- Merge dialog captured at `[519,229,847,499]`, PNG `328×270`; its handles change between openings and are not replay targets.
- Authorized exact-app `Pillow.ImageGrab.screen` fallback. Exact client viewport/DPI/monitor unmeasured; native screenshot remains `UNVERIFIED`.
- [Fixture](../fixtures/PC-07-merge-connecting-line-fixture.md): current rotated irregular Part, two PC-06 splits, then a temporary yellow middle-fragment assignment. No new import.
- [Raw run](../../../debug_output/part-correction-behavior-pc07-20261116/): **48 PNGs opened**, **47 guarded input attempts**. 46 produced normal inspected after-captures; one input was sent before its after-capture refused occlusion. No input replay; recovery described below. Sidecar `NOT_RECORDED` is the helper's field; viewing is attested here separately.

## MANUAL

Page 55: combine curves connected end-to-end into one curve. Example: three
starts on a rectangular tube's end indicate three piercing/cutting operations;
select the three portions and merge. Checked path-only mode does not change
their original layer process or intersecting-hole process.

Pages 55–56: split out an arc for branch-pipe intersection processing, assign
it a separate layer for different machining parameters, then merge the three
portions into one cut. Starting from 1, cutting continues through the arc
without stopping and uses its intersecting-hole process/yellow-layer parameters.
This is a manual machining example, not a live machine/simulation verification.

## OBSERVED action ledger

All coordinates below are historical image pixels, not model mm or replay
instructions. Every input used one inspected fresh snapshot/one attempt.

| PNG | One action and actual after-state |
|---|---|
| `00-before.png` | Capture only; clean current irregular Part; original ordinals 1/2; no selection/modal. |
| `01-curve-menu.png` | Open Curve tool. Merge connecting line present. |
| `02-merge-default.png` | Choose Merge; modal: `0.1 mm`, selected graphic scope, path-only checked. |
| `03-scopes.png` | Open scope selector: selected graphic / all graphic. |
| `04-selected-scope.png` | Choose selected graphic. |
| `05-no-selection-confirm.png` | Confirm with none selected: closes; identical hash to `00`; no new log. |
| `06-split-menu.png` | Open Curve tool for fixture preparation. |
| `07-split-mode.png` | Choose PC-06 Curve segment; direct picker. |
| `08-one-split.png` | Pick `(660,505)`: first split; far ordinal 2→3. |
| `09-two-splits.png` | Pick `(650,475)`: second split; far ordinal 3→4. |
| `10-three-fragments.png` | Escape PC-06; starts 1/2/3 on near end, far end 4. |
| `11-merge-menu.png` | Open Curve tool. |
| `12-fixture-dialog.png` | Choose Merge: same initial form settings. |
| No PNG `13` | Click distance arrow `(247,142)` was sent; after-capture refused `Target appears occluded; screen capture refused`. Receipt at `12-fixture-dialog.png.json.action.json`. Numeric popup state/range unknown. |
| No PNG `14`/`15` | Read-only inventory and dialog/main capture attempts; same occlusion refusal. No input. |
| `16-dialog-recovered.png` | After native read-only inventory/AX/capture recovery, new fallback capture succeeds. Distance edit shows selected `0.1`; no numeric value change established. |
| `17-cancel-retains-fragments.png` | Cancel dialog: three fragments retained; hash equals `10`. |
| `18-merge-menu.png` | Open Curve tool. |
| `19-before-all.png` | Choose Merge; selected scope, checked, 0.1 mm. |
| `20-scope-popup.png` | Open scope selector. |
| `21-all-checked.png` | Choose all graphic. |
| `22-merged-checked.png` | Confirm: near three starts → one; far 4→2; log `Command: Merge connecting line`. |
| `23-select-merged.png` | Click near contour `(655,490)`: whole near contour dotted/highlighted; far contour not selected. |
| `24-undo-merge.png` | Undo once: three fragments/start markers restored; log `Undo: Merge connecting line`. |
| `25-select-middle-fragment.png` | Click `(655,490)` now selects whole Part (blue faces and all labels highlighted). Filename is initial intent, not accepted fixture selection. No layer applied. |
| `26-clear-selection.png` | Background click clears that whole-Part selection. |
| `27-middle-only.png` | Click `(658,490)`: only short middle fragment highlighted; ordinal 2 colored, others white. |
| `28-yellow-fragment.png` | Click yellow palette: selected fragment assigned layer; log `Command: Set layer`. |
| `29-mixed-layer-before.png` | Background deselect: only middle fragment visibly yellow, rest green; three near starts remain. |
| `30-mixed-menu.png` | Open Curve tool. |
| `31-mixed-dialog.png` | Choose Merge: remembers all graphic/checked/0.1 mm from prior Confirm. |
| `32-mixed-path-only-merged.png` | Confirm: one near start, far 2; yellow subspan retained. |
| `33-select-mixed-merged.png` | Click former yellow middle span: whole near contour highlighted, single start 1 colored. |
| `34-undo-mixed-merge.png` | One Undo restores three fragments with yellow middle span. |
| `35-unchecked-menu.png` | Open Curve tool. |
| `36-before-uncheck.png` | Choose Merge: all scope/checked/0.1 mm. |
| `37-all-unchecked.png` | Uncheck Only merge the cutting path. |
| `38-mixed-unchecked-result.png` | Confirm: one near start, far 2; yellow span becomes green; no warning observed. |
| `39-undo-unchecked.png` | One Undo restores three fragments and yellow middle span. |
| `40-one-selected.png` | Select only middle fragment `(658,490)`. |
| `41-subset-menu.png` | Open Curve tool. |
| `42-remembered-unchecked.png` | Choose Merge: remembers all scope/unchecked from prior Confirm. |
| `43-restored-path-only.png` | Check path-only again. |
| `44-subset-scope-menu.png` | Open scope selector. |
| `45-selected-only.png` | Choose selected graphic. |
| `46-subset-no-merge.png` | Confirm one selected fragment: three near starts remain; log command then `Cancel`. |
| `47-undo-layer.png` | Undo removes Set layer (not an extra merge); next Undo tooltip Curve segment. |
| `48-undo-second-split.png` | Undo second fixture split: two near starts; far ordinal 3. |
| `49-undo-first-split.png` | Undo first fixture split: original ordinals 1/2; next Undo tooltip Rotate section. |
| `50-final-clean.png` | Background click removes tooltip/selection; final clean geometry and process inventory inspected. |

## Capture recovery boundary

The distance-arrow action was **sent**, then after-capture failed. Its receipt
must not be described as input refused before sending. Subsequent read-only
fallback captures of dialog and main also refused occlusion. No old frame was
reused and no arrow click repeated.

Fresh native `cua.listWindows()` returned exact dialog/main identity. Selecting
the dialog returned AX unavailable; one dialog native screenshot attempt
timed out. Selecting the returned main window exposed the modal's AX tree
(edit value `0.1`, scopes, checkbox, Confirm/Cancel). A fresh fallback dialog
capture `16` then succeeded. No native input, security/provider/skill/helper
changes or new process. Recovery does not prove numeric popup behavior or
repair native capture; native screenshots remain UNVERIFIED.

## Established behavior and remaining gates

**OBSERVED:** actual three-fragment merge, one-start result, whole-contour
selection and one-step Undo, for same-layer checked, mixed-layer checked and
mixed-layer unchecked cases. Checked mode retains the yellow subspan;
unchecked mode makes it green in this fixture. Both distant tube ends remain
separate. Scope selected with none selected is a visually identical no-op;
with one fragment selected it leaves the neighboring unselected fragments
separate, logs command/Cancel and adds no extra Undo entry ahead of Set layer.
Explicit dialog Cancel also gives identical before/after frames.

**INFERRED:** continuous merged path can own spans with distinct metadata.
Flattening all spans to a single curve-wide layer would fail the checked-mode
display behavior. Native data structures and unchecked metadata winner policy
are not established.

**OPEN:** numeric max-distance threshold/range/invalid values, endpoint metric,
gap bridge/snap, orientation and start choice, open-chain/arc/spline/branch and
crossing behavior, selected multi-fragment success, cross-Part/group scope,
actual layer/process ID readback, intersecting-hole process, source provenance,
Result/CAM invalidation, Redo and Save/Open. Visible shape continuity is not
numerically measured geometry conservation or evidence of a solid change.

## Hashes, final state and cleanup

| PNG | SHA256 |
|---|---|
| `00-before.png` = `05-no-selection-confirm.png` | `96772A569A8554712A1721406B20BF352EC3215A0B02998E768CD461551825F7` |
| `10-three-fragments.png` = `17-cancel-retains-fragments.png` | `2CBF9D88327115F4FA613F7F98BF079A5B02D64A98B3793F5785AEF16F324A54` |
| `22-merged-checked.png` | `2E1658CFFCBAD5EECA75B03E49F33402498AB1D0A818D33E9EFF5919D17AF160` |
| `29-mixed-layer-before.png` | `FC2449BCDAC963BD0E528718B7E3D8A2A8807DD8B9BE45583CF70EEC59672CEF` |
| `32-mixed-path-only-merged.png` | `F2AE727CE36AB2F5FD18B6BA9B9635B7C9C9CDA8E6334209410A1D518A8B2D4F` |
| `38-mixed-unchecked-result.png` | `1DD69A4223EC64DAA0B77F8CE37B377A306891E4D21DAE2685E7D737BD72212A` |
| `50-final-clean.png` | `E06CB725B62FA0111859FAEE4BBCDCBCE3CAEB020E9C0AF28F5136E515AA33B9` |

Final capture `2026-11-16 15:33:25` Asia/Bangkok (Unix
`1794818005.5143597`). All three successful merges, the temporary layer
assignment and two PC-06 splits were undone. Original end contours remain;
no selection/modal/active mode. Last confirmed dialog settings restored to
selected scope/checked/0.1 mm. Session history/log changed; no Save/export or
disk round-trip. No input after final capture.

User TubeKit PID `19852` retained for subsequent Part correction survey;
user R51 PID `22856` retained untouched. No process launched/closed. No
Qt/source/build/automated producer test, registry decision, immutable
approved/prepared bytes or hardware state changed. Next ordered function:
**PC-08 — Break up the curve**.

Integrity verification is recorded in
[PC07-DOCS-EVIDENCE-VALIDATION.json](../../../debug_output/part-correction-behavior-pc07-20261116/PC07-DOCS-EVIDENCE-VALIDATION.json).
It checks artifacts and links, not numerical geometry or producer correctness.
