#include <gtest/gtest.h>
#include <ordering/OrderingStage.h>
#include <core/cut_feature.h>
#include <core/toolpath.h>
#include <ordering/ResultOrderOptimizer.h>
#include <core/cam_surface.h>
#include <core/result_workflow.h>
#include <algorithm>
#include <limits>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

using namespace ltc;

namespace {
TubeDocument wave2bSortFixture(ProfileType type=ProfileType::Square) {
    TubeDocument d;LibraryPart source;source.id="part";
    auto &p=source.profile;p.type=type;p.outerRadius=25;p.width=80;p.height=40;p.wallThickness=2;p.webThickness=2;p.length=200;
    if(type==ProfileType::Square)p.height=80;
    if(type==ProfileType::Stadium)p.cornerRadius=20;
    const auto cp=camProfileFor(p);const auto perimeter=camProfilePerimeter(cp).value();
    std::vector<std::optional<CamFace>> faces={CamFace::Top,CamFace::Right,CamFace::Bottom,CamFace::Left};
    if(type==ProfileType::Angle)faces={CamFace::Left,CamFace::Bottom};
    if(type==ProfileType::Channel)faces={CamFace::Left,CamFace::Top,CamFace::Right};
    if(type==ProfileType::HBeam)faces={CamFace::Top,CamFace::Web,CamFace::Bottom};
    if(type==ProfileType::Round||type==ProfileType::Ellipse||type==ProfileType::Stadium)faces={{},{},{},{}};
    LayerPart binding;binding.id=source.id;binding.sectionKey="section";
    const auto add=[&](int id,double x,std::size_t face,ContourKind kind,int parent=-1,CutoffEnd end=CutoffEnd::Unknown){
        double s=perimeter*(face+.2)/faces.size();
        if(cp.kind==CamProfileKind::Angle||cp.kind==CamProfileKind::Channel||cp.kind==CamProfileKind::HBeam) {
            const auto interval=camOpenFaceInterval(cp,*faces[face]);s=(interval->first+interval->second)/2;
        } else if(faces[face]) {
            const double bounds[]={0,p.width,p.width+p.height,2*p.width+p.height,perimeter};
            const auto idx=static_cast<int>(*faces[face]);s=(bounds[idx]+bounds[idx+1])/2;
        }
        const auto value=evaluateCamSurface(cp,{x,s},faces[face]).value();
        CutFeature f;f.id=id;f.type=kind==ContourKind::Mark?FeatureType::Engrave:kind==ContourKind::Cutoff?FeatureType::StraightEndCut:FeatureType::CircularHole;
        f.parentId=parent;f.boundary3D.points={value.position,value.position,value.position};f.axialPosition=x;
        source.features.features.push_back(f);
        binding.contours.push_back({std::to_string(id),kind,kind==ContourKind::Mark?layerId(8):layerId(1),true,true,end});
    };
    add(1,170,0,ContourKind::Mark);add(2,30,0,ContourKind::Hole,3);add(3,30,0,ContourKind::Hole);
    for(std::size_t face=0;face<faces.size();++face)for(int i=0;i<4;++i)add(10+static_cast<int>(face)*4+i,i<2?20+i*60:120+(i-2)*60,face,ContourKind::Hole);
    add(100,0,0,ContourKind::Cutoff,-1,CutoffEnd::Start);add(101,200,0,ContourKind::Cutoff,-1,CutoffEnd::End);
    d.library={source};d.layerProject.parts={binding};
    LayerResult r;r.id="r";r.sectionPartId="part";r.placements=3;r.stock=ResultStock{"stock",1,1000,2,0,604};
    for(int i=0;i<3;++i) {
        ResultPlacement p;p.id="p"+std::to_string(i);p.partId="part";p.lengthMm=200;p.offsetMm=i*202;
        for(const auto &c:binding.contours){p.contourIds.push_back(c.localId);r.order.insert(r.order.begin(),p.id+"/"+c.localId);}
        r.partIds.push_back("part");r.placementItems.push_back(p);
    }
    d.layerProject.results={r};return d;
}
}

