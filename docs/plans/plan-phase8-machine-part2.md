# Phase 8: Machine Kinematics & Post-Processor (Part 2/2) — PostProcessor

> Continues from [plan-phase8-machine-part1.md](plan-phase8-machine-part1.md)

---

## Task 2: IPostProcessor Interface & Registry

**Files:**
- Create: `src/postprocessor/api/CMakeLists.txt`
- Create: `src/postprocessor/api/IPostProcessor.h`
- Create: `src/postprocessor/PostProcessorRegistry.h`

- [ ] **Step 1: Create src/postprocessor/api/CMakeLists.txt**

```cmake
add_library(postprocessor_api INTERFACE)
target_include_directories(postprocessor_api INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(postprocessor_api INTERFACE core)
```

- [ ] **Step 2: Implement IPostProcessor.h**

```cpp
#pragma once

#include <core/toolpath.h>
#include <core/tube_profile.h>
#include <core/process_params.h>
#include <core/result.h>
#include <string>

namespace ltc {

struct PostProcessorConfig {
    std::string     name;
    std::string     fileExtension;      // ".nc", ".gcode"
    int             decimals = 3;
    bool            absoluteMode = true;
    bool            metricMode = true;
    std::string     lineEnding = "\n";
};

class IPostProcessor {
public:
    virtual ~IPostProcessor() = default;

    virtual PostProcessorConfig config() const = 0;

    virtual Result<std::string, std::string> generate(
        const MachineToolpathSet& paths,
        const MachineConfig& machine,
        const TubeProfile& tube) = 0;

    virtual std::string header(const TubeProfile& tube) = 0;
    virtual std::string rapidMove(const MachinePoint& target) = 0;
    virtual std::string linearMove(const MachinePoint& target) = 0;
    virtual std::string pierceSequence(const MachinePoint& pos, double pierceTime) = 0;
    virtual std::string laserOn(double power) = 0;
    virtual std::string laserOff() = 0;
    virtual std::string footer() = 0;
};

} // namespace ltc
```

- [ ] **Step 3: Implement PostProcessorRegistry.h**

```cpp
#pragma once

#include "api/IPostProcessor.h"
#include <memory>
#include <map>
#include <string>
#include <functional>
#include <vector>

namespace ltc {

class PostProcessorRegistry {
public:
    using Factory = std::function<std::unique_ptr<IPostProcessor>()>;

    void registerPost(const std::string& name, Factory factory) {
        registry_[name] = std::move(factory);
    }

    std::unique_ptr<IPostProcessor> create(const std::string& name) const {
        auto it = registry_.find(name);
        if (it == registry_.end()) return nullptr;
        return it->second();
    }

    std::vector<std::string> availableNames() const {
        std::vector<std::string> names;
        for (const auto& [name, _] : registry_) {
            names.push_back(name);
        }
        return names;
    }

    static PostProcessorRegistry& instance() {
        static PostProcessorRegistry reg;
        return reg;
    }

private:
    std::map<std::string, Factory> registry_;
};

} // namespace ltc
```

- [ ] **Step 4: Commit**

```powershell
git add src/postprocessor/api/ src/postprocessor/PostProcessorRegistry.h
git commit -m "feat(postprocessor): add IPostProcessor interface and registry"
```

---

## Task 3: CustomPostProcessor

**Files:**
- Create: `src/postprocessor/custom/CMakeLists.txt`
- Create: `src/postprocessor/custom/CustomPostProcessor.h`
- Create: `src/postprocessor/custom/CustomPostProcessor.cpp`
- Create: `tests/test_postprocessor.cpp`

- [ ] **Step 1: Create src/postprocessor/custom/CMakeLists.txt**

```cmake
add_library(postprocessor_custom STATIC
    CustomPostProcessor.cpp
)
target_include_directories(postprocessor_custom PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(postprocessor_custom PUBLIC postprocessor_api core)
```

- [ ] **Step 2: Write tests for CustomPostProcessor**

