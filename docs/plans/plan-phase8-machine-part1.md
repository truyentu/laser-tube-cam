# Phase 8: Machine Kinematics & Post-Processor (Part 1/2) — KinematicsStage

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Convert surface-coordinate toolpaths (CLPoints) to machine axis values (MachinePoints), handle feedrate scaling and angle unwrapping, then generate G-code via pluggable post-processor.

**Architecture:** `machine/` module converts CLPoint→MachinePoint based on machine type (XA/XYA/XYZA). `postprocessor/` generates G-code text from MachineToolpathSet.

**Tech Stack:** C++20, core types, ISurfaceMapper (for rect tube head height)

**Specs:** spec-08 (full)

**Depends on:** Phase 7 complete (ordered, compensated toolpaths)

---

## File Structure

```
src/
├── machine/
│   ├── CMakeLists.txt
│   ├── KinematicsStage.h
│   └── KinematicsStage.cpp
├── postprocessor/
│   ├── api/
│   │   ├── CMakeLists.txt
│   │   └── IPostProcessor.h
│   ├── custom/
│   │   ├── CMakeLists.txt
│   │   ├── CustomPostProcessor.h
│   │   └── CustomPostProcessor.cpp
│   └── PostProcessorRegistry.h
tests/
├── test_kinematics.cpp
└── test_postprocessor.cpp
```

---

## Task 1: KinematicsStage

**Files:**
- Create: `src/machine/CMakeLists.txt`
- Create: `src/machine/KinematicsStage.h`
- Create: `src/machine/KinematicsStage.cpp`
- Create: `tests/test_kinematics.cpp`
- Modify: `CMakeLists.txt`

- [ ] **Step 1: Create src/machine/CMakeLists.txt**

```cmake
add_library(machine STATIC
    KinematicsStage.cpp
)
target_include_directories(machine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(machine PUBLIC core geometry_api)
```

- [ ] **Step 2: Update top-level CMakeLists.txt**

```cmake
add_subdirectory(src/machine)
add_subdirectory(src/postprocessor/api)
add_subdirectory(src/postprocessor/custom)
```

- [ ] **Step 3: Write tests for KinematicsStage**

