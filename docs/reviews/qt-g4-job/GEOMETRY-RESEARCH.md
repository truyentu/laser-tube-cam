# G4 T04 — installed geometry API research

Date: 2026-11-14. Scope: preservation of actual source curves/provenance;
not machine output or TubeKit parity. Plan27/approved G4 contract sections2–4.
No relevant NotebookLM notebook ID is recorded for this project. Sources below
are the actual installed SDK headers and existing project producers; no dependency
installation/download or guessed version-specific API.

## OCCT source verified before implementation

SDK root: `out/sdk/occt-vc144-64/inc/`. `Standard_Version.hxx` declares **7.9.0**.

| Header / API | Verified meaning and implementation consequence |
| --- | --- |
| BRepTools_WireExplorer.hxx: constructor(W), More, Next, Current, Orientation | Connected edge traversal, with warning that defective wires may not visit all edges. Compare traversal count with indexed wire inventory; reject partial chains. |
| BRepAdaptor_Curve.hxx: constructor(edge), FirstParameter, LastParameter, NbIntervals/Intervals(GeomAbs_C2), Value | Evaluates actual normalized BREP edge. Split at C2 continuity intervals before controlled deflection. Do not derive a CAD arc by fitting display samples. |
| GCPnts_UniformDeflection.hxx: (curve,deflection,u1,u2,true), IsDone, NbPoints, Parameter | Controlled maximum curve-to-polygon deflection; requires C2. `withControl=true` checks actual curve rather than only interpolating quadratics. Preserve parameter samples and explicit approximation bound. |
| GCPnts_UniformAbscissa.hxx: (curve,abscissa,u1,u2,tolerance), IsDone, NbPoints, Parameter | Additional arc-length sample distribution. Merge parameters and check actual segment lengths; refine bounded intervals if needed. |
| GCPnts_AbscissaPoint.hxx: Length(curve,u1,u2,tolerance) | Preflight edge/interval length and sampling budget before allocating a large output. |
| TopExp.hxx / TopTools_IndexedMapOfShape.hxx | Indexed normalized edge key scoped by accepted-source digest and qualified ContourRef/topology epoch. Not an absolute CAD identity across arbitrary topology changes. |

Raw STEP/parametric boundaries retain ordered, oriented edge samples, parameters,
source-edge key, curve-kind label and bound in **XYZ mm**. They are explicitly
bounded samples from the real edge, not analytic chart arcs. T05 converts these
source records into face-aware chart paths and validates surface reconstruction.
The T04 numeric oracle for the hollow Round through-hole fixture is independent:
outer stock `Y^2+Z^2=625`, cutter `(X-100)^2+Y^2=25`; max segment2mm and bounded
mid-chord deviation are checked against this analytic intersection.

## DXF semantics and scope

Before T04, the reader retained entity center/radius/start/end angles but
ContourBuilder discarded them. LINE/ARC/CIRCLE must stay analytic alongside display
samples through chaining, reversal, positive similarity transforms and tiling.
ARC is CCW from group50 to51; CIRCLE is canonical +360. Reversing a chained arc
reverses endpoints and signed sweep; no shortest-route reconstruction.

Entity handle group5 is used when supplied, with a deterministic source-record
location fallback when absent. Layer remains a separate field. A key is qualified
by source digest and ContourRef, not by current row or layer name. Existing
mixed-layer contour rejection is preserved. Open Engrave is a valid chain;
layer-name purpose remains inferred, not newly verified marking metadata.

Transforms are the existing recipe: positive scale and chart rotation, then x/y
offsets; axial copies add spacing in the same order as existing feature IDs.
Transform analytic endpoints/center/radius together; preserve sweep and entity key.
Do not collapse arcs solely because their endpoints match a straight line.

T04 review reproduced silent-loss cases with the real reader: unsupported
entities were skipped, LWPOLYLINE group42 bulges became straight segments, and
the group70 closed bit lost the final segment. Import now rejects unsupported
non-reference geometry/bulges explicitly; no spline or bulge producer is claimed.
Linear closed polylines retain the closing source segment. Reference-purpose
entities continue to be excluded before source-curve validation. A bulge's encoded
zero is exact absence of the feature; any nonzero value requires an actual curve
producer, so it must not be rounded away using a coincidence tolerance.

## Persistence boundary

Accepted imported bytes are already captured in SourceAsset and embedded in
project2. SHA256 uses existing `io::sha256Hex` at the UI/source commit boundary;
core curve records have no JSON/Qt dependency. Parametric sources have no invented
asset digest. Runtime curve records remain outside the project schema and are
reconstructed in the temporary Open candidate from embedded bytes/options.
Original path and serialized shapeHandle are never used as curve authority.
The detached pipeline snapshot also recomputes SHA256 from nonempty accepted
bytes and checks every chain digest, rather than trusting a digest-shaped string.
This adds pipeline -> io; io itself still depends only on core and its pinned
JSON header package, with no Qt/OCCT/Machine dependency.

The reused STEP test fixture is an exact copy of the historical G3 generated
`debug_output/g3-r43-fixture-078ef280-ec0c-4283-ae3e-baf2a2ad2b18/accepted-hole.step`:
new `tests/fixtures/ltcp/g4-D50-t2-L200-hole.step`,84613bytes, SHA256
`e596ad88d3f42b1b27aa5ba6b0e1f4af9bb8463da1a9768317f309269371eb15`.
Original G3 bytes are preserved. This is a real OCCT solid, not an HTML fixture.
