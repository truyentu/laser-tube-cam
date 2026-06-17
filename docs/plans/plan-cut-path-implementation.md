# Implementation Plan: Cut Path Detection from STEP Topology

> **Spec reference:** `docs/spec-cut-path-detection.md`
> **Priority:** Highest — core feature enabling STEP→G-code pipeline
> **Depends on:** normalizeOrientation() (đã implement)

---

## Overview

Rewrite `OcctTubeAnalyzer` detection logic theo spec hybrid AAG + Cylinder Grouping.
Thay thế inner-wire approach bằng boundary-edge approach.

**Strategy: 2-pass (S-02 adoption):**
- Pass 1: Collect ALL boundary edges WITHOUT dihedral angle check → fast results
- Pass 2: Nếu feature count bất thường (>2x expected) → enable dihedral filter

---

## Task 0: Quick Verification (S-01)

**Goal:** Log face topology từ test file → verify assumptions TRƯỚC khi code full algorithm.

**Files:** `src/geometry/occt/OcctTubeAnalyzer.cpp` (temporary debug)

### Step 1: Add temporary logging in `analyzeTube()`

```cpp
// After buildIndex():
int cylCount = 0, planeCount = 0, otherCount = 0;
for (int i = 1; i <= faceMap_.Extent(); i++) {
    BRepAdaptor_Surface surf(TopoDS::Face(faceMap_(i)));
    switch(surf.GetType()) {
        case GeomAbs_Cylinder: cylCount++; break;
        case GeomAbs_Plane: planeCount++; break;
        default: otherCount++; break;
    }
}
// Log: "Faces: N total, C cylindrical, P planar, O other"
// For cylindrical: log axis direction + radius
```

### Step 2: Build, load test_onh.STEP, check Log tab

**Expected:** See multiple cylindrical faces with same radius (25mm), axis≈Z (before normalize) or axis≈X (after normalize).

### Step 3: Remove temporary logging after verification

```
chore: verify face topology assumptions with test STEP file
```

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

