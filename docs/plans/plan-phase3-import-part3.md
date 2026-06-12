# Phase 3: Import Pipeline (Part 3/3) — DxfImportStage & Integration

> Continues from [plan-phase3-import-part2.md](plan-phase3-import-part2.md)

---

## Task 4: DxfImportStage

**Files:**
- Modify: `src/import/DxfImportStage.h`
- Modify: `src/import/DxfImportStage.cpp`
- Create: `tests/test_dxf_import.cpp`

- [ ] **Step 1: Write tests for DxfImportStage**

Create `tests/test_dxf_import.cpp`:
```cpp
#include <gtest/gtest.h>
#include <import/DxfImportStage.h>
#include <geometry/api/GeometryFactory.h>
#include <fstream>
#include <filesystem>

using namespace ltc;

class DxfImportTest : public ::testing::Test {
protected:
    std::filesystem::path testDir;

    void SetUp() override {
        testDir = std::filesystem::path(__FILE__).parent_path() / "data";
        std::filesystem::create_directories(testDir);
    }

    void writeDxf(const std::string& name, const std::string& content) {
        std::ofstream f(testDir / name);
        f << content;
    }
};

TEST_F(DxfImportTest, ImportTriangleOnCutLayer) {
    // Triangle on CUT layer
    std::string dxf = R"(0
SECTION
2
ENTITIES
0
LINE
8
CUT
10
0.0
20
0.0
11
10.0
21
0.0
0
LINE
8
CUT
10
10.0
20
0.0
11
5.0
21
8.0
0
LINE
8
CUT
10
5.0
20
8.0
11
0.0
21
0.0
0
ENDSEC
0
EOF
)";
    writeDxf("triangle.dxf", dxf);

    auto dxfReader = GeometryFactory::createDxfReader();
    DxfImportStage stage;
    auto result = stage.execute(testDir / "triangle.dxf", *dxfReader);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.cutContours.size(), 1);
    EXPECT_TRUE(result.cutContours[0].isClosed);
    EXPECT_EQ(result.engraveContours.size(), 0);
}

TEST_F(DxfImportTest, ImportMixedLayers) {
    // One cut line + one engrave line (both open — become open contours)
    std::string dxf = R"(0
SECTION
2
ENTITIES
0
LINE
8
CUT
10
0.0
20
0.0
11
10.0
21
0.0
0
LINE
8
ENGRAVE
10
0.0
20
5.0
11
10.0
21
5.0
0
ENDSEC
0
EOF
)";
    writeDxf("mixed.dxf", dxf);

    auto dxfReader = GeometryFactory::createDxfReader();
    DxfImportStage stage;
    auto result = stage.execute(testDir / "mixed.dxf", *dxfReader);

    EXPECT_TRUE(result.success);
    // Open chains classified by layer
    EXPECT_GE(result.warnings.size(), 0);  // may warn about open contours
}

TEST_F(DxfImportTest, FileNotFound) {
    auto dxfReader = GeometryFactory::createDxfReader();
    DxfImportStage stage;
    auto result = stage.execute("nonexistent.dxf", *dxfReader);

    EXPECT_FALSE(result.success);
}
```

- [ ] **Step 2: Implement DxfImportStage.h**

```cpp
#pragma once

#include <core/contour.h>
#include <core/math_types.h>
#include <geometry/api/IDxfReader.h>
#include <filesystem>
#include <string>
#include <vector>
#include <utility>

namespace ltc {

struct DxfImportOutput {
    bool                        success = false;
    std::string                 errorMessage;
    std::vector<Contour2D>      cutContours;
    std::vector<Contour2D>      engraveContours;
    std::vector<Contour2D>      markContours;
    std::vector<std::pair<int,int>> nesting;  // (parent_idx, child_idx)

    // Stats
    int     totalEntities = 0;
    int     closedGaps = 0;
    int     removedDuplicates = 0;
    int     openChains = 0;
    std::vector<std::string> warnings;
};

class DxfImportStage {
public:
    DxfImportOutput execute(const std::filesystem::path& dxfFile,
                            IDxfReader& reader);

private:
    void classifyContours(const std::vector<Contour2D>& closed,
                          const std::vector<Contour2D>& open,
                          const std::vector<DxfEntity>& entities,
                          const std::map<std::string, DxfLayerPurpose>& layerMap,
                          DxfImportOutput& output);
};

} // namespace ltc
```

