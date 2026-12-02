# PC-09 Split long hole â€” native evidence matrix

Date: 2026-11-16. TubeKit PID `19852`, HWND `134390`; authorized GDI fallback; native CUA `UNVERIFIED`. Manual PDF SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.

Raw run: `debug_output/part-correction-behavior-pc09-20261116/`; follow-up recognized-tube/classifier probe: `debug_output/pc09-long-matrix-20261116/`. Final clean PNG for the follow-up is `66-after-undo-long-narrow.png` (the earlier clean baseline remains `62-final-restored.png`).

| ID | Observation | Classification |
|---|---|---|
| UI-01 | Curve menu includes Split long hole | `OBSERVED` |
| UI-02 | Form title, three scope groups, equal/max controls and Confirm/Cancel | `OBSERVED` |
| UI-03 | Defaults equal/20 mm/0.1 mm and process-loss warning | `OBSERVED` + `MANUAL` |
| N-01 | No selected feature Confirm â†’ log `Command: Split long holes`, then `Cancel`; no visible edit | `OBSERVED` no-op |
| N-02 | Two long contours selected on scratch import classified `Flat steel`; Confirm â†’ same no-op | `OBSERVED` blocker, not unsupported-rule proof |
| N-04 | PC-10-derived `Rectangular tube 80 × 80 × 200`, H-wide 10 mm contour selected; `equal parts / 5 mm / 0.1 mm` Confirm â†’ same no-op | `OBSERVED` recognized-tube short/non-qualifying branch; not a segmentation rejection proof |
| N-05 | 120/125 mm, 0.20 mm-width long-narrow probe classified `Flat steel`; selected contour + 5 mm Confirm â†’ same no-op | `OBSERVED` classifier blocker |
| N-03 | Max length radio visible; numeric keypad popup clipped; temporary edit canceled | `OBSERVED` UI only |
| C-01 | Three scratch Add-from-file entries removed with native Undo; original irregular part restored | `OBSERVED` cleanup |
| C-02 | Follow-up long-narrow Add-from-file entry removed with one native Undo; retained PC-10 context visible again | `OBSERVED` cleanup |

No qualifying native segmentation producer, geometry success, process remap, persistence or CAM evidence was obtained. The recognized-tube run establishes only that a 10 mm contour is a no-op under the selected parameters; it does not establish the long-hole eligibility threshold. Do not use this matrix as parity acceptance.

