#include <gtest/gtest.h>
#include <core/math_types.h>
#include <cmath>

using namespace ltc;

// --- Vec2 ---

TEST(Vec2, DefaultZero) {
    Vec2 v{};
    EXPECT_DOUBLE_EQ(v.x, 0.0);
    EXPECT_DOUBLE_EQ(v.y, 0.0);
}

TEST(Vec2, Addition) {
    Vec2 a{1.0, 2.0};
    Vec2 b{3.0, 4.0};
    Vec2 c = a + b;
    EXPECT_DOUBLE_EQ(c.x, 4.0);
    EXPECT_DOUBLE_EQ(c.y, 6.0);
}

TEST(Vec2, Subtraction) {
    Vec2 a{5.0, 3.0};
    Vec2 b{2.0, 1.0};
    Vec2 c = a - b;
    EXPECT_DOUBLE_EQ(c.x, 3.0);
    EXPECT_DOUBLE_EQ(c.y, 2.0);
}

TEST(Vec2, ScalarMultiply) {
    Vec2 a{2.0, 3.0};
    Vec2 b = a * 2.0;
    EXPECT_DOUBLE_EQ(b.x, 4.0);
    EXPECT_DOUBLE_EQ(b.y, 6.0);
}

TEST(Vec2, Length) {
    Vec2 a{3.0, 4.0};
    EXPECT_DOUBLE_EQ(a.length(), 5.0);
}

TEST(Vec2, Normalized) {
    Vec2 a{3.0, 4.0};
    Vec2 n = a.normalized();
    EXPECT_NEAR(n.length(), 1.0, 1e-12);
    EXPECT_DOUBLE_EQ(n.x, 0.6);
    EXPECT_DOUBLE_EQ(n.y, 0.8);
}

TEST(Vec2, Dot) {
    Vec2 a{1.0, 0.0};
    Vec2 b{0.0, 1.0};
    EXPECT_DOUBLE_EQ(a.dot(b), 0.0);
}

// --- Vec3 ---

TEST(Vec3, DefaultZero) {
    Vec3 v{};
    EXPECT_DOUBLE_EQ(v.x, 0.0);
    EXPECT_DOUBLE_EQ(v.y, 0.0);
    EXPECT_DOUBLE_EQ(v.z, 0.0);
}

TEST(Vec3, Addition) {
    Vec3 a{1.0, 2.0, 3.0};
    Vec3 b{4.0, 5.0, 6.0};
    Vec3 c = a + b;
    EXPECT_DOUBLE_EQ(c.x, 5.0);
    EXPECT_DOUBLE_EQ(c.y, 7.0);
    EXPECT_DOUBLE_EQ(c.z, 9.0);
}

TEST(Vec3, CrossProduct) {
    Vec3 x{1.0, 0.0, 0.0};
    Vec3 y{0.0, 1.0, 0.0};
    Vec3 z = x.cross(y);
    EXPECT_DOUBLE_EQ(z.x, 0.0);
    EXPECT_DOUBLE_EQ(z.y, 0.0);
    EXPECT_DOUBLE_EQ(z.z, 1.0);
}

TEST(Vec3, Length) {
    Vec3 a{1.0, 2.0, 2.0};
    EXPECT_DOUBLE_EQ(a.length(), 3.0);
}

TEST(Vec3, Normalized) {
    Vec3 a{0.0, 0.0, 5.0};
    Vec3 n = a.normalized();
    EXPECT_NEAR(n.length(), 1.0, 1e-12);
    EXPECT_DOUBLE_EQ(n.z, 1.0);
}

TEST(Vec3, Dot) {
    Vec3 a{1.0, 0.0, 0.0};
    Vec3 b{0.0, 1.0, 0.0};
    EXPECT_DOUBLE_EQ(a.dot(b), 0.0);

    Vec3 c{1.0, 2.0, 3.0};
    Vec3 d{4.0, 5.0, 6.0};
    EXPECT_DOUBLE_EQ(c.dot(d), 32.0);
}

TEST(Vec3, ScalarMultiply) {
    Vec3 a{1.0, 2.0, 3.0};
    Vec3 b = a * 3.0;
    EXPECT_DOUBLE_EQ(b.x, 3.0);
    EXPECT_DOUBLE_EQ(b.y, 6.0);
    EXPECT_DOUBLE_EQ(b.z, 9.0);
}

// --- Matrix4x4 ---

TEST(Matrix4x4, Identity) {
    Matrix4x4 id = Matrix4x4::identity();
    EXPECT_DOUBLE_EQ(id.m[0][0], 1.0);
    EXPECT_DOUBLE_EQ(id.m[1][1], 1.0);
    EXPECT_DOUBLE_EQ(id.m[2][2], 1.0);
    EXPECT_DOUBLE_EQ(id.m[3][3], 1.0);
    EXPECT_DOUBLE_EQ(id.m[0][1], 0.0);
}