// New methods
void classifyFaces();
std::vector<TopoDS_Edge> findCutBoundaryEdges();
std::vector<TopoDS_Wire> chainEdgesIntoLoops(const std::vector<TopoDS_Edge>& edges);
bool isConcaveEdge(const TopoDS_Edge& edge, const TopoDS_Face& f1, const TopoDS_Face& f2);
```

### Step 2: Implement `classifyFaces()`

```cpp
void OcctTubeAnalyzer::classifyFaces() {
    // W-01 fix: MUST call after normalizeOrientation
    assert(normalized_);
    
    // 1. Find main tube cylinder: largest cylindrical face area
    //    → get tubeRadius, tubeAxis (should be X after normalize)
    
    // 2. For each face in faceMap_:
    //    BRepAdaptor_Surface surf(face)
    //    switch(surf.GetType()):
    //      GeomAbs_Cylinder:
    //        cyl = surf.Cylinder()
    //        if axis ≈ (1,0,0) && |radius - tubeRadius| < tol::gapClose:
    //          Check normal direction (outward/inward):
    //            // Get UV midpoint of face parameter domain
    //            Standard_Real uMid = (surf.FirstUParameter() + surf.LastUParameter()) / 2;
    //            Standard_Real vMid = (surf.FirstVParameter() + surf.LastVParameter()) / 2;
    //            gp_Pnt pt; gp_Vec du, dv;
    //            surf.D1(uMid, vMid, pt, du, dv);
    //            gp_Vec normal = du.Crossed(dv);
    //            // Flip if face reversed
    //            if (face.Orientation() == TopAbs_REVERSED) normal.Reverse();
    //            // Check: does normal point away from tube axis?
    //            gp_Vec radial(0, pt.Y(), pt.Z()); // radial from X-axis
    //            If normal.Dot(radial) > 0 → OUTER_TUBE
    //            Else → INNER_TUBE
    //        elif |dot(axis, (1,0,0))| < 0.1 (axis ⊥ tube):
    //          → HOLE_WALL
    //        else:
    //          → OTHER
    //      GeomAbs_Plane:
    //        plane = surf.Plane()
    //        gp_Dir planeNormal = plane.Axis().Direction()
    //        if |dot(planeNormal, (1,0,0))| > 0.9:  // normal ≈ tube axis
    //          BBox of face → check X position
    //          endTol = min(5.0, detectedLength_ * 0.05)
    //          if X < endTol or X > length - endTol → END_CAP
    //          else → CUT_FACE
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
        
        // W-02 fix: Guard for faces not in faceMap_
        int id1 = faceMap_.FindIndex(f1);
        int id2 = faceMap_.FindIndex(f2);
        if (id1 < 1 || id2 < 1) continue;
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
    // C-01 fix: Full implementation detail
    
    // 1. Get edge midpoint
    Standard_Real first, last;
    Handle(Geom_Curve) curve = BRep_Tool::Curve(edge, first, last);
    if (curve.IsNull()) return true;  // assume concave if can't evaluate
    Standard_Real mid = (first + last) / 2.0;
    gp_Pnt midPt = curve->Value(mid);
    
    // 2. Get UV on face1 at midpoint using ShapeAnalysis_Surface
    Handle(Geom_Surface) surf1 = BRep_Tool::Surface(f1);
    Handle(Geom_Surface) surf2 = BRep_Tool::Surface(f2);
    ShapeAnalysis_Surface sas1(surf1);
    ShapeAnalysis_Surface sas2(surf2);
    gp_Pnt2d uv1 = sas1.ValueOfUV(midPt, tol::coincident);
    gp_Pnt2d uv2 = sas2.ValueOfUV(midPt, tol::coincident);
    
    // 3. Evaluate normals
    gp_Pnt p1; gp_Vec du1, dv1;
    surf1->D1(uv1.X(), uv1.Y(), p1, du1, dv1);
    gp_Vec n1 = du1.Crossed(dv1);
    if (f1.Orientation() == TopAbs_REVERSED) n1.Reverse();
    
    gp_Pnt p2; gp_Vec du2, dv2;
    surf2->D1(uv2.X(), uv2.Y(), p2, du2, dv2);
    gp_Vec n2 = du2.Crossed(dv2);
    if (f2.Orientation() == TopAbs_REVERSED) n2.Reverse();
    
    // 4. Compute angle between normals
    if (n1.Magnitude() < 1e-10 || n2.Magnitude() < 1e-10) return true;
    n1.Normalize();
    n2.Normalize();
    double cosAngle = n1.Dot(n2);
    
    // 5. angle > 90° (cosAngle < 0) → concave → cut boundary
    //    angle ≤ 90° (cosAngle ≥ 0) → convex → fillet/chamfer, skip
    return cosAngle < 0.0;
}
```

**2-pass strategy (from Risk Assessment):**
```cpp
// Pass 1: Skip dihedral check entirely → fast, may have false positives
// Pass 2: If too many features detected (>2x visual count), 
//          re-run with dihedral enabled

// Implementation flag:
bool useDihedralFilter_ = false;  // Start disabled