TEST(ResultOrder, Wave2BAlongYAllProfilesTopologyAndPlacementOrder) {
    for(auto type:{ProfileType::Round,ProfileType::Square,ProfileType::Rectangular,ProfileType::Ellipse,
        ProfileType::Stadium,ProfileType::Angle,ProfileType::Channel,ProfileType::HBeam}) {
        const auto d=wave2bSortFixture(type);std::string e;
        const auto sorted=sortResultAlongY(d,"r",&e);ASSERT_TRUE(sorted)<<e;
        const auto &order=sorted->order;EXPECT_TRUE(sorted->changed);
        auto expected=d.layerProject.results[0].order,actual=order;std::sort(expected.begin(),expected.end());std::sort(actual.begin(),actual.end());EXPECT_EQ(actual,expected);
        const auto count=d.layerProject.parts[0].contours.size();
        for(int i=0;i<3;++i) {
            const auto base=i*count;const auto prefix="p"+std::to_string(i)+"/";
            EXPECT_EQ(order[base],prefix+"1");EXPECT_EQ(order[base+1],prefix+"2");
            EXPECT_EQ(order[base+count-2],prefix+"100");EXPECT_EQ(order[base+count-1],prefix+"101");
            for(std::size_t j=base;j<base+count;++j)EXPECT_TRUE(order[j].starts_with(prefix));
        }
    }
}
TEST(ResultOrder, Wave2BFlipAndRollUseStockGeometry) {
    auto d=wave2bSortFixture();auto &r=d.layerProject.results[0];r.placementItems[0].flipZ=true;r.placementItems[0].rotationDeg=180;
    const auto sorted=sortResultAlongY(d,"r");ASSERT_TRUE(sorted);
    const auto &order=sorted->order;
    EXPECT_LT(std::find(order.begin(),order.end(),"p0/13"),std::find(order.begin(),order.end(),"p0/10"));
    const auto count=d.layerProject.parts[0].contours.size();EXPECT_EQ(order[count-2],"p0/101");EXPECT_EQ(order[count-1],"p0/100");
}
TEST(ResultOrder, Wave2BFaceSortRejectsInvalidAndAlternatesDirection) {
    for(auto type:{ProfileType::Square,ProfileType::Rectangular,ProfileType::Angle,ProfileType::Channel,ProfileType::HBeam}) {
        const auto d=wave2bSortFixture(type);const auto before=d.layerProject.results[0].order;
        for(double invalid:{0.,-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})EXPECT_FALSE(sortResultByFace(d,"r",invalid));
        const auto sorted=sortResultByFace(d,"r",100);ASSERT_TRUE(sorted);
        const auto &o=sorted->order;
        // The first two active faces traverse their first segment in opposite directions.
        EXPECT_LT(std::find(o.begin(),o.end(),"p0/10"),std::find(o.begin(),o.end(),"p0/11"));
        EXPECT_LT(std::find(o.begin(),o.end(),"p0/15"),std::find(o.begin(),o.end(),"p0/14"));
        EXPECT_EQ(d.layerProject.results[0].order,before);
    }
}
TEST(ResultOrder, Wave2BStaticFourArrowsAreExactPermutationsAndNoOps) {
    const std::vector<std::string> order={"a","b","c","d"};
    EXPECT_FALSE(stepResultContourOrder(order,"",StaticOrderStep::MoveFirst).changed);
    EXPECT_FALSE(stepResultContourOrder(order,"missing",StaticOrderStep::MoveLast).changed);
    EXPECT_FALSE(stepResultContourOrder(order,"a",StaticOrderStep::MoveEarlier).changed);
    EXPECT_EQ(stepResultContourOrder(order,"c",StaticOrderStep::MoveEarlier).order,(std::vector<std::string>{"a","c","b","d"}));
    EXPECT_EQ(stepResultContourOrder(order,"b",StaticOrderStep::MoveLater).order,(std::vector<std::string>{"a","c","b","d"}));
    EXPECT_EQ(stepResultContourOrder(order,"c",StaticOrderStep::MoveFirst).order,(std::vector<std::string>{"c","a","b","d"}));
    EXPECT_EQ(stepResultContourOrder(order,"b",StaticOrderStep::MoveLast).order,(std::vector<std::string>{"a","c","d","b"}));
}
TEST(ResultOrder, Wave2BSFormAlternatesConsecutiveActiveFaces) {
    auto d=wave2bSortFixture();
    const std::set<std::string> keep={"10","11","18","19","100","101"};
    auto &bindings=d.layerProject.parts[0].contours;
    std::erase_if(bindings,[&](const auto &v){return !keep.contains(v.localId);});
    auto &r=d.layerProject.results[0];
    for(auto &p:r.placementItems)std::erase_if(p.contourIds,[&](const auto &v){return !keep.contains(v);});
    std::erase_if(r.order,[&](const auto &key){return !keep.contains(key.substr(key.find('/')+1));});
    const auto sorted=sortResultByFace(d,"r",100);ASSERT_TRUE(sorted);
    const auto &o=sorted->order;
    EXPECT_LT(std::find(o.begin(),o.end(),"p0/19"),std::find(o.begin(),o.end(),"p0/18"));
}
TEST(ResultOrder, Wave2BRotationBreaksEqualAxialTiesClockwiseAndCyclesReject) {
    auto d=wave2bSortFixture();d.layerProject.results[0].placementItems[0].rotationDeg=90;
    const auto sorted=sortResultAlongY(d,"r");ASSERT_TRUE(sorted);const auto &o=sorted->order;
    EXPECT_LT(std::find(o.begin(),o.end(),"p0/10"),std::find(o.begin(),o.end(),"p0/22"));
    EXPECT_LT(std::find(o.begin(),o.end(),"p0/22"),std::find(o.begin(),o.end(),"p0/18"));
    EXPECT_LT(std::find(o.begin(),o.end(),"p0/18"),std::find(o.begin(),o.end(),"p0/14"));
    d.library[0].features.findById(3)->parentId=2;EXPECT_FALSE(sortResultAlongY(d,"r"));
}
TEST(ResultOrder, Wave2BSFormReducesTravelComparedWithInterleavedFaces) {
    auto d=wave2bSortFixture();
    for(auto &f:d.library[0].features.features)if(f.id>=10&&f.id<100)for(auto &p:f.boundary3D.points)p.x=20+20*((f.id-10)%4);
    const auto sorted=sortResultByFace(d,"r",100);ASSERT_TRUE(sorted);
    std::vector<int> actual,naive;
    for(const auto &key:sorted->order)if(key.starts_with("p0/")){const auto id=std::stoi(key.substr(3));if(id>=10&&id<100)actual.push_back(id);}
    naive=actual;const auto point=[&](int id){return d.library[0].features.findById(id)->boundary3D.points.front();};
    std::sort(naive.begin(),naive.end(),[&](int a,int b){return std::pair{point(a).x,a}<std::pair{point(b).x,b};});
    const auto distance=[&](const auto &order){double length=0;for(std::size_t i=1;i<order.size();++i)length+=(point(order[i])-point(order[i-1])).length();return length;};
    EXPECT_LT(distance(actual),distance(naive));
}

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

