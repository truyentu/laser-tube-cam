# Spec: Cut Path Detection from STEP Topology

> **Feature quan trọng nhất** của project. Document này define algorithm, data flow, và edge cases.

---

## 1. Problem Statement

Khi import STEP file của tube đã boolean-cut (holes, slots, cope cuts), cần **tự động detect tất cả cut profiles** trên bề mặt ống — bất kể:
- Tube axis hướng nào (X/Y/Z/arbitrary)
- Mặt trụ bị split thành nhiều faces hay không
- Holes through-cut hay blind
- Geometry phức tạp (cope cuts, miter cuts, freeform)

---

## 2. Background — Tại sao approach cũ fail

### Inner Wire Loop (approach cũ):
```
Tìm 1 cylindrical face lớn nhất → getInnerLoops() → features
```

**Fail vì:** SolidWorks/Fusion boolean-cut splits mặt trụ thành nhiều faces nhỏ. Sau cut, không còn "1 big face chứa inner wires". Cut boundaries trở thành **shared edges giữa các faces**.

### Minh chứng từ test file:
- File `test_onh.STEP`: 42 faces, 16 cylindrical surfaces, 26 FACE_BOUNDs
- Outer tube R=25mm, axis=Z, length~647mm
- Cuts visible nhưng detection = 0

---

## 3. Proposed Algorithm — Hybrid AAG + Cylinder Grouping

### Overview Flow:
```
┌─────────────────────────────────────────────────────────────┐
│ Step 1: normalizeOrientation()                              │
│         Align tube axis → X                                 │
├─────────────────────────────────────────────────────────────┤
│ Step 2: classifyFaces()                                     │
│         Group faces: OUTER_TUBE / HOLE_WALL / END_CAP /     │
│         CUT_FACE / OTHER                                    │
├─────────────────────────────────────────────────────────────┤
│ Step 3: findCutBoundaryEdges()                              │
│         Edges shared between OUTER_TUBE and non-OUTER faces │
│         + verify concavity via dihedral angle               │
├─────────────────────────────────────────────────────────────┤
│ Step 4: chainEdgesIntoLoops()                               │
│         Connect boundary edges → closed wire loops          │
├─────────────────────────────────────────────────────────────┤
│ Step 5: loopToFeature()                                     │
│         Discretize each loop → CutFeature with boundary3D   │
└─────────────────────────────────────────────────────────────┘
```

---

## 4. Step-by-Step Algorithm Detail

### Step 1: Normalize Orientation (đã implement)

```cpp
// Detect largest cylindrical face → get axis
// Transform entire shape: tube_axis → X_axis via gp_Trsf::SetDisplacement
// Result: tube luôn dọc X, center tại origin
```

### Step 2: Face Classification

```
Input: shape_ (normalized)
Output: map<int faceId, FaceClass>

enum FaceClass {
    OUTER_TUBE,    // cylindrical, same axis+radius as main tube
    HOLE_WALL,     // cylindrical, smaller radius OR different axis
    END_CAP,       // planar, perpendicular to tube axis, at tube ends
    CUT_FACE,      // planar or other, inside tube volume
    OTHER          // unclassified
};
```

**Classification rules:**

| Condition | Class |
|-----------|-------|
| Cylindrical + axis ≈ tube axis + radius ≈ tube radius | OUTER_TUBE |
| Cylindrical + axis ⊥ tube axis | HOLE_WALL (radial hole) |
| Cylindrical + axis ≈ tube axis + radius < tube radius | HOLE_WALL (inner surface) |
| Planar + normal ≈ tube axis + position at X≈0 or X≈length | END_CAP |
| Planar + not end cap | CUT_FACE |
| Other surface types | OTHER |

**Tolerances:**
- Axis comparison: `dot(axisA, axisB) > 1 - ltc::tol::parallel`
- Radius comparison: `|R_face - R_tube| < ltc::tol::coincident`
- Position end cap: `X < 5mm` or `X > length - 5mm`

### Step 3: Find Cut Boundary Edges

