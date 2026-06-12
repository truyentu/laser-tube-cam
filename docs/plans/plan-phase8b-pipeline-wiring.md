# Phase 8b: Pipeline Wiring — rebuildFrom() Implementation

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Implement `TubeDocument::rebuildFrom()` — the central pipeline orchestrator that runs all stages in sequence, and add the missing `PostProcessStage` class.

**Architecture:** `rebuildFrom()` lives in `core/` (implementation in `.cpp`). It creates geometry engine instances via `GeometryFactory`, injects them into stages, and writes results back into TubeDocument fields. Each stage is independent — the orchestrator is the only place that knows the full pipeline.

**Tech Stack:** C++20, all stage modules, GeometryFactory

**Specs:** spec-01 §12 (rebuildFrom pseudo-code), spec-08 §7 (PostProcessStage)

**Depends on:** All phases 1-8 complete

---

## File Structure

```
src/
├── core/
│   └── tube_document.cpp              ← NEW: rebuildFrom() implementation
├── postprocessor/
│   ├── PostProcessStage.h             ← NEW
│   └── PostProcessStage.cpp           ← NEW
tests/
└── test_pipeline.cpp                  ← integration test
```

---

## Task 1: PostProcessStage Class

**Files:**
- Create: `src/postprocessor/PostProcessStage.h`
- Create: `src/postprocessor/PostProcessStage.cpp`

- [ ] **Step 1: Implement PostProcessStage.h**

```cpp
#pragma once

#include <core/toolpath.h>
#include <core/tube_profile.h>
#include <core/process_params.h>
#include "PostProcessorRegistry.h"
#include <string>
#include <vector>

namespace ltc {

struct PostProcessOutput {
    bool                success = false;
    std::string         errorMessage;
    std::string         gcode;
    std::string         filename;
    int                 lineCount = 0;
    double              estimatedTime = 0.0;
    std::vector<std::string> warnings;
};

class PostProcessStage {
public:
    PostProcessOutput execute(const MachineToolpathSet& machinePaths,
                              const TubeProfile& profile,
                              const MachineConfig& machine,
                              const std::string& postName);
};

} // namespace ltc
```

- [ ] **Step 2: Implement PostProcessStage.cpp**

```cpp
#include "PostProcessStage.h"
#include <sstream>

namespace ltc {

PostProcessOutput PostProcessStage::execute(const MachineToolpathSet& machinePaths,
                                             const TubeProfile& profile,
                                             const MachineConfig& machine,
                                             const std::string& postName) {
    PostProcessOutput output;

    auto post = PostProcessorRegistry::instance().create(postName);
    if (!post) {
        output.success = false;
        output.errorMessage = "Post-processor not found: " + postName;
        return output;
    }

    auto result = post->generate(machinePaths, machine, profile);
    if (result.isErr()) {
        output.success = false;
        output.errorMessage = result.error();
        return output;
    }

    output.gcode = result.value();
    output.success = true;

    // Count lines
    output.lineCount = 0;
    for (char c : output.gcode) {
        if (c == '\n') output.lineCount++;
    }

    // Suggested filename
    auto cfg = post->config();
    output.filename = "output" + cfg.fileExtension;

    return output;
}

} // namespace ltc
```

- [ ] **Step 3: Add to postprocessor/custom/CMakeLists.txt**

Update to include PostProcessStage:
```cmake
add_library(postprocessor_custom STATIC
    CustomPostProcessor.cpp
    ../PostProcessStage.cpp
)
target_include_directories(postprocessor_custom PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(postprocessor_custom PUBLIC postprocessor_api core)
```

- [ ] **Step 4: Commit**

```powershell
git add src/postprocessor/PostProcessStage.h src/postprocessor/PostProcessStage.cpp
git commit -m "feat(postprocessor): add PostProcessStage class"
```

---

## Task 2: TubeDocument::rebuildFrom() Implementation

**Files:**
- Create: `src/core/tube_document.cpp`
- Modify: `src/core/CMakeLists.txt`

- [ ] **Step 1: Create src/core/tube_document.cpp**

