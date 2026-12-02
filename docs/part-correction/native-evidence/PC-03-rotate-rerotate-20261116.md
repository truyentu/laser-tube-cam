# PC-03 — Rotate section / Re-rotate — native behavior matrix (E1)

Date: 2026-11-16, Asia/Bangkok  
Scope: TubeKit Part correction only. This is native evidence, not Qt
implementation acceptance.

## Evidence boundary

- **Manual:** printed page 53, evidence [E-PC-053](../../ui-reference/tubekit/PART-CORRECTION-R01-source/evidence/E-PC-053.md); full page image `../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-053.png` was opened.
- **Native app:** `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID `19852`, main HWND `134390`, title `EmpowerTubekit`, outer bounds `[6,0,1370,726]`.
- **Transport:** user-authorized exact-app Pillow/GDI fallback. Native CUA screenshot transport remains `UNVERIFIED`.
- **Run directory:** `debug_output/part-correction-behavior-pc03-20261116/`; all listed PNGs were opened at native size after capture.
- **Fixtures:** rectangular `pc02-asymmetric-mirror` for rejection; [PC-03 pentagonal irregular fixture](../fixtures/PC-03-rotate-rerotate-fixture.md) for the accepted branch.

Primary inspected PNG hashes:

- Rectangle rejection prompt: `02-rotate-rect-prompt.png` / `05-rerotate-rect-prompt.png`, SHA256 `C3E01111DA8E3EA17F9F36A935B9A0E28E14BB11BBCC6B52A2D8E4E6DDFEA0CB`.
- Irregular dialog default: `17-rotate-dialog.png`, SHA256 `A0E426F61B28177328FA9E2F2D33254701B03E8829915330D5B6892D21282290`.
- Edge selection total `135°`: `18-edge-left-selected.png`, SHA256 `921540E50B844C0E47B63471E7A08EAF83614C8EB79F48C209A870CF0B9FCC96`.
- Right edge total `225°`: `23-edge-right-selected.png`, SHA256 `557E26A674195A5C8B60D28518787D6ED0D228968E5D7FB908126AA67CFD7152`.
- Additional angle and clockwise: `32-angle30-clockwise.png`, SHA256 `63AC67753C56F92591A9CEA5B7BFCA2348BF7DA981D1A7A97C6748DC5D6BF10B`.
- Anticlockwise return: `33-angle30-anticlockwise.png`, SHA256 `496FF7A6C5F1609778642B2F0C992B538C4F313C810FF7E60229676BABCF1208`.
- Confirmed mutation: `34-rotate-confirmed.png`, SHA256 `2F351FED6DC95FC421AE425CAEA7D0406F6F9A84BAA76D7D44794E68D70C654A`.
- Re-rotate mutation: `37-rerotate-success-try.png`, SHA256 `36DA57088A14154E9C5F420E56CCBA3C1A30578B216F83E32AAF9C917A76B671`.
- Rotate dialog after re-rotate: `40-rotate-after-rerotate-dialog.png`, SHA256 `B5DADB8CE0B92CDD6BCC71737B4E553141E8BE1EE9C2DAC069BDC5717C99E95F`.

## MANUAL

Page 53 describes a section-rotation dialog for irregular profiles. It shows a
section selector, thumbnail, **Additional angle**, counter-clockwise and
clockwise controls, **Total rotation angle**, tips, Confirm and Cancel. The
manual text says clicking an edge makes that edge face upward and calls
Re-rotate an additional-angle operation. Example values are OEM examples, not
target defaults or algorithm validation.

## OBSERVED native sequence

| Step | Action and observed result | Evidence |
|---|---|---|
| 1 | On a current rectangular `pc02-asymmetric-mirror` part, Section correction → **Rotate section** opened a `prompt` dialog with exact text `Please select an irregularly shaped section part that has not been sampled!`; acknowledging it returned to the same main frame. | `02-rotate-rect-prompt.png`, `03-after-rotate-reject.png` |
| 2 | On the same rectangular part, **Re-rotate** produced the identical prompt and no visible mutation. | `05-rerotate-rect-prompt.png`, `06-after-rerotate-reject.png` |
| 3 | Imported `pc03-pentagonal-irregular.step` with Profile checked and explicit X. TubeKit displayed `Free-shaped tube1 Width80 X Height45 X Thickness1.273 X Length200`; no tree checkbox was checked. | `13-axis-x.png`, `14-imported-irregular.png`, `15-irregular-baseline.png` |
| 4 | Rotate section opened titled `Section rotation`. The dialog showed one section selector, an irregular thumbnail with a red reference marker, Angle `0°`, Anticlockwise/Clockwise, Total rotation angle `0°`, tips, Confirm and Cancel. | `17-rotate-dialog.png` |
| 5 | Clicking a left slanted thumbnail edge staged a new orientation and changed Total rotation angle to `135°`; no main document mutation occurred while the dialog stayed open. | `18-edge-left-selected.png` |
| 6 | Cancel returned to a byte-identical main capture; the imported part stayed `80 × 45 × 200 mm`. | `19-cancel-rotate.png` (same hash as `14-imported-irregular.png`) |
| 7 | Reopened Rotate section and clicked the opposite slanted edge. Total rotation angle became `225°`. | `22-rotate-right-dialog.png`, `23-edge-right-selected.png` |
| 8 | The Angle editor opens a calculator keypad. Setting the field to `30`, closing the keypad, then clicking **Clockwise** changed Total rotation angle `225° → 255°` and rotated the thumbnail. | `24-angle-dropdown.png`, `30-angle30-committed.png`, `31-keypad-closed.png`, `32-angle30-clockwise.png` |
| 9 | Clicking **Anticlockwise** with Angle `30°` changed Total rotation angle `255° → 225°` and restored the previous staged thumbnail orientation. | `33-angle30-anticlockwise.png` |
| 10 | Confirm committed the irregular section. The log appended `Command: Rotate section`; the current part changed from `Free-shaped tube1 Width80 X Height45` to `Free-shaped tube3 Width58.69 X Height58.69`, while length `200 mm` and thickness `1.273` remained displayed. | `34-rotate-confirmed.png`, `35-after-rotate-main.png` |
| 11 | Selecting **Re-rotate** on the already corrected current part did not open a dialog; it directly appended a second `Command: Rotate section` and changed the current part to `Free-shaped tube5 Width77.274 X Height53.302 X Thickness1.273 X Length200`. | `36-section-menu-rerotate-success.png`, `37-rerotate-success-try.png` |
| 12 | Opening Rotate section after that Re-rotate showed the current `Free-shaped tube5 Width77.274` section with Angle `0°` and Total rotation angle `0°`; Cancel left the main geometry unchanged. | `40-rotate-after-rerotate-dialog.png`, `41-cancel-after-rerotate-dialog.png` |

The native log therefore distinguishes the staged dialog command from the
direct Re-rotate command only by the resulting state: both append the text
`Command: Rotate section`.

## Geometry observations

The UI does not expose the transformed 3-D coordinates or source topology.
Observed displayed bounds were:

| State | Displayed section | Length | Evidence class |
|---|---|---:|---|
| Imported | Free-shaped tube1, `80 × 45`, thickness `1.273` | `200` | `OBSERVED` |
| After Confirm at total `225°` | Free-shaped tube3, `58.69 × 58.69`, thickness `1.273` | `200` | `OBSERVED` |
| After Re-rotate | Free-shaped tube5, `77.274 × 53.302`, thickness `1.273` | `200` | `OBSERVED` |

The width/height changes are displayed-section bounds after orientation, not a
proof that TubeKit changed physical wall thickness or the source STEP geometry.
Exact edge-to-frame mapping, profile normal, seam, and source-ID transform are
`OPEN`.

## Classification

- **MANUAL:** irregular section; click an edge to orient it upward; additional angle with CW/CCW; Confirm/Cancel; Re-rotate is an additional rotation; tips mention current-part default and Ctrl+Z/Ctrl+Y.
- **OBSERVED:** rectangular rejection; accepted free-shaped fixture; dialog controls; edge clicks produce total angles `135°`/`225°`; `Clockwise` adds `30°`, `Anticlockwise` subtracts `30°`; Confirm mutates current section and log; Re-rotate directly mutates the current eligible section without showing the dialog; Cancel is a no-op.
- **INFERRED:** Rotate section stores an orientation correction in the current part; Re-rotate likely re-applies or advances a stored correction state, but the proprietary state transition is not recoverable from the UI alone.
- **OPEN:** exact angle sign/frame convention; how edge hit maps to the selected profile edge; source IDs/provenance; layer/process ownership; Result/CAM invalidation; undo/redo; Save/Open persistence; multi-section selector; stale/locked results; mixed selection; behavior after a fresh imported irregular part with Re-rotate before any Rotate commit.

## Producer consequence

This evidence is sufficient to define a candidate producer boundary but not to
choose an OCCT transform or claim OEM parity. LaserTubeCam still has no
operation-specific PC-03 producer; the existing PC-14 transaction boundary is
only a commit guard. Do not implement from the displayed bounds alone.
