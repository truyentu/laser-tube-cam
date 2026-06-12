#include <gtest/gtest.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/IDxfReader.h>
#include <fstream>
#include <filesystem>

using namespace ltc;

class DxfReaderTest : public ::testing::Test {
protected:
    std::unique_ptr<IDxfReader> reader;
    std::filesystem::path testDir;

    void SetUp() override {
        reader = GeometryFactory::createDxfReader();
        testDir = std::filesystem::temp_directory_path() / "ltc_test_dxf";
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

TEST_F(DxfReaderTest, ImportTriangle) {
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

    auto result = reader->import(testDir / "triangle.dxf");
    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.entities.size(), 3);
    EXPECT_EQ(result.layerMap["CUT"], DxfLayerPurpose::Cut);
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
    writeDxf("circle.dxf", dxf);

    auto result = reader->import(testDir / "circle.dxf");
    EXPECT_TRUE(result.success);
    ASSERT_EQ(result.entities.size(), 1);
    EXPECT_EQ(result.entities[0].type, DxfEntityType::Circle);
    EXPECT_EQ(result.entities[0].points.size(), 36);
    EXPECT_NEAR(result.entities[0].radius, 25.0, 0.001);
}

TEST_F(DxfReaderTest, LayerClassification) {
    EXPECT_EQ(reader->classifyLayer("CUT"), DxfLayerPurpose::Cut);
    EXPECT_EQ(reader->classifyLayer("Cutting"), DxfLayerPurpose::Cut);
    EXPECT_EQ(reader->classifyLayer("ENGRAVE"), DxfLayerPurpose::Engrave);
    EXPECT_EQ(reader->classifyLayer("etch_line"), DxfLayerPurpose::Engrave);
    EXPECT_EQ(reader->classifyLayer("MARK"), DxfLayerPurpose::Mark);
    EXPECT_EQ(reader->classifyLayer("Reference"), DxfLayerPurpose::Reference);
    EXPECT_EQ(reader->classifyLayer("Layer1"), DxfLayerPurpose::Unknown);
}

TEST_F(DxfReaderTest, FileNotFound) {
    auto result = reader->import("nonexistent.dxf");
    EXPECT_FALSE(result.success);
}

TEST_F(DxfReaderTest, MixedLayers) {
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

    auto result = reader->import(testDir / "mixed.dxf");
    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.entities.size(), 2);
    EXPECT_EQ(result.layerMap["CUT"], DxfLayerPurpose::Cut);
    EXPECT_EQ(result.layerMap["ENGRAVE"], DxfLayerPurpose::Engrave);
}