// --- Legacy tests (backward-compatible) ---

TEST_F(OrderingTest, EngraveBeforeCut) {
    auto features = makeFeatures();
    auto toolpaths = makeToolpaths(features);
    ProcessParams params;
    params.ordering.insideFirst = true;
    params.ordering.endCutLast = true;

    OrderingStage stage;
    auto result = stage.execute(toolpaths, features, params);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.orderedPaths.paths[0].featureId, 5);
}

TEST_F(OrderingTest, ChildBeforeParent) {
    auto features = makeFeatures();
    auto toolpaths = makeToolpaths(features);
    ProcessParams params;
    params.ordering.insideFirst = true;
    params.ordering.endCutLast = true;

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
    params.ordering.insideFirst = true;
    params.ordering.endCutLast = true;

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

// --- New tests: Distance metric ---

TEST_F(OrderingTest, TravelDistanceStraight) {
    OrderingStage stage;
    double perimeter = 2.0 * M_PI * 25.0; // R=25mm → ~157.08mm

    // Same angular → pure axial distance
    double d = stage.travelDistance(0, 0, 100, 0, perimeter);
    EXPECT_NEAR(d, 100.0, 0.01);

    // Same axial → angular distance
    double d2 = stage.travelDistance(100, 0, 100, 90, perimeter);
    double expected = 90.0 / 360.0 * perimeter;
    EXPECT_NEAR(d2, expected, 0.01);
}

TEST_F(OrderingTest, TravelDistanceWrapAround) {
    OrderingStage stage;
    double perimeter = 2.0 * M_PI * 25.0; // ~157.08mm

    // 350° to 10° should be 20° worth, NOT 340°
    double d = stage.travelDistance(0, 350, 0, 10, perimeter);
    double expected = 20.0 / 360.0 * perimeter; // ~8.73mm
    EXPECT_NEAR(d, expected, 0.01);

    // 10° to 350° same thing (symmetric)
    double d2 = stage.travelDistance(0, 10, 0, 350, perimeter);
    EXPECT_NEAR(d2, expected, 0.01);
}

TEST_F(OrderingTest, TravelDistanceZeroSamePoint) {
    OrderingStage stage;
    double perimeter = 157.08;
    double d = stage.travelDistance(100, 45, 100, 45, perimeter);
    EXPECT_NEAR(d, 0.0, 1e-6);
}

// --- New tests: Thermal penalty ---

TEST_F(OrderingTest, ThermalPenaltyZeroDistance) {
    OrderingStage stage;
    double perimeter = 157.08;
    double minDist = 10.0;

    // Same point → max penalty = 1.0
    double p = stage.thermalPenalty(100, 0, 100, 0, minDist, perimeter);
    EXPECT_NEAR(p, 1.0, 1e-6);
}

TEST_F(OrderingTest, ThermalPenaltyHalfDistance) {
    OrderingStage stage;
    double perimeter = 157.08;
    double minDist = 10.0;

    // Distance = 5mm → penalty = (10-5)/10 = 0.5
    double p = stage.thermalPenalty(100, 0, 105, 0, minDist, perimeter);
    EXPECT_NEAR(p, 0.5, 0.01);
}

TEST_F(OrderingTest, ThermalPenaltyBeyondMinDist) {
    OrderingStage stage;
    double perimeter = 157.08;
    double minDist = 10.0;

    // Distance = 50mm → penalty = 0
    double p = stage.thermalPenalty(100, 0, 150, 0, minDist, perimeter);
    EXPECT_NEAR(p, 0.0, 1e-6);
}

TEST_F(OrderingTest, ThermalPenaltyDisabled) {
    OrderingStage stage;
    double perimeter = 157.08;

    // minDist = 0 → disabled, always returns 0
    double p = stage.thermalPenalty(100, 0, 100, 0, 0.0, perimeter);
    EXPECT_NEAR(p, 0.0, 1e-6);
}

// --- New tests: Edge cost ---

TEST_F(OrderingTest, EdgeCostNoThermal) {
    OrderingStage stage;
    double perimeter = 157.08;
    OrderingParams params;
    params.thermalAware = false;
    params.travelWeight = 1.0;

    double cost = stage.edgeCost(0, 0, 100, 0, params, perimeter);
    EXPECT_NEAR(cost, 100.0, 0.01); // pure travel
}

TEST_F(OrderingTest, EdgeCostWithThermal) {
    OrderingStage stage;
    double perimeter = 157.08;
    OrderingParams params;
    params.thermalAware = true;
    params.thermalMinDist = 10.0;
    params.travelWeight = 1.0;
    params.thermalWeight = 50.0;

    // Distance = 5mm → travel=5, thermal=0.5 → cost = 5 + 50*0.5 = 30
    double cost = stage.edgeCost(100, 0, 105, 0, params, perimeter);
    EXPECT_NEAR(cost, 30.0, 0.1);
}

// --- New tests: New execute overload ---

TEST_F(OrderingTest, NewExecuteEndCutLast) {
    auto features = makeFeatures();
    auto toolpaths = makeToolpaths(features);
    ProcessParams params;
    params.ordering.optimizeTravel = true;
    MachineConfig machine;
    machine.chuckGripLength = 80.0;
    double perimeter = 157.08;

    OrderingStage stage;
    auto result = stage.execute(toolpaths, features, params, machine, perimeter);

    EXPECT_TRUE(result.success);
    // End cut (id=4) must be last
    EXPECT_EQ(result.orderedPaths.paths.back().featureId, 4);
}

TEST_F(OrderingTest, NewExecuteChildBeforeParent) {
    auto features = makeFeatures();
    auto toolpaths = makeToolpaths(features);
    ProcessParams params;
    params.ordering.optimizeTravel = true;
    MachineConfig machine;
    double perimeter = 157.08;

    OrderingStage stage;
    auto result = stage.execute(toolpaths, features, params, machine, perimeter);

    EXPECT_TRUE(result.success);
    int parentPos = -1, childPos = -1;
    for (int i = 0; i < static_cast<int>(result.orderedPaths.paths.size()); i++) {
        if (result.orderedPaths.paths[i].featureId == 1) parentPos = i;
        if (result.orderedPaths.paths[i].featureId == 3) childPos = i;
    }
    EXPECT_LT(childPos, parentPos);
}

TEST_F(OrderingTest, NewExecuteThermalSpreads) {
    // Two features very close together — with thermal, they should NOT be consecutive
    FeatureList features;

    CutFeature f1; f1.id = 1; f1.type = FeatureType::CircularHole;
    f1.axialPosition = 100.0; f1.angularPosition = 0.0;
    f1.bbox2D.min = {95, 0}; f1.bbox2D.max = {105, 10};

    CutFeature f2; f2.id = 2; f2.type = FeatureType::CircularHole;
    f2.axialPosition = 105.0; f2.angularPosition = 5.0;
    f2.bbox2D.min = {100, 0}; f2.bbox2D.max = {110, 10};

    // f3 at moderate distance — far enough to avoid thermal penalty
    // but close enough that travel cost < thermal penalty of f1→f2
    CutFeature f3; f3.id = 3; f3.type = FeatureType::CircularHole;
    f3.axialPosition = 120.0; f3.angularPosition = 90.0;
    f3.bbox2D.min = {115, 0}; f3.bbox2D.max = {125, 10};

    features.features = {f1, f2, f3};

    ToolpathSet toolpaths;
    for (const auto& f : features.features) {
        Toolpath p; p.featureId = f.id;
        CLPoint cl; cl.x = f.axialPosition; cl.a = f.angularPosition;
        cl.pointType = CLPoint::Cut; p.points.push_back(cl);
        toolpaths.paths.push_back(p);
    }

    ProcessParams params;
    params.ordering.optimizeTravel = true;
    params.ordering.thermalAware = true;
    params.ordering.thermalMinDist = 20.0;  // f1 and f2 are within 20mm
    params.ordering.thermalWeight = 200.0;  // strong thermal weight
    params.ordering.travelWeight = 1.0;
    MachineConfig machine;
    double perimeter = 157.08;

    OrderingStage stage;
    auto result = stage.execute(toolpaths, features, params, machine, perimeter);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.orderedPaths.paths.size(), 3);

    // With strong thermal penalty, f1 and f2 should NOT be consecutive
    // Expected order: f1 → f3 → f2 (or f3 first, then others)
    std::vector<int> order;
    for (const auto& p : result.orderedPaths.paths) {
        order.push_back(p.featureId);
    }

    // f1 and f2 should not be adjacent
    for (size_t i = 0; i + 1 < order.size(); i++) {
        bool adjacent12 = (order[i] == 1 && order[i+1] == 2) ||
                          (order[i] == 2 && order[i+1] == 1);
        EXPECT_FALSE(adjacent12) << "Thermal penalty should prevent f1/f2 adjacency";
    }
}

