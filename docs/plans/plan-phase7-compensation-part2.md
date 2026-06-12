# Phase 7: Compensation & Ordering (Part 2/2) — OrderingStage

> Continues from [plan-phase7-compensation-part1.md](plan-phase7-compensation-part1.md)

---

## Task 2: OrderingStage

**Files:**
- Create: `src/ordering/CMakeLists.txt`
- Create: `src/ordering/OrderingStage.h`
- Create: `src/ordering/OrderingStage.cpp`
- Create: `tests/test_ordering.cpp`

- [ ] **Step 1: Create src/ordering/CMakeLists.txt**

```cmake
add_library(ordering STATIC
    OrderingStage.cpp
)
target_include_directories(ordering PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(ordering PUBLIC core)
```

- [ ] **Step 2: Write tests for OrderingStage**

Create `tests/test_ordering.cpp`:
```cpp
#include <gtest/gtest.h>
#include <ordering/OrderingStage.h>
#include <core/cut_feature.h>
#include <core/toolpath.h>

using namespace ltc;

class OrderingTest : public ::testing::Test {
protected:
    FeatureList makeFeatures() {
        FeatureList list;

        CutFeature hole1;
        hole1.id = 1; hole1.type = FeatureType::CircularHole;
        hole1.isThrough = true; hole1.parentId = -1;
        hole1.axialPosition = 100.0; hole1.angularPosition = 45.0;

        CutFeature hole2;
        hole2.id = 2; hole2.type = FeatureType::CircularHole;
        hole2.isThrough = true; hole2.parentId = -1;
        hole2.axialPosition = 500.0; hole2.angularPosition = 90.0;

        CutFeature inner;
        inner.id = 3; inner.type = FeatureType::CircularHole;
        inner.isThrough = true; inner.parentId = 1;
        inner.axialPosition = 100.0; inner.angularPosition = 45.0;

        CutFeature endCut;
        endCut.id = 4; endCut.type = FeatureType::StraightEndCut;
        endCut.isThrough = true; endCut.parentId = -1;
        endCut.axialPosition = 900.0;

        CutFeature engrave;
        engrave.id = 5; engrave.type = FeatureType::Engrave;
        engrave.isThrough = false; engrave.parentId = -1;
        engrave.axialPosition = 300.0;

        list.features = {hole1, hole2, inner, endCut, engrave};
        return list;
    }

    ToolpathSet makeToolpaths(const FeatureList& features) {
        ToolpathSet set;
        for (const auto& f : features.features) {
            Toolpath p;
            p.featureId = f.id;
            CLPoint cl;
            cl.x = f.axialPosition;
            cl.a = f.angularPosition;
            cl.pointType = CLPoint::Cut;
            p.points.push_back(cl);
            set.paths.push_back(p);
        }
        return set;
    }
};

TEST_F(OrderingTest, EngraveBeforeCut) {
    auto features = makeFeatures();
    auto toolpaths = makeToolpaths(features);
    ProcessParams params;
    params.insideFirst = true;
    params.endCutLast = true;

    OrderingStage stage;
    auto result = stage.execute(toolpaths, features, params);

    EXPECT_TRUE(result.success);
    // Engrave (id=5) should be first
    EXPECT_EQ(result.orderedPaths.paths[0].featureId, 5);
}

TEST_F(OrderingTest, ChildBeforeParent) {
    auto features = makeFeatures();
    auto toolpaths = makeToolpaths(features);
    ProcessParams params;
    params.insideFirst = true;
    params.endCutLast = true;

    OrderingStage stage;
    auto result = stage.execute(toolpaths, features, params);

    EXPECT_TRUE(result.success);
    // Find positions of parent (id=1) and child (id=3)
    int parentPos = -1, childPos = -1;
    for (int i = 0; i < (int)result.orderedPaths.paths.size(); i++) {
        if (result.orderedPaths.paths[i].featureId == 1) parentPos = i;
        if (result.orderedPaths.paths[i].featureId == 3) childPos = i;
    }
    EXPECT_LT(childPos, parentPos);
}

TEST_F(OrderingTest, EndCutLast) {
    auto features = makeFeatures();
    auto toolpaths = makeToolpaths(features);
    ProcessParams params;
    params.insideFirst = true;
    params.endCutLast = true;

    OrderingStage stage;
    auto result = stage.execute(toolpaths, features, params);

    EXPECT_TRUE(result.success);
    // End cut (id=4) should be last
    EXPECT_EQ(result.orderedPaths.paths.back().featureId, 4);
}

TEST_F(OrderingTest, InsertsRapids) {
    auto features = makeFeatures();
    auto toolpaths = makeToolpaths(features);
    ProcessParams params;

    OrderingStage stage;
    auto result = stage.execute(toolpaths, features, params);

    EXPECT_TRUE(result.success);
    // Should have rapid moves between features
    bool hasRapid = false;
    for (const auto& path : result.orderedPaths.paths) {
        for (const auto& pt : path.points) {
            if (pt.pointType == CLPoint::Rapid) { hasRapid = true; break; }
        }
        if (hasRapid) break;
    }
    EXPECT_TRUE(hasRapid);
}
```

- [ ] **Step 3: Implement OrderingStage.h**

```cpp
#pragma once

#include <core/cut_feature.h>
#include <core/toolpath.h>
#include <core/process_params.h>
#include <string>
#include <vector>

namespace ltc {

struct OrderingOutput {
    bool                success = false;
    std::string         errorMessage;
    ToolpathSet         orderedPaths;
    std::vector<std::string> warnings;
};

class OrderingStage {
public:
    OrderingOutput execute(const ToolpathSet& compensatedPaths,
                           const FeatureList& features,
                           const ProcessParams& params);

private:
    int assignPriority(const CutFeature& feature, const FeatureList& all) const;
    std::vector<int> computeOrder(const FeatureList& features,
                                   const ProcessParams& params);
    std::vector<int> nearestNeighbor(const std::vector<int>& ids,
                                      const FeatureList& features);
    void insertRapids(ToolpathSet& set);
};

} // namespace ltc
```

