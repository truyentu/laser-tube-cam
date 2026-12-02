# Plan27 T02 Craft prerequisite + T06 — GREEN

2026-11-14. Implemented on the existing project; no agents, worktree or commit.
T02 Craft prerequisite is complete; T02 UI-DELTA remains before T11. T06 closes
the detached Craft producer. **M2/G4 remain PARTIAL/OPEN; next T07.**

## Source/engineering contract

[CRAFT-CONTRACT](CRAFT-CONTRACT.md) maps every existing Start/Lead/Compensation/
Microjoint field to selected B03 functions and manual physical/printed34–38,
40–42. Read text and opened all8 actual PNGs. Image41 supplies the move-start
control absent from OCR. Native exact numeric solver behavior remains OPEN;
engineering formulas/tie-breaks/adaptations are labeled separately. No live
TubeKit input/capture or new OEM parity claim.

The G4 presented contract bytes/approval remain intact. No exact UI delta or
new UI approval is inferred from the technical decision.

## Implementation and observable behavior

`applyCamCraft(const CamPart&, const CamSourcePaths&)` consumes actual per-contour
intents, not dialog history/lastApplied/default ProcessParams. Immutable input,
detached candidate and qualified errors preserve all-or-nothing behavior.

- Validates raw signature/identity/geometry revision/profile, source inventory,
  enabled contour coverage, assigned layer, roles/normals/continuity and closure.
  Already-crafted input, dangling/stale identity and unsupported fields reject.
- Compensation uses measured analytic winding, parallel lines/concentric arcs,
  explicit intersections/miter joins and collapse/crossing guards. Automatic
  holes inward / cutoff outward; straight periodic begin/end cutoffs shift along
  the correct axial waste side. Explicit0 keeps geometry unchanged.
- Start uses deterministic angle/priorities, accuracy ranking and source-vertex/
  sharp-face avoidance. Source tessellation does not create artificial vertices.
  Lead section/hole placement overrides start when selected. Reparameterization
  retains arc sweep, geometry, identity and unwrapped winding.
- Microjoint Count/Interval partitions compensated chart arclength into exact
  cut/gap geometry. Gaps use MicrojointGap, hence beam off in later consumers.
  Raw-length range filter and moveStart are honored. MoveStart tries legal gap
  boundaries and keeps avoidance; no gap distribution reset after rotation.
- Independent None/Straight/Line+Arc leads preserve analytic tangent arcs and
  straight tails. Normals are evaluated again; rectangle crossings split into
  one-sided faces. Local analytic intersection/waste guards reject leads touching
  the contour away from attachment. No global collision optimization claim.
- Cut/Engrave restrictions, nonfinite/enums/degeneracy/expansion/work budgets reject
  explicitly; no silent skipping of unsupported intent or tiny geometry spans.

No Qt/OCCT types in new public API. Compensation reuses the existing headless
toolpath primitive builder, without the legacy arc-to-line lead implementation.
Producer signature distinguishes raw from crafted paths. No runtime cache or
project2 schema change; T07 still owns Qt operation/commit integration.

## Verification observed

Ten-target Debug build exit0, followed by a final g4 target rebuild for the
cross-face fixture. **460/460 direct tests PASS**, no disabled tests:

| Target | Tests |
| --- | ---: |
| g4_geometry_tests | 86 (CamCraft40 + CamProducer28 + CamCurve18) |
| core_tests | 271 |
| geometry_tests | 28 |
| recognition_tests | 3 |
| toolpath_tests | 7 |
| import_tests | 9 |
| unwrap_tests | 6 |
| persistence_ui_tests | 38 |
| pipeline_tests | 3 |
| compensation_tests | 9 |

Focused CTest `^CamCraft\.`: **40/40 PASS**, overlapping the direct suite.
G3 reconstruction14 is included in persistence38. This is not a whole-CTest or
full-product build claim. Final build logs contain no warnings/errors; bootstrap
build also reported the existing unchanged legacy unused-parameter warning.

Numeric oracles: both windings of square20 outward1 give22x22/perimeter88;
Automatic hole inward gives72; Circle R10 inward1 remains analytic R9; Straight
lead3; tangent R3/sweep90 arc length3*pi/2 plus independent straight tail3;
C100/N5/W1 gives gap5/cut95. Count, Interval, raw-length range boundaries,
moveStart, major/clockwise curves and combined order/provenance are checked.

Actual-source integration: parametric Circle; embedded hollow Round STEP with
both hole/end paths; sharp Square/Rectangle reconstructed through Open; DXF
Open retaining arcs/digest. A rectangular hole crossing Bottom/Right verifies
face resplitting after combined offset/joints/leads. Small hole fixtures use
explicit0.5mm radius/tail;3mm leads are not assumed valid inside every tiny hole.
Analytic chart geometry and evaluated normals are checked separately from raw
source approximation bounds. Bounds retain source reconstruction provenance;
they are not certified errors against an offset of the original BREP.

## TDD and inline review

No independent reviewer/subagent. Inline review checked domain signs/frames,
analytic preservation, source identity, immutable ownership, process restrictions,
seam continuity, tiny-span conservation and resource limits. Receipts in
`debug_output/g4-t06-*` preserve bootstrap compile RED, stub20/22 behavior failures,
first22/22 GREEN, review4/33 failures and the following additional RED→GREEN fixes:

1. Smooth circle was incorrectly exposed as a vertex; Angle cutoff incorrectly
   required enabled priorities; raw closure/stamp inventory were trusted.
2. Joint partition lost0.0005mm near an edge boundary. It now rejects unrepresentable
   spans; only machine roundoff is snapped. Avoidance is rechecked when moving
   start after a joint instead of selecting a geometric corner.
3. Lead on an existing boundary / crossing a hole was accepted. It now rejects
   actual contour intersections and retained-material placement. Initial square
   lead fixtures were corrected to choose an explicit side midpoint; raw corner
   lead remains a rejection test.
4. The local intersection guard then falsely treated nearby tangent STEP points
   as coincident arc overlap. Diagnostics captured hit/attachment/sourceKey;
   overlap witnesses now require coincident supports, rather than generic geometry
   tolerance membership. Actual STEP regression and invalid-lead tests both pass.
5. Start candidate expansion lacked a work fence; reproduced on8200 primitives,
   now rejects before expansion. Operation limits are explicit in the contract.

## Checkpoint and remaining gates

R43/R42, G4 approved contract,11 selected baseline manifests and3 production
guard files checked unchanged. Current R43 SHA256:
`C1E1F865BD8F7CBED82D6654AC689AA9B251D8A5A7C653A1D9EFE7CA0ACAD320`.
No R44, shown GUI app, desktop capture/input, installed skill/security/provider
change, cleanup/deletion/install/download. Test processes exited; final inventory
and exact artifact hashes are in [T06 evidence](T06-EVIDENCE.json). Pre-existing
user TubeKit PID19852/executable was present in both initial and final inventories;
it is intentionally retained untouched. No agent-created QA/build/test process
remains. Its UI state was not inspected in this headless task.

**Next T07:** immutable CAM request/candidate/cache/token integration and atomic
Apply Craft commit. Then T08 consumer, T09–T10 strict job codec/atomic output,
T11–T12 Qt/final-binary QA; exact UI-DELTA still precedes T11. Qt R43 still has the
earlier intent/revision workflow; this headless producer is not connected to its
Apply route yet. Production RequiredCapabilityMissing retained. G3 supported
runtime CLOSED; full R5/G4 OPEN. No visual/native/Machine/hardware acceptance.
