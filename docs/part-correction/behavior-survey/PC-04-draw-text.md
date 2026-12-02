# PC-04 — Curve tool → Draw text — behavior card

Date: 2026-11-16; updated 2026-11-18, Asia/Bangkok  
Survey status: `EVIDENCE_READY`  
Active owner: Part correction behavior survey  
Native executable/PID/HWND: `C:\RayToolSoftWare\TubeKit\TubeKit.exe` /
`19852` / `134390`

Evidence: [PC-04 native matrix](../native-evidence/PC-04-draw-text-20261116.md)  
Fixture: [PC-04 free-shaped face fixture](../fixtures/PC-04-draw-text-fixture.md)

**18-Nov PC-04-G04 RECORDED BOUNDED:**
[Disrupt ON/OFF return-pass](../native-evidence/PC-04-disrupt-text-20261118.md).
BO8/Arial Black/20mm/layer1/Rotate90 OFF, same placement/camera: OFF selects
all text as one group; ON independently selects B outer and O inner contour.
Eight independent labels2…9 replace group2/child2_1…2_8. One Undo removes the
whole text in either case. No visible automatic bridge/gap is established.
Actual Bridge was OPEN in that18-Nov slice. The19-Nov [GP-10 Bridge card](../../graphic-process/behavior-survey/functions/GP-10-bridge.md) now records disrupted-O two-point Bridge/Clear/Undo/Redo and parameter discriminators; exact internal topology remains OPEN; no pre-existing hole/bridge on
the tube is required to observe the grouping effect. Overall E1_NATIVE_PARTIAL.

## 1. Intent

### MANUAL

Draw text adds user-configured text to a part surface. The user chooses a font,
enters text, chooses a layer and style, confirms, then clicks the placement
location. Source: printed/manual page 54, evidence `E-PC-054`.
The dialog image says `打散文字（需要桥接时请打散文字）`: break apart text
when Bridge is needed. It does not specify a bridge construction algorithm.

### OBSERVED

TubeKit's Curve tool → Draw text opens `Insert wrapping text`. Confirm enters a
surface-placement mode. A click on the visible face creates text outlines; Undo
removes the result. Rotate 90° visibly changes orientation. Clicking outside the
face is a no-op, and Escape cancels the placement mode. The18-Nov matched
pair shows Disrupt OFF grouped text selection versus ON independent
outline/counter selection; see the return-pass for the precise fixture.

### INFERRED / OPEN

The result is consistent with a font glyph run projected/wrapped onto a selected
face. Grouped-versus-independent contour selection is observed; internal
group storage is inferred. Exact outline generation, surface parameterization,
actual Bridge construction,
layer/process ownership, source identity, CAM invalidation and persistence are
not recoverable from the UI alone.

## 2. Preconditions

- **Current context:** an imported/current part with a selectable visible face;
  the explicit row checkbox was not required in this run.
- **Geometry:** the accepted irregular free-shaped section was accepted for
  placement.18-Nov BO8 glyph counters isolate grouping on a plain face;
  a pre-existing bridge/hole on the tube is not a demonstrated prerequisite.
- **Dialog:** the run used saved values `Arial Black`, `truyentu`, `20 mm`,
  layer `1`; the dialog visibly exposes Font, Text, Height, Layer, Rotate 90°,
  Disrupt text (when bridging), preview, Confirm and Cancel.
- **Invalid/empty behavior:** a click outside the visible face produced no
  change; unsupported/empty/stale/locked behavior remains `OPEN`.

## 3. Native workflow observed

| Step | Action | Result | Class |
|---|---|---|---|
| 1 | Open Curve tool | Eight entries including Draw text | `OBSERVED` |
| 2 | Choose Draw text | `Insert wrapping text` dialog opens | `OBSERVED` |
| 3 | Confirm default values | Modal closes; dotted preview enters placement mode | `OBSERVED` |
| 4 | Click visible planar face | Text outline is created and remains visible | `OBSERVED` |
| 5 | Undo | Text is removed; log records `Undo: Draw text` | `OBSERVED` |
| 6 | Reopen, check Rotate 90°, Confirm and place | Text is visibly rotated on the face | `OBSERVED` |
| 7 | Click outside face in placement mode | No visible geometry change | `OBSERVED` |
| 8 | Escape | Placement mode exits without a text result | `OBSERVED` |
| 9 | Cancel from dialog | No text result | `OBSERVED` |

The fallback PNGs were inspected at native size. Native CUA remains
`UNVERIFIED`; no source file, Save/Open or hardware action occurred.

## 4. Parameter contract

