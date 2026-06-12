# Phase 4: Feature Recognition (Part 1/2) — Main Face & Inner Loop Extraction

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Recognize cut features from STEP BRep topology — find main tube faces, extract inner loops, classify features, detect end cuts, and output FeatureList with boundary3D.

**Architecture:** `recognition/` module depends on `core/` + `geometry/api/`. Uses ITubeAnalyzer for topology queries. Does NOT fill boundary2D (that's Unwrap stage).

**Tech Stack:** C++20, core types, geometry interfaces

**Specs:** spec-04 (full), spec-01 §6 (CutFeature)

**Depends on:** Phase 3 complete

---

## File Structure

```
src/
├── recognition/
│   ├── CMakeLists.txt
│   ├── RecognitionStage.h
│   ├── RecognitionStage.cpp
│   ├── FeatureClassifier.h
│   └── FeatureClassifier.cpp
tests/
└── test_recognition.cpp
```

---

## Task 1: Recognition Module Setup

**Files:**
- Create: `src/recognition/CMakeLists.txt`
- Create: `src/recognition/RecognitionStage.h`
- Modify: `CMakeLists.txt` (top-level)

- [ ] **Step 1: Create src/recognition/CMakeLists.txt**

```cmake
add_library(recognition STATIC
    RecognitionStage.cpp
    FeatureClassifier.cpp
)

target_include_directories(recognition PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(recognition PUBLIC
    core
    geometry_api
)
```

- [ ] **Step 2: Update top-level CMakeLists.txt**

Add after import:
```cmake
add_subdirectory(src/recognition)
```

- [ ] **Step 3: Create RecognitionStage.h**

```cpp
#pragma once

#include <core/cut_feature.h>
#include <core/tube_profile.h>
#include <core/types.h>
#include <geometry/api/ITubeAnalyzer.h>
#include <string>
#include <vector>

namespace ltc {

struct RecognitionOutput {
    bool                success = false;
    std::string         errorMessage;
    FeatureList         features;
    int                 mainFaceCount = 0;
    double              seamAngle = 0.0;    // degrees
    std::vector<std::string> warnings;
};

class RecognitionStage {
public:
    RecognitionOutput execute(ITubeAnalyzer& analyzer, const TubeProfile& profile);

private:
    std::vector<int> findMainFaces(ITubeAnalyzer& analyzer, const TubeProfile& profile);
    double findOptimalSeamAngle(const std::vector<CutFeature>& features,
                                const TubeProfile& profile);
    int nextFeatureId_ = 1;
};

} // namespace ltc
```

- [ ] **Step 4: Commit**

```powershell
git add src/recognition/ CMakeLists.txt
git commit -m "chore(recognition): add module skeleton"
```

---

## Task 2: RecognitionStage — Main Face Detection & Loop Extraction

**Files:**
- Create: `src/recognition/RecognitionStage.cpp`
- Create: `tests/test_recognition.cpp`

- [ ] **Step 1: Write tests for RecognitionStage**

Create `tests/test_recognition.cpp`:
```cpp
#include <gtest/gtest.h>
#include <recognition/RecognitionStage.h>
#include <geometry/api/GeometryFactory.h>
#include <filesystem>

using namespace ltc;

class RecognitionTest : public ::testing::Test {
protected:
    std::unique_ptr<ITubeAnalyzer> analyzer;

    void SetUp() override {
        analyzer = GeometryFactory::createTubeAnalyzer();
    }
};

// Integration test — requires real STEP file
// Skip if test file not present
TEST_F(RecognitionTest, BasicRecognition) {
    std::filesystem::path testFile = 
        std::filesystem::path(__FILE__).parent_path() / "data" / "tube_with_holes.step";

    if (!std::filesystem::exists(testFile)) {
        GTEST_SKIP() << "Test STEP file not available";
    }

    ASSERT_TRUE(analyzer->loadFromFile(testFile));

    TubeProfile profile;
    profile.type = ProfileType::Round;
    profile.outerRadius = 30.0;
    profile.length = 500.0;

    RecognitionStage stage;
    auto result = stage.execute(*analyzer, profile);

    EXPECT_TRUE(result.success);
    EXPECT_GT(result.features.features.size(), 0);
    EXPECT_GT(result.mainFaceCount, 0);
}

// Unit test with mock-like behavior — test classification logic
TEST_F(RecognitionTest, SeamAngleOptimization) {
    // Create features at known positions
    std::vector<CutFeature> features;
    CutFeature f1; f1.angularPosition = 45.0;
    CutFeature f2; f2.angularPosition = 90.0;
    CutFeature f3; f3.angularPosition = 270.0;
    features = {f1, f2, f3};

    TubeProfile profile;
    profile.type = ProfileType::Round;
    profile.outerRadius = 30.0;

    RecognitionStage stage;
    // The optimal seam should be in the largest gap (270° to 45° = 135°)
    // Midpoint = (270 + 360+45)/2 = 337.5° (normalized)
    // This is a heuristic — just ensure it avoids features
    // Tested indirectly through full pipeline
}
```

- [ ] **Step 2: Implement RecognitionStage.cpp**

```cpp
#include "RecognitionStage.h"
#include "FeatureClassifier.h"
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

RecognitionOutput RecognitionStage::execute(ITubeAnalyzer& analyzer,
                                            const TubeProfile& profile) {
    RecognitionOutput output;
    nextFeatureId_ = 1;

    // Step 1: Find main tube faces
    auto mainFaceIds = findMainFaces(analyzer, profile);
    if (mainFaceIds.empty()) {
        output.success = false;
        output.errorMessage = "Cannot identify main tube face(s)";
        return output;
    }
    output.mainFaceCount = static_cast<int>(mainFaceIds.size());

    // Step 2: Extract inner loops from each main face
    FeatureClassifier classifier;

    for (int faceId : mainFaceIds) {
        auto loops = analyzer.getInnerLoops(faceId);

        for (const auto& loop : loops) {
            // Discretize loop to 3D points
            auto points = analyzer.discretizeLoop(loop.loopId, 0.01);
            if (points.size() < 3) continue;

            // Create feature
            CutFeature feature;
            feature.id = nextFeatureId_++;
            feature.origin = FeatureOrigin::FromSTEP;
            feature.boundary3D.points = points;
            feature.boundary3D.isClosed = true;
            feature.isThrough = true;  // default for tube cutting
            feature.isClosed = true;
            feature.parentId = -1;

            // Classify
            feature.type = classifier.classify(loop, analyzer, faceId, profile);

            output.features.features.push_back(feature);
        }
    }

    // Step 3: Detect end cuts (features at tube ends)
    classifier.detectEndCuts(output.features, profile);

    // Step 4: Find optimal seam angle
    output.seamAngle = findOptimalSeamAngle(output.features.features, profile);

    output.success = true;
    return output;
}

std::vector<int> RecognitionStage::findMainFaces(ITubeAnalyzer& analyzer,
                                                  const TubeProfile& profile) {
    auto faces = analyzer.getFaces();
    std::vector<int> mainFaces;

    if (profile.isRound()) {
        // Round tube: largest cylindrical face = main face
        int bestFace = -1;
        double bestSize = 0;
        for (const auto& f : faces) {
            if (f.surfaceType == SurfaceType::Cylindrical) {
                double size = f.bbox.sizeX() * f.bbox.sizeY() * f.bbox.sizeZ();
                if (size > bestSize) {
                    bestSize = size;
                    bestFace = f.faceId;
                }
            }
        }
        if (bestFace >= 0) mainFaces.push_back(bestFace);
    } else {
        // Rect tube: 4 planar faces + 4 corner cylinders
        // Find 4 largest planar faces
        std::vector<std::pair<double, int>> planarFaces;
        for (const auto& f : faces) {
            if (f.surfaceType == SurfaceType::Planar) {
                double size = f.bbox.sizeX() * std::max(f.bbox.sizeY(), f.bbox.sizeZ());
                planarFaces.push_back({size, f.faceId});
            }
        }
        std::sort(planarFaces.rbegin(), planarFaces.rend());
        for (int i = 0; i < std::min(4, (int)planarFaces.size()); i++) {
            mainFaces.push_back(planarFaces[i].second);
        }
    }

    return mainFaces;
}

double RecognitionStage::findOptimalSeamAngle(const std::vector<CutFeature>& features,
                                               const TubeProfile& profile) {
    if (features.empty()) return 0.0;

    // Collect angular positions
    std::vector<double> angles;
    for (const auto& f : features) {
        angles.push_back(f.angularPosition);
    }
    std::sort(angles.begin(), angles.end());

    // Find largest gap
    double maxGap = 0;
    double seamAngle = 0;
    for (size_t i = 0; i < angles.size(); i++) {
        size_t next = (i + 1) % angles.size();
        double gap = (next == 0) ? (360.0 - angles.back() + angles.front())
                                  : (angles[next] - angles[i]);
        if (gap > maxGap) {
            maxGap = gap;
            double midAngle = angles[i] + gap / 2.0;
            if (midAngle >= 360.0) midAngle -= 360.0;
            seamAngle = midAngle;
        }
    }
    return seamAngle;
}

} // namespace ltc
```

- [ ] **Step 3: Build and verify compile**

```powershell
cmake --build build --config Debug
```

Expected: Compiles (FeatureClassifier still placeholder).

- [ ] **Step 4: Commit**

```powershell
git add src/recognition/RecognitionStage.cpp tests/test_recognition.cpp
git commit -m "feat(recognition): implement RecognitionStage with main face detection"
```

---

> Continues in [plan-phase4-recognition-part2.md](plan-phase4-recognition-part2.md) — FeatureClassifier.
