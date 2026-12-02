# PC-09 — Split long hole — C-edge / coordinate behavior

Date: 2026-11-17, Asia/Bangkok. Track: PC-R01-E1, native behavior only.
No algorithm, OCCT operation, producer, TDD or Qt change is selected here.

## Source and controlled case

- Manual: [TubeKit.pdf](../../raytools/TubeKit.pdf), physical/printed57–58,
  section6. Text and both full page PNGs were read/opened again in this run.
  PDF SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
- Native executable: `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, existing user
  PID19852, main HWND134390, title `EmpowerTubekit`, image1364×726.
  The successful second 2D editor was HWND4788784, title `2D editing`,
  rect[156,36,1344,768], image1188×732. Build/About not rechecked.
- Reused STEP from the [Equal-ratio run](PC-09-split-long-hole-equal-ratio-20261117.md):
  `debug_output/pc09-equal-ratio-20261117/pc09-rect-tube-z-equal-ratio-135-145.step`.
  Open copy: `debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-equal-ratio-135-145-20261117.step`.
  Both SHA256 `F809252C302C4FCEB79AC2A1474BA416405C1EEA8D5DEF966197D19ECBC56868`.
- Source TCL: `debug_output/pc09-equal-ratio-20261117/create-135-145.tcl`:
  outer80×80×200, wall2, R0; H135 box(-5,37,40), size10×6×135;
  H145 box(15,37,40), size10×6×145. These are source dimensions/axes.
- Import Tube extension **Z** → recognized rectangular80×80/R0/t2/L200.
  Select H135 only; scope Currently displayed / Selected, Part/Nest unchecked.
- **Actual dialog13b: Equal parts40 mm / tolerance0.01 mm.** The tolerance
  was not edited in this run. This differs from the earlier Equal-ratio run's
  confirmed0.10; the two runs must not be conflated. Repeating four fragments
  at0.01 is observed, not a controlled tolerance-isolation experiment.
- Raw run: [pc09-cedge-20261117](../../../debug_output/pc09-cedge-20261117/).
  Menu item Bottom view was selected; native log says Top view in this run.
  Record the discrepancy rather than treating either view name as a frame proof.

## Manual anchor — MANUAL

Page57 describes segmenting a tube-surface hole with a long OEM-Y span using
**C-type common-edge cutting** to avoid pulling/repositioning backward along Y.
Page58 describes segment length and merging a final remainder smaller than
tolerance. The manual does not specify edge ownership, coordinate transforms,
the terminal path's closed flag or the CAM execution sequence.

## Selection / C-edge behavior — OBSERVED

Confirm produced H135 starts3,4,5,6; H145 remained whole. Main picks18–21
and developed-view picks33–36 independently selected the four H135 portions.
In the developed view, selected geometry changes from solid to dotted green.

| Portion, bottom to top | Geometry that changes selection style | Geometry at its upper/lower boundary |
|---|---|---|
| 3 | Two axial sides plus outer bottom edge: three-sided C/U | Upper divider73.75 stays unselected when3 is selected |
| 4 | Two axial sides plus lower divider73.75: three-sided C/U | Upper divider107.5 stays unselected when4 is selected |
| 5 | Two axial sides plus lower divider107.5: three-sided C/U | Upper divider141.25 stays unselected when5 is selected |
| 6, terminal | **Both axial sides, outer top and lower divider141.25: four sides** | Divider141.25 changes selection style with6 |

Thus the visible selection ownership is divider73.75→4,107.5→5,141.25→6.
The final portion is closed-looking; it is **not another three-sided C** in
this evidence. Full PNG36 and the enlarged upper-divider crop60 show its
lower horizontal edge dotted while that same edge stays solid in PNG35.
The white labels obscure portions of the line, so retain the native images.

An initial working interpretation called all four portions three-sided and
assigned the last divider to5. Enlarged image inspection corrected it before
this evidence/card was finalized. The corrected table above is the finding.

**OBSERVED:** start markers3/4/5 are at their upper-right corners; marker6 is
at its lower-left. Arrows on3/4/5 point left along the lower horizontal edge;
the top edge of6 points right.

**INFERRED route, from markers/arrows/highlight:**3/4/5 start upper-right,
go down the right side, across the lower edge and up the left side, ending
upper-left.6 starts lower-left, goes up-left, across the top, down-right and
back across its lower divider. These are local direction readings, not a
verified global cutting order, internal topology ID/closed flag or CAM trace.

## Native coordinate readback — OBSERVED

Adsorption dialog37 showed object snap enabled, capture distance8, Endpoint,
Midpoint, Node and Intersection checked; Nearest/Center/Quadrant unchecked.
Settings were inspected and Cancelled, without changing them.

| Capture | Native 2D readback (mm) | Evidence qualification |
|---|---|---|
| 40 | Start(125,73.75) | Endpoint tooltip visible |
| 41 | End(115,73.75), Length10, ΔX−10, ΔY0 | Snapped endpoint pair; width10 |
| 44 | Start(125,107.5) | Endpoint tooltip visible |
| 45 | End(125,141.25), Length33.75, ΔX0, ΔY33.75 | Snapped endpoint pair; internal axial pitch33.75 |
| 48 | End(115,141.25) | Exact endpoint readback; its preceding start47 was unsnapped |

Internal divider coordinates are **Y73.75,107.5,141.25**; the first-to-second
difference is also33.75 by arithmetic. This supports equal internal spacing
on the tested H135/Equal40 case. `135/4=33.75` is consistent with the source
dimensions. It does not establish the count/length formula for every input.

**OPEN:** exact native outer-corner coordinatesY40/175 and therefore direct
measurement of all four complete axial spans. Those values are source-based
expectations; the outer picks did not snap. Width was measured between path
endpoints, not along a cut divider ownership readback.

### Excluded measurements

- Main23–24: (-5,73.2661,-40)→(-5,40.1446,-40),33.1216 mm.
- Main27–28: (-4.9682,175,-40)→(-5,140.9288,-40),34.0712 mm.
- 2D47: (124.7313,39.978), despite its filename containing `snap`.
- 2D48's101.7385 mm length starts at unsnapped47; it is not a segment length.
- 2D52–53: (114.6035,39.978)→(119.9339,39.978),5.3304 mm; neither pick snapped.
- PNG42's `y40` filename records no coordinate40.

These remain diagnostic captures and are excluded from exact-length proof.
Measure ends after each pair; the command was re-entered for a new pair.

## Coordinate frames

- **OBSERVED:** main measurement readback on this face hasZ−40, transverse
  X approximately−5…5 and axialY. Developed readback has transverseX115…125
  and the exact internal axialY coordinates above.
- **INFERRED:** the local relation may be `X2D=120−X3D`, with axialY retained,
  on this one face. Source dimensions and approximate3D values support it;
  exact multi-point3D snaps have not verified it.
- **OPEN:** general source/import/model/developed transform, seam origin,
  winding, other faces/orientations and nonrectangular/cross-seam cases.
  Do not promote one view's left/right raster order into a global transform.

## Capture and recovery boundary

Native screenshot transport timed out after bounded recovery earlier in this
run and remains **UNVERIFIED**. The already authorized exact-executable helper
provided foreground Pillow screen PNGs, identity/hash sidecars and guarded
one-action receipts. No security/configuration/helper scope was changed.

- 58 native PNG/sidecars and54 receipts exist.49 receipts have an after-frame;
  four sent inputs have failed after-capture; one point was refused before input.
  Hash verification is separate from visual inspection; the QA manifest lists
  the selected images actually opened for this final interpretation.
- Failed after-captures at12,15,36 were followed by fresh actual-state recovery;
  actions were not blindly replayed. The first2D editor could not be reliably
  captured; Escape/Alt+F4 and a fresh raise returned main17. The second editor
  was observed at32.
- At53, the editor's side-X was clicked; expected-main capture failed because
  the editor remained open. Fresh55 showed it unchanged. Titlebar Close from55
  then closed the editor at56. No geometry edit/Save/Complete was submitted.
- `--method window` on2D returned mismatched dimensions and was not used.
  Derived crops59/60 are enlarged native pixels, **not new native captures**.
  Explicit DPI/DPR is absent from this helper's sidecar schema; it was not
  measured independently. No cross-DPI/parity claim follows from image bounds.

## Restoration and final state

Editor closed without a geometry mutation; one Undo at57 restored the whole
H135 contour and tooltip `Undo:Add from file`. A second Undo at58 removed only
the scratch import and restored the original Circle D100 Result, L302/X1,
second Result row active. Tooltip then names older Contour vector edit:
**do not Undo further into user history**. No input followed58.

Final inspected PNG58 SHA256:
`224B960519AEFCCB10286662FC8CF4018CC3AE0006F8D5115522D55850A1A275`.
Final window inventory confirms no2D modal; TubeKit19852/main134390 and
untouched LaserTubeCam R51 PID22856 remain open. No new GUI/test process was
launched. Visible session restoration is observed; exact log/history/focus,
parameter memory and disk equivalence are not claimed. No Save/Export occurred.

No production source/build/test/LaserTubeCam QA, Qt capability upgrade,
approval/registry or approved/prepared-byte change occurred.

## Remaining behavior questions

This bounded C-edge/coordinate slice is recorded; full PC-09 remains PARTIAL.
Exact outer spans/global frame, internal representation and CAM duplicate-cut
behavior remain OPEN. General Equal/range/invalid inputs, other scopes,
preassigned-process loss/remap, provenance and Save/Open also remain OPEN.
Recommended next bounded survey: **PC-09 preassigned process / remap behavior**,
using the visible process-loss warning as the question. No new run is started
by this recommendation; algorithm/producer design remains deferred.

Read-only audit: [DOC-QA-r01.json](../../../debug_output/pc09-cedge-20261117/DOC-QA-r01.json).
