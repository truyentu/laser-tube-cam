# Plan28 — actual producer fixtures vs approved illustrations

**Current 2026-11-15:** CV-R02-P1 is explicitly approved/frozen/selected. Its
supported F02-B/F04 inventories and existing inline error replace the R01 target
assumptions below. Final R46 b27 inspected18 pairs and independent rejected-Apply/
Cancel QA close those required V1 context gates. No composite producer was added;
the limitations of the source model remain. [Final results](T05-RESULTS.md).

2026-11-14. Frozen CV-R01-P1 and its fixture manifest remain unchanged.

## F02 gap discovered during T04

The approved illustration combines two parametric end cutoffs, a circle in the
unwrapped chart and an open engraving line on one part. Current `CamPart` has one
source kind. The parametric recipe reconstructs solid cutoffs/through holes and
does not accept an open mark; DXF reconstructs chart contours and skips open Cut
chains; STEP supplies recognized real solid boundaries. There is no verified
composite source adapter. Appending synthetic features or changing kind/IDs after
import would not survive strict Open and would be misleading final-binary QA.

T04 therefore adds `tests/fixtures/ltcp/cv-hole-mark.dxf`: a real circle centered
at (100,25*pi/2), radius10, plus an open mark from82 to118 at s=25*pi/2+8.
Actual import maps CUT explicitly to L2 and MARK explicitly to L8. Its contour
inventory is two, not the four in the approved F02 illustration. The target
package is not changed or silently reapproved.

- F01 validates actual end cutoffs, Start90, Count5/Interval10 gaps and role paths.
- F02-B validates actual chart hole/open mark, analytic leads, offset reference,
  L2/L8, selection and strict project Save/Open reconstruction. Full F02 images
  remain **CONTEXT_MISMATCH**, even if scoped controls/role semantics are correct.
- F03 reconstructs the real sharp Rectangle60x40 recipe through portable Open.
- F04 uses actual accepted transformed DXF and accepted STEP separately. Their
  curves differ from the illustrative F04; no full-state visual PASS is inferred.
- F05 uses the actual CircleD100/L100/demand3 + locked manual1 + auto2 producers,
  allowing a same-data shell audit. Real OCCT projection/shading is documented
  separately from HTML's explicitly illustrative affine projection.

## Remaining gate

Required exact F02 parity is not closed by these diagnostics. Before final M4
acceptance, either review a new concrete target revision with the supported real
source fixtures, or separately scope/design/implement a composite source producer.
Do not add an unreviewed source model or call this missing adapter an existing
capability. Native numeric Compensation Apply, picked tools and physical placed
Result CAM paths remain outside this delivery.
