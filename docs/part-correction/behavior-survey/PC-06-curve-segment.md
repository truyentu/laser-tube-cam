# PC-06 — Curve tool → Curve segment — behavior card

## Latest held-Ctrl result — 2026-11-18

[Native report](../native-evidence/PC-held-ctrl-deviation-return-pass-20261118.md):
three fixed1s-before/1s-after Ctrl-left gestures; OS Ctrl DOWN before click/up
afterwards. Ordinary split125→held Ctrl at boundary126 gives identical PNG;
fragments independently selectable128/129. One Undo130 restores unsplit.
Held Ctrl on same unsplit point133 creates split, interior134 adds another;
exit135 retains and136/137 undo separately. No visible reverse/merge/direction
delta established. **HELD_GESTURE_RECORDED / SEMANTICS_UNRESOLVED**: intended
prompt meaning OPEN, not a remaining tool-timing gate or confirmed app bug.
Manual55 text/full PNG reopened; it does not define Ctrl. Native file version
2.0.0.53437 read. [R03 queue](REMAINING-BRANCHES-20261118-R03.md) supersedes
earlier cursors; do not repeat equivalent gestures/hold sweeps. Helper39 tests
OK, no LaserTubeCam producer/Qt/approval upgrade. Earlier results historical.

## Current survey routing — 2026-11-18

Ctrl **ATTEMPTED / SEMANTICS_UNRESOLVED**, superseding TOOL_GATED:
[native report](../native-evidence/PC-modifier-return-pass-20261118.md).
Approved helper injected Ctrl-left packets4/4 on end/open curves and an existing
boundary; both ordinary/Ctrl split cases add ordinals, arrow readbacks show no
discriminating reverse behavior. Injection is not handler-state proof. Neither
direction reversal, undo-split nor a broken feature is established.
Current queue/status: [matrix](FUNCTION-MATRIX.md) / [CURRENT](../../ui-inspire/CURRENT.md).
[Two remaining questions](REMAINING-BRANCHES-20261118-R02.md); obtain a discriminating native example/gesture before more equivalent packets. No native parity/producer/Qt acceptance upgrade.
Earlier findings and next-cursors below are historical.

Date: 2026-11-16, Asia/Bangkok  
Survey status: `EVIDENCE_READY` for bounded workflow; numerical/producer gates `OPEN`  
Active owner: Part correction behavior survey

## 1. Scope and source identity

