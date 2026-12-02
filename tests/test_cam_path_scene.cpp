#include <core/cam_path_scene.h>
#include "g4_path_fixtures.h"
#include <gtest/gtest.h>

using namespace ltc;

namespace {
struct SceneFixture {
    CamPart part;
    CamSourcePaths raw;
};

SceneFixture fixture() {
    SceneFixture out;
    out.part.id = "part-a";
    out.part.profile = g4test::roundProfile();
    out.part.contours = {{{"part-a", 1, "loop"}, ContourKind::Hole, layerId(1), true}};
    const CamInputStamp stamp{"part-a", 1, 0, 0, 1, {"loop"}};
    const CamPathSegment segment{ChartLine{g4test::roundNode(0, 0),
                                           g4test::roundNode(0, g4test::roundPerimeter)},
                                 CamPathRole::Cut, "source:loop", {}};
    const CamContourPath path{out.part.contours[0].ref, layerId(1), LayerIntent::Cut,
                              true, {segment}};
    out.raw = {"part-a", stamp, 0, "g4-raw-chart-v1/bounded-xyz-v1",
               out.part.profile, {path}, {}};
    return out;
}
} // namespace

TEST(CamPathScene, BuildsDetachedRawAndCraftedSegmentsWithLayerSnapshot) {
    const auto fixture = ::fixture();
    const auto layers = defaultCamLayers();
    const auto scene = buildCamPathScene(fixture.part, layers, fixture.raw, fixture.raw, 1000000);
    ASSERT_TRUE(scene.isOk());
    ASSERT_EQ(scene.value().partId, fixture.part.id);
    ASSERT_EQ(scene.value().layers, layers);
    ASSERT_EQ(scene.value().segments.size(), fixture.raw.paths[0].segments.size() * 2);
    EXPECT_TRUE(scene.value().segments.front().rawReference);
    EXPECT_FALSE(scene.value().segments.back().rawReference);
}

TEST(CamPathScene, RejectsMismatchedCraftRevisionWithoutPartialScene) {
    const auto fixture = ::fixture();
    auto crafted = fixture.raw;
    crafted.stamp.craftRevision = 9;
    const auto scene = buildCamPathScene(fixture.part, defaultCamLayers(),
                                         fixture.raw, crafted, 1000000);
    ASSERT_TRUE(scene.isErr());
    EXPECT_TRUE(scene.error().code == CamPathIssue::StaleInput ||
                scene.error().code == CamPathIssue::InvalidIdentity);
}

TEST(CamPathScene, RejectsInvalidGeometryBeforeAllocatingOutput) {
    auto fixture = ::fixture();
    fixture.raw.paths[0].segments[0].sourceKey.clear();
    const auto scene = buildCamPathScene(fixture.part, defaultCamLayers(),
                                         fixture.raw, fixture.raw, 1);
    EXPECT_TRUE(scene.isErr());
    EXPECT_EQ(scene.error().code, CamPathIssue::InvalidIdentity);
}

TEST(CamPathScene, RawReferenceIsRequestedOnlyForCommittedNonzeroCutCompensation) {
    auto f = fixture();
    auto scene = buildCamPathScene(f.part, defaultCamLayers(), f.raw, f.raw, 1000000);
    ASSERT_TRUE(scene.isOk());
    EXPECT_TRUE(scene.value().compensationReferences.empty());
    f.part.craft.contours["loop"].compensation = CompensationIntent{1, CompensationSide::Outward};
    scene = buildCamPathScene(f.part, defaultCamLayers(), f.raw, f.raw, 1000000);
    ASSERT_TRUE(scene.isOk());
    EXPECT_TRUE(scene.value().compensationReferences.contains(f.part.contours[0].ref));
    f.part.craft.contours["loop"].compensation->distance = 0;
    scene = buildCamPathScene(f.part, defaultCamLayers(), f.raw, f.raw, 1000000);
    ASSERT_TRUE(scene.isOk());
    EXPECT_TRUE(scene.value().compensationReferences.empty());
}

TEST(CamPathScene, RejectsAValidButWrongAssignedLayerOrIntent) {
    const auto f = fixture(); auto crafted = f.raw;
    crafted.paths[0].layerId = layerId(2);
    EXPECT_TRUE(buildCamPathScene(f.part, defaultCamLayers(), f.raw, crafted, 1000000).isErr());
    crafted = f.raw; crafted.paths[0].intent = LayerIntent::Engrave;
    EXPECT_TRUE(buildCamPathScene(f.part, defaultCamLayers(), f.raw, crafted, 1000000).isErr());
}

TEST(CamPathScene, RejectsIncompleteForeignDuplicateAndOverBudgetPaths) {
    const auto f = fixture();
    auto invalid = f.raw; invalid.paths.clear();
    EXPECT_TRUE(buildCamPathScene(f.part, defaultCamLayers(), f.raw, invalid, 1000000).isErr());
    invalid = f.raw; invalid.paths.push_back(invalid.paths.front());
    EXPECT_TRUE(buildCamPathScene(f.part, defaultCamLayers(), f.raw, invalid, 1000000).isErr());
    invalid = f.raw; invalid.paths[0].contour.partId = "foreign";
    EXPECT_TRUE(buildCamPathScene(f.part, defaultCamLayers(), f.raw, invalid, 1000000).isErr());
    const auto scene = buildCamPathScene(f.part, defaultCamLayers(), f.raw, f.raw, 1000000);
    ASSERT_TRUE(scene.isOk()); std::size_t count = 0;
    for (const auto& segment : scene.value().segments) count += segment.nodes.size();
    ASSERT_GT(count, 1u);
    EXPECT_TRUE(buildCamPathScene(f.part, defaultCamLayers(), f.raw, f.raw, count).isOk());
    const auto over = buildCamPathScene(f.part, defaultCamLayers(), f.raw, f.raw, count - 1);
    ASSERT_TRUE(over.isErr()); EXPECT_EQ(over.error().code, CamPathIssue::LimitExceeded);
}

TEST(CamPathScene, RejectsSharedWrongInventoryDigestAndUnknownCraftedRole) {
    const auto f=fixture();auto raw=f.raw,crafted=f.raw;
    raw.stamp.contourIds={"wrong"};crafted.stamp.contourIds={"wrong"};
    EXPECT_TRUE(buildCamPathScene(f.part,defaultCamLayers(),raw,crafted,1000000).isErr());
    raw=f.raw;crafted=f.raw;crafted.sourceDigest=std::string(64,'a');
    EXPECT_TRUE(buildCamPathScene(f.part,defaultCamLayers(),raw,crafted,1000000).isErr());
    crafted=f.raw;crafted.paths[0].segments[0].role=static_cast<CamPathRole>(99);
    EXPECT_TRUE(buildCamPathScene(f.part,defaultCamLayers(),f.raw,crafted,1000000).isErr());
    auto duplicate=f.part;duplicate.contours.push_back(duplicate.contours.front());
    EXPECT_TRUE(buildCamPathScene(duplicate,defaultCamLayers(),f.raw,f.raw,1000000).isErr());
}