Create `tests/test_postprocessor.cpp`:
```cpp
#include <gtest/gtest.h>
#include <postprocessor/custom/CustomPostProcessor.h>
#include <core/toolpath.h>
#include <core/tube_profile.h>
#include <core/process_params.h>

using namespace ltc;

class PostProcessorTest : public ::testing::Test {
protected:
    TubeProfile tube;
    MachineConfig machine;

    void SetUp() override {
        tube.type = ProfileType::Round;
        tube.outerRadius = 30.0;
        tube.wallThickness = 2.0;
        tube.length = 1000.0;

        machine.type = MachineType::XA;
        machine.defaultStandoff = 1.0;
    }
};

TEST_F(PostProcessorTest, GeneratesValidGCode) {
    CustomPostProcessor post;

    MachineToolpathSet paths;
    MachineToolpath mp;
    mp.featureId = 1;
    mp.points = {
        {100.0, 45.0, 0, 0, 0, 0, CLPoint::Rapid},
        {100.0, 45.0, 0, 0, 3000.0, 1000.0, CLPoint::Pierce},
        {101.0, 46.0, 0, 0, 3000.0, 1000.0, CLPoint::Cut},
        {102.0, 47.0, 0, 0, 3000.0, 1000.0, CLPoint::Cut},
    };
    paths.paths.push_back(mp);

    auto result = post.generate(paths, machine, tube);
    EXPECT_TRUE(result.isOk());

    std::string gcode = result.value();
    // Should contain header
    EXPECT_NE(gcode.find("G21"), std::string::npos);   // metric
    EXPECT_NE(gcode.find("G90"), std::string::npos);   // absolute
    // Should contain rapid
    EXPECT_NE(gcode.find("G0"), std::string::npos);
    // Should contain linear move
    EXPECT_NE(gcode.find("G1"), std::string::npos);
    // Should contain laser on/off
    EXPECT_NE(gcode.find("M3"), std::string::npos);
    EXPECT_NE(gcode.find("M5"), std::string::npos);
    // Should contain footer
    EXPECT_NE(gcode.find("M30"), std::string::npos);
}

TEST_F(PostProcessorTest, HeaderContainsTubeInfo) {
    CustomPostProcessor post;
    std::string h = post.header(tube);
    EXPECT_NE(h.find("ROUND"), std::string::npos);
    EXPECT_NE(h.find("30.000"), std::string::npos);
}

TEST_F(PostProcessorTest, RapidMoveFormat) {
    CustomPostProcessor post;
    MachinePoint p{100.5, 45.2, 0, 0, 0, 0, CLPoint::Rapid};
    std::string line = post.rapidMove(p);
    EXPECT_NE(line.find("G0"), std::string::npos);
    EXPECT_NE(line.find("X100.500"), std::string::npos);
    EXPECT_NE(line.find("A45.200"), std::string::npos);
}

TEST_F(PostProcessorTest, LinearMoveFormat) {
    CustomPostProcessor post;
    MachinePoint p{101.0, 46.0, 0, 0, 3000.0, 1000.0, CLPoint::Cut};
    std::string line = post.linearMove(p);
    EXPECT_NE(line.find("G1"), std::string::npos);
    EXPECT_NE(line.find("F3000"), std::string::npos);
}

TEST_F(PostProcessorTest, EmptyPathsError) {
    CustomPostProcessor post;
    MachineToolpathSet empty;
    auto result = post.generate(empty, machine, tube);
    EXPECT_TRUE(result.isErr());
}
```

- [ ] **Step 3: Implement CustomPostProcessor.h**

```cpp
#pragma once

#include <postprocessor/api/IPostProcessor.h>

namespace ltc {

class CustomPostProcessor : public IPostProcessor {
public:
    PostProcessorConfig config() const override;

    Result<std::string, std::string> generate(
        const MachineToolpathSet& paths,
        const MachineConfig& machine,
        const TubeProfile& tube) override;

    std::string header(const TubeProfile& tube) override;
    std::string rapidMove(const MachinePoint& target) override;
    std::string linearMove(const MachinePoint& target) override;
    std::string pierceSequence(const MachinePoint& pos, double pierceTime) override;
    std::string laserOn(double power) override;
    std::string laserOff() override;
    std::string footer() override;

private:
    std::string formatCoord(const char* axis, double value) const;
    int decimals_ = 3;
};

} // namespace ltc
```

- [ ] **Step 4: Implement CustomPostProcessor.cpp**