TEST_F(OrderingTest, NewExecuteClampZoneDefer) {
    FeatureList features;

    // Feature in clamp zone (X=50 < chuckGripLength=80)
    CutFeature f1; f1.id = 1; f1.type = FeatureType::CircularHole;
    f1.axialPosition = 50.0; f1.angularPosition = 0.0;
    f1.bbox2D.min = {45, 0}; f1.bbox2D.max = {55, 10};

    // Feature outside clamp zone
    CutFeature f2; f2.id = 2; f2.type = FeatureType::CircularHole;
    f2.axialPosition = 300.0; f2.angularPosition = 0.0;
    f2.bbox2D.min = {295, 0}; f2.bbox2D.max = {305, 10};

    features.features = {f1, f2};

    ToolpathSet toolpaths;
    for (const auto& f : features.features) {
        Toolpath p; p.featureId = f.id;
        CLPoint cl; cl.x = f.axialPosition; cl.a = f.angularPosition;
        cl.pointType = CLPoint::Cut; p.points.push_back(cl);
        toolpaths.paths.push_back(p);
    }

    ProcessParams params;
    params.ordering.clampZoneDefer = true;
    MachineConfig machine;
    machine.chuckGripLength = 80.0;
    double perimeter = 157.08;

    OrderingStage stage;
    auto result = stage.execute(toolpaths, features, params, machine, perimeter);

    EXPECT_TRUE(result.success);

    // f1 (in clamp zone) should come AFTER f2
    int pos1 = -1, pos2 = -1;
    for (int i = 0; i < static_cast<int>(result.orderedPaths.paths.size()); i++) {
        if (result.orderedPaths.paths[i].featureId == 1) pos1 = i;
        if (result.orderedPaths.paths[i].featureId == 2) pos2 = i;
    }
    EXPECT_GT(pos1, pos2);
}

