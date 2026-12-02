# T05 implementation notes — raw paths and normals

Date: 2026-11-14. Scope: approved Plan27 T05, no UI/export release.
Design authority remains G4-DRAFT.md plus the recorded technical decision.

## Input boundary and geometry

Use the actual T04 `vector<SourceCurveChain>` boundary rather than the planning
sketch's already-normalized CamSourceCurve. Each chain retains qualified contour
identity/digest; its primitives are either analytic developed 2D geometry or
bounded actual XYZ samples. Requiring a ChartCurve on input would move T05's
normal/face conversion into its caller. This is a file/API seam adaptation, not
a change to approved chart/normal semantics.

The producer receives detached values, resolves enabled assigned layers, retains
source keys and emits part-local chart paths. Do not apply DXF transforms again:
T04 source records already contain them. Raw production deliberately precedes
Craft composition and cannot silently invent default kerf/leads. Input/Craft/
layer stamps remain available for later generation/commit validation.

Analytic rectangle curves split at every crossed unwrapped face boundary,
including arc interior crossings, with one-sided normals at sharp corners.
Analytic round curves retain their unwrapped chart coordinates and sweep.
CW full circles use two -180 arcs as required by the approved canonical model.
Surface closure allows an integral perimeter winding; internal chain continuity
cannot be repaired with arbitrary links.

## XYZ approximation budget

An XYZ edge's source bound alone does not bound the final surface chart path.
For each source sample pair, the triangle inequality gives a conservative bound:
actual edge ↔ original chord (source bound), plus projected chart path ↔ chord.
For Round, the latter is bounded by endpoint projection error plus
`R * deltaTheta^2 / 8`, using the second-derivative linear interpolation bound.
For sharp Rectangle it is the maximum deviation at piecewise-linear face split
vertices (including endpoints). Keep the combined bound in segment metadata;
reject a missing/unsafe bound rather than relabeling the approximation.

Reserve source sampling error at `tol::chordCut/4` in RecognitionStage so that
normal supported STEP/parametric geometry leaves room for chart projection.
Existing tolerance values and user geometry are not relaxed. Finite samples,
consistent monotonic parameters, segment/point/winding budgets and actual outer
surface membership must be checked. Ambiguous/aliased jumps must reject.

## Independent installed-API oracle

Installed OCCT7.9 headers checked before test use:

- `BRepBuilderAPI_MakeVertex.hxx`: MakeVertex(gp_Pnt), Vertex().
- `BRepExtrema_DistShapeShape.hxx`: constructor(shape1,shape2) computes distance,
  IsDone(), Value(); default deflection is Precision::Confusion().
- Existing `OcctTubeAnalyzer::getNormalizedShape()` plus TopExp::MapShapes gives
  normalized actual BREP edges with the same source-key indexing as T04.

The test evaluates output chart interiors and independently measures their
distance to the keyed actual edge. It also checks the stock radius, unit normals
and maximum segment length. This does not reuse producer source samples as the
distance oracle and does not constitute machine/native/visual acceptance.
No relevant NotebookLM ID is recorded; contract, installed SDK and existing
source producers are the available authoritative inputs. No new dependency.

## CAD seam regression found during T05

The additional legacy PipelineTest.DrawnPartEndToEnd fixture exposed a T04
recognition/extraction interaction at a Round through-hole at angle0. Physical
boundary loops were correct (two3-edge loops), but the inner-wire fallback also
selected a periodic face trim wire. The ordered explorer visited9 occurrences
of7 unique edges, including repeated CAD seam edges. Treating that parameter
trim as another cut contour was the underlying error.

`getInnerLoops` now excludes wires containing an edge closed on the owning face,
using the already-installed `BRep_Tool::IsClosed(edge,face)` API. The actual
physical hole is retained by boundary-edge recognition. Source extraction's
strict completeness guard is preserved, with visit/unique counts added to its
error message; it was not relaxed to admit the false contour. The new fixture
requires exactly2 recognized openings and4 raw paths including the2 explicit
parametric ends. The focused case and legacy pipeline both observed RED then
GREEN. Installed `BRepTools_WireExplorer.hxx` documents occurrence traversal and
its incomplete-traversal cases; no new OCCT API or dependency was guessed.