```cpp
#include "tube_document.h"
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <geometry/api/ITubeAnalyzer.h>
#include <geometry/api/ICurveOperations.h>
#include <recognition/RecognitionStage.h>
#include <wrapping/DxfWrapStage.h>
#include <unwrap/UnwrapStage.h>
#include <toolpath/ToolpathStage.h>
#include <compensation/CompensationStage.h>
#include <ordering/OrderingStage.h>
#include <machine/KinematicsStage.h>
#include <postprocessor/PostProcessStage.h>

namespace ltc {

void TubeDocument::rebuildFrom(PipelineStage stage) {
    auto analyzer = GeometryFactory::createTubeAnalyzer();
    auto mapper   = GeometryFactory::createSurfaceMapper();
    auto curveOps = GeometryFactory::createCurveOperations();

    mapper->setTubeProfile(profile);
    mapper->setSeamAngle(seamAngle);

    int start = static_cast<int>(stage);

    // Stage 0: Import — triggered by user action, not auto-rebuild
    if (start <= 0 && !pipelineState.isValid(PipelineStage::Import)) {
        pipelineState.stageValid[0] = true;
    }

    // Stage 1: Recognition / DXF Wrapping
    if (start <= 1 && !pipelineState.isValid(PipelineStage::Recognition)) {
        if (importedGeom.isSTEP()) {
            RecognitionStage recogStage;
            auto result = recogStage.execute(*analyzer, profile);
            if (result.success) {
                features = std::move(result.features);
                seamAngle = result.seamAngle;
                mapper->setSeamAngle(seamAngle);
            }
        } else if (importedGeom.isDXF()) {
            DxfWrapStage wrapStage;
            auto result = wrapStage.execute(importedGeom, profile, *mapper);
            if (result.success) {
                features = std::move(result.features);
            }
        }
        pipelineState.stageValid[1] = true;
    }

    // Stage 2: Unwrap (3D → 2D for all features)
    if (start <= 2 && !pipelineState.isValid(PipelineStage::Unwrap)) {
        UnwrapStage unwrapStage;
        unwrapStage.execute(features, *mapper, profile);
        pipelineState.stageValid[2] = true;
    }

    // Stage 3: Toolpath generation
    if (start <= 3 && !pipelineState.isValid(PipelineStage::Toolpath)) {
        ToolpathStage toolpathStage;
        auto result = toolpathStage.execute(features, profile, params, *mapper);
        if (result.success) {
            toolpaths = std::move(result.toolpaths);
        }
        pipelineState.stageValid[3] = true;
    }

    // Stage 4: Compensation (kerf + lead-in/out)
    if (start <= 4 && !pipelineState.isValid(PipelineStage::Compensate)) {
        CompensationStage compStage;
        auto result = compStage.execute(toolpaths, features, params, profile, *curveOps);
        if (result.success) {
            toolpaths = std::move(result.compensatedPaths);
        }
        pipelineState.stageValid[4] = true;
    }

    // Stage 5: Ordering
    if (start <= 5 && !pipelineState.isValid(PipelineStage::Ordering)) {
        OrderingStage orderStage;
        auto result = orderStage.execute(toolpaths, features, params);
        if (result.success) {
            toolpaths = std::move(result.orderedPaths);
        }
        pipelineState.stageValid[5] = true;
    }

    // Stage 6: Kinematics
    if (start <= 6 && !pipelineState.isValid(PipelineStage::Kinematics)) {
        KinematicsStage kinStage;
        auto result = kinStage.execute(toolpaths, profile, machine, *mapper);
        if (result.success) {
            machinePaths = std::move(result.machinePaths);
        }
        pipelineState.stageValid[6] = true;
    }

    // Stage 7: Post-process
    if (start <= 7 && !pipelineState.isValid(PipelineStage::PostProcess)) {
        PostProcessStage postStage;
        auto result = postStage.execute(machinePaths, profile, machine, selectedPostName);
        if (result.success) {
            gcode.content = std::move(result.gcode);
            gcode.postName = selectedPostName;
            gcode.lineCount = result.lineCount;
            gcode.estimatedTime = result.estimatedTime;
        }
        pipelineState.stageValid[7] = true;
    }
}

} // namespace ltc
```

