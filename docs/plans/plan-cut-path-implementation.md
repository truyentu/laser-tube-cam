# Implementation Plan: Cut Path Detection from STEP Topology

> **Spec reference:** `docs/spec-cut-path-detection.md`
> **Priority:** Highest — core feature enabling STEP→G-code pipeline
> **Depends on:** normalizeOrientation() (đã implement)

---

## Overview

Rewrite `OcctTubeAnalyzer` detection logic theo spec hybrid AAG + Cylinder Grouping.
Thay thế inner-wire approach bằng boundary-edge approach.

---

## Task 1: Face Classification (`classifyFaces()`)

**Files:** `src/geometry/occt/OcctTubeAnalyzer.h`, `src/geometry/occt/OcctTubeAnalyzer.cpp`

### Step 1: Add FaceClass enum và data structures

```cpp
// In OcctTubeAnalyzer.h (inside #ifdef LTC_HAS_OCCT)
enum class FaceClass {
    OuterTube, InnerTube, HoleWall, EndCap, CutFace, Other
};

std::map<int, FaceClass> faceClasses_;
double detectedRadius_ = 0.0;
double detectedLength_ = 0.0;
gp_Trsf normalizeTransform_;
gp_Trsf inverseTransform_;
```

### Step 2: Implement `classifyFaces()`

```cpp
void OcctTubeAnalyzer::classifyFaces() {
    // 1. Find main tube cylinder: largest cylindrical face area
    //    → get tubeRadius, tubeAxis (should be X after normalize)
    
    // 2. For each face in faceMap_:
    //    BRepAdaptor_Surface surf(face)
    //    switch(surf.GetType()):
    //      GeomAbs_Cylinder:
    //        cyl = surf.Cylinder()
    //        if axis ≈ tubeAxis && |radius - tubeRadius| < tol::gapClose:
    //          Check normal direction (outward/inward):
    //            Evaluate normal at face UV midpoint
    //            If points away from axis → OUTER_TUBE
    //            Else → INNER_TUBE
    //        elif axis ⊥ tubeAxis:
    //          → HOLE_WALL
    //        else:
    //          → OTHER
    //      GeomAbs_Plane:
    //        plane = surf.Plane()
    //        if normal ≈ tubeAxis && position at ends:
    //          → END_CAP
    //        else:
    //          → CUT_FACE
    //      default: → OTHER
}
```

### Step 3: Debug logging

```cpp
// Log output: face count per class
// "[CutPathDetect] classifyFaces: OUTER=8, INNER=0, HOLE_WALL=14, END_CAP=2, CUT=12, OTHER=6"
```

### Step 4: Verify build

```powershell
cmake --build build --config Debug --target laser-tube-cam-ui
```

### Step 5: Commit

```
feat(geometry): add face classification for cut path detection
```

---

## Task 2: Find Cut Boundary Edges (`findCutBoundaryEdges()`)

**Files:** `src/geometry/occt/OcctTubeAnalyzer.cpp`

### Step 1: Implement boundary edge collection

```cpp
std::vector<TopoDS_Edge> OcctTubeAnalyzer::findCutBoundaryEdges() {
    std::vector<TopoDS_Edge> result;
    
    TopTools_IndexedDataMapOfShapeListOfShape edgeFaceMap;
    TopExp::MapShapesAndAncestors(shape_, TopAbs_EDGE, TopAbs_FACE, edgeFaceMap);
    
    for (int i = 1; i <= edgeFaceMap.Extent(); i++) {
        TopoDS_Edge edge = TopoDS::Edge(edgeFaceMap.FindKey(i));
        const TopTools_ListOfShape& faces = edgeFaceMap.FindFromIndex(i);
        
        // Guard: exactly 2 adjacent faces
        if (faces.Extent() != 2) continue;
        
        // Guard: skip seam edges
        auto it = faces.begin();
        TopoDS_Face f1 = TopoDS::Face(*it); ++it;
        TopoDS_Face f2 = TopoDS::Face(*it);
        if (BRep_Tool::IsClosed(edge, f1)) continue;
        if (BRep_Tool::IsClosed(edge, f2)) continue;
        
        int id1 = faceMap_.FindIndex(f1);
        int id2 = faceMap_.FindIndex(f2);
        FaceClass c1 = faceClasses_[id1];
        FaceClass c2 = faceClasses_[id2];
        
        // Boundary condition: OUTER_TUBE ↔ (not OUTER/INNER/END_CAP)
        bool isBoundary = false;
        if (c1 == FaceClass::OuterTube && 
            c2 != FaceClass::OuterTube && c2 != FaceClass::InnerTube && c2 != FaceClass::EndCap)
            isBoundary = true;
        if (c2 == FaceClass::OuterTube && 
            c1 != FaceClass::OuterTube && c1 != FaceClass::InnerTube && c1 != FaceClass::EndCap)
            isBoundary = true;
            
        if (!isBoundary) continue;
        
        // Dihedral angle check (REQUIRED): skip convex edges (fillets)
        if (!isConcaveEdge(edge, f1, f2)) continue;
        
        result.push_back(edge);
    }
    return result;
}
```