```cpp
#include "CustomPostProcessor.h"
#include <sstream>
#include <iomanip>
#include <cmath>

namespace ltc {

PostProcessorConfig CustomPostProcessor::config() const {
    return {
        "Custom Tube Laser",
        ".nc",
        3,
        true,
        true,
        "\n"
    };
}

std::string CustomPostProcessor::formatCoord(const char* axis, double value) const {
    std::ostringstream ss;
    ss << axis << std::fixed << std::setprecision(decimals_) << value;
    return ss.str();
}

std::string CustomPostProcessor::header(const TubeProfile& tube) {
    std::ostringstream ss;
    ss << "%\n";
    ss << "O1000 (TUBE-CUT-JOB)\n";
    ss << "G21 (metric)\n";
    ss << "G90 (absolute)\n";
    ss << "G94 (feed per minute)\n";
    ss << "; TUBE: " << (tube.isRound() ? "ROUND" : "RECT");
    ss << " R=" << std::fixed << std::setprecision(3) << tube.outerRadius;
    ss << " L=" << tube.length;
    ss << " WALL=" << tube.wallThickness << "\n";
    return ss.str();
}

std::string CustomPostProcessor::rapidMove(const MachinePoint& target) {
    std::ostringstream ss;
    ss << "G0 " << formatCoord("X", target.X) << " " << formatCoord("A", target.A);
    if (target.Y != 0) ss << " " << formatCoord("Y", target.Y);
    ss << "\n";
    return ss.str();
}

std::string CustomPostProcessor::linearMove(const MachinePoint& target) {
    std::ostringstream ss;
    ss << "G1 " << formatCoord("X", target.X) << " " << formatCoord("A", target.A);
    if (target.Y != 0) ss << " " << formatCoord("Y", target.Y);
    if (target.F > 0) ss << " F" << static_cast<int>(std::round(target.F));
    ss << "\n";
    return ss.str();
}

std::string CustomPostProcessor::pierceSequence(const MachinePoint& pos,
                                                  double pierceTime) {
    std::ostringstream ss;
    ss << "M10\n";  // gas ON
    ss << "G4 P" << static_cast<int>(pierceTime) << "\n";  // dwell
    ss << "M3 S" << static_cast<int>(pos.P) << "\n";  // laser ON
    ss << "G4 P50\n";  // pierce dwell
    return ss.str();
}

std::string CustomPostProcessor::laserOn(double power) {
    std::ostringstream ss;
    ss << "M3 S" << static_cast<int>(power) << "\n";
    return ss.str();
}

std::string CustomPostProcessor::laserOff() {
    return "M5\nM11\n";  // laser OFF + gas OFF
}

std::string CustomPostProcessor::footer() {
    return "M30\n%\n";
}

Result<std::string, std::string> CustomPostProcessor::generate(
    const MachineToolpathSet& paths,
    const MachineConfig& machine,
    const TubeProfile& tube) {

    if (paths.paths.empty()) {
        return Result<std::string, std::string>::err("No toolpaths to post-process");
    }

    std::ostringstream ss;
    ss << header(tube);

    for (const auto& mpath : paths.paths) {
        ss << "; FEATURE: " << mpath.featureId << "\n";

        bool laserIsOn = false;
        for (const auto& pt : mpath.points) {
            switch (pt.type) {
            case CLPoint::Rapid:
                if (laserIsOn) { ss << laserOff(); laserIsOn = false; }
                ss << rapidMove(pt);
                break;

            case CLPoint::Pierce:
                ss << rapidMove(pt);
                ss << pierceSequence(pt, 200);
                laserIsOn = true;
                break;

            case CLPoint::LeadIn:
            case CLPoint::Cut:
            case CLPoint::LeadOut:
            case CLPoint::Engrave:
                if (!laserIsOn) { ss << laserOn(pt.P); laserIsOn = true; }
                ss << linearMove(pt);
                break;
            }
        }

        if (laserIsOn) { ss << laserOff(); laserIsOn = false; }
    }

    ss << footer();
    return Result<std::string, std::string>::ok(ss.str());
}

} // namespace ltc
```

- [ ] **Step 5: Update tests/CMakeLists.txt**

```cmake
add_executable(postprocessor_tests
    test_postprocessor.cpp
)
target_link_libraries(postprocessor_tests PRIVATE
    postprocessor_custom
    core
    GTest::gtest_main
)
include(GoogleTest)
gtest_discover_tests(postprocessor_tests)
```

- [ ] **Step 6: Build and run tests**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R postprocessor_tests
```

Expected: All post-processor tests PASS.

- [ ] **Step 7: Commit**

```powershell
git add src/postprocessor/ tests/test_postprocessor.cpp tests/CMakeLists.txt
git commit -m "feat(postprocessor): implement CustomPostProcessor with G-code generation"
```

---

## Phase 8 Completion Checklist

```
[ ] KinematicsStage — CLPoint→MachinePoint for XA/XYA/XYZA
[ ] Angle unwrapping (continuous, no 360° jumps)
[ ] Feedrate scaling (axis velocity limits)
[ ] Chuck zone validation with warnings
[ ] IPostProcessor interface + PostProcessorRegistry
[ ] CustomPostProcessor — full G-code output
[ ] G-code format: header, rapid, linear, pierce, laser on/off, footer
[ ] M-codes: M3/M5 (laser), M10/M11 (gas), M30 (end)
[ ] All tests pass
```

**Next phase:** [plan-phase9-ui-part1.md](plan-phase9-ui-part1.md) — Qt UI.
