#include <gtest/gtest.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <core/tube_profile.h>
#include <core/math_types.h>
#include <core/cam_surface.h>
#include <geometry/occt/OcctSurfaceMapper.h>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

using namespace ltc;

TEST(SurfaceMapperWave1B, DisjointHBeamEndpointsKeepIncidentFace) {
    TubeProfile p;p.type=ProfileType::HBeam;p.width=100;p.height=100;p.wallThickness=8;p.webThickness=6;p.cornerRadius=5;p.length=250;
    OcctSurfaceMapper mapper;mapper.setTubeProfile(p);const auto cp=camProfileFor(p);
    for(auto face:{CamFace::Top,CamFace::Bottom,CamFace::Web}) {
        const auto domain=camOpenFaceInterval(cp,face);ASSERT_TRUE(domain.has_value());
        for(double s:{domain->first,domain->second}) {
            const auto expected=evaluateCamSurface(cp,{100,s},face);ASSERT_TRUE(expected.isOk());
            auto point=mapper.to3D({100,s},face);EXPECT_LT((point-expected.value().position).length(),1e-9);
            EXPECT_LT((mapper.to3D(mapper.to2D(point))-point).length(),1e-6);
        }
    }
}

TEST(SurfaceMapperWave1B, NonPeriodicOpenFacesRoundTripAndNormals) {
    for(auto kind:{ProfileType::Angle,ProfileType::Channel,ProfileType::HBeam}) {
        TubeProfile p;p.type=kind;p.width=100;p.height=80;p.wallThickness=8;p.webThickness=6;p.cornerRadius=4;p.length=300;
        auto mapper=GeometryFactory::createSurfaceMapper();mapper->setTubeProfile(p);
        const auto cp=camProfileFor(p);
        for(auto face:{CamFace::Left,CamFace::Right,CamFace::Top,CamFace::Bottom,CamFace::Web}) {
            const auto bounds=camOpenFaceInterval(cp,face);if(!bounds)continue;
            for(double fraction:{.01,.23,.5,.87,.99}) {
                const double s=std::lerp(bounds->first,bounds->second,fraction);
                auto expected=evaluateCamSurface(cp,{100,s},face);ASSERT_TRUE(expected.isOk());
                const auto point=mapper->to3D({100,s});EXPECT_LT((point-expected.value().position).length(),1e-6);
                const auto back=mapper->to2D(point);EXPECT_NEAR(back.y,s,1e-6);
                EXPECT_LT((mapper->to3D(back)-point).length(),1e-6);
                EXPECT_LT((mapper->surfaceNormal(point)-expected.value().normal).length(),1e-9);
            }
        }
        EXPECT_THROW(mapper->to3D({100,p.perimeter()+100}),std::invalid_argument);
    }
}

TEST(SurfaceMapperWave1A, AllSmoothSectionsRoundTripAndExactNormals) {
    for(auto kind:{ProfileType::Square,ProfileType::Rectangular,ProfileType::Ellipse,ProfileType::Stadium}) {
        TubeProfile p; p.type=kind; p.width=80; p.height=kind==ProfileType::Square?80:40;
        p.cornerRadius=kind==ProfileType::Ellipse?0:kind==ProfileType::Stadium?20:5;
        p.wallThickness=2; p.length=200;
        auto mapper=GeometryFactory::createSurfaceMapper(); mapper->setTubeProfile(p);
        for(int i=0;i<256;++i) {
            SCOPED_TRACE("kind="+std::to_string(static_cast<int>(kind))+" sample="+std::to_string(i));
            const Vec2 uv{100,p.perimeter()*i/256}; const auto xyz=mapper->to3D(uv);
            const auto back=mapper->to2D(xyz);
            ASSERT_TRUE(std::isfinite(back.y)) << "xyz=" << xyz.y << "," << xyz.z;
            const auto again=mapper->to3D(back);
            EXPECT_LT((xyz-again).length(),1e-6) << static_cast<int>(kind) << " s=" << uv.y;
            EXPECT_LT(std::abs(std::remainder(back.y-uv.y,p.perimeter())),1e-6) << static_cast<int>(kind) << " s=" << uv.y;
            const auto n=mapper->surfaceNormal(xyz);
            EXPECT_DOUBLE_EQ(n.x,0); EXPECT_NEAR(n.length(),1,1e-12);
            const auto tangent=mapper->to3D({100,uv.y+1e-5})-mapper->to3D({100,uv.y-1e-5});
            EXPECT_NEAR(n.dot(tangent)/tangent.length(),0,1e-5);
        }
    }
}