```
Input: face classification map, edge-face adjacency
Output: set<TopoDS_Edge> cutBoundaryEdges

Algorithm:
  MapShapesAndAncestors(shape, TopAbs_EDGE, TopAbs_FACE, edgeFaceMap)
  
  For each edge E:
    Get adjacent faces F1, F2 from edgeFaceMap
    
    If (classify(F1) == OUTER_TUBE && classify(F2) != OUTER_TUBE)
    OR (classify(F2) == OUTER_TUBE && classify(F1) != OUTER_TUBE):
      // Edge lies on boundary between tube surface and cut
      
      // Optional: verify concavity (dihedral angle check)
      // Normal of OUTER face points outward
      // Normal of CUT face points into cut volume
      // → angle between them at edge < 180° = concave = cut boundary ✓
      
      cutBoundaryEdges.insert(E)
```

**Dihedral angle verification (optional but recommended):**
```cpp
// At edge midpoint:
//   Get normal N1 of face1 (pointing outward from solid)
//   Get normal N2 of face2
//   Compute angle = acos(N1 · N2)
//   If angle > 90° → concave → confirmed cut boundary
//   If angle < 90° → convex → likely fillet/chamfer, skip
```

### Step 4: Chain Edges Into Closed Loops

```
Input: set<TopoDS_Edge> cutBoundaryEdges
Output: vector<TopoDS_Wire> cutLoops

Algorithm:
  remaining = cutBoundaryEdges (copy)
  
  While remaining not empty:
    Take first edge E → start new chain
    chain = [E]
    currentVertex = end_vertex(E)
    
    Repeat:
      Find edge E' in remaining where:
        start_vertex(E') == currentVertex OR end_vertex(E') == currentVertex
      
      If found:
        chain.append(E')
        remaining.remove(E')
        currentVertex = other_vertex(E', currentVertex)
      Else:
        break  // gap or open chain
    
    Until currentVertex == start_vertex(chain[0])  // loop closed
    
    If closed:
      Build TopoDS_Wire from chain
      cutLoops.push_back(wire)
    Else:
      warnings.push_back("Open edge chain detected")
```

**Edge cases:**
- Gaps smaller than tolerance → close
- Branching (T-junctions) → may need disambiguation
- Self-intersecting loops → split into sub-loops

### Step 5: Loop → CutFeature

```
Input: TopoDS_Wire loop
Output: CutFeature

Algorithm:
  Discretize wire with GCPnts_UniformDeflection(chordError = tol::chordCut)
  → vector<Vec3> points
  
  CutFeature feature;
  feature.boundary3D.points = points
  feature.boundary3D.isClosed = true
  feature.origin = FeatureOrigin::FromSTEP
  
  // Classify feature type from geometry:
  //   BBox aspect ratio → CircularHole vs OvalHole vs RectSlot
  //   Edge count → Freeform vs Structured
  //   Position → EndCut detection
```

---

## 5. OCCT API Reference

| Purpose | OCCT Class/Method |
|---------|------------------|
| Index all faces | `TopExp::MapShapes(shape, TopAbs_FACE, faceMap)` |
| Edge-face adjacency | `TopExp::MapShapesAndAncestors(shape, TopAbs_EDGE, TopAbs_FACE, map)` |
| Surface type | `BRepAdaptor_Surface(face).GetType()` |
| Cylinder params | `BRepAdaptor_Surface(face).Cylinder()` → axis, radius |
| Face normal at point | `BRepGProp_Face::Normal(u, v, point, normal)` |
| Edge vertices | `TopExp::Vertices(edge, v1, v2)` |
| Vertex point | `BRep_Tool::Pnt(vertex)` |
| Discretize edge | `BRepAdaptor_Curve + GCPnts_UniformDeflection` |
| Build wire | `BRepBuilderAPI_MakeWire` |
| Outer wire | `ShapeAnalysis::OuterWire(face)` |
| Shape transform | `gp_Trsf::SetDisplacement + BRepBuilderAPI_Transform` |

---

## 6. Data Structures

```cpp
enum class FaceClass {
    OuterTube,
    HoleWall,
    EndCap,
    CutFace,
    Other
};

struct TubeTopology {
    double tubeRadius;
    gp_Dir tubeAxis;           // always (1,0,0) after normalize
    gp_Pnt tubeOrigin;        // always (0,0,0) after normalize
    double tubeLength;
    
    std::map<int, FaceClass> faceClassification;
    std::vector<TopoDS_Edge> cutBoundaryEdges;
    std::vector<TopoDS_Wire> cutLoops;
};
```

