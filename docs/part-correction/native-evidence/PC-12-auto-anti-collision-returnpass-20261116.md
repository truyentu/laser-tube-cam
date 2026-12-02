# PC-12 — Auto anti-collision — return-pass native evidence

Date: 2026-11-16, Asia/Bangkok. Track: E1 behavior survey only.

## Scope and transport

This supplement extends
[PC-12-auto-anti-collision-20261116.md](PC-12-auto-anti-collision-20261116.md).
TubeKit remained the user-owned `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID
19852, main HWND 134390. Native screenshot transport remained `UNVERIFIED`;
the authorized exact-app Pillow/GDI fallback supplied the inspected frames and
guarded inputs. AX was used only for current-window inspection and numeric field
readback.

## Controlled failure branch

After the PC-09 fixture was undone, the recognized `pc10-narrow-wide`
rectangular tube (80 × 80 × 200 mm, R0, thickness 2) was current. The Auto form
opened with head `BC.BM03E.1002`, Follow height 1 mm, allowance 1 mm and
deviation distance 20 mm. A return-pass probe changed **Cutting head allowance
to 50 mm** and submitted **Current section group**.

| Step | Observation | Evidence |
|---|---|---|
| Form with extreme allowance | Form accepts and displays `50.` / 50 mm; no validation error before submit | `56-auto-form-pc10.png`, `57-auto-allowance50.png` |
| Auto correct | No corrected vector was displayed; TubeKit opened a warning dialog | `58-auto-allowance50-result.png`, AX modal inventory |
| Warning text | `There are parts that have failed to be modified, please confirm!` | `59-pc12-warning-allowance50.png` |
| Warning confirm | Warning closes; log appends `Failed to modify parts: Rectangular tube Width80 X Height80 X R0 Thickness2`, then `Cancel:Auto anti-collision` | `60-pc12-warning-confirmed.png`, AX log readback |

This is a native failure/feedback branch for an extreme parameter. It does not
prove that the normal head solver corrected a collision, and it does not identify
whether the failure is caused by the artificial allowance, the R0 geometry, or
another eligibility rule.

## Cleanup and state boundary

The allowance was set back to 1 mm and verified in a freshly reopened Auto form
(`62-auto-restore-form.png`, `63-auto-restore1.png`), then the form was closed.
Normal vector display was toggled off after inspection (`65-display-menu-clean.png`
→ `66-clean-main.png` → `67-display-menu-off.png` → `68-clean-final.png`). The
final main view has no modal/menu, the recognized PC-10 tube is visible, and no
new import or save/export was performed.

## Classification and limits

- `MANUAL`: Auto anti-collision modifies contour vectors using head geometry,
  follow height, allowance and deviation distance; the associated simulation 3D
  model is explicitly excluded from interference detection by the native warning.
- `OBSERVED`: numeric allowance entry, warning dialog, failed-part diagnostic,
  `Cancel:Auto anti-collision` log, and restoration to 1 mm.
- `OPEN`: qualifying collision fixture, before/after corrected vectors, exact
  head-envelope/sweep rule, normal numeric limits, current/all scope semantics,
  metadata/Result/CAM invalidation, Undo/Redo and Save/Open persistence.

No source, Qt, LaserTubeCam build, producer, approval package, or hardware
operation was changed. The final inspected frame is `68-clean-final.png` with
SHA256 `d690f3500302785809c1d0a37fd8510ebbe0410ede160907b32f311e05c64c24`.