### Step 2: Implement dihedral angle check

```cpp
bool OcctTubeAnalyzer::isConcaveEdge(const TopoDS_Edge& edge,
                                      const TopoDS_Face& f1,
                                      const TopoDS_Face& f2) {
    // 1. Get edge midpoint parameter
    // 2. Project onto both faces to get UV
    // 3. Evaluate normals (consider face orientation)
    // 4. angle = acos(N1 · N2)
    // 5. Return angle > 90° (concave)
    
    // Implementation using BRepAdaptor_Curve + BRepAdaptor_Surface
    // + ShapeAnalysis_Surface::ValueOfUV for projection
}
```

### Step 3: Debug logging

```
"[CutPathDetect] findCutBoundaryEdges: 56 found (skipped: 4 seam, 2 non-manifold, 8 convex)"
```

### Step 4: Commit

```
feat(geometry): find cut boundary edges with dihedral angle filtering
```

---

## Task 3: Chain Edges Into Loops (`chainEdgesIntoLoops()`)

**Files:** `src/geometry/occt/OcctTubeAnalyzer.cpp`

### Step 1: Implement edge chaining

```cpp
std::vector<TopoDS_Wire> OcctTubeAnalyzer::chainEdgesIntoLoops(
    const std::vector<TopoDS_Edge>& boundaryEdges) {
    
    std::vector<TopoDS_Wire> loops;
    std::set<int> remaining;  // indices into boundaryEdges
    for (int i = 0; i < (int)boundaryEdges.size(); i++) remaining.insert(i);
    
    while (!remaining.empty()) {
        // Start new chain from first remaining edge
        int startIdx = *remaining.begin();
        remaining.erase(startIdx);
        
        std::vector<TopoDS_Edge> chain = { boundaryEdges[startIdx] };
        
        // Get start/end vertices (oriented)
        TopoDS_Vertex vFirst, vLast;
        TopExp::Vertices(boundaryEdges[startIdx], vFirst, vLast, Standard_True);
        
        gp_Pnt startPt = BRep_Tool::Pnt(vFirst);
        gp_Pnt currentPt = BRep_Tool::Pnt(vLast);
        
        // Extend chain
        bool extended = true;
        while (extended) {
            extended = false;
            for (int idx : remaining) {
                TopoDS_Vertex v1, v2;
                TopExp::Vertices(boundaryEdges[idx], v1, v2, Standard_True);
                gp_Pnt p1 = BRep_Tool::Pnt(v1);
                gp_Pnt p2 = BRep_Tool::Pnt(v2);
                
                if (currentPt.Distance(p1) < tol::gapClose) {
                    chain.push_back(boundaryEdges[idx]);
                    currentPt = p2;
                    remaining.erase(idx);
                    extended = true;
                    break;
                }
                if (currentPt.Distance(p2) < tol::gapClose) {
                    chain.push_back(TopoDS::Edge(boundaryEdges[idx].Reversed()));
                    currentPt = p1;
                    remaining.erase(idx);
                    extended = true;
                    break;
                }
            }
        }
        
        // Check if closed
        if (currentPt.Distance(startPt) < tol::gapClose) {
            BRepBuilderAPI_MakeWire wireBuilder;
            for (const auto& e : chain) wireBuilder.Add(e);
            if (wireBuilder.IsDone()) {
                loops.push_back(wireBuilder.Wire());
            }
        }
        // else: open chain → warning
    }
    return loops;
}
```