---

## 7. Edge Cases & Handling

| Edge Case | Handling |
|-----------|----------|
| Tube axis không song song X/Y/Z | normalizeOrientation() xoay về X |
| Multiple cylinders cùng radius (split faces) | Group by axis+radius, all = OUTER_TUBE |
| Hole wall cũng cylindrical | Different axis OR smaller radius → HOLE_WALL |
| Fillet/chamfer edges | Dihedral angle = convex → skip (not cut boundary) |
| Cope cut (tube-on-tube intersection) | Complex curve = OUTER_TUBE ↔ CUT_FACE boundary |
| End cuts (miter, angled) | Edge at X≈0 or X≈length, face = planar angled |
| Open edge chains (tolerance gaps) | Close nếu gap < tol::gapClose |
| T-junctions (3+ edges meet at vertex) | Split into separate loops |
| Inner surfaces (tube wall thickness) | Classify as HOLE_WALL, not OUTER_TUBE |

---

## 8. Performance Considerations

- Face count: typical tube part = 20-100 faces → O(N²) OK
- Edge count: typical = 50-300 edges → fast
- Discretization: chord error = 0.01mm → 50-500 points per feature
- Total time target: < 1 second for typical tube part

---

## 9. Validation Criteria

```
[ ] Detect ALL through-holes (circular, oval, rectangular)
[ ] Detect cope cuts (tube intersection curves)
[ ] Detect end cuts (straight, angled, compound)
[ ] Detect slots (elongated holes)
[ ] Handle split cylindrical faces (SolidWorks boolean result)
[ ] Handle arbitrary tube axis orientation
[ ] No false positives (fillet edges, chamfer edges excluded)
[ ] Closed loops (no open chains for through-cuts)
[ ] Correct point ordering (consistent CW/CCW)
[ ] Performance < 1s for 100-feature tube
```

---

## 10. Testing Strategy

### Unit tests:
- Known tube with 1 circular hole → detect 1 feature, points on circle
- Known tube with 3 holes + 1 slot → detect 4 features
- Tube axis = Z → normalizes to X, still detects

### Integration tests:
- Load `test_onh.STEP` → detect expected number of features
- Generate toolpath → verify toolpath follows feature boundaries
- Display in 3D viewer → visual confirmation

### Files needed:
- `test_onh.STEP` (existing — tube with cuts, axis Z, R=25)
- Create: simple tube with 1 hole (validation baseline)

---

## 11. Implementation Plan

| Task | Files | Effort |
|------|-------|--------|
| 1. Rewrite OcctTubeAnalyzer with new algorithm | `OcctTubeAnalyzer.cpp` | High |
| 2. Add face classification method | `OcctTubeAnalyzer.cpp` | Medium |
| 3. Add edge boundary collection | `OcctTubeAnalyzer.cpp` | Medium |
| 4. Add edge chaining into loops | `OcctTubeAnalyzer.cpp` | Medium |
| 5. Update RecognitionStage to use new API | `RecognitionStage.cpp` | Low |
| 6. Test with real STEP file | `test_recognition.cpp` | Medium |
| 7. Visual verification in UI | Manual | Low |

---

## 12. References

- [Attributed Adjacency Graph](http://analysissitus.org/features/features_aag.html)
- [Sheet Metal Features + AAG](https://analysissitus.org/features/features_sheet-metal.html)
- [Recognizing Cylindrical Surfaces](https://analysis-situs.medium.com/on-recognizing-canonical-surfaces-cylinders-9e0a5be2831e)
- [OCCT Dihedral Angle](https://dev.opencascade.org/content/how-get-dihedral-angle-adjoin-faces)
- [Edge Convexity](https://dev.opencascade.org/content/calculating-attribute-edge)
- [Process Planning Using Adjacency-Based Feature Extraction](https://link.springer.com/article/10.1007/s001700200222)
- [Hole Feature Recognition from 3D Solid Model](https://pubs.aip.org/aip/acp/article/2665/1/030002/2912616)
- [Feature Recognition Wikipedia](https://en.wikipedia.org/wiki/Feature_recognition)