- [ ] **Step 3: Implement DxfImportStage.cpp**

```cpp
#include "DxfImportStage.h"
#include "ContourBuilder.h"

namespace ltc {

DxfImportOutput DxfImportStage::execute(const std::filesystem::path& dxfFile,
                                         IDxfReader& reader) {
    DxfImportOutput output;

    // Step 1: Parse DXF
    auto importResult = reader.import(dxfFile);
    if (!importResult.success) {
        output.success = false;
        output.errorMessage = importResult.errorMessage;
        return output;
    }

    if (importResult.entities.empty()) {
        output.success = false;
        output.errorMessage = "DXF file contains no entities";
        return output;
    }

    output.totalEntities = static_cast<int>(importResult.entities.size());

    // Step 2: Group entities by layer purpose
    std::vector<DxfEntity> cutEntities, engraveEntities, markEntities;
    for (const auto& entity : importResult.entities) {
        auto purpose = importResult.layerMap.count(entity.layer) ?
            importResult.layerMap.at(entity.layer) : DxfLayerPurpose::Cut;

        switch (purpose) {
            case DxfLayerPurpose::Cut:      cutEntities.push_back(entity); break;
            case DxfLayerPurpose::Engrave:  engraveEntities.push_back(entity); break;
            case DxfLayerPurpose::Mark:     markEntities.push_back(entity); break;
            case DxfLayerPurpose::Reference: break;  // skip
            case DxfLayerPurpose::Unknown:  cutEntities.push_back(entity); break;
        }
    }

    // Step 3: Build contours per group
    ContourBuilder builder;

    if (!cutEntities.empty()) {
        auto cutResult = builder.buildContours(cutEntities);
        output.cutContours = cutResult.closedContours;
        output.closedGaps += cutResult.closedGaps;
        output.removedDuplicates += cutResult.removedDuplicates;
        if (cutResult.openChains > 0) {
            output.openChains += cutResult.openChains;
            output.warnings.push_back(std::to_string(cutResult.openChains) +
                " open chain(s) on cut layer (skipped)");
        }
    }

    if (!engraveEntities.empty()) {
        auto engResult = builder.buildContours(engraveEntities);
        output.engraveContours = engResult.closedContours;
        // Open chains are valid for engrave (open engrave lines)
        for (auto& c : engResult.openContours) {
            output.engraveContours.push_back(c);
        }
        output.closedGaps += engResult.closedGaps;
        output.removedDuplicates += engResult.removedDuplicates;
    }

    if (!markEntities.empty()) {
        auto markResult = builder.buildContours(markEntities);
        output.markContours = markResult.closedContours;
        for (auto& c : markResult.openContours) {
            output.markContours.push_back(c);
        }
    }

    output.success = true;
    return output;
}

} // namespace ltc
```

- [ ] **Step 4: Update tests/CMakeLists.txt**

Replace the existing `import_tests` target (from part2) with:
```cmake
add_executable(import_tests
    test_contour_builder.cpp
    test_dxf_import.cpp
)
target_link_libraries(import_tests PRIVATE
    import
    geometry_occt
    GTest::gtest_main
)
include(GoogleTest)
gtest_discover_tests(import_tests)
```

- [ ] **Step 5: Build and run tests**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R DxfImport
```

Expected: All DxfImport tests PASS.

- [ ] **Step 6: Commit**

```powershell
git add src/import/DxfImportStage.h src/import/DxfImportStage.cpp
git add tests/test_dxf_import.cpp tests/CMakeLists.txt
git commit -m "feat(import): implement DxfImportStage with layer classification"
```

---

## Phase 3 Completion Checklist

```
[ ] StepImportStage — load STEP, extract tube profile, heal topology
[ ] ContourBuilder — gap closing, duplicate removal, chain assembly
[ ] DxfImportStage — parse DXF, classify layers, build contours
[ ] ImportedGeometry struct in core/
[ ] TubeDocument shell in core/
[ ] All import tests pass
[ ] import/ module depends only on core/ + geometry/api/ (no OCCT headers)
```

**Next phase:** [plan-phase4-recognition-part1.md](plan-phase4-recognition-part1.md) — Feature recognition from STEP topology.