TEST_F(OrderingTest, TwoOptImprovesOverNN) {
    // Create a case where NN produces crossed path that 2-opt can fix
    FeatureList features;

    // Square arrangement: A(0,0) B(100,0) C(100,100) D(0,100)
    // NN from origin picks A→B→C→D (perimeter path, optimal)
    // But if we add an extra feature, NN may cross
    CutFeature fa; fa.id = 1; fa.type = FeatureType::CircularHole;
    fa.axialPosition = 0.0; fa.angularPosition = 0.0;
    fa.bbox2D.min = {0, 0}; fa.bbox2D.max = {5, 5};

    CutFeature fb; fb.id = 2; fb.type = FeatureType::CircularHole;
    fb.axialPosition = 100.0; fb.angularPosition = 0.0;
    fb.bbox2D.min = {95, 0}; fb.bbox2D.max = {105, 5};

    CutFeature fc; fc.id = 3; fc.type = FeatureType::CircularHole;
    fc.axialPosition = 50.0; fc.angularPosition = 180.0;
    fc.bbox2D.min = {45, 0}; fc.bbox2D.max = {55, 5};

    CutFeature fd; fd.id = 4; fd.type = FeatureType::CircularHole;
    fd.axialPosition = 200.0; fd.angularPosition = 0.0;
    fd.bbox2D.min = {195, 0}; fd.bbox2D.max = {205, 5};

    features.features = {fa, fb, fc, fd};

    OrderingStage stage;
    OrderingParams params;
    params.optimizeTravel = true;
    params.thermalAware = false;
    double perimeter = 157.08;

    std::vector<int> ids = {1, 2, 3, 4};

    // NN result
    auto nnOrder = stage.nnWithThermal(ids, features, params, perimeter);

    // 2-opt result
    auto optOrder = stage.twoOptImprove(nnOrder, features, params, perimeter);

    // Calculate total cost for both
    auto totalCost = [&](const std::vector<int>& order) {
        double cost = 0;
        for (size_t i = 0; i + 1 < order.size(); i++) {
            const CutFeature* a = features.findById(order[i]);
            const CutFeature* b = features.findById(order[i+1]);
            if (a && b) {
                cost += stage.travelDistance(a->axialPosition, a->angularPosition,
                                             b->axialPosition, b->angularPosition,
                                             perimeter);
            }
        }
        return cost;
    };

    double nnCost = totalCost(nnOrder);
    double optCost = totalCost(optOrder);

    // 2-opt should be <= NN (never worse)
    EXPECT_LE(optCost, nnCost + 0.01);
}