- [ ] **Step 2: Update src/core/CMakeLists.txt**

```cmake
add_library(core STATIC
    math_types.cpp
    contour.cpp
    tube_profile.cpp
    cut_feature.cpp
    tube_document.cpp
)

target_include_directories(core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_compile_features(core PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(core PRIVATE /W4)
endif()

# tube_document.cpp needs all stage headers — link them
# NOTE: This creates circular dependency core→stages→core
# Solution: tube_document.cpp compiled separately in a "pipeline" lib
```

**IMPORTANT:** `tube_document.cpp` includes stage headers, but stages link `core`. This creates a circular dependency. The fix:

- [ ] **Step 3: Create src/pipeline/ module to avoid circular deps**

Move `rebuildFrom()` into a separate library:

Create `src/pipeline/CMakeLists.txt`:
```cmake
add_library(pipeline STATIC
    PipelineRunner.cpp
)
target_include_directories(pipeline PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(pipeline PUBLIC
    core
    geometry_api
    recognition
    unwrap
    wrapping
    toolpath
    compensation
    ordering
    machine
    postprocessor_custom
)
```

Create `src/pipeline/PipelineRunner.h`:
```cpp
#pragma once

#include <core/tube_document.h>

namespace ltc {

class PipelineRunner {
public:
    // Run pipeline stages starting from the given stage
    void rebuildFrom(TubeDocument& doc, PipelineStage stage);
};

} // namespace ltc
```

Create `src/pipeline/PipelineRunner.cpp`:
```cpp
#include "PipelineRunner.h"
#include <geometry/api/GeometryFactory.h>
#include <recognition/RecognitionStage.h>
#include <wrapping/DxfWrapStage.h>
#include <unwrap/UnwrapStage.h>
#include <toolpath/ToolpathStage.h>
#include <compensation/CompensationStage.h>
#include <ordering/OrderingStage.h>
#include <machine/KinematicsStage.h>
#include <postprocessor/PostProcessStage.h>

namespace ltc {

void PipelineRunner::rebuildFrom(TubeDocument& doc, PipelineStage stage) {
    auto analyzer = GeometryFactory::createTubeAnalyzer();
    auto mapper   = GeometryFactory::createSurfaceMapper();
    auto curveOps = GeometryFactory::createCurveOperations();

    mapper->setTubeProfile(doc.profile);
    mapper->setSeamAngle(doc.seamAngle);

    int start = static_cast<int>(stage);

    if (start <= 0 && !doc.pipelineState.isValid(PipelineStage::Import)) {
        doc.pipelineState.stageValid[0] = true;
    }

    if (start <= 1 && !doc.pipelineState.isValid(PipelineStage::Recognition)) {
        if (doc.importedGeom.isSTEP()) {
            RecognitionStage recogStage;
            auto result = recogStage.execute(*analyzer, doc.profile);
            if (result.success) {
                doc.features = std::move(result.features);
                doc.seamAngle = result.seamAngle;
                mapper->setSeamAngle(doc.seamAngle);
            }
        } else if (doc.importedGeom.isDXF()) {
            DxfWrapStage wrapStage;
            auto result = wrapStage.execute(doc.importedGeom, doc.profile, *mapper);
            if (result.success) {
                doc.features = std::move(result.features);
            }
        }
        doc.pipelineState.stageValid[1] = true;
    }

    if (start <= 2 && !doc.pipelineState.isValid(PipelineStage::Unwrap)) {
        UnwrapStage unwrapStage;
        unwrapStage.execute(doc.features, *mapper, doc.profile);
        doc.pipelineState.stageValid[2] = true;
    }

    if (start <= 3 && !doc.pipelineState.isValid(PipelineStage::Toolpath)) {
        ToolpathStage toolpathStage;
        auto result = toolpathStage.execute(doc.features, doc.profile, doc.params, *mapper);
        if (result.success) {
            doc.toolpaths = std::move(result.toolpaths);
        }
        doc.pipelineState.stageValid[3] = true;
    }

    if (start <= 4 && !doc.pipelineState.isValid(PipelineStage::Compensate)) {
        CompensationStage compStage;
        auto result = compStage.execute(doc.toolpaths, doc.features, doc.params,
                                         doc.profile, *curveOps);
        if (result.success) {
            doc.toolpaths = std::move(result.compensatedPaths);
        }
        doc.pipelineState.stageValid[4] = true;
    }

    if (start <= 5 && !doc.pipelineState.isValid(PipelineStage::Ordering)) {
        OrderingStage orderStage;
        auto result = orderStage.execute(doc.toolpaths, doc.features, doc.params);
        if (result.success) {
            doc.toolpaths = std::move(result.orderedPaths);
        }
        doc.pipelineState.stageValid[5] = true;
    }

    if (start <= 6 && !doc.pipelineState.isValid(PipelineStage::Kinematics)) {
        KinematicsStage kinStage;
        auto result = kinStage.execute(doc.toolpaths, doc.profile, doc.machine, *mapper);
        if (result.success) {
            doc.machinePaths = std::move(result.machinePaths);
        }
        doc.pipelineState.stageValid[6] = true;
    }

    if (start <= 7 && !doc.pipelineState.isValid(PipelineStage::PostProcess)) {
        PostProcessStage postStage;
        auto result = postStage.execute(doc.machinePaths, doc.profile,
                                         doc.machine, doc.selectedPostName);
        if (result.success) {
            doc.gcode.content = std::move(result.gcode);
            doc.gcode.postName = doc.selectedPostName;
            doc.gcode.lineCount = result.lineCount;
            doc.gcode.estimatedTime = result.estimatedTime;
        }
        doc.pipelineState.stageValid[7] = true;
    }
}

} // namespace ltc
```

