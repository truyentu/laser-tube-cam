# PC-09 — Split long hole — Equal ratio/range probe

Date: 2026-11-17, Asia/Bangkok  
Track: PC-R01-E1 native behavior survey. This evidence records TubeKit
behavior only; it does not select an algorithm, OCCT operation, producer or Qt
implementation.

## Scope and identity

- Native app: `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID `19852`, main
  HWND `134390`, title `EmpowerTubekit`.
- Scratch STEP source:
  `debug_output/pc09-equal-ratio-20261117/pc09-rect-tube-z-equal-ratio-135-145.step`.
- TubeKit-open copy (the fallback helper's allowed fixture scope):
  `debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-equal-ratio-135-145-20261117.step`.
- STEP SHA256 (both copies):
  `F809252C302C4FCEB79AC2A1474BA416405C1EEA8D5DEF966197D19ECBC56868`.
- Geometry source: shell 80×80×200 mm, wall 2 mm, R0; two 10 mm-wide
  side-face holes with axial spans `L=135` and `L=145` mm.
- Import route: Tube extension **Z**. TubeKit header after import:
  `Rectangular tube Width80 X Height80 X R0 X Thickness2 X Length200`.
- Scope in dialog: Currently displayed / Selected; Part list and Nest list
  unchecked.
- Native screenshot transport remained **UNVERIFIED** after the earlier
  bounded timeout/recovery. The authorized exact-app Pillow/GDI fallback was
  used for capture and one-action input; every relevant after-frame was opened.

## Manual anchor

The manual (TubeKit.pdf, printed pages 57–58, section 6) describes Split long
hole as dividing a long hole in the OEM Y direction into multiple cutting
segments using a C-type common-edge strategy. It states that a final remainder
smaller than tolerance merges into its predecessor. The manual does not state
whether Equal parts chooses `floor`, `nearest` or `ceil` when `L/segment` is
non-integral.

## Controlled Equal probe

The dialog was run with `Equal parts`, Segment length `40 mm`, tolerance
`0.10 mm`, and the selected-only scope.

| Hole fixture | Ratio `L/40` | Candidate counts | Native visible result | Classification |
|---|---:|---:|---|---|
| H135 | 3.375 | floor=3, nearest=3, ceil=4 | Four start labels on the selected contour (`3,4,5,6`); one resulting fragment could be clicked and selected independently | **OBSERVED: 4 fragments** |
| H145 | 3.625 | floor=3, nearest=4, ceil=4 | Four-label mutation on the selected contour; the selected-only mutation was then undone | **OBSERVED: consistent with 4 fragments** |

For H135, the first run used a dialog value entered as `0.1`; the run was
repeated after setting and visually confirming the field as `0.10`. Both runs
produced the same four-label result. This removes the earlier ambiguity about
the displayed decimal entry from the rounding probe.

The unselected hole stayed unchanged in each run. H135's selected fragment was
independently selectable after the split (`43-fragment-pick.png`), supporting
real topology/selection mutation rather than a label-only repaint.

## Evidence images

All listed PNGs were opened at native size and their JSON sidecars/hash checked.

| Image | SHA256 | Meaning |
|---|---|---|
| `20-dialog-135-eq40-t0p1.png` | `11D0E1FB45ABDAD7910D2EDFC165AEF17846E7AEE40AB9B57F5B021AF04F1304` | H135 Equal40 dialog |
| `21-result-135-eq40-t0p1.png` | `E7CB1C0AE008243EA40948D8A005C94ED889405282052731710964A8E7952899` | H135 first result; labels 3–6 |
| `30-dialog-145-eq40-t0p10.png` | `EF60B8858308CDB2C55AD71DA6E986D1331A2476BCB1139C187B1F4C22B50155` | H145 Equal40, tolerance 0.10 |
| `31-result-145-eq40-t0p10.png` | `4BCDE27191A46AB2F6C8DFBF7F56F69095FF779107B6CB05F421BCB21AB21421` | H145 result |
| `40-dialog-135-eq40-t0p10.png` | `EF60B8858308CDB2C55AD71DA6E986D1331A2476BCB1139C187B1F4C22B50155` | H135 repeated dialog, tolerance 0.10 |
| `41-result-135-eq40-t0p10.png` | `E207CB859BB16EEF18A36AB106482CB94062CCC037C3676E18E7176333C75A96` | H135 repeated result; labels 3–6 |
| `43-fragment-pick.png` | `A9AC896BCFB57E6C2F94145AAA889E03BDF997BEE22909C30369F9FE2DE704DE` | Independent selection of one H135 fragment |
| `47-after-undo-import.png` | `44EE617491DF865F258082716E8A7A7CBDCC6F0D30FC423536207A0F28BAE29F` | Original Circle Result restored |

Raw run folder: `debug_output/pc09-equal-ratio-20261117/`.
Read-only QA report: `debug_output/pc09-equal-ratio-20261117/DOC-QA-r01.json`
(`PASS`: 47 PNGs, every sidecar hash matches, source/copy STEP hashes match).

## Interpretation boundary

- **OBSERVED:** On this recognized rectangular-tube fixture, Equal40 with
  `L=135` produces four independently selectable segments. H145 shows the same
  four-label pattern. Confirm creates a visible reversible mutation; one Undo
  removes each split and a final Undo removes the scratch import.
- **INFERRED:** `135/40=3.375` yielding four segments is compatible with a
  `ceil(L/segment)` count policy and rules out `floor` and `nearest` for this
  tested branch. This is not a general OEM formula proof.
- **OPEN:** exact native segment lengths and endpoints; C-common-edge ownership
  and order; frame/coordinate mapping; whether the count is literally `ceil`
  for every ratio/range; tolerance interaction outside this Equal case;
  invalid numeric policy; process remap/provenance; Part/Nest/Result scope;
  Result/CAM invalidation; Save/Open persistence.

No Save/Export, source/build/test, LaserTubeCam QA, producer or algorithm work
was performed. TubeKit PID 19852 and LaserTubeCam R51 remained user-owned/open.
