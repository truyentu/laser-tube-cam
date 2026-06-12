# Phase 2: Geometry Engine (Part 5/6) — DxfReader & OcctStepReader

> Continues from [plan-phase2-geometry-part4.md](plan-phase2-geometry-part4.md)

---

## Task 8: DxfReader (Custom Parser — No OCCT)

**Files:**
- Create: `src/geometry/occt/DxfReader.h`
- Modify: `src/geometry/occt/DxfReader.cpp`
- Create: `tests/test_dxf_reader.cpp`
- Create: `tests/data/simple.dxf` (test fixture)

- [ ] **Step 1: Write tests for DxfReader**

Create `tests/test_dxf_reader.cpp`:
```cpp
#include <gtest/gtest.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/IDxfReader.h>
#include <fstream>
#include <filesystem>

using namespace ltc;

class DxfReaderTest : public ::testing::Test {
protected:
    std::unique_ptr<IDxfReader> reader;
    std::filesystem::path testDataDir;

    void SetUp() override {
        reader = GeometryFactory::createDxfReader();
        testDataDir = std::filesystem::path(__FILE__).parent_path() / "data";
        std::filesystem::create_directories(testDataDir);
    }

    void writeTestDxf(const std::string& filename, const std::string& content) {
        std::ofstream f(testDataDir / filename);
        f << content;
    }
};

TEST_F(DxfReaderTest, ClassifyLayerCut) {
    EXPECT_EQ(reader->classifyLayer("CUT"), DxfLayerPurpose::Cut);
    EXPECT_EQ(reader->classifyLayer("cutting"), DxfLayerPurpose::Cut);
    EXPECT_EQ(reader->classifyLayer("PROFILE"), DxfLayerPurpose::Cut);
    EXPECT_EQ(reader->classifyLayer("Through"), DxfLayerPurpose::Cut);
}

TEST_F(DxfReaderTest, ClassifyLayerEngrave) {
    EXPECT_EQ(reader->classifyLayer("ENGRAVE"), DxfLayerPurpose::Engrave);
    EXPECT_EQ(reader->classifyLayer("etch"), DxfLayerPurpose::Engrave);
    EXPECT_EQ(reader->classifyLayer("score_line"), DxfLayerPurpose::Engrave);
}

TEST_F(DxfReaderTest, ClassifyLayerReference) {
    EXPECT_EQ(reader->classifyLayer("REF"), DxfLayerPurpose::Reference);
    EXPECT_EQ(reader->classifyLayer("construction"), DxfLayerPurpose::Reference);
    EXPECT_EQ(reader->classifyLayer("guide"), DxfLayerPurpose::Reference);
}

TEST_F(DxfReaderTest, ClassifyLayerDefault) {
    EXPECT_EQ(reader->classifyLayer("Layer1"), DxfLayerPurpose::Cut);
    EXPECT_EQ(reader->classifyLayer("0"), DxfLayerPurpose::Cut);
}

TEST_F(DxfReaderTest, ImportNonexistentFile) {
    auto result = reader->import("nonexistent.dxf");
    EXPECT_FALSE(result.success);
}

TEST_F(DxfReaderTest, ImportSimpleLine) {
    // Minimal DXF with one LINE entity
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
100.0
21
50.0
0
ENDSEC
0
EOF
)";
    writeTestDxf("line.dxf", dxf);
    auto result = reader->import(testDataDir / "line.dxf");

    EXPECT_TRUE(result.success);
    ASSERT_GE(result.entities.size(), 1);
    EXPECT_EQ(result.entities[0].type, DxfEntityType::Line);
    EXPECT_EQ(result.entities[0].layer, "CUT");
    ASSERT_GE(result.entities[0].points.size(), 2);
    EXPECT_NEAR(result.entities[0].points[0].x, 0.0, 0.01);
    EXPECT_NEAR(result.entities[0].points[1].x, 100.0, 0.01);
}

TEST_F(DxfReaderTest, ImportCircle) {
    std::string dxf = R"(0
SECTION
2
ENTITIES
0
CIRCLE
8
CUT
10
50.0
20
50.0
40
25.0
0
ENDSEC
0
EOF
)";
    writeTestDxf("circle.dxf", dxf);
    auto result = reader->import(testDataDir / "circle.dxf");

    EXPECT_TRUE(result.success);
    ASSERT_GE(result.entities.size(), 1);
    EXPECT_EQ(result.entities[0].type, DxfEntityType::Circle);
    EXPECT_NEAR(result.entities[0].center.x, 50.0, 0.01);
    EXPECT_NEAR(result.entities[0].radius, 25.0, 0.01);
    EXPECT_GE(result.entities[0].points.size(), 36);  // at least 36 segments
}
```

