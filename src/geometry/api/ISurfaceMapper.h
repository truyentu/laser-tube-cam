#pragma once

#include <core/math_types.h>
#include <core/tube_profile.h>
#include <vector>

namespace ltc {

class ISurfaceMapper {
public:
    virtual ~ISurfaceMapper() = default;

    virtual void setTubeProfile(const TubeProfile& profile) = 0;
    virtual void setSeamAngle(double angleDeg) = 0;

    virtual Vec2 to2D(const Vec3& point3D) const = 0;
    virtual Vec3 to3D(const Vec2& point2D) const = 0;
    virtual Vec3 surfaceNormal(const Vec3& point3D) const = 0;

    virtual std::vector<Vec2> batchTo2D(const std::vector<Vec3>& points) const = 0;
    virtual std::vector<Vec3> batchTo3D(const std::vector<Vec2>& points) const = 0;

    virtual double perimeter() const = 0;
    virtual double tubeLength() const = 0;
};

} // namespace ltc
