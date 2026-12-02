# PC-09 — Split long hole — return-pass native evidence

Date: 2026-11-16, Asia/Bangkok. Track: E1 behavior survey only.

## Scope and transport

This is a return-pass supplement to
[PC-09-split-long-hole-20261116.md](PC-09-split-long-hole-20261116.md).
TubeKit was the user-owned `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID
19852, main HWND 134390. Native CUA AX remained readable, but native screenshot
transport stayed `UNVERIFIED` after the bounded retry/reset policy. The actual
inputs and PNGs below used the already authorized, exact-app Pillow/GDI helper
scoped to that executable. Every source and after-frame was freshly captured and
visually opened before the next action.

Raw evidence: `debug_output/part-correction-returnpass-20261116/`.

## Return-pass observations

The fresh imported scratch part was the PC-09 v2 axial fixture. TubeKit still
classified it as `Flat steel Width200 × Thickness80 × Length80`; that classifier
is therefore not a qualifying rectangular-tube proof. The selected long
rectangular contour nevertheless produced a visible principal result in the
same TubeKit session, so the result establishes UI/geometry behavior of the
segmentation command while the eligibility boundary remains open.

| Case | Form values | Result | Evidence |
|---|---|---|---|
| Equal, divisible | `equal parts`, 5 mm, tolerance 0.1 mm | Green segmented geometry; log has `Command: Split long rectangular holes` without immediate `Cancel` | `13-success-split-z-5mm.png`, `24-result-retry5.png` (earlier bounded run) |
| Equal, default-like no-op | `equal parts`, 20 mm, 0.1 mm | No visible delta; command followed by `Cancel` | `31-dialog-eq20dot0.png`, `32-result-eq20dot0.png` |
| Max length, too large | `max length`, 20 mm, 0.1 mm | No visible delta; command followed by `Cancel` | `35-dialog-max-open.png`–`37-result-max20.png` |
| Max length, qualifying for this contour | `max length`, 5 mm, 0.1 mm | Green segmented geometry; command remains successful with no immediate `Cancel` | `40-dialog-max5-open.png`, `41-dialog-max5.png`, `42-result-max5.png` |
| Equal, remainder at/under tolerance probe | `equal parts`, 9.9 mm, 0.1 mm | No visible delta; command followed by `Cancel` | `47-dialog-eq9p9.png`, `48-result-eq9p9.png` |
| Equal, remainder above tolerance probe | `equal parts`, 9.8 mm, 0.1 mm | Green segmented geometry; command remains successful with no immediate `Cancel` | `51-dialog-eq9p8.png`, `52-result-eq9p8.png` |

The 9.9/9.8 pair is the first controlled remainder boundary probe on this
fixture. It is consistent with the manual statement that a final remainder
shorter than tolerance is merged into its predecessor; the exact source
contour length and strict/inclusive comparison are still not measured from
native vector coordinates, so the boundary is recorded as `OBSERVED + OPEN`,
not as a general formula.

Each successful return-pass result was undone once with the native Undo command:
`43-undo-max5.png` and `53-undo-eq9p8.png`. The imported v2 fixture was then
removed with one more Undo (`54-undo-pc09-import.png`), returning the visible
current context to the recognized `pc10-narrow-wide` rectangular tube.

## Classification and limits

- `MANUAL`: the operation divides long holes along OEM Y, uses C-type common
  edges, and merges a final remainder below tolerance.
- `OBSERVED`: equal/max controls, successful visible green segmentation, no-op
  at an oversized segment, and the 9.9/9.8 tolerance probe.
- `INFERRED`: the 9.9/9.8 pair suggests a remainder threshold at or near the
  displayed 0.1 mm tolerance.
- `OPEN`: exact recognized-tube/long-hole classifier, native contour length,
  segment count/placement, C-common-edge geometry, process remap, provenance,
  Result/CAM invalidation, persistence, and mixed scope behavior.

No source, Qt, LaserTubeCam build, producer, approval package, or hardware
operation was changed. Final inspected frame is `68-clean-final.png` (SHA256
`d690f3500302785809c1d0a37fd8510ebbe0410ede160907b32f311e05c64c24`); TubeKit
remained open for the following PC-12 return-pass.
