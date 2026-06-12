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
    int parentPos = -1, childPos = -1;
    for (int i = 0; i < static_cast<int>(result.orderedPaths.paths.size()); i++) {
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
    EXPECT_EQ(result.orderedPaths.paths.back().featureId, 4);
}

TEST_F(OrderingTest, InsertsRapids) {
    auto features = makeFeatures();
    auto toolpaths = makeToolpaths(features);
    ProcessParams params;

    OrderingStage stage;
    auto result = stage.execute(toolpaths, features, params);

    EXPECT_TRUE(result.success);
    bool hasRapid = false;
    for (const auto& path : result.orderedPaths.paths) {
        for (const auto& pt : path.points) {
            if (pt.pointType == CLPoint::Rapid) { hasRapid = true; break; }
        }
        if (hasRapid) break;
    }
    EXPECT_TRUE(hasRapid);
}