// In findCutBoundaryEdges():
if (useDihedralFilter_ && !isConcaveEdge(edge, f1, f2)) continue;
```

**Required includes for dihedral:**
```cpp
#include <ShapeAnalysis_Surface.hxx>
#include <Geom_Surface.hxx>
#include <Geom_Curve.hxx>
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
    std::vector<bool> used(boundaryEdges.size(), false);
    
    for (size_t startIdx = 0; startIdx < boundaryEdges.size(); startIdx++) {
        if (used[startIdx]) continue;
        
        // Start new chain
        used[startIdx] = true;
        std::vector<TopoDS_Edge> chain = { boundaryEdges[startIdx] };
        
        // Get start/end vertices (oriented)
        // C-03 fix: Standard_True = consider edge orientation
        TopoDS_Vertex vFirst, vLast;
        TopExp::Vertices(boundaryEdges[startIdx], vFirst, vLast, Standard_True);
        
        gp_Pnt startPt = BRep_Tool::Pnt(vFirst);
        gp_Pnt currentPt = BRep_Tool::Pnt(vLast);
        
        // Extend chain — C-03 fix: no iterator invalidation
        // Pattern: scan → mark used → restart scan
        bool extended = true;
        while (extended) {
            extended = false;
            for (size_t idx = 0; idx < boundaryEdges.size(); idx++) {
                if (used[idx]) continue;
                
                TopoDS_Vertex v1, v2;
                TopExp::Vertices(boundaryEdges[idx], v1, v2, Standard_True);
                gp_Pnt p1 = BRep_Tool::Pnt(v1);
                gp_Pnt p2 = BRep_Tool::Pnt(v2);
                
                if (currentPt.Distance(p1) < tol::gapClose) {
                    chain.push_back(boundaryEdges[idx]);
                    currentPt = p2;
                    used[idx] = true;
                    extended = true;
                    break;  // restart scan from beginning
                }
                if (currentPt.Distance(p2) < tol::gapClose) {
                    // Reverse edge to maintain consistent direction
                    chain.push_back(TopoDS::Edge(boundaryEdges[idx].Reversed()));
                    currentPt = p1;
                    used[idx] = true;
                    extended = true;
                    break;  // restart scan from beginning
                }
            }
        }
        
        // Check if closed
        if (currentPt.Distance(startPt) < tol::gapClose && chain.size() >= 3) {
            // W-03: BRepBuilderAPI_MakeWire — check IsDone after build
            BRepBuilderAPI_MakeWire wireBuilder;
            for (const auto& e : chain) wireBuilder.Add(e);
            if (wireBuilder.IsDone()) {
                loops.push_back(wireBuilder.Wire());
            }
            // else: log warning about wire build failure
        }
        // else: open chain → log warning with gap distance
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
        // W-04 fix: Fallback uses findMainFaces (not all faces)
        // This targets OUTER_TUBE faces only — same as original approach
        auto mainFaces = findMainFaces(analyzer, profile);
        for (int faceId : mainFaces) {
            auto loops = analyzer.getInnerLoops(faceId);
            for (auto& loop : loops) {
                CutLoopInfo info;
                info.loopId = loop.loopId;
                info.bbox = loop.bbox;
                cutLoops.push_back(info);
            }
        }
        if (!cutLoops.empty()) {
            output.warnings.push_back("Used inner-wire fallback method");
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
        feature.origin = FeatureOrigin::FromSTEP;
        feature.boundary3D.points = points;
        feature.boundary3D.isClosed = true;
        feature.isThrough = true;
        // classify type from geometry...
        feature.type = classifier.classify(loop, analyzer, 0, profile);
        output.features.features.push_back(feature);
    }
    
    output.seamAngle = findOptimalSeamAngle(output.features.features, profile);
    output.success = true;
    return output;
}
```

### Step 2: Commit

```
refactor(recognition): use getCutLoops() with inner-wire fallback
```

---

## Task 6: Viewer — Display Normalized Shape (C-04 fix)

**Files:** `src/geometry/occt/OcctTubeAnalyzer.h/.cpp`, `src/ui/TubeViewerWidget.h/.cpp`, `src/ui/MainWindow.cpp`

**C-04 fix:** NO duplicate normalize logic. Analyzer exposes normalized shape → viewer uses it.

### Step 1: Add `getNormalizedShape()` to OcctTubeAnalyzer

```cpp
// OcctTubeAnalyzer.h:
#ifdef LTC_HAS_OCCT
    const TopoDS_Shape& getNormalizedShape() const { return shape_; }
    // shape_ is already normalized after healTopology() → normalizeOrientation()
#endif
```

### Step 2: Add `displayShape()` to TubeViewerWidget (accepts TopoDS_Shape directly)

```cpp
// TubeViewerWidget.h:
#ifdef LTC_HAS_OCCT
    void displayShape(const TopoDS_Shape& shape);
#endif

