# Phase 4: Feature Recognition (Part 2/2) — FeatureClassifier & End Cuts

> Continues from [plan-phase4-recognition-part1.md](plan-phase4-recognition-part1.md)

---

## Task 3: FeatureClassifier

**Files:**
- Create: `src/recognition/FeatureClassifier.h`
- Create: `src/recognition/FeatureClassifier.cpp`

- [ ] **Step 1: Implement FeatureClassifier.h**

```cpp
#pragma once

#include <core/cut_feature.h>
#include <core/tube_profile.h>
#include <geometry/api/ITubeAnalyzer.h>

namespace ltc {

class FeatureClassifier {
public:
    // Classify a single inner loop into feature type
    FeatureType classify(const WireLoopInfo& loop,
                         ITubeAnalyzer& analyzer,
                         int parentFaceId,
                         const TubeProfile& profile);

    // Post-process: detect end cuts by axial position
    void detectEndCuts(FeatureList& features, const TubeProfile& profile);

private:
    struct LoopGeometry {
        int edgeCount = 0;
        int lineEdges = 0;
        int arcEdges = 0;
        int bsplineEdges = 0;
        bool allSameRadius = false;
        double dominantRadius = 0.0;
        BBox3D bbox;
        double axialSpan = 0.0;
        double angularSpan = 0.0;  // degrees
    };

    LoopGeometry analyzeLoopGeometry(const WireLoopInfo& loop,
                                      ITubeAnalyzer& analyzer,
                                      int parentFaceId);

    bool isCircularHole(const LoopGeometry& geom) const;
    bool isOvalHole(const LoopGeometry& geom) const;
    bool isRectSlot(const LoopGeometry& geom) const;
    bool isCopeCut(const LoopGeometry& geom, ITubeAnalyzer& analyzer,
                    const WireLoopInfo& loop) const;
};

} // namespace ltc
```

- [ ] **Step 2: Implement FeatureClassifier.cpp**