- [ ] **Step 4: Update TubeDocument to delegate to PipelineRunner**

Update `src/core/tube_document.h` — remove `rebuildFrom()` declaration (it moves to PipelineRunner). Or keep it as a convenience wrapper that the UI calls via PipelineRunner.

Alternatively, keep `tube_document.h` as data-only and call `PipelineRunner::rebuildFrom(doc, stage)` from UI directly.

- [ ] **Step 5: Update top-level CMakeLists.txt**

```cmake
add_subdirectory(src/pipeline)
```

- [ ] **Step 6: Commit**

```powershell
git add src/pipeline/ src/postprocessor/PostProcessStage.h src/postprocessor/PostProcessStage.cpp
git commit -m "feat(pipeline): implement PipelineRunner with full rebuildFrom() orchestration"
```

---

## Task 3: Integration Test

**Files:**
- Create: `tests/test_pipeline.cpp`

- [ ] **Step 1: Write pipeline integration test**

```cpp
#include <gtest/gtest.h>
#include <pipeline/PipelineRunner.h>
#include <core/tube_document.h>
#include <geometry/api/GeometryFactory.h>
#include <postprocessor/PostProcessorRegistry.h>
#include <postprocessor/custom/CustomPostProcessor.h>
#include <cmath>

using namespace ltc;

class PipelineTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Register custom post-processor
        PostProcessorRegistry::instance().registerPost("custom",
            []{ return std::make_unique<CustomPostProcessor>(); });
    }
};

TEST_F(PipelineTest, DxfEndToEnd) {
    TubeDocument doc;
    doc.profile.type = ProfileType::Round;
    doc.profile.outerRadius = 30.0;
    doc.profile.length = 1000.0;
    doc.profile.wallThickness = 2.0;

    // Simulate DXF import: one circular contour
    doc.importedGeom.source = ImportSource::DXF;
    Contour2D circle;
    int N = 36;
    for (int i = 0; i < N; i++) {
        double a = 2.0 * M_PI * i / N;
        circle.points.push_back({100.0 + 10.0 * std::cos(a),
                                  50.0 + 10.0 * std::sin(a)});
    }
    circle.isClosed = true;
    doc.importedGeom.dxfCutContours = {circle};

    doc.params.kerf.width = 0.2;
    doc.params.cutting.feedrate = 3000.0;
    doc.params.cutting.power = 1000.0;
    doc.machine.type = MachineType::XA;
    doc.machine.xAxis.maxVelocity = 20000.0;
    doc.machine.aAxis.maxVelocity = 36000.0;
    doc.selectedPostName = "custom";

    // Run full pipeline
    PipelineRunner runner;
    runner.rebuildFrom(doc, PipelineStage::Import);

    // Verify all stages ran
    for (int i = 0; i < 8; i++) {
        EXPECT_TRUE(doc.pipelineState.isValid(static_cast<PipelineStage>(i)))
            << "Stage " << i << " not valid";
    }

    // Verify outputs
    EXPECT_FALSE(doc.features.features.empty());
    EXPECT_FALSE(doc.toolpaths.paths.empty());
    EXPECT_FALSE(doc.machinePaths.paths.empty());
    EXPECT_FALSE(doc.gcode.isEmpty());
    EXPECT_NE(doc.gcode.content.find("G1"), std::string::npos);
    EXPECT_NE(doc.gcode.content.find("M30"), std::string::npos);
}

TEST_F(PipelineTest, IncrementalRebuild) {
    TubeDocument doc;
    doc.profile.type = ProfileType::Round;
    doc.profile.outerRadius = 25.0;
    doc.profile.length = 500.0;
    doc.profile.wallThickness = 1.5;

    doc.importedGeom.source = ImportSource::DXF;
    Contour2D square;
    square.points = {{50,20}, {70,20}, {70,40}, {50,40}};
    square.isClosed = true;
    doc.importedGeom.dxfCutContours = {square};
    doc.selectedPostName = "custom";
    doc.machine.type = MachineType::XA;
    doc.machine.xAxis.maxVelocity = 20000.0;
    doc.machine.aAxis.maxVelocity = 36000.0;

    PipelineRunner runner;

    // Full build
    runner.rebuildFrom(doc, PipelineStage::Import);
    std::string gcode1 = doc.gcode.content;

    // Change kerf → only rebuild from Compensate
    doc.params.kerf.width = 0.3;
    doc.pipelineState.invalidateFrom(PipelineStage::Compensate);
    runner.rebuildFrom(doc, PipelineStage::Compensate);

    // G-code should be different (different offset)
    EXPECT_NE(doc.gcode.content, gcode1);
    // But stages 0-2 should still be valid (not re-run)
    EXPECT_TRUE(doc.pipelineState.isValid(PipelineStage::Import));
    EXPECT_TRUE(doc.pipelineState.isValid(PipelineStage::Recognition));
    EXPECT_TRUE(doc.pipelineState.isValid(PipelineStage::Unwrap));
}
```

