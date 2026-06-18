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
    OUTER_TUBE,    // cylindrical, same axis+radius as main tube, normal points OUTWARD
    INNER_TUBE,    // cylindrical, same axis+radius, normal points INWARD (wall thickness)
    HOLE_WALL,     // cylindrical, smaller radius OR different axis
    END_CAP,       // planar, perpendicular to tube axis, at tube ends
    CUT_FACE,      // planar or other, inside tube volume
    OTHER          // unclassified
};
```

**Classification rules:**

| Condition | Class |
|-----------|-------|
| Cylindrical + axis ≈ tube axis + radius ≈ tube radius + **normal outward** | OUTER_TUBE |
| Cylindrical + axis ≈ tube axis + radius ≈ tube radius + **normal inward** | INNER_TUBE |
| Cylindrical + axis ⊥ tube axis | HOLE_WALL (radial hole) |
| Cylindrical + axis ≈ tube axis + radius < tube radius | HOLE_WALL (inner surface) |
| Planar + normal ≈ tube axis + position at ends (proportional check) | END_CAP |
| Planar + not end cap | CUT_FACE |
| Other surface types | OTHER |

**Normal direction check (C-01 fix):**
```cpp
// Evaluate face normal at UV midpoint
// If normal dot (point - tube_axis_line) > 0 → outward → OUTER_TUBE
// If normal dot (point - tube_axis_line) < 0 → inward → INNER_TUBE
// This distinguishes outer surface from inner wall thickness surface
```

**Tolerances:**
- Axis comparison: `dot(axisA, axisB) > 1 - ltc::tol::parallel`
- Radius comparison: `|R_face - R_tube| < ltc::tol::gapClose` (0.01mm, not coincident)
- Position end cap: proportional `X < min(5mm, length*0.05)` or `X > length - min(5mm, length*0.05)`

### Step 3: Find Cut Boundary Edges

```
Input: face classification map, edge-face adjacency
Output: set<TopoDS_Edge> cutBoundaryEdges

Algorithm:
  MapShapesAndAncestors(shape, TopAbs_EDGE, TopAbs_FACE, edgeFaceMap)
  
  For each edge E:
    // C-02 fix: Guard for non-manifold edges
    adjacentFaces = edgeFaceMap.FindFromKey(E)
    If adjacentFaces.count != 2: skip  // seam, free, or non-manifold edge
    
    // W-04 fix: Skip seam edges (cylinder parametric closure)
    For each adjacent face F:
      If BRep_Tool::IsClosed(E, F): skip edge entirely
    
    Get face F1, F2 from adjacentFaces
    
    If (classify(F1) == OUTER_TUBE && classify(F2) != OUTER_TUBE && classify(F2) != INNER_TUBE && classify(F2) != END_CAP)
    OR (classify(F2) == OUTER_TUBE && classify(F1) != OUTER_TUBE && classify(F1) != INNER_TUBE && classify(F1) != END_CAP):
      // Edge lies on boundary between tube outer surface and cut
      // END_CAP excluded → avoids false positive on normal tube ends
      // Notched ends: notch surface = CUT_FACE (not END_CAP) → detected correctly
      
      // W-03 fix: Dihedral angle check REQUIRED (not optional)
      // Excludes fillet/chamfer edges that also border OUTER_TUBE
      angle = computeDihedralAngle(E, F1, F2)
      If angle > 90°:  // concave → confirmed cut boundary
        cutBoundaryEdges.insert(E)
      Else:
        // convex → fillet/chamfer/tangent edge → skip