TEST(Matrix4x4, TransformPoint) {
    Matrix4x4 t = Matrix4x4::identity();
    t.m[0][3] = 10.0;
    t.m[1][3] = 20.0;
    t.m[2][3] = 30.0;

    Vec3 p{1.0, 2.0, 3.0};
    Vec3 result = t.transform(p);
    EXPECT_DOUBLE_EQ(result.x, 11.0);
    EXPECT_DOUBLE_EQ(result.y, 22.0);
    EXPECT_DOUBLE_EQ(result.z, 33.0);
}

TEST(Matrix4x4, TransformDir) {
    Matrix4x4 t = Matrix4x4::identity();
    t.m[0][3] = 10.0;

    Vec3 d{1.0, 0.0, 0.0};
    Vec3 result = t.transformDir(d);
    EXPECT_DOUBLE_EQ(result.x, 1.0);
    EXPECT_DOUBLE_EQ(result.y, 0.0);
    EXPECT_DOUBLE_EQ(result.z, 0.0);
}

TEST(Matrix4x4, Multiply) {
    Matrix4x4 a = Matrix4x4::identity();
    a.m[0][3] = 5.0;

    Matrix4x4 b = Matrix4x4::identity();
    b.m[1][3] = 7.0;

    Matrix4x4 c = a * b;
    Vec3 p{0.0, 0.0, 0.0};
    Vec3 result = c.transform(p);
    EXPECT_DOUBLE_EQ(result.x, 5.0);
    EXPECT_DOUBLE_EQ(result.y, 7.0);
    EXPECT_DOUBLE_EQ(result.z, 0.0);
}

TEST(Matrix4x4, Inverse) {
    Matrix4x4 t = Matrix4x4::identity();
    t.m[0][3] = 10.0;
    t.m[1][3] = 20.0;
    t.m[2][3] = 30.0;

    Matrix4x4 inv = t.inverse();
    Vec3 p{5.0, 5.0, 5.0};
    Vec3 transformed = t.transform(p);
    Vec3 back = inv.transform(transformed);

    EXPECT_NEAR(back.x, p.x, 1e-10);
    EXPECT_NEAR(back.y, p.y, 1e-10);
    EXPECT_NEAR(back.z, p.z, 1e-10);
}

TEST(Matrix4x4, InverseRotation) {
    // 90-degree rotation around Z axis
    Matrix4x4 rot = Matrix4x4::identity();
    rot.m[0][0] = 0.0;  rot.m[0][1] = -1.0;
    rot.m[1][0] = 1.0;  rot.m[1][1] = 0.0;

    Matrix4x4 inv = rot.inverse();
    Matrix4x4 product = rot * inv;

    EXPECT_NEAR(product.m[0][0], 1.0, 1e-10);
    EXPECT_NEAR(product.m[1][1], 1.0, 1e-10);
    EXPECT_NEAR(product.m[0][1], 0.0, 1e-10);
    EXPECT_NEAR(product.m[1][0], 0.0, 1e-10);
}

// --- BBox2D ---

TEST(BBox2D, Contains) {
    BBox2D box{{0.0, 0.0}, {10.0, 10.0}};
    EXPECT_TRUE(box.contains({5.0, 5.0}));
    EXPECT_TRUE(box.contains({0.0, 0.0}));
    EXPECT_FALSE(box.contains({-1.0, 5.0}));
    EXPECT_FALSE(box.contains({5.0, 11.0}));
}

TEST(BBox2D, Dimensions) {
    BBox2D box{{1.0, 2.0}, {4.0, 7.0}};
    EXPECT_DOUBLE_EQ(box.width(), 3.0);
    EXPECT_DOUBLE_EQ(box.height(), 5.0);
}

// --- BBox3D ---

TEST(BBox3D, Contains) {
    BBox3D box{{0.0, 0.0, 0.0}, {10.0, 10.0, 10.0}};
    EXPECT_TRUE(box.contains({5.0, 5.0, 5.0}));
    EXPECT_FALSE(box.contains({11.0, 5.0, 5.0}));
}

TEST(BBox3D, Size) {
    BBox3D box{{1.0, 2.0, 3.0}, {4.0, 6.0, 9.0}};
    EXPECT_DOUBLE_EQ(box.sizeX(), 3.0);
    EXPECT_DOUBLE_EQ(box.sizeY(), 4.0);
    EXPECT_DOUBLE_EQ(box.sizeZ(), 6.0);
}