Create `tests/test_kinematics.cpp`:
```cpp
#include <gtest/gtest.h>
#include <machine/KinematicsStage.h>
#include <geometry/api/GeometryFactory.h>
#include <core/toolpath.h>
#include <core/tube_profile.h>
#include <core/process_params.h>
#include <cmath>

using namespace ltc;

class KinematicsTest : public ::testing::Test {
protected:
    TubeProfile roundTube;
    MachineConfig machine;
    std::unique_ptr<ISurfaceMapper> mapper;

    void SetUp() override {
        roundTube.type = ProfileType::Round;
        roundTube.outerRadius = 30.0;
        roundTube.length = 1000.0;

        machine.type = MachineType::XA;
        machine.xAxis.maxVelocity = 20000.0;
        machine.aAxis.maxVelocity = 36000.0;
        machine.defaultStandoff = 1.0;
        machine.chuckGripLength = 80.0;

        mapper = GeometryFactory::createSurfaceMapper();
        mapper->setTubeProfile(roundTube);
        mapper->setSeamAngle(0.0);
    }
};

TEST_F(KinematicsTest, XA_BasicConversion) {
    ToolpathSet paths;
    Toolpath p;
    p.featureId = 1;
    p.points = {
        {100.0, 45.0, 3000.0, 1000.0, CLPoint::Cut},
        {110.0, 50.0, 3000.0, 1000.0, CLPoint::Cut}
    };
    paths.paths.push_back(p);

    KinematicsStage stage;
    auto result = stage.execute(paths, roundTube, machine, *mapper);

    EXPECT_TRUE(result.success);
    ASSERT_EQ(result.machinePaths.paths.size(), 1);
    ASSERT_EQ(result.machinePaths.paths[0].points.size(), 2);
    EXPECT_DOUBLE_EQ(result.machinePaths.paths[0].points[0].X, 100.0);
    EXPECT_DOUBLE_EQ(result.machinePaths.paths[0].points[0].A, 45.0);
}

TEST_F(KinematicsTest, AngleUnwrap) {
    ToolpathSet paths;
    Toolpath p;
    p.featureId = 1;
    // Crossing 360°→0° should unwrap to continuous
    p.points = {
        {100.0, 350.0, 3000.0, 1000.0, CLPoint::Cut},
        {101.0, 355.0, 3000.0, 1000.0, CLPoint::Cut},
        {102.0, 5.0, 3000.0, 1000.0, CLPoint::Cut},  // wrapped from 365
    };
    paths.paths.push_back(p);

    KinematicsStage stage;
    auto result = stage.execute(paths, roundTube, machine, *mapper);

    EXPECT_TRUE(result.success);
    auto& pts = result.machinePaths.paths[0].points;
    // Should be continuous: 350, 355, 365 (not 350, 355, 5)
    EXPECT_NEAR(pts[2].A, 365.0, 0.1);
}

TEST_F(KinematicsTest, FeedrateScaling) {
    ToolpathSet paths;
    Toolpath p;
    p.featureId = 1;
    // Large angle change in small X → requires scaling
    p.points = {
        {100.0, 0.0, 50000.0, 1000.0, CLPoint::Cut},   // very high feed
        {100.1, 90.0, 50000.0, 1000.0, CLPoint::Cut},  // 90° in 0.1mm
    };
    paths.paths.push_back(p);

    machine.aAxis.maxVelocity = 36000.0;  // deg/min

    KinematicsStage stage;
    auto result = stage.execute(paths, roundTube, machine, *mapper);

    EXPECT_TRUE(result.success);
    // Feedrate should be scaled down
    EXPECT_LT(result.machinePaths.paths[0].points[1].F, 50000.0);
}

TEST_F(KinematicsTest, ChuckZoneWarning) {
    ToolpathSet paths;
    Toolpath p;
    p.featureId = 1;
    p.points = {
        {50.0, 45.0, 3000.0, 1000.0, CLPoint::Cut},  // inside chuck zone (80mm)
    };
    paths.paths.push_back(p);

    KinematicsStage stage;
    auto result = stage.execute(paths, roundTube, machine, *mapper);

    EXPECT_TRUE(result.success);
    EXPECT_GE(result.warnings.size(), 1);
}
```

- [ ] **Step 4: Implement KinematicsStage.h**

```cpp
#pragma once

#include <core/toolpath.h>
#include <core/tube_profile.h>
#include <core/process_params.h>
#include <geometry/api/ISurfaceMapper.h>
#include <string>
#include <vector>

namespace ltc {

struct KinematicsOutput {
    bool                    success = false;
    std::string             errorMessage;
    MachineToolpathSet      machinePaths;
    std::vector<std::string> warnings;
};

class KinematicsStage {
public:
    KinematicsOutput execute(const ToolpathSet& orderedPaths,
                             const TubeProfile& profile,
                             const MachineConfig& machine,
                             ISurfaceMapper& mapper);

private:
    MachineToolpath convertPath(const Toolpath& path, const TubeProfile& profile,
                                 const MachineConfig& machine, ISurfaceMapper& mapper);
    void unwrapAngles(MachineToolpath& path);
    void scaleFeedrates(MachineToolpath& path, const TubeProfile& profile,
                        const MachineConfig& machine);
    void validateChuckZone(const MachineToolpathSet& paths,
                           const MachineConfig& machine,
                           std::vector<std::string>& warnings);
};

} // namespace ltc
```

- [ ] **Step 5: Implement KinematicsStage.cpp**