### Step 2: Debug logging

```
"[CutPathDetect] chainEdgesIntoLoops: 7 closed loops (0 open chains)"
```

### Step 3: Commit

```
feat(geometry): chain boundary edges into closed wire loops
```

---

## Task 4: New API — `getCutLoops()` method

**Files:** `src/geometry/api/ITubeAnalyzer.h`, `src/geometry/occt/OcctTubeAnalyzer.h/.cpp`

### Step 1: Add to interface

```cpp
// ITubeAnalyzer.h
struct CutLoopInfo {
    int loopId = -1;
    BBox3D bbox;
    int edgeCount = 0;
};

virtual std::vector<CutLoopInfo> getCutLoops() = 0;
```

### Step 2: Implement in OcctTubeAnalyzer

```cpp
std::vector<CutLoopInfo> OcctTubeAnalyzer::getCutLoops() {
    buildIndex();
    classifyFaces();
    auto boundaryEdges = findCutBoundaryEdges();
    auto loops = chainEdgesIntoLoops(boundaryEdges);
    
    // Store loops in wireMap_ for later discretization
    std::vector<CutLoopInfo> result;
    for (auto& wire : loops) {
        wireMap_.Add(wire);
        int wireIdx = wireMap_.Extent();
        
        CutLoopInfo info;
        info.loopId = wireIdx;
        // compute bbox, edge count...
        result.push_back(info);
    }
    return result;
}
```

### Step 3: Fallback — if getCutLoops() returns 0, try getInnerLoops()

```cpp
// In RecognitionStage or PipelineRunner:
auto loops = analyzer.getCutLoops();
if (loops.empty()) {
    // Fallback: try inner wire method on all faces
    for (auto& face : analyzer.getFaces()) {
        auto innerLoops = analyzer.getInnerLoops(face.faceId);
        loops.insert(loops.end(), innerLoops.begin(), innerLoops.end());
    }
}
```

### Step 4: Commit

```
feat(geometry): add getCutLoops() API with fallback to inner wire method
```

---

## Task 5: Update RecognitionStage

**Files:** `src/recognition/RecognitionStage.cpp`

### Step 1: Replace findMainFaces + getInnerLoops with getCutLoops

```cpp
RecognitionOutput RecognitionStage::execute(ITubeAnalyzer& analyzer,
                                            const TubeProfile& profile) {
    RecognitionOutput output;
    nextFeatureId_ = 1;

    // NEW: Use boundary-edge detection
    auto cutLoops = analyzer.getCutLoops();
    
    if (cutLoops.empty()) {
        // Fallback: inner wire method
        auto mainFaces = findMainFaces(analyzer, profile);
        for (int faceId : mainFaces) {
            auto loops = analyzer.getInnerLoops(faceId);
            for (auto& loop : loops) {
                cutLoops.push_back({loop.loopId, loop.bbox, 0});
            }
        }
    }
    
    if (cutLoops.empty()) {
        output.success = false;
        output.errorMessage = "No cut features detected";
        return output;
    }

    // Discretize each loop → CutFeature
    FeatureClassifier classifier;
    for (const auto& loop : cutLoops) {
        auto points = analyzer.discretizeLoop(loop.loopId, tol::chordCut);
        if (points.size() < 3) continue;
        
        CutFeature feature;
        feature.id = nextFeatureId_++;
        feature.boundary3D.points = points;
        feature.boundary3D.isClosed = true;
        // ... classify, etc
        output.features.features.push_back(feature);
    }
    
    output.success = true;
    return output;
}
```

### Step 2: Commit

```
refactor(recognition): use getCutLoops() with inner-wire fallback
```

---

## Task 6: Viewer — Display Normalized Shape