- [ ] **Step 2: Implement DxfReader.h**

```cpp
#pragma once

#include <geometry/api/IDxfReader.h>
#include <string>
#include <vector>
#include <fstream>

namespace ltc {

class DxfReader : public IDxfReader {
public:
    DxfImportResult import(const std::filesystem::path& path) override;
    DxfLayerPurpose classifyLayer(const std::string& layerName) override;

private:
    // Parser state
    struct GroupCode {
        int code;
        std::string value;
    };

    std::vector<GroupCode> readGroupCodes(std::ifstream& file);
    void parseEntities(const std::vector<GroupCode>& codes, DxfImportResult& result);
    DxfEntity parseLine(const std::vector<GroupCode>& codes, size_t& idx);
    DxfEntity parseArc(const std::vector<GroupCode>& codes, size_t& idx);
    DxfEntity parseCircle(const std::vector<GroupCode>& codes, size_t& idx);

    // Discretize arc to polyline
    std::vector<Vec2> discretizeArc(Vec2 center, double radius,
                                     double startDeg, double endDeg, int segments);

    // Case-insensitive substring search
    static bool containsCI(const std::string& str, const std::string& sub);
};

} // namespace ltc
```

- [ ] **Step 3: Implement DxfReader.cpp**

```cpp
#include "DxfReader.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

bool DxfReader::containsCI(const std::string& str, const std::string& sub) {
    std::string lower = str;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    std::string lowerSub = sub;
    std::transform(lowerSub.begin(), lowerSub.end(), lowerSub.begin(), ::tolower);
    return lower.find(lowerSub) != std::string::npos;
}

DxfLayerPurpose DxfReader::classifyLayer(const std::string& name) {
    if (containsCI(name, "cut") || containsCI(name, "profile") || containsCI(name, "through"))
        return DxfLayerPurpose::Cut;
    if (containsCI(name, "engrave") || containsCI(name, "etch") ||
        containsCI(name, "mark") || containsCI(name, "score"))
        return DxfLayerPurpose::Engrave;
    if (containsCI(name, "ref") || containsCI(name, "construction") || containsCI(name, "guide"))
        return DxfLayerPurpose::Reference;
    return DxfLayerPurpose::Cut;  // default
}

DxfImportResult DxfReader::import(const std::filesystem::path& path) {
    DxfImportResult result;
    std::ifstream file(path);
    if (!file.is_open()) {
        result.success = false;
        result.errorMessage = "Cannot open file: " + path.string();
        return result;
    }

    auto codes = readGroupCodes(file);
    if (codes.empty()) {
        result.success = false;
        result.errorMessage = "Empty or invalid DXF file";
        return result;
    }

    parseEntities(codes, result);
    result.success = true;

    // Classify layers
    for (const auto& e : result.entities) {
        if (result.layerMap.find(e.layer) == result.layerMap.end()) {
            result.layerMap[e.layer] = classifyLayer(e.layer);
        }
    }
    return result;
}

std::vector<DxfReader::GroupCode> DxfReader::readGroupCodes(std::ifstream& file) {
    std::vector<GroupCode> codes;
    std::string codeLine, valueLine;
    while (std::getline(file, codeLine) && std::getline(file, valueLine)) {
        // Trim whitespace
        while (!codeLine.empty() && (codeLine.back() == '\r' || codeLine.back() == ' '))
            codeLine.pop_back();
        while (!valueLine.empty() && (valueLine.back() == '\r' || valueLine.back() == ' '))
            valueLine.pop_back();

        int code = 0;
        try { code = std::stoi(codeLine); } catch (...) { continue; }
        codes.push_back({code, valueLine});
    }
    return codes;
}

void DxfReader::parseEntities(const std::vector<GroupCode>& codes, DxfImportResult& result) {
    // Find ENTITIES section
    size_t i = 0;
    bool inEntities = false;
    while (i < codes.size()) {
        if (codes[i].code == 2 && codes[i].value == "ENTITIES") {
            inEntities = true;
            i++;
            break;
        }
        i++;
    }
    if (!inEntities) return;

    while (i < codes.size()) {
        if (codes[i].code == 0) {
            if (codes[i].value == "ENDSEC" || codes[i].value == "EOF") break;
            if (codes[i].value == "LINE") {
                result.entities.push_back(parseLine(codes, i));
            } else if (codes[i].value == "ARC") {
                result.entities.push_back(parseArc(codes, i));
            } else if (codes[i].value == "CIRCLE") {
                result.entities.push_back(parseCircle(codes, i));
            } else {
                i++;  // skip unknown entity
            }
        } else {
            i++;
        }
    }
}

DxfEntity DxfReader::parseLine(const std::vector<GroupCode>& codes, size_t& idx) {
    DxfEntity e;
    e.type = DxfEntityType::Line;
    double x0=0, y0=0, x1=0, y1=0;
    idx++;  // skip entity type code

    while (idx < codes.size() && !(codes[idx].code == 0)) {
        switch (codes[idx].code) {
            case 8: e.layer = codes[idx].value; break;
            case 10: x0 = std::stod(codes[idx].value); break;
            case 20: y0 = std::stod(codes[idx].value); break;
            case 11: x1 = std::stod(codes[idx].value); break;
            case 21: y1 = std::stod(codes[idx].value); break;
        }
        idx++;
    }
    e.points = {{x0, y0}, {x1, y1}};
    return e;
}

DxfEntity DxfReader::parseArc(const std::vector<GroupCode>& codes, size_t& idx) {
    DxfEntity e;
    e.type = DxfEntityType::Arc;
    idx++;

    while (idx < codes.size() && !(codes[idx].code == 0)) {
        switch (codes[idx].code) {
            case 8: e.layer = codes[idx].value; break;
            case 10: e.center.x = std::stod(codes[idx].value); break;
            case 20: e.center.y = std::stod(codes[idx].value); break;
            case 40: e.radius = std::stod(codes[idx].value); break;
            case 50: e.startAngle = std::stod(codes[idx].value); break;
            case 51: e.endAngle = std::stod(codes[idx].value); break;
        }
        idx++;
    }
    e.points = discretizeArc(e.center, e.radius, e.startAngle, e.endAngle, 36);
    return e;
}

DxfEntity DxfReader::parseCircle(const std::vector<GroupCode>& codes, size_t& idx) {
    DxfEntity e;
    e.type = DxfEntityType::Circle;
    idx++;

    while (idx < codes.size() && !(codes[idx].code == 0)) {
        switch (codes[idx].code) {
            case 8: e.layer = codes[idx].value; break;
            case 10: e.center.x = std::stod(codes[idx].value); break;
            case 20: e.center.y = std::stod(codes[idx].value); break;
            case 40: e.radius = std::stod(codes[idx].value); break;
        }
        idx++;
    }
    e.startAngle = 0.0;
    e.endAngle = 360.0;
    e.points = discretizeArc(e.center, e.radius, 0.0, 360.0, 72);
    return e;
}

std::vector<Vec2> DxfReader::discretizeArc(Vec2 center, double radius,
                                            double startDeg, double endDeg, int segments) {
    std::vector<Vec2> pts;
    double startRad = startDeg * M_PI / 180.0;
    double endRad = endDeg * M_PI / 180.0;
    if (endRad <= startRad) endRad += 2.0 * M_PI;

    double step = (endRad - startRad) / segments;
    for (int i = 0; i <= segments; i++) {
        double a = startRad + i * step;
        pts.push_back({center.x + radius * std::cos(a),
                       center.y + radius * std::sin(a)});
    }
    return pts;
}

} // namespace ltc
```

- [ ] **Step 4: Update tests/CMakeLists.txt**

```cmake
if(USE_OCCT)
    add_executable(geometry_tests
        test_surface_mapper.cpp
        test_curve_operations.cpp
        test_dxf_reader.cpp
    )
    target_link_libraries(geometry_tests PRIVATE
        geometry_occt
        GTest::gtest_main
    )
    include(GoogleTest)
    gtest_discover_tests(geometry_tests)
endif()
```

- [ ] **Step 5: Build and run tests**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R DxfReader
```

Expected: All DxfReader tests PASS.

- [ ] **Step 6: Commit**

```powershell
git add src/geometry/occt/DxfReader.h src/geometry/occt/DxfReader.cpp
git add tests/test_dxf_reader.cpp tests/CMakeLists.txt
git commit -m "feat(geometry): implement DxfReader with LINE/ARC/CIRCLE parsing"
```

---

> Continues in [plan-phase2-geometry-part6.md](plan-phase2-geometry-part6.md) — OcctStepReader, OcctTubeAnalyzer, GeometryFactory.
