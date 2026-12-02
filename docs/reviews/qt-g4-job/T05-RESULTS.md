# T05 — CAM-only raw paths and normals

Verified: **2026-11-14 14:46 +07:00**. **T05 GREEN; M2/G4 PARTIAL/OPEN.**
Continued the approved Plan27 task on the existing project, including the prior
turn's unfinished implementation. No UI/output capability was released.

## Implemented boundary

`ltc::produceCamPaths` in the toolpath library consumes detached CamPart,
eight-layer catalogue and qualified T04 SourceCurveChain values. It emits
part-local typed chart paths with outward endpoint normals, assigned layer/role,
ContourRef, source keys/digest, input/layer stamps and producer signature.
It has no Qt/OCCT/Machine calls or live document handles. The planning API sketch
was adapted to the actual T04 source boundary; [notes](T05-NOTES.md) explain why.

- Round/Circle cutoffs retain the actual circumference and unwrapped chart/seam.
  Sharp Square/Rectangle cutoffs use2*(W+H) and split at every crossed face,
  including interior arc crossings, retaining one-sided corner normals.
- DXF LINE/ARC/CIRCLE remain analytic after transforms/tiling/portable Open;
  the producer does not apply the source transform a second time. Major/seam
  arcs retain their sweep; a CW full circle becomes two canonical -180 arcs.
- Actual parametric through-hole and embedded hollow Round STEP edges project
  to chart lines with source/projection approximation metadata. Source sampling
  reserves tol::chordCut/4; the combined conservative bound must fit the assigned
  Cut/Engrave quality. No tolerance was increased and no sampled arc was fitted.
- Disabled contours emit no path. Missing enabled paths, mixed/stale/duplicate
  identities, missing/mixed digests, malformed arcs, discontinuities, open Cut,
  unsupported profiles, ambiguous sharp-corner axial lines, unsafe sampling,
  off-surface/axis points and resource overflows reject with typed errors.
  Open/closed Engrave is retained. Errors on missing enabled paths identify the
  qualified contour. Raw production does not invent kerf/leads or apply Craft;
  committed Craft remains available for T06 composition.

## Observed verification

Final nine-target Debug build **exit0**, existing windows-cam tree,
Machine OFF / OCCT ON / UI ON. Fresh direct tests: **411/411 PASS**.

| Target | Tests PASS |
| --- | ---: |
| g4_geometry_tests |46 (CamCurve18 + CamProducer28) |
| core_tests |271 |
| geometry_tests |28 |
| recognition_tests |3 |
| toolpath_tests |7 |
| import_tests |9 |
| unwrap_tests |6 |
| persistence_ui_tests |38 |
| pipeline_tests |3 |

Focused CTest `^CamProducer\.`: **28/28 PASS**, overlapping the direct suite.
G3 reconstruction14 is included in persistence38. No full-product/whole-CTest
claim is made. Exact source/test/binary/log pins are in [evidence](T05-EVIDENCE.json).

TDD receipts preserve bootstrap compile RED, initial stub behavior16/20 failures
(4 existing rejection cases passed), initial implementation4/20 failures, resume
5/24 failures, first24/24 GREEN, and the later seam regression RED→GREEN.
Additional integration checks cover actual sharp parametric Open, transformed/
tiled DXF across all3 supported profiles and closed Engrave on actual layer8.
One additional fixture initially assumed layer2 was Engrave; its data was
corrected to the existing Mark/Engrave layer8, without changing product policy.

The STEP oracle samples each output span at endpoints and quarter/mid fractions,
then uses BRepExtrema_DistShapeShape against the keyed normalized actual BREP
edge. Distance must remain within the retained bound plus roundTrip tolerance;
stock radius, unit normals and maximum chart span length are also checked.
This uses the actual edge as distance authority, not the producer's interpolation.

## Inline review and fixed findings

No subagent or independent reviewer was used. Inline review checked value-only
ownership, units/frame/signs, seam winding, canonical arcs, rectangular faces,
identity/layer resolution, sampling/error budgets, capacity limits and dependency
direction. New headers/implementations/tests remain within file-size limits.

Observed failures fixed:

1. Source sampling used the entire cutting error budget. It now reserves space
   for projection rather than asserting an invented final approximation bound.
2. Tiny Round axis points passed absolute surface tolerance and could acquire an
   invented angular normal. Radial membership now rejects that degeneracy.
3. Missing enabled-source errors lacked qualified contour identity.
4. Broader regression exposed a T04 interaction: a periodic face trim wire through
   a CAD seam was misidentified as an additional hole. Physical loops were correct,
   but that trim visited9 occurrences of7 unique edges and failed extraction.
   getInnerLoops now excludes seam-containing parameter trim wires. The actual
   boundary loops remain; strict extraction completeness was not loosened.
   New test requires exactly2 openings plus2 end paths, and the legacy DrawnPart
   pipeline is GREEN again. [Diagnostic/API details](T05-NOTES.md).

## Checkpoint

R43 remains the current executable, unchanged SHA256
`C1E1F865BD8F7CBED82D6654AC689AA9B251D8A5A7C653A1D9EFE7CA0ACAD320`.
R42, approved G4 contract and11 selected baseline manifests are checked unchanged.
No R44/full-product build, shown QA app, desktop input/capture, visual/native or
hardware acceptance. QApplication tests exited normally; final process inventory
is empty for matching builds/tests/project apps. User TubeKit was untouched.

**Next: finish T02 Craft semantics/source preparation, then T06 accepted Craft
producer.** T07 immutable orchestration, T08 result consumer, T09–T10 codec/output
and T11–T12 Qt/final-binary QA remain. T05 closes raw geometry only; production
RequiredCapabilityMissing remains. G3 supported runtime stays CLOSED; full R5/G4
remain OPEN. No approved/prepared/security/provider/installed-skill changes,
deletion, new tree, worktree, commit, agents, install or download.