```cpp
#include "FeatureClassifier.h"
#include <cmath>

namespace ltc {

FeatureType FeatureClassifier::classify(const WireLoopInfo& loop,
                                         ITubeAnalyzer& analyzer,
                                         int parentFaceId,
                                         const TubeProfile& profile) {
    auto geom = analyzeLoopGeometry(loop, analyzer, parentFaceId);

    // Decision tree (per spec-04 §4.1)
    if (isCircularHole(geom)) return FeatureType::CircularHole;
    if (isOvalHole(geom))     return FeatureType::OvalHole;
    if (isRectSlot(geom))     return FeatureType::RectSlot;
    if (isCopeCut(geom, analyzer, loop)) return FeatureType::CopeCut;

    return FeatureType::FreeformCutout;
}

FeatureClassifier::LoopGeometry FeatureClassifier::analyzeLoopGeometry(
    const WireLoopInfo& loop, ITubeAnalyzer& analyzer, int parentFaceId) {

    LoopGeometry geom;
    // Get discretized points for bbox
    auto points = analyzer.discretizeLoop(loop.loopId, 0.01);

    if (!points.empty()) {
        geom.bbox.min = points[0];
        geom.bbox.max = points[0];
        for (const auto& p : points) {
            geom.bbox.min.x = std::min(geom.bbox.min.x, p.x);
            geom.bbox.min.y = std::min(geom.bbox.min.y, p.y);
            geom.bbox.min.z = std::min(geom.bbox.min.z, p.z);
            geom.bbox.max.x = std::max(geom.bbox.max.x, p.x);
            geom.bbox.max.y = std::max(geom.bbox.max.y, p.y);
            geom.bbox.max.z = std::max(geom.bbox.max.z, p.z);
        }
        geom.axialSpan = geom.bbox.sizeX();
    }

    // Edge count heuristic based on point density changes
    // Simplified: count sharp direction changes
    geom.edgeCount = 0;
    if (points.size() >= 3) {
        for (size_t i = 1; i + 1 < points.size(); i++) {
            Vec3 d1 = points[i] - points[i-1];
            Vec3 d2 = points[i+1] - points[i];
            double dot = d1.normalized().dot(d2.normalized());
            if (dot < 0.95) geom.edgeCount++;  // significant direction change
        }
    }

    return geom;
}

bool FeatureClassifier::isCircularHole(const LoopGeometry& geom) const {
    // Circular hole: bbox is roughly square in YZ, few sharp edges
    double yzAspect = geom.bbox.sizeY() / std::max(geom.bbox.sizeZ(), 0.001);
    bool squarish = (yzAspect > 0.7 && yzAspect < 1.4);
    bool fewEdges = (geom.edgeCount <= 2);  // circle has 0-1 sharp changes
    bool smallAxialSpan = (geom.axialSpan < geom.bbox.sizeY() * 1.5);
    return squarish && fewEdges && smallAxialSpan;
}

bool FeatureClassifier::isOvalHole(const LoopGeometry& geom) const {
    // Oval: 4 direction changes (2 arcs + 2 lines transition)
    double yzAspect = geom.bbox.sizeY() / std::max(geom.bbox.sizeZ(), 0.001);
    return (geom.edgeCount >= 3 && geom.edgeCount <= 6) &&
           (yzAspect > 1.5 || yzAspect < 0.67);
}

bool FeatureClassifier::isRectSlot(const LoopGeometry& geom) const {
    // Rect slot: 4+ sharp corners
    return geom.edgeCount >= 4 && geom.edgeCount <= 8;
}

bool FeatureClassifier::isCopeCut(const LoopGeometry& geom,
                                   ITubeAnalyzer& analyzer,
                                   const WireLoopInfo& loop) const {
    // Cope cut: complex curve (many direction changes), spans large angular range
    return geom.edgeCount > 8;
}

void FeatureClassifier::detectEndCuts(FeatureList& features,
                                       const TubeProfile& profile) {
    double endTol = 5.0;  // mm from tube end

    for (auto& f : features.features) {
        if (f.boundary3D.points.empty()) continue;

        // Compute axial extent
        double minX = 1e9, maxX = -1e9;
        for (const auto& p : f.boundary3D.points) {
            minX = std::min(minX, p.x);
            maxX = std::max(maxX, p.x);
        }

        // At start of tube (near X=0)
        if (minX < endTol) {
            f.type = FeatureType::StraightEndCut;  // simplified
        }
        // At end of tube
        else if (maxX > profile.length - endTol) {
            f.type = FeatureType::StraightEndCut;
        }
    }
}

} // namespace ltc
```

- [ ] **Step 3: Update tests/CMakeLists.txt**

Add recognition tests:
```cmake
add_executable(recognition_tests
    test_recognition.cpp
)
target_link_libraries(recognition_tests PRIVATE
    recognition
    geometry_occt
    GTest::gtest_main
)
include(GoogleTest)
gtest_discover_tests(recognition_tests)
```

- [ ] **Step 4: Build and run tests**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R Recognition
```

Expected: Tests compile. Integration test skips if no STEP file available.

- [ ] **Step 5: Commit**

```powershell
git add src/recognition/FeatureClassifier.h src/recognition/FeatureClassifier.cpp
git add tests/CMakeLists.txt
git commit -m "feat(recognition): implement FeatureClassifier with decision tree"
```

---

## Phase 4 Completion Checklist

```
[ ] RecognitionStage — execute flow (find faces → extract loops → classify → end cuts)
[ ] Main face detection (round: largest cylinder, rect: 4 largest planar)
[ ] Inner loop extraction via ITubeAnalyzer
[ ] FeatureClassifier decision tree (CircularHole, Oval, Rect, Cope, Freeform)
[ ] End cut detection by axial position
[ ] Optimal seam angle calculation
[ ] Output: FeatureList with boundary3D populated
[ ] boundary2D NOT filled (Unwrap stage responsibility)
[ ] No OCCT headers in recognition/
```

**Next phase:** [plan-phase5-unwrap-part1.md](plan-phase5-unwrap-part1.md) — Surface unwrap + DXF wrapping.