| Parameter | Default | Unit | Range/step | Boundary behavior | Evidence |
|---|---|---|---|---|---|
| Font | `Arial Black` in this session | font family | list visible; exact list open | persisted when dialog reopened | `02`, `26` |
| Text | `truyentu` in this session | Unicode/string | nonempty assumed; entry not changed by fallback | exact validation open | `02` |
| Height | `20` | mm | numeric combo; range open | no boundary run | `02` |
| Layer | `1` | layer ID | combo; manual example shows 2 | remapping/ownership open | `02`, `E-PC-054` |
| Rotate 90° | unchecked initially | boolean | checked/unchecked | checked state persisted on reopen; orientation changed after placement | `11`, `13`, `26` |
| Disrupt text (when bridging) | unchecked in16-Nov run; saved ON at18-Nov entry | boolean | checked/unchecked | OFF grouped selection; ON independent outer/counter selection; one text Undo either way | [18-Nov params11/18, selects14/21/22](../native-evidence/PC-04-disrupt-text-20261118.md) |
| Placement point | none before Confirm | model/surface pick | visible face | outside-face click is no-op | `03`, `34` |

## 5. Geometry contract status

### Before

- Free-shaped current section displayed `77.274 × 53.302 × 200 mm`, thickness
  `1.273`.
- No text feature was visible in the final clean baseline.

### After

- A valid face click produced visible `truyentu` outlines on the face.
- Rotate 90° produced a visibly orthogonal/in-plane orientation.
- Undo removed the result. Exact glyph edges, face coordinates, seam and
  projected 3-D endpoints were not available.

| Rule | Classification | Status |
|---|---|---|
| Confirm stages placement before mutation | `OBSERVED` | bounded preview captured |
| Valid face click creates text | `MANUAL/OBSERVED` | successful branch captured |
| Outside-face click is a no-op | `OBSERVED` | after-frame unchanged before Escape |
| Rotate 90° changes orientation | `OBSERVED` | visual only |
| Disrupt changes text contour grouping | `OBSERVED` | matched BO8 OFF/ON labels and independent picks recorded18-Nov |
| Disrupt automatically creates bridge/gap | `OPEN` | not established by manual; no visible new bridge/gap in matched pair; actual Bridge command not run |
| Font outlines and surface mapping | `INFERRED/OPEN` | no native geometry export |

## 6. Metadata and dependency behavior

- Source ID/provenance before → after: `OPEN`.
- Layer/process/intersection ownership: `OPEN`.
- Scope/current-part rule: current displayed part accepted; exact checkbox and
  multi-selection semantics `OPEN`.
- Revision/epoch, Result/CAM invalidation and rebuild: `OPEN`.
- Undo: observed for each placed text result. Redo and Save/Open: `OPEN`.

## 7. Branch matrix

| Branch | Fixture/input | Native result | Candidate target result | Status |
|---|---|---|---|---|
| Qualifying input | current irregular face, default text | text outlines created | typed text-surface candidate | `OBSERVED/OPEN` |
| Rotate 90° | same face, Rotate 90° checked | rotated text result | orientation flag in candidate | `OBSERVED/OPEN` |
| Disrupt on plain face | BO8 glyph counters, same placement OFF/ON | OFF picks whole run; ON picks B outer and O inner independently | preserve explicit grouping mode; Bridge geometry is separate | `OBSERVED`, bounded18-Nov |
| Outside face | placement click in black viewport | no-op | structured placement miss/no-op | `OBSERVED` |
| Cancel/Escape | dialog cancel or placement Escape | no text result | staged draft discarded | `OBSERVED` |
| Mixed selection | not run | unknown | preserve unrelated parts | `OPEN` |
| Unsupported face/profile | not run | unknown | structured diagnostic | `OPEN` |
| Stale/locked Result | not run | unknown | PC-14 guarded rejection | `OPEN` |

## 8. Candidate LaserTubeCam boundary

1. Capture a unique `PartContext` and a valid model-space surface pick.
2. Resolve font family and glyph outlines in an application/font layer; keep
   text layout, baseline, height and Rotate 90° explicit.
3. Map glyph contours to the selected tube face with a measured parameterization
   and seam policy. Keep open/closed contour meaning explicit.
4. Preserve text grouping versus independent contour selection according to
   Disrupt. Specify actual Bridge geometry separately if that workflow is
   later requested; do not invent a stencil-gap producer from this checkbox.
5. Preserve stable source identity, layer/process ownership and affected-part
   IDs; invalidate dependent CAM Results.
6. Commit the validated candidate only through
   `DocumentController::commitPartCorrection()` (PC-14).

This is a LaserTubeCam proposal, not a claim about TubeKit's proprietary
implementation. `ISurfaceMapper` exists in the source tree, but the source
audit confirms there is no font-outline, text-to-contour, placement or feature
insertion producer wired to Part correction.

Final classification: `MANUAL` + `OBSERVED` for the bounded dialog/placement/
orientation/no-op workflow, with `INFERRED` font-to-surface interpretation;
producer geometry, actual Bridge construction, provenance, dependencies and persistence
remain `OPEN`.