- [ ] **Step 4: Implement OrderingStage.cpp**

```cpp
#include "OrderingStage.h"
#include <algorithm>
#include <map>
#include <set>
#include <cmath>
#include <cfloat>

namespace ltc {

OrderingOutput OrderingStage::execute(const ToolpathSet& compensatedPaths,
                                       const FeatureList& features,
                                       const ProcessParams& params) {
    OrderingOutput output;

    if (compensatedPaths.paths.empty()) {
        output.success = false;
        output.errorMessage = "No paths to order";
        return output;
    }

    // Compute order
    auto order = computeOrder(features, params);

    // Reorder paths
    std::map<int, const Toolpath*> pathByFeature;
    for (const auto& p : compensatedPaths.paths) {
        pathByFeature[p.featureId] = &p;
    }

    for (int featureId : order) {
        auto it = pathByFeature.find(featureId);
        if (it != pathByFeature.end()) {
            output.orderedPaths.paths.push_back(*(it->second));
        }
    }

    // Add any paths not in order (safety)
    for (const auto& p : compensatedPaths.paths) {
        bool found = false;
        for (const auto& op : output.orderedPaths.paths) {
            if (op.featureId == p.featureId) { found = true; break; }
        }
        if (!found) output.orderedPaths.paths.push_back(p);
    }

    // Insert rapid moves
    insertRapids(output.orderedPaths);

    output.success = true;
    return output;
}

int OrderingStage::assignPriority(const CutFeature& feature,
                                   const FeatureList& all) const {
    // Lower = cut first
    if (feature.type == FeatureType::Engrave || feature.type == FeatureType::Mark)
        return 0;

    if (feature.isInner())
        return 1;  // child before parent

    // Check if this feature HAS children
    for (const auto& f : all.features) {
        if (f.parentId == feature.id) return 10;  // parent — after children
    }

    if (feature.isEndCut())
        return 100;

    return 5;  // normal through-cut
}

std::vector<int> OrderingStage::computeOrder(const FeatureList& features,
                                              const ProcessParams& params) {
    // Group by priority
    std::map<int, std::vector<int>> priorityGroups;
    for (const auto& f : features.features) {
        int prio = assignPriority(f, features);
        priorityGroups[prio].push_back(f.id);
    }

    // Within each group: nearest neighbor
    std::vector<int> result;
    for (auto& [prio, ids] : priorityGroups) {
        if (params.optimizeTravel && ids.size() > 1) {
            auto ordered = nearestNeighbor(ids, features);
            result.insert(result.end(), ordered.begin(), ordered.end());
        } else {
            result.insert(result.end(), ids.begin(), ids.end());
        }
    }

    return result;
}

std::vector<int> OrderingStage::nearestNeighbor(const std::vector<int>& ids,
                                                 const FeatureList& features) {
    std::vector<int> result;
    std::set<int> remaining(ids.begin(), ids.end());
    Vec2 current{0, 0};  // start at chuck

    while (!remaining.empty()) {
        int nearest = -1;
        double minDist = DBL_MAX;

        for (int id : remaining) {
            const CutFeature* f = features.findById(id);
            if (!f) continue;
            double dx = f->axialPosition - current.x;
            double dy = f->angularPosition - current.y;
            double d = std::sqrt(dx*dx + dy*dy);
            if (d < minDist) {
                minDist = d;
                nearest = id;
            }
        }

        if (nearest < 0) break;
        result.push_back(nearest);
        const CutFeature* f = features.findById(nearest);
        if (f) current = {f->axialPosition, f->angularPosition};
        remaining.erase(nearest);
    }

    return result;
}

void OrderingStage::insertRapids(ToolpathSet& set) {
    for (auto& path : set.paths) {
        if (path.points.empty()) continue;

        // Prepend rapid to first cut point
        CLPoint rapid;
        rapid.x = path.points[0].x;
        rapid.a = path.points[0].a;
        rapid.feedrate = 0;  // rapid
        rapid.power = 0;
        rapid.pointType = CLPoint::Rapid;
        path.points.insert(path.points.begin(), rapid);
    }
}

} // namespace ltc
```

- [ ] **Step 5: Update tests/CMakeLists.txt**

```cmake
add_executable(ordering_tests
    test_ordering.cpp
)
target_link_libraries(ordering_tests PRIVATE
    ordering
    core
    GTest::gtest_main
)
include(GoogleTest)
gtest_discover_tests(ordering_tests)
```

- [ ] **Step 6: Build and run tests**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R ordering_tests
```

Expected: All ordering tests PASS.

- [ ] **Step 7: Commit**

```powershell
git add src/ordering/ tests/test_ordering.cpp tests/CMakeLists.txt
git commit -m "feat(ordering): implement cut ordering with priority groups and nearest-neighbor"
```

---

## Phase 7 Completion Checklist

```
[ ] CompensationStage — kerf offset via ICurveOperations
[ ] Lead-in generation (arc/line) prepended to path
[ ] Lead-out (overcut) appended
[ ] Engrave/Mark skip compensation
[ ] OrderingStage — priority assignment (engrave→child→normal→parent→endcut)
[ ] Nearest-neighbor travel optimization within priority groups
[ ] Rapid moves inserted between features
[ ] End cuts always last
[ ] All tests pass
```

**Next phase:** [plan-phase8-machine-part1.md](plan-phase8-machine-part1.md) — Kinematics + post-processor.