```

**Dihedral angle computation (REQUIRED):**
```cpp
// At edge midpoint:
//   1. Get parameter t at edge midpoint
//   2. Get UV on face1 at edge point → evaluate normal N1
//   3. Get UV on face2 at edge point → evaluate normal N2
//   4. Consider face Orientation() to flip normals correctly
//   5. angle = acos(N1 · N2)
//   6. If angle > 90° → concave (cut boundary)
//   7. If angle ≤ 90° → convex (fillet/chamfer, skip)
//
// OCCT: BRepGProp_Face(face).Normal(u, v, point, normal)
// Or: BRepAdaptor_Surface + evaluating D1() for UV derivatives → cross product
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
    
    // C-03 fix: Use oriented vertices (respect edge FORWARD/REVERSED)
    TopoDS_Vertex vFirst, vLast;
    TopExp::Vertices(E, vFirst, vLast, Standard_True)  // True = consider orientation
    currentVertex = vLast
    startVertex = vFirst
    
    Repeat:
      Find edge E' in remaining where:
        TopExp::Vertices(E', v1, v2, Standard_True)
        v1 == currentVertex OR v2 == currentVertex
        (use BRep_Tool::Pnt() distance < tol::coincident for comparison)
      
      If found:
        chain.append(E')
        remaining.remove(E')
        // Update currentVertex to the OTHER end of E'
        If v1 ≈ currentVertex: currentVertex = v2
        Else: currentVertex = v1
      Else:
        break  // gap or open chain
    
    Until BRep_Tool::Pnt(currentVertex).Distance(BRep_Tool::Pnt(startVertex)) < tol::gapClose
    
    If closed:
      Build TopoDS_Wire from chain using BRepBuilderAPI_MakeWire
      cutLoops.push_back(wire)
    Else:
      // Attempt gap closing: if gap < tol::gapClose, force close
      If gap < tol::gapClose:
        close and add to cutLoops
      Else:
        warnings.push_back("Open edge chain detected, gap=" + gapSize)
```

**Edge cases:**
- Gaps smaller than tolerance → close automatically
- Branching (T-junctions where 3+ edges meet at vertex) → pick edge that maintains smoothest direction (tangent continuity)
- Self-intersecting loops → split into sub-loops
- **W-04: Seam edges already filtered in Step 3** → won't appear here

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

## 6. Coordinate System & Transform (C-04 fix)

### Problem:
- Viewer hiện shape GỐC (từ STEP file, axis có thể là Z/Y/arbitrary)
- Analyzer normalize shape về X-axis cho pipeline processing
- Toolpath generated trên X-axis coords → không khớp với display

### Solution: Lưu transform, apply inverse cho display

```cpp
struct TubeTopology {
    double tubeRadius;
    gp_Dir tubeAxis;           // always (1,0,0) after normalize
    gp_Pnt tubeOrigin;        // always (0,0,0) after normalize
    double tubeLength;
    
    gp_Trsf normalizeTransform;   // original → normalized
    gp_Trsf inverseTransform;     // normalized → original (for display)
    
    std::map<int, FaceClass> faceClassification;
    std::vector<TopoDS_Edge> cutBoundaryEdges;
    std::vector<TopoDS_Wire> cutLoops;
};
```

**Workflow:**
```
Import STEP → shape_original
normalizeOrientation() → shape_normalized + store transform T
Pipeline runs on shape_normalized → toolpath coords in X-axis system

Display options:
  Option A (recommended): Viewer shows NORMALIZED shape
    → toolpath overlays match directly
    → User sees tube horizontal (X-axis), familiar CAM orientation
    
  Option B: Viewer shows original shape
    → apply T_inverse to toolpath points before display
    → More complex, user sees original orientation
```

**Decision: Option A** — hiện normalized shape trong viewer.
- CAM software convention: tube luôn hiện nằm ngang
- Toolpath coords match viewer coords 1:1
- Simpler implementation

```cpp
// In TubeViewerWidget::displayStepShape():
// Load STEP → apply same normalizeTransform → display normalized shape
// OR: analyzer exposes normalized shape for display
```

---

## 7. Data Structures

```cpp
enum class FaceClass {
    OuterTube,     // outer cylindrical surface (normal outward)
    InnerTube,     // inner cylindrical surface (wall thickness, normal inward)
    HoleWall,      // hole/slot cylindrical wall
    EndCap,        // planar end face
    CutFace,       // planar/other cut surface
    Other          // unclassified
};

struct TubeTopology {
    double tubeRadius;
    double tubeLength;
    
    // Transform: original STEP coords → normalized (tube along X)
    // Stored so viewer can display normalized shape
    gp_Trsf normalizeTransform;
    gp_Trsf inverseTransform;
    
    std::map<int, FaceClass> faceClassification;
    std::vector<TopoDS_Edge> cutBoundaryEdges;
    std::vector<TopoDS_Wire> cutLoops;
};
```

---

## 8. Detection Strategy — Combination (NOT Fallback)

> **CRITICAL LESSON:** Một file STEP có thể chứa CẢ HAI loại topology cùng lúc:
> - Rectangular slots/notches → split outer face → boundary edges
> - Circular holes → inner wire loops trên outer face (face KHÔNG bị split)
>
> Không thể dùng "if A=0 then try B" — phải chạy CẢ HAI và merge.

### Strategy: Combination

```
results = []

// Method A: Boundary-edge detection (slots, notches, cope cuts)
results += getCutLoops()   // finds edges between OUTER_TUBE and cut faces

// Method B: Inner-wire detection (circular holes, blind holes)
for each face classified as OUTER_TUBE:
    results += getInnerLoops(face)  // finds wire loops inside outer face

// Deduplicate (if both methods find same loop)
results = removeDuplicateLoops(results)
```

### Why combination needed:

| Cut type | STEP topology | Detection method |
|----------|--------------|-----------------|
| Rectangular slot | Boolean cut splits outer face into fragments | Boundary edges (Method A) |
| Cope cut / saddle | Same — face split | Boundary edges (Method A) |
| Miter / end notch | Same — face split | Boundary edges (Method A) |
| Circular hole (through) | Inner wire loop on unsplit outer face | Inner wires (Method B) |
| Oval hole | May be either, depends on CAD software | Both methods |
| Blind hole | Inner wire loop | Inner wires (Method B) |

### Deduplication:

Nếu cả 2 methods detect cùng 1 feature (edge case):
```
// Compare loop bboxes — if overlap > 90% → same feature → keep one
for each pair (loopA, loopB):
    if bboxOverlap(loopA, loopB) > 0.9:
        remove loopB  // prefer boundary-edge result (more accurate)
```

### Previous approach (WRONG):
```
// WRONG: Fallback pattern — misses holes when slots exist
results = getCutLoops()
if (results.empty()) {
    results = getInnerLoops(...)  // NEVER RUNS if slots found
}
```

---

## 9. Debug Logging (S-01)

**Every step MUST produce structured log output** cho debugging:

```
[CutPathDetect] Step 1: normalizeOrientation — axis=(0,0,1)→(1,0,0), translated origin
[CutPathDetect] Step 2: classifyFaces — 42 faces total:
  OUTER_TUBE: 8, INNER_TUBE: 0, HOLE_WALL: 14, END_CAP: 2, CUT_FACE: 12, OTHER: 6
[CutPathDetect] Step 3: findCutBoundaryEdges — 56 boundary edges found (of 180 total)
  Skipped: 4 seam edges, 2 non-manifold, 8 convex (fillet)
[CutPathDetect] Step 4: chainEdgesIntoLoops — 7 closed loops formed
  Loop 1: 12 edges, closed ✓
  Loop 2: 8 edges, closed ✓
  ...
[CutPathDetect] Step 5: loopToFeature — 7 features generated
  Feature 1: 48 points, bbox 10x10x8mm, type=CircularHole
  Feature 2: 64 points, bbox 20x5x12mm, type=RectSlot
  ...
```

Implementation: dùng callback hoặc string vector cho UI Log tab.

---

## 10. Edge Cases & Handling

| Edge Case | Handling |
|-----------|----------|
| Tube axis không song song X/Y/Z | normalizeOrientation() xoay về X |
| Multiple cylinders cùng radius (split faces) | Group by axis+radius+normal outward, all = OUTER_TUBE |
| Inner tube surface (wall thickness) | Normal inward → INNER_TUBE, excluded from boundary detection |
| Hole wall cũng cylindrical | Different axis OR smaller radius → HOLE_WALL |
| Fillet/chamfer edges | Dihedral angle ≤ 90° (convex) → skip (REQUIRED check) |
| Seam edges on cylinder | BRep_Tool::IsClosed(edge,face) → skip |
| Non-manifold edges (1 or 3+ faces) | adjacentFaces.count != 2 → skip |
| Cope cut (tube-on-tube intersection) | Complex curve = OUTER_TUBE ↔ CUT_FACE boundary |
| End cuts (miter, angled) | Planar face at tube ends, proportional position check |
| Open edge chains (tolerance gaps) | Close nếu gap < tol::gapClose |
| T-junctions (3+ edges meet at vertex) | Pick edge with smoothest tangent continuity |
| Edge orientation inconsistent | TopExp::Vertices with consider_orientation=True |
| Shell model (no solid, no inner surface) | Skip INNER_TUBE check, works same way |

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
