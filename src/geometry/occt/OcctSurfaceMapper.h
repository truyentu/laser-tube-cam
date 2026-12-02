#pragma once

#include <geometry/api/ISurfaceMapper.h>
#include <core/tube_profile.h>
#include <core/cam_surface.h>
#include <array>

namespace ltc {

class OcctSurfaceMapper : public ISurfaceMapper {
public:
    OcctSurfaceMapper() = default;

    void setTubeProfile(const TubeProfile& profile) override;
    void setSeamAngle(double angleDeg) override;

    Vec2 to2D(const Vec3& point3D) const override;
    Vec3 to3D(const Vec2& point2D) const override;
    // Disjoint H-beam interval endpoints require face identity.
    Vec3 to3D(const Vec2&, CamFace) const;
    Vec3 surfaceNormal(const Vec3& point3D) const override;

    std::vector<Vec2> batchTo2D(const std::vector<Vec3>& points) const override;
    std::vector<Vec3> batchTo3D(const std::vector<Vec2>& points) const override;

    double perimeter() const override;
    double tubeLength() const override;

private:
    TubeProfile profile_;
    double seamAngleRad_ = 0.0;

};

} // namespace ltc