```cpp
#include "KinematicsStage.h"
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

KinematicsOutput KinematicsStage::execute(const ToolpathSet& orderedPaths,
                                           const TubeProfile& profile,
                                           const MachineConfig& machine,
                                           ISurfaceMapper& mapper) {
    KinematicsOutput output;

    for (const auto& path : orderedPaths.paths) {
        auto mpath = convertPath(path, profile, machine, mapper);
        unwrapAngles(mpath);
        scaleFeedrates(mpath, profile, machine);
        output.machinePaths.paths.push_back(mpath);
    }

    validateChuckZone(output.machinePaths, machine, output.warnings);
    output.success = true;
    return output;
}

MachineToolpath KinematicsStage::convertPath(const Toolpath& path,
                                              const TubeProfile& profile,
                                              const MachineConfig& machine,
                                              ISurfaceMapper& mapper) {
    MachineToolpath mpath;
    mpath.featureId = path.featureId;
    mpath.totalLength = path.totalLength;
    mpath.estimatedTime = path.estimatedTime;

    for (const auto& cl : path.points) {
        MachinePoint mp;
        mp.X = cl.x;
        mp.A = cl.a;
        mp.F = cl.feedrate;
        mp.P = cl.power;
        mp.type = cl.pointType;

        // Y axis (head height) for rect tube
        if (machine.type == MachineType::XYA || machine.type == MachineType::XYZA) {
            if (profile.isRound()) {
                mp.Y = profile.outerRadius + machine.defaultStandoff;
            } else {
                // Rect: Y varies by face — simplified calculation
                mp.Y = std::max(profile.width, profile.height) / 2.0 + machine.defaultStandoff;
            }
        }

        // Z axis (standoff)
        if (machine.type == MachineType::XYZA) {
            mp.Z = machine.defaultStandoff;
        }

        mpath.points.push_back(mp);
    }
    return mpath;
}

void KinematicsStage::unwrapAngles(MachineToolpath& path) {
    for (size_t i = 1; i < path.points.size(); i++) {
        double diff = path.points[i].A - path.points[i-1].A;
        if (diff > 180.0)  path.points[i].A -= 360.0;
        if (diff < -180.0) path.points[i].A += 360.0;
    }
}

void KinematicsStage::scaleFeedrates(MachineToolpath& path,
                                      const TubeProfile& profile,
                                      const MachineConfig& machine) {
    double R = profile.isRound() ? profile.outerRadius :
               std::max(profile.width, profile.height) / 2.0;

    for (size_t i = 1; i < path.points.size(); i++) {
        if (path.points[i].type == CLPoint::Rapid) continue;
        if (path.points[i].F <= 0) continue;

        double dx = path.points[i].X - path.points[i-1].X;
        double da = path.points[i].A - path.points[i-1].A;
        double ds = std::sqrt(dx*dx + std::pow(da * M_PI / 180.0 * R, 2));
        if (ds < 1e-6) continue;

        double requiredVx = path.points[i].F * std::abs(dx) / ds;
        double requiredVa = path.points[i].F * std::abs(da) / ds;

        double scaleX = (requiredVx > machine.xAxis.maxVelocity) ?
            machine.xAxis.maxVelocity / requiredVx : 1.0;
        double scaleA = (requiredVa > machine.aAxis.maxVelocity) ?
            machine.aAxis.maxVelocity / requiredVa : 1.0;

        double scale = std::min(scaleX, scaleA);
        if (scale < 1.0) {
            path.points[i].F *= scale;
        }
    }
}

void KinematicsStage::validateChuckZone(const MachineToolpathSet& paths,
                                         const MachineConfig& machine,
                                         std::vector<std::string>& warnings) {
    double minX = machine.chuckGripLength;
    for (const auto& path : paths.paths) {
        for (const auto& pt : path.points) {
            if (pt.X < minX && pt.type != CLPoint::Rapid) {
                warnings.push_back("Cut point in chuck zone at X=" +
                    std::to_string(pt.X) + "mm (grip=" +
                    std::to_string(minX) + "mm)");
                return;  // one warning per path is enough
            }
        }
    }
}

} // namespace ltc
```

- [ ] **Step 6: Update tests/CMakeLists.txt**

```cmake
add_executable(machine_tests
    test_kinematics.cpp
)
target_link_libraries(machine_tests PRIVATE
    machine
    core
    GTest::gtest_main
)
include(GoogleTest)
gtest_discover_tests(machine_tests)
```

- [ ] **Step 7: Build and run tests**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R machine_tests
```

Expected: All kinematics tests PASS.

- [ ] **Step 8: Commit**

```powershell
git add src/machine/ tests/test_kinematics.cpp tests/CMakeLists.txt CMakeLists.txt
git commit -m "feat(machine): implement KinematicsStage with angle unwrap and feedrate scaling"
```

---

> Continues in [plan-phase8-machine-part2.md](plan-phase8-machine-part2.md) — PostProcessor.