// TubeViewerWidget.cpp:
void TubeViewerWidget::displayShape(const TopoDS_Shape& shape) {
    if (!impl_->initialized || impl_->context.IsNull()) return;
    if (!impl_->tubeShape.IsNull()) {
        impl_->context->Remove(impl_->tubeShape, Standard_False);
    }
    impl_->tubeShape = new AIS_Shape(shape);
    impl_->tubeShape->SetColor(Quantity_NOC_LIGHTSTEELBLUE);
    impl_->tubeShape->SetTransparency(0.3);
    impl_->context->Display(impl_->tubeShape, AIS_Shaded, -1, Standard_False);
    fitAll();
}
```

### Step 3: MainWindow gets normalized shape from pipeline

```cpp
// Option: PipelineRunner exposes analyzer after recognition
// OR: separate call flow

void MainWindow::onOpenStep() {
    // Import → StepImportStage → get profile
    // ...existing code...
    
    // Display normalized shape:
    // Load + normalize (same as pipeline does internally)
    auto stepReader = GeometryFactory::createStepReader();
    auto analyzer = GeometryFactory::createTubeAnalyzer();
    auto result = stepReader->import(path.toStdString());
    if (result.success) {
        int idx = result.tubeIndices.empty() ? 0 : result.tubeIndices[0];
        stepReader->transferToAnalyzer(*analyzer, idx);
        analyzer->healTopology(tol::healing);
        // healTopology calls normalizeOrientation internally
        // Now shape is normalized → display it
        auto* occtAnalyzer = dynamic_cast<OcctTubeAnalyzer*>(analyzer.get());
        if (occtAnalyzer) {
            viewer_->displayShape(occtAnalyzer->getNormalizedShape());
        }
    }
}
```

**Single source of truth:** `normalizeOrientation()` lives ONLY in OcctTubeAnalyzer. Viewer just displays whatever shape analyzer produces.

### Step 4: Remove old `displayStepShape()` (loads raw STEP → wrong coords)

### Step 5: Commit

```
fix(ui): viewer displays normalized shape from analyzer (no duplicate logic)
```

---

## Task 7: Integration Test + Debug Verification

**Files:** `tests/test_recognition.cpp`, manual UI test

### Step 1: Test with `test_onh.STEP`

```cpp
TEST_F(RecognitionTest, DetectsCutFeaturesFromSTEP) {
    // W-05 fix: Use __FILE__ based path for test data
    std::filesystem::path testFile = 
        std::filesystem::path(__FILE__).parent_path().parent_path() / "test_onh.STEP";
    
    if (!std::filesystem::exists(testFile)) {
        GTEST_SKIP() << "Test STEP file not available at: " << testFile.string();
    }
    
    auto stepReader = GeometryFactory::createStepReader();
    auto analyzer = GeometryFactory::createTubeAnalyzer();
    
    auto stepResult = stepReader->import(testFile);
    ASSERT_TRUE(stepResult.success);
    
    int tubeIdx = stepResult.tubeIndices.empty() ? 0 : stepResult.tubeIndices[0];
    stepReader->transferToAnalyzer(*analyzer, tubeIdx);
    analyzer->healTopology(tol::healing);
    
    auto tubeInfo = analyzer->analyzeTube();
    ASSERT_TRUE(tubeInfo.has_value());
    EXPECT_NEAR(tubeInfo->mainCylinder.radius, 25.0, 0.1);
    
    TubeProfile profile;
    profile.type = tubeInfo->profileType;
    profile.outerRadius = tubeInfo->mainCylinder.radius;
    profile.length = tubeInfo->length;
    
    RecognitionStage stage;
    auto result = stage.execute(*analyzer, profile);
    
    EXPECT_TRUE(result.success);
    EXPECT_GT(result.features.features.size(), 0);
    // File test_onh has ~7 cuts visible in SolidWorks
    EXPECT_GE(result.features.features.size(), 5);
    
    // Verify all features have valid boundary3D
    for (const auto& f : result.features.features) {
        EXPECT_GE(f.boundary3D.points.size(), 3);
        EXPECT_TRUE(f.boundary3D.isClosed);
    }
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
