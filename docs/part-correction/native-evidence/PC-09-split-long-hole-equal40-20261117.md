# PC-09 — Split long hole — Equal40 follow-up

Date: 2026-11-17, Asia/Bangkok. Track: E1 behavior survey.
This is a bounded follow-up to the recognized rectangular-tube precision run;
it does not define an algorithm, OCCT operation, producer, or Qt implementation.

## Scope and identity

- Native app: `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID `19852`, main
  HWND `134390`, title `EmpowerTubekit`.
- Fixture: `debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-long-v2-returnpass.step`;
  SHA256 `C046000D4B862D1F03A4768287822271448F97F7A9DF9A430A1D71CBE2085F80`.
- Import context: Tube extension **Z**; native header recognized
  rectangular tube `80×80`, `R0`, thickness `2`, length `200 mm`.
- Selected context: `Currently displayed / Selected`; Part list and Nest list
  unchecked. The selected contour was the H125 branch from the precision run.
- Native screenshot transport timed out on bounded retry and reset. Native AX
  remained readable, but AX click returned `coordinate input geometry is
  unavailable`; the mutation and cleanup used the already authorized,
  exact-executable Pillow/GDI fallback. This is not native Computer Use parity.

## Observed workflow

1. The `Long hole segmentation` dialog opened with `Equal parts` selected.
   The entry dialog was captured as `17-dialog-fresh.png` and the Equal mode
   state as `18-equal.png`.
2. AX `setValue` set **Segment length = 40 mm**. The dialog capture
   `19-dialog-equal40.png` shows Equal parts, `40 mm`, tolerance `5.1 mm`,
   and the same selected-only scope. No process was assigned.
3. Confirm produced a visible mutation without an immediate `Cancel` in the
   log. `20-result-equal40.png` shows additional start/divider labels and a
   changed selected-hole topology. The unselected hole remained visibly whole.
4. One Undo was sent from the fresh fallback capture. `21-undo-equal40.png`
   shows the Equal40 mutation removed; AX log contains
   `Undo: Split long rectangular holes`.
5. A second, separately captured fallback Undo removed the scratch import.
   `23-after-undo-import.png` shows the original Circle Result scene; AX log
   ends with `Undo: Add from file`, and the Part table contains only the
   original Circle D100 rows. No further Undo was sent.

## Evidence files

| Image | SHA256 | Meaning |
|---|---|---|
| `debug_output/pc09-equal-followup-20261117/19-dialog-equal40.png` | `C2CBD27330668C4C1E557CCFBCD066C6C976B5E6ECE9B374A26338C1725634A0` | Equal40 form |
| `debug_output/pc09-equal-followup-20261117/20-result-equal40.png` | `D0457E1553ADC1B8F0614B7CCF7170C51B556AD9683F641A30696D5F2DE7486E` | after Confirm |
| `debug_output/pc09-equal-followup-20261117/21-undo-equal40.png` | `F5844AF4941521D673961832F6616ED32ED31F864238F21155686709C69D0A00` | after Undo split |
| `debug_output/pc09-equal-followup-20261117/22-before-undo-import.png` | `1D6FAF9F906C95C3CCF4B53C50A990E4B4AED6734C10E2820D084C5CD9CB2A34` | fresh cleanup source |
| `debug_output/pc09-equal-followup-20261117/23-after-undo-import.png` | `B6FEF10EA4CCBFB650CAEBD2CD41555DC442954F2BA35B3F5C65334B99C2D46C` | original Result restored |

All five images were opened. The PNGs and sidecars record the exact TubeKit
window identity, bounds `1364×726`, fallback method, and source/after hashes.

## Behavior classification

- **OBSERVED:** Equal40 Confirm creates a reversible mutation on the recognized
  rectangular-tube fixture; the visible start-label topology changes.
- **OBSERVED:** one Undo removes that mutation; a second Undo removes the
  scratch import and restores the original displayed Result.
- **OPEN:** exact fragment count for Equal40, exact segment lengths, the Equal
  count/rounding formula for arbitrary ratios, C-common-edge ownership/order,
  endpoint coordinates, process remap/provenance, Result/CAM invalidation,
  scope branches, and Save/Open persistence.
- **INFERRED (not accepted as proof):** the additional labels are consistent
  with multiple Equal40 fragments, but the raster does not establish a count
  or any `ceil`, `floor`, or nearest-rounding policy.

## Side effects and boundary

No source, STEP/TCL fixture, approved/prepared package, LaserTubeCam process,
Qt/C++ code, build, test, Save, Export, or machine operation was changed.
TubeKit PID `19852` and LaserTubeCam R51 PID `22856` remain user-owned/open.
The visible scene is restored; internal undo/log/focus history is not claimed
identical to the pre-run state.

**Next:** continue the PC-09 behavior gaps (general Equal ratio/range and exact
C-edge/coordinate behavior) before any producer or algorithm work.
