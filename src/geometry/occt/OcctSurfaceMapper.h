#pragma once

#include <geometry/api/ISurfaceMapper.h>
#include <core/tube_profile.h>
#include <array>

namespace ltc {

class OcctSurfaceMapper : public ISurfaceMapper {
public:
    OcctSurfaceMapper() = default;

    void setTubeProfile(const TubeProfile& profile) override;
    void setSeamAngle(double angleDeg) override;

    Vec2 to2D(const Vec3& point3D) const override;
    Vec3 to3D(const Vec2& point2D) const override;
    Vec3 surfaceNormal(const Vec3& point3D) const override;

    std::vector<Vec2> batchTo2D(const std::vector<Vec3>& points) const override;
    std::vector<Vec3> batchTo3D(const std::vector<Vec2>& points) const override;

    double perimeter() const override;
    double tubeLength() const override;

private:
    TubeProfile profile_;
    double seamAngleRad_ = 0.0;

    // Round tube helpers
    Vec2 cylinderTo2D(const Vec3& p) const;
    Vec3 cylinderTo3D(const Vec2& p) const;

    // Rect tube helpers
    Vec2 rectTo2D(const Vec3& p) const;
    Vec3 rectTo3D(const Vec2& p) const;

    // Precomputed for rect tube
    struct RectSegment {
        double arcStart = 0.0;
        double arcEnd = 0.0;
        bool isCorner = false;
        // Flat face: normal direction and offset
        int faceIndex = 0;  // 0=bottom, 1=right, 2=top, 3=left
    };
    std::vector<RectSegment> segments_;
    double halfW_ = 0.0;
    double halfH_ = 0.0;
    void precomputeRectArcs();
};

} // namespace ltc
