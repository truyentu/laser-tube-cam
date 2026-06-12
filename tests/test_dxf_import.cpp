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
        testDir = std::filesystem::temp_directory_path() / "ltc_test_import";
        std::filesystem::create_directories(testDir);
    }

    void TearDown() override {
        std::filesystem::remove_all(testDir);
    }

    void writeDxf(const std::string& name, const std::string& content) {
        std::ofstream f(testDir / name);
        f << content;
    }
};

TEST_F(DxfImportTest, ImportTriangleOnCutLayer) {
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
    EXPECT_EQ(result.totalEntities, 2);
}

TEST_F(DxfImportTest, FileNotFound) {
    auto dxfReader = GeometryFactory::createDxfReader();
    DxfImportStage stage;
    auto result = stage.execute("nonexistent.dxf", *dxfReader);

    EXPECT_FALSE(result.success);
}