- App: `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID `19852`, HWND `134390`; current build not rechecked.
- Manual physical/printed page 55, [E-PC-055](../../ui-reference/tubekit/PART-CORRECTION-R01-source/evidence/E-PC-055.md), text and full PNG opened. PDF SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
- [Native matrix](../native-evidence/PC-06-curve-segment-20261116.md), [fixture](../fixtures/PC-06-curve-segment-fixture.md).
- Raw run `debug_output/part-correction-behavior-pc06-20261116/`, 37 inspected PNGs/35 guarded inputs.
- LaserTubeCam state inherited from [R01 source audit](../../reviews/qt-part-correction/R01-SOURCE-AUDIT-20261115.md); no new source audit or LaserTubeCam app run in this slice.
- Display units mm; model frame, exact picks and parameters unmeasured. Image pixels below are historical observations only.

## 2. Function intent

| Field | Value | Class | Locator |
|---|---|---|---|
| User goal | Divide a curve into portions for separate toolpath editing | `MANUAL` | page 55 |
| Example use | Isolate an arc portion for intersecting-hole processing | `MANUAL` | page 55, example under Merge connecting line |
| Input tested | Current tube end contour and a temporary open wrapping line | `OBSERVED` | native `04`–`20`, `25`–`34` |
| Output | Independently selectable portions with new start ordinals | `OBSERVED` | native `18`, `30`, `32` |
| Representation | Editable segmentation, exact native storage unknown | `INFERRED/OPEN` | selection/Undo evidence only |

## 3. Availability and preconditions

**OBSERVED:** current rotated irregular tube with unchecked row checkbox;
menu enters contour-picking mode directly. A contour need not be selected
before entering the operation. Face interior/background is not a qualifying
pick. Both existing end contour and newly drawn open line were accepted.

**OPEN:** empty library, other profiles, unsupported curves, overlap/layer
visibility, batch/mixed selection, stale/locked Results. No machine/head data
was entered; this does not prove all availability rules.

## 4. Native workflow matrix

| Action | Actual after-state | Evidence |
|---|---|---|
| Choose Curve segment | No modal; contour prompt with Ctrl instruction | `02` |
| Click qualifying contour point | New split marker; mode still active, no Finish | `04`, `07`, `28` |
| Click another point on same contour | Further subdivision, separate Undo entry | `07`–`10` |
| Click background/face interior | No split; same prompt | `03`, `06` |
| Repeat same image-pixel pick | Identical after-frame; no extra marker | `13`=`15` |
| Escape | Exit, `Cancel curve segment` log; splits retained | `08`, `29` |
| Right-click then choose context Cancel | Menu first; exit retains split | `16`, `17` |
| Ordinary click after exit | Individual fragment alone highlighted | `18`, `30`, `32` |
| Undo | One successful split restored per Undo | `09`, `10`, `20`, `34` |

The native matrix records a fresh observation and one action for each step.
There is no separately observed select-contour→select-split-point stage: the
first valid click itself produces the split in these cases.

## 5. Parameter contract

| Parameter | Default/unit | Boundary behavior | Status |
|---|---|---|---|
| Curve pick / split location | model-space location unresolved | click on qualifying contour; background/interior miss | `OBSERVED`, exact mapping `OPEN` |
| Split count / spacing | no numeric control observed | repeated picks create further portions; no equal-spacing rule established | `OBSERVED/OPEN` |
| Ctrl modifier | exact prompt: `hold down the ctrl key to reverse it` | branch not executed; meaning unresolved | instruction `OBSERVED`, behavior `OPEN` |
| Snap / duplicate tolerance | no value exposed | same tested image pixel adds no new visible split | bounded `OBSERVED`, numeric rule `OPEN` |

## 6. Geometry behavior

### Before

- Current `pc03-pentagonal-irregular` / `Free-shaped tube5`, displayed
  `77.274 × 53.302 × 200 mm`, thickness `1.273`.
- Existing tube end contours carry ordinals 1/2; no scratch curve.
- For the open-line branch only, PC-05 creates a temporary visible line from
  image `(800,400)` to `(950,320)`, ordinal 3.

### After

- End-contour picks `(660,505)` and `(650,475)` add separate markers and
  renumber the far contour 2→3→4. A resulting portion can be highlighted alone.
- Open-line pick `(875,360)` adds ordinal 4; the start→split and split→end
  portions can each be highlighted independently after exit.
- Visible curve locus and displayed section envelope appear unchanged.
  Exact coordinates, length conservation and continuity were not measured.
- Display ordinals are not stable IDs or exported topological entities.

| Assertion | Class | Measurement boundary |
|---|---|---|
| Single valid click yields a retained split result | `OBSERVED` | markers + independent selection + Undo |
| Repeated picks subdivide same contour | `OBSERVED` | two new markers, two Undo actions |
| Open line yields two independently selectable portions | `OBSERVED` | selected portions captured separately |
| Same-pixel repeat produces no extra visible split | `OBSERVED` | identical PNG hash and one-Undo restoration |
| Exact model point / parameter / tolerance | `OPEN` | no geometry export |
| Native geometric trimming versus logical split metadata | `OPEN` | UI does not distinguish |

## 7. Metadata and dependency behavior

- Provenance, original IDs→fragment IDs and layer/process inheritance: `OPEN`.
- Separate process editing is a manual use case; not executed in this run.
- Current displayed part accepts picks with row unchecked: `OBSERVED`;
  batch/group scope: `OPEN`.
- Revision/epoch and Result/CAM invalidation/rebuild: `OPEN`.
- Undo per successful split: `OBSERVED`. Redo and Save/Open: `OPEN`.

## 8. Branch matrix

| Branch | Input | Native result | Status |
|---|---|---|---|
| End-contour interior | valid point away from displayed original start | split result, retained after exit | `OBSERVED` |
| Repeated subdivision | second point on same contour | additional independently undoable split | `OBSERVED` |
| Open line | one interior point | two independently selectable portions | `OBSERVED` |
| Duplicate image pixel | same pixel after split | no extra marker; identical after-frame | `OBSERVED`, exact tolerance `OPEN` |
| Non-curve pick | background / planar face interior | no split | `OBSERVED` |
| Escape/context Cancel | completed split(s) | exit retains results | `OBSERVED` |
| Ctrl reverse | not sent | exact meaning unknown | `OPEN` |
| Curve endpoint/corner/seam/arc/spline | not isolated | unknown | `OPEN` |
| Mixed/unsupported/stale/locked | not run | unknown | `OPEN` |

## 9. Algorithm boundary

**MANUAL:** split a curve into multiple editable toolpath portions; manual
process example and Escape/right-click exit.

**OBSERVED:** immediate pick-based subdivision, independent portion selection,
bounded duplicate/no-match handling, retained results after exit and per-split
Undo. Ctrl instruction only.

**INFERRED:** keep the visible locus but alter editable segmentation. Do not
assume solid topology changes or recover TubeKit's proprietary representation.

**PROPOSED LaserTubeCam:** a typed producer should take a captured Part context,
stable curve identity and a resolved model-space pick/parameter; return validated
ordered fragments or a structured no-op/diagnostic. Specify open/closed/seam
policy, endpoint and duplicate tolerance, orientation, provenance, process
ownership and CAM invalidation before implementation. Commit each accepted
split through PC-14 if native per-click semantics are chosen for the target;
exit then ends picking without rolling back earlier accepted splits.

Record any delta from a staged whole-session target contract for later review;
do not mutate prepared/approved packages. No OCCT API/algorithm is selected
here. Geometric trimming may be useful, but application segmentation/process
ownership and Ctrl semantics require evidence and explicit design.

## 10. Acceptance gate

- [x] Manual text/full-page image and fresh native baseline inspected.
- [x] End-contour and open-line successful branches observed.
- [x] Independent fragment selection captured.
- [x] Repeated subdivision, no-match and duplicate-pixel branches captured.
- [x] Escape/context exit and per-split Undo captured; scratch restored.
- [ ] Ctrl reverse and endpoint/corner/seam/arc/spline rules measured.
- [ ] Numerical geometry, provenance/process and Result/CAM effects measured.
- [ ] Redo and Save/Open verified.
- [ ] Typed producer contract, RED/GREEN and offline integration evidence.

Final classification: `MANUAL` + bounded `OBSERVED`; segmentation
interpretation `INFERRED`; numerical geometry/producer/persistence `OPEN`.
Next ordered survey: **PC-07 — Merge connecting line**.
