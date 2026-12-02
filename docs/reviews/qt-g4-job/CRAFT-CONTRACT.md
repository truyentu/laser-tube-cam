# T02 / T06 — Craft semantics

Authority: approved G4 technical sections2–7, Plan27 T06; B03 selected baseline
`TK-CRAFT-003-B03-R01-P1`. This is an engineering elaboration for that authorized
implementation, not a new OEM-parity or UI approval. Frozen B03 bytes stay intact.

## Source inspection and limits

2026-11-14: read B03 SPEC/FUNCTIONS/source study and manual text; opened the actual
full PNG pages physical/printed34,35,36,37,38,40,41,42 under
`docs/ui-reference/tubekit/B03-manual/`. PDF digest:
`25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
Build/edition match remains UNKNOWN. Page41 image contains controls absent from
extracted text. No new live TubeKit mutation or proprietary solver measurement.
Historical OBSERVED dialog/Lead Apply evidence is in B03-source/SOURCE-STUDY.md;
it establishes fields and markers, not exact trajectories.

| Fields / B03 function | MANUAL / historical OBSERVED | Engineering rule for T06 (PROPOSED target, within G4) |
| --- | --- | --- |
| Start method/angle, TK-C03 | p34 start location; batch angle observed in03-start-batch.png | Angle applies to cutoffs; hole uses enabled priorities as existing intent/UI specify. Section angle shares Lead position convention below. |
| accuracy | observed0.1mm; no algorithm published | Positive mm equivalence window for ranking axial/height scores; never used as geometry/chord tolerance. |
| priority/enabled | near/far/long-side/max-Z observed; p34 near/far from source Y=0 | Source axial Y maps to project axial X. Near=min X, Far=max X, LongSide=midpoint of longest analytic primitive, MaxZ=max evaluated surface Z. Enabled entries applied in listed order; tied scores within accuracy advance to next criterion. Final tie: earliest original arclength. |
| avoidCorner/avoidVertex | observed switches, no distance rule published | Vertex=original source-entity junction; tessellation/splits of the same entity are not vertices. Corner=source-entity tangent discontinuity or sharp tube-face transition. Exclude candidates within accuracy along contour of forbidden junction; try interior candidates. No legal candidate -> typed rejection, never silently ignore flags. |
| Lead in/out type/angle/length/radius, TK-C04 | p35–36 Line and Line+Arc, conditional radius; independent in/out | None or length0 omits end. Straight: endpoint displacement length L, angle measured from forward contour tangent toward waste. Arc means Line+Arc: straight tail length L plus tangent arc radius R, signed sweep magnitude angle (0..360); angle0 omits arc only. Analytic arc stays arc. |
| sectionPosition/sectionAngle, TK-C05 | p36 clockwise from +Z in main section view | Define main section view looking along -X: clockwise +Z toward +Y. Round target physical theta=90-alpha degrees, chart s=R*(theta-seam). Rectangle target is ray from centre, intersected with section boundary then converted to chart s. Choose first occurrence along path; missing intersection -> reject. Overrides Start for cutoff. |
| holePosition/holeSide, TK-C05 | p37 near/far/long-side/vertex | Near/Far as above, LongSide midpoint, Vertex earliest real geometric corner (arc extremum only if no vertex is available -> reject Vertex). Overrides Start for holes; avoidance still constrains placement. |
| compensation side/distance, TK-C06 | p38 Auto holes inward, cutoffs outward; half-kerf recommendation only | Nonnegative mm; exact0 no-op. Contractible simple loops: signed left offset from measured analytic area, inward toward bounded interior. Parallel lines / concentric arcs, miter intersections at non-tangent joins. Periodic straight cutoffs: outward means axial -X at begin and +X at end. Unsupported ambiguous offset, collapse, crossing or reversed edge -> reject; no clamp/default kerf. |
| microjoint method/count/interval/width, TK-C08 | p40–41 count/interval and uncut width | On compensated chart arclength C, Count uses N; Interval N=floor(C/interval), reject N<1. Equal spacing C/N; gaps centred at (i+0.5)*C/N, width W, require W<C/N. Preserve exact line/arc subcurves; gap role=MicrojointGap (beam off), not removed motion. |
| range/minimum/maximum, TK-C09 | p42 trajectory length filter | Authoring Apply already filters original raw trajectory length: Below strict<minimum, Above strict>maximum, Between inclusive. Stored committed intents have Any. Direct producer also honors a supplied range against raw length, before offset, and uses compensated length for gap distribution. |
| moveStart, TK-C08 | p41 says automatically move start to microjoint; exact point unspecified | Project adaptation required by G4: move pierce to cut boundary immediately after first gap satisfying existing start avoidance (try subsequent gaps; otherwise reject); never place pierce within beam-off gap. Rotate existing gap geometry/roles, do not regenerate the distribution. False preserves selected start. Leads attach to cut start/end with correct one-sided tangents. |
| all/selected/cutoff/hole/pseudo, lastApplied | B03 staged Apply/Cancel target | Authoring selects contours before producer. Only actual per-contour intents consumed; lastApplied is form history only. Pseudo absent from supported geometry. |

## Geometry and process rules

Order: raw -> offset -> start/Lead-position override -> joint partition/start
adjustment -> leads. ContourRef, assigned layer and sourceKey survive each split;
generated leads retain the adjacent sourceKey. Source approximation bounds stay
on derived pieces as source reconstruction provenance (no claim of final distance
to the original BREP, exact offset of that BREP, or a certified error bound on its
continuous offset at miters); analytic primitives use no
approximation flag. Re-evaluate normals and split rectangular face crossings.
Chart length is mm, not angular degrees; surface sampling/deviation is a separate
consumer responsibility. No surface-isometry claim across sharp edges.

No contour intent -> unchanged raw geometry, roles, stamp and signature. Crafted
output has a distinct signature and current Craft revision; reject already-crafted
input to prevent applying twice. Raw geometry identity/revision/profile and enabled
contour completeness must match request. All failures are detached/atomic.

Start requires closed nondegenerate paths (Cut or Engrave). Leads/compensation/
Microjoint require closed Cut; Engrave has no pierce/kerf defaults. Open Engrave
without intent stays valid; closed-only intent on open rejects with qualified
ContourRef. Zero compensation and omitted leads are explicit no-ops on supported
closed Cut. Generated leads must stay in waste and may touch the same contour only
at attachment; exact line/arc intersections include periodic representatives.
This local guard is not global stock/other-part interference optimization.
Invalid enums/nonfinite fields/limits reject, even when passed without
the authoring validator. Output budget250000 segments, checked before expansion;
Start candidate work at most7812 input primitives (250000/32), offset pairwise
checks at most4096, lead checks at most250000 pairs and4096 per side. Exceeding an
operation budget returns LimitExceeded. Sub-coincidence partition spans reject
rather than disappear; snapping is limited to floating point summation roundoff.

Required oracles:20x20 square outward1 ->22x22/perimeter88; straight3;
Line+Arc R3/sweep90 has arc length3*pi/2 and tangent dot1 (plus straight tail3);
C100/N5/W1 ->gap5/cut95. Both winding directions, analytic circles/arcs, periodic
cutoffs, sharp faces and combined operations require tests. No Qt/UI/output fence
or machine changes. OEM numeric editing, solver distribution, exact priority
fallback and interference optimization remain OPEN; tests prove this contract,
not proprietary TubeKit numerical parity.