- [ ] **Step 2: Update tests/CMakeLists.txt**

```cmake
add_executable(pipeline_tests
    test_pipeline.cpp
)
target_link_libraries(pipeline_tests PRIVATE
    pipeline
    geometry_occt
    GTest::gtest_main
)
include(GoogleTest)
gtest_discover_tests(pipeline_tests)
```

- [ ] **Step 3: Build and run**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R pipeline_tests
```

Expected: End-to-end pipeline test PASSES — DXF → G-code in one call.

- [ ] **Step 4: Commit**

```powershell
git add tests/test_pipeline.cpp tests/CMakeLists.txt
git commit -m "test(pipeline): add end-to-end integration test"
```

---

## Phase 8b Completion Checklist

```
[ ] PostProcessStage class created (wraps registry + IPostProcessor)
[ ] PipelineRunner::rebuildFrom() — full 8-stage orchestration
[ ] No circular dependencies (pipeline/ links all stages, core/ stays clean)
[ ] GeometryFactory injects mapper/analyzer/curveOps into stages
[ ] seamAngle stored in TubeDocument, passed to mapper
[ ] Incremental rebuild works (only dirty stages re-run)
[ ] End-to-end integration test: DXF → features → toolpath → G-code
[ ] selectedPostName plumbed through to PostProcessStage
```