**Files:** `src/ui/TubeViewerWidget.cpp`, `src/ui/MainWindow.cpp`

### Step 1: TubeViewerWidget shows normalized shape

```cpp
// Option: analyzer exposes normalized shape
// OR: viewer applies same transform as analyzer

void TubeViewerWidget::displayNormalizedStepShape(const std::filesystem::path& stepFile) {
    // Load STEP → find largest cylinder → compute normalize transform
    // Apply transform → display normalized shape
    // Same logic as OcctTubeAnalyzer::normalizeOrientation()
}
```

### Step 2: MainWindow calls displayNormalizedStepShape

```cpp
void MainWindow::onOpenStep() {
    // ... existing import ...
    viewer_->displayNormalizedStepShape(doc_.importedGeom.originalFile);
}
```

### Step 3: Commit

```
fix(ui): viewer displays normalized shape matching pipeline coordinates
```

---

## Task 7: Integration Test + Debug Verification

**Files:** `tests/test_recognition.cpp`, manual UI test

### Step 1: Test with `test_onh.STEP`

```cpp
TEST_F(RecognitionTest, DetectsCutFeaturesFromSTEP) {
    auto stepReader = GeometryFactory::createStepReader();
    auto analyzer = GeometryFactory::createTubeAnalyzer();
    
    auto stepResult = stepReader->import("test_onh.STEP");
    ASSERT_TRUE(stepResult.success);
    
    stepReader->transferToAnalyzer(*analyzer, 0);
    analyzer->healTopology(tol::healing);
    
    TubeProfile profile;
    auto tubeInfo = analyzer->analyzeTube();
    ASSERT_TRUE(tubeInfo.has_value());
    
    RecognitionStage stage;
    auto result = stage.execute(*analyzer, profile);
    
    EXPECT_TRUE(result.success);
    EXPECT_GT(result.features.features.size(), 0);
    // File test_onh has ~7 cuts visible
    EXPECT_GE(result.features.features.size(), 5);
}
```

### Step 2: Visual verification in UI

```
1. Open test_onh.STEP → tube hiện normalized (nằm ngang)
2. Click Generate → Log tab shows:
   "[CutPathDetect] classifyFaces: OUTER=8..."
   "[CutPathDetect] findCutBoundaryEdges: N edges..."
   "[CutPathDetect] chainEdgesIntoLoops: M loops..."
   "Features detected: M"
3. Toolpath overlay visible on tube surface
```

### Step 3: Commit

```
test(recognition): verify cut path detection with real STEP file
```

---

## Execution Order & Dependencies

```
Task 1 (classifyFaces)
  ↓
Task 2 (findCutBoundaryEdges) — depends on Task 1
  ↓
Task 3 (chainEdgesIntoLoops) — depends on Task 2
  ↓
Task 4 (getCutLoops API) — wraps Tasks 1-3
  ↓
Task 5 (RecognitionStage update) — depends on Task 4
  ↓
Task 6 (Viewer normalized) — independent, can parallel with Task 5
  ↓
Task 7 (Integration test) — depends on all above
```

---

## Risk Assessment

| Risk | Mitigation |
|------|-----------|
| Dihedral angle computation complex | Start without it, add later if false positives appear |
| Edge chaining has bugs (gaps, T-junctions) | Extensive logging, test with simple geometry first |
| normalizeOrientation changes shape topology | Verify face count same before/after transform |
| Performance slow on complex tube | Profile, cache classification results |
| Some STEP files use different conventions | Fallback to inner-wire method |

---

## Estimated Effort

| Task | Effort | Risk |
|------|--------|------|
| Task 1: classifyFaces | Medium | Low |
| Task 2: findCutBoundaryEdges | High | Medium (dihedral angle) |
| Task 3: chainEdgesIntoLoops | Medium | Medium (edge cases) |
| Task 4: getCutLoops API | Low | Low |
| Task 5: RecognitionStage | Low | Low |
| Task 6: Viewer normalized | Low | Low |
| Task 7: Integration test | Medium | High (real file) |
| **Total** | **~4-6 hours** | |
