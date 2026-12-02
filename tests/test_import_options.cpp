#include <gtest/gtest.h>
#include <core/import_options.h>
#include <core/layer_import.h>

using namespace ltc;

TEST(LayerImport, OffDefaultsAndOnUsesVerifiedEvidenceOrExplicitMapping) {
    LayerProject project;
    std::vector<ImportContourEvidence> contours={{{"cut"},true,false},{{"mark"},true,true}};
    LayerImportOptions options;
    EXPECT_EQ(resolveImportLayers(project,contours,options),
              (std::vector<std::string>{layerId(1),layerId(1)}));
    options.recognize=true;
    EXPECT_EQ(resolveImportLayers(project,contours,options),
              (std::vector<std::string>{layerId(1),layerId(8)}));
    options.targets["mark"]=layerId(3);
    EXPECT_EQ(resolveImportLayers(project,contours,options).back(),layerId(3));
}
TEST(LayerImport, StructuralGuardsPrecedeOffAndFallbackNeedsAcknowledgment) {
    LayerProject project;
    LayerImportOptions options;
    EXPECT_THROW(resolveImportLayers(project,{{{"a","b"},true,false}},options),LayerError);
    options.targets["a"]="layer-09";
    EXPECT_THROW(resolveImportLayers(project,{{{"a"},true,false}},options),LayerError);
    options.targets.clear(); options.recognize=true;
    EXPECT_THROW(resolveImportLayers(project,{{{"unknown"},false,true}},options),LayerError);
    options.acknowledgeFallback=true;
    EXPECT_EQ(resolveImportLayers(project,{{{"unknown"},false,true}},options).front(),layerId(8));
    EXPECT_EQ(resolveImportLayers(project,{{{"mark-by-name"},false,false}},options).front(),layerId(1));
}

// Task 3.1: ImportOptions tests

TEST(ImportOptions, DefaultValues) {
    ImportOptions opts;

    EXPECT_EQ(opts.extensionDirection, ImportOptions::ExtensionDirection::Auto);
    EXPECT_FALSE(opts.isProfileSteel);
    EXPECT_DOUBLE_EQ(opts.leadInLength, 0.0);
    EXPECT_DOUBLE_EQ(opts.leadOutLength, 0.0);
    EXPECT_FALSE(opts.nestedHoleRecognition);
    EXPECT_FALSE(opts.onlyOuterWall);
    EXPECT_FALSE(opts.identifyMarkingLayer);
    EXPECT_TRUE(opts.previewEnabled);
}

TEST(ImportOptions, SetExtensionDirection) {
    ImportOptions opts;

    opts.extensionDirection = ImportOptions::ExtensionDirection::X;
    EXPECT_EQ(opts.extensionDirection, ImportOptions::ExtensionDirection::X);

    opts.extensionDirection = ImportOptions::ExtensionDirection::Y;
    EXPECT_EQ(opts.extensionDirection, ImportOptions::ExtensionDirection::Y);

    opts.extensionDirection = ImportOptions::ExtensionDirection::Z;
    EXPECT_EQ(opts.extensionDirection, ImportOptions::ExtensionDirection::Z);

    opts.extensionDirection = ImportOptions::ExtensionDirection::Manual;
    EXPECT_EQ(opts.extensionDirection, ImportOptions::ExtensionDirection::Manual);
}

TEST(ImportOptions, SetLeadInLength) {
    ImportOptions opts;

    opts.leadInLength = 3.0;
    EXPECT_DOUBLE_EQ(opts.leadInLength, 3.0);

    opts.leadInLength = 5.5;
    EXPECT_DOUBLE_EQ(opts.leadInLength, 5.5);
}

TEST(ImportOptions, SetLeadOutLength) {
    ImportOptions opts;

    opts.leadOutLength = 3.0;
    EXPECT_DOUBLE_EQ(opts.leadOutLength, 3.0);
}

TEST(ImportOptions, ProfileSteelToggle) {
    ImportOptions opts;

    EXPECT_FALSE(opts.isProfileSteel);

    opts.isProfileSteel = true;
    EXPECT_TRUE(opts.isProfileSteel);

    opts.isProfileSteel = false;
    EXPECT_FALSE(opts.isProfileSteel);
}

TEST(ImportOptions, NestedHoleRecognition) {
    ImportOptions opts;

    EXPECT_FALSE(opts.nestedHoleRecognition);

    opts.nestedHoleRecognition = true;
    EXPECT_TRUE(opts.nestedHoleRecognition);
}

TEST(ImportOptions, OnlyOuterWall) {
    ImportOptions opts;

    EXPECT_FALSE(opts.onlyOuterWall);

    opts.onlyOuterWall = true;
    EXPECT_TRUE(opts.onlyOuterWall);
}

TEST(ImportOptions, IdentifyMarkingLayer) {
    ImportOptions opts;

    EXPECT_FALSE(opts.identifyMarkingLayer);

    opts.identifyMarkingLayer = true;
    EXPECT_TRUE(opts.identifyMarkingLayer);
}

TEST(ImportOptions, PreviewEnabled) {
    ImportOptions opts;

    EXPECT_TRUE(opts.previewEnabled);

    opts.previewEnabled = false;
    EXPECT_FALSE(opts.previewEnabled);
}

TEST(ImportOptions, CopyConstructor) {
    ImportOptions opts1;
    opts1.extensionDirection = ImportOptions::ExtensionDirection::Z;
    opts1.isProfileSteel = true;
    opts1.leadInLength = 5.0;
    opts1.leadOutLength = 3.0;
    opts1.nestedHoleRecognition = true;

    ImportOptions opts2 = opts1;

    EXPECT_EQ(opts2.extensionDirection, ImportOptions::ExtensionDirection::Z);
    EXPECT_TRUE(opts2.isProfileSteel);
    EXPECT_DOUBLE_EQ(opts2.leadInLength, 5.0);
    EXPECT_DOUBLE_EQ(opts2.leadOutLength, 3.0);
    EXPECT_TRUE(opts2.nestedHoleRecognition);
}