TEST_F(OrderingTest, ValidationRepairsInnerBeforeOuter) {
    FeatureList features;

    CutFeature parent; parent.id = 1; parent.type = FeatureType::FreeformCutout;
    parent.parentId = -1;
    CutFeature child; child.id = 2; child.type = FeatureType::CircularHole;
    child.parentId = 1;

    features.features = {parent, child};

    // Wrong order: parent before child
    std::vector<int> order = {1, 2};
    std::vector<std::string> warnings;

    OrderingStage stage;
    bool repaired = stage.validateAndRepair(order, features, warnings);

    EXPECT_TRUE(repaired);
    EXPECT_EQ(order[0], 2); // child first
    EXPECT_EQ(order[1], 1); // parent after
    EXPECT_FALSE(warnings.empty());
}

TEST_F(OrderingTest, ValidationNoRepairWhenCorrect) {
    FeatureList features;

    CutFeature parent; parent.id = 1; parent.type = FeatureType::FreeformCutout;
    parent.parentId = -1;
    CutFeature child; child.id = 2; child.type = FeatureType::CircularHole;
    child.parentId = 1;

    features.features = {parent, child};

    // Correct order: child before parent
    std::vector<int> order = {2, 1};
    std::vector<std::string> warnings;

    OrderingStage stage;
    bool repaired = stage.validateAndRepair(order, features, warnings);

    EXPECT_FALSE(repaired);
    EXPECT_TRUE(warnings.empty());
}
