#pragma once

#include <cmath>
#include <array>

namespace ltc {

struct Vec2 {
    double x = 0.0;
    double y = 0.0;

    Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(double s) const { return {x * s, y * s}; }
    Vec2 operator/(double s) const { return {x / s, y / s}; }
    Vec2 operator-() const { return {-x, -y}; }

    double dot(const Vec2& o) const { return x * o.x + y * o.y; }
    double length() const { return std::sqrt(x * x + y * y); }
    double lengthSq() const { return x * x + y * y; }
    Vec2 normalized() const {
        double len = length();
        return (len > 1e-15) ? Vec2{x / len, y / len} : Vec2{};
    }

    bool operator==(const Vec2& o) const = default;
};

inline Vec2 operator*(double s, const Vec2& v) { return v * s; }

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
    Vec3 operator/(double s) const { return {x / s, y / s, z / s}; }
    Vec3 operator-() const { return {-x, -y, -z}; }

    double dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
    Vec3 cross(const Vec3& o) const {
        return {y * o.z - z * o.y,
                z * o.x - x * o.z,
                x * o.y - y * o.x};
    }
    double length() const { return std::sqrt(x * x + y * y + z * z); }
    double lengthSq() const { return x * x + y * y + z * z; }
    Vec3 normalized() const {
        double len = length();
        return (len > 1e-15) ? Vec3{x / len, y / len, z / len} : Vec3{};
    }

    bool operator==(const Vec3& o) const = default;
};

inline Vec3 operator*(double s, const Vec3& v) { return v * s; }

struct Matrix4x4 {
    double m[4][4] = {};

    static Matrix4x4 identity();
    Vec3 transform(const Vec3& p) const;
    Vec3 transformDir(const Vec3& d) const;
    Matrix4x4 inverse() const;
    Matrix4x4 operator*(const Matrix4x4& o) const;
};

struct Plane {
    Vec3 origin;
    Vec3 normal;
    Vec3 xDir;  // local X direction on plane
};

struct Cylinder {
    Vec3   origin;  // point on axis
    Vec3   axis;    // unit vector along axis
    double radius = 0.0;
};

struct BBox2D {
    Vec2 min;
    Vec2 max;

    double width() const { return max.x - min.x; }
    double height() const { return max.y - min.y; }
    bool contains(const Vec2& p) const {
        return p.x >= min.x && p.x <= max.x && p.y >= min.y && p.y <= max.y;
    }
};

struct BBox3D {
    Vec3 min;
    Vec3 max;

    double sizeX() const { return max.x - min.x; }
    double sizeY() const { return max.y - min.y; }
    double sizeZ() const { return max.z - min.z; }
    bool contains(const Vec3& p) const {
        return p.x >= min.x && p.x <= max.x &&
               p.y >= min.y && p.y <= max.y &&
               p.z >= min.z && p.z <= max.z;
    }
};

} // namespace ltc