class SurfaceMapperTest : public ::testing::Test {
protected:
    std::unique_ptr<ISurfaceMapper> mapper;

    void SetUp() override {
        mapper = GeometryFactory::createSurfaceMapper();
    }
};

// --- Round Tube ---

TEST_F(SurfaceMapperTest, RoundTo2D_BottomSeam) {
    TubeProfile tube;
    tube.type = ProfileType::Round;
    tube.outerRadius = 30.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);
    mapper->setSeamAngle(0.0);

    Vec3 p{100.0, 30.0, 0.0};
    Vec2 uv = mapper->to2D(p);

    EXPECT_NEAR(uv.x, 100.0, 0.01);
    EXPECT_NEAR(uv.y, 0.0, 0.01);
}

TEST_F(SurfaceMapperTest, RoundTo2D_90Degrees) {
    TubeProfile tube;
    tube.type = ProfileType::Round;
    tube.outerRadius = 30.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);
    mapper->setSeamAngle(0.0);

    Vec3 p{50.0, 0.0, 30.0};
    Vec2 uv = mapper->to2D(p);

    double expectedY = (M_PI / 2.0) * 30.0;
    EXPECT_NEAR(uv.x, 50.0, 0.01);
    EXPECT_NEAR(uv.y, expectedY, 0.01);
}

TEST_F(SurfaceMapperTest, RoundRoundTrip) {
    TubeProfile tube;
    tube.type = ProfileType::Round;
    tube.outerRadius = 25.0;
    tube.length = 500.0;
    mapper->setTubeProfile(tube);
    mapper->setSeamAngle(0.0);

    Vec2 original{150.0, 40.0};
    Vec3 p3d = mapper->to3D(original);
    Vec2 back = mapper->to2D(p3d);

    EXPECT_NEAR(back.x, original.x, 0.001);
    EXPECT_NEAR(back.y, original.y, 0.001);
}

TEST_F(SurfaceMapperTest, RoundPerimeter) {
    TubeProfile tube;
    tube.type = ProfileType::Round;
    tube.outerRadius = 30.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);

    EXPECT_NEAR(mapper->perimeter(), 2.0 * M_PI * 30.0, 0.001);
}

TEST_F(SurfaceMapperTest, RoundBatchConsistency) {
    TubeProfile tube;
    tube.type = ProfileType::Round;
    tube.outerRadius = 20.0;
    tube.length = 800.0;
    mapper->setTubeProfile(tube);
    mapper->setSeamAngle(0.0);

    std::vector<Vec2> points2D = {{10, 5}, {50, 30}, {100, 60}};
    auto points3D = mapper->batchTo3D(points2D);
    auto back2D = mapper->batchTo2D(points3D);

    ASSERT_EQ(back2D.size(), 3);
    for (int i = 0; i < 3; i++) {
        EXPECT_NEAR(back2D[i].x, points2D[i].x, 0.001);
        EXPECT_NEAR(back2D[i].y, points2D[i].y, 0.001);
    }
}

// --- Rect Tube ---

TEST_F(SurfaceMapperTest, RectRoundTrip_NoCorner) {
    TubeProfile tube;
    tube.type = ProfileType::Rectangular;
    tube.width = 40.0;
    tube.height = 60.0;
    tube.cornerRadius = 0.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);
    mapper->setSeamAngle(0.0);

    Vec2 original{300.0, 50.0};
    Vec3 p3d = mapper->to3D(original);
    Vec2 back = mapper->to2D(p3d);

    EXPECT_NEAR(back.x, original.x, 0.01);
    EXPECT_NEAR(back.y, original.y, 0.01);
}

TEST_F(SurfaceMapperTest, RectRoundTrip_WithCorner) {
    TubeProfile tube;
    tube.type = ProfileType::Rectangular;
    tube.width = 40.0;
    tube.height = 60.0;
    tube.cornerRadius = 5.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);
    mapper->setSeamAngle(0.0);

    // Test on flat face region
    Vec2 original{200.0, 10.0};
    Vec3 p3d = mapper->to3D(original);
    Vec2 back = mapper->to2D(p3d);

    EXPECT_NEAR(back.x, original.x, 0.01);
    EXPECT_NEAR(back.y, original.y, 0.01);
}

TEST_F(SurfaceMapperTest, RectPerimeter) {
    TubeProfile tube;
    tube.type = ProfileType::Rectangular;
    tube.width = 40.0;
    tube.height = 60.0;
    tube.cornerRadius = 0.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);

    EXPECT_NEAR(mapper->perimeter(), 200.0, 0.001);
}
