// core/math_types.cpp — Vec3, Matrix4x4 implementations
#include "math_types.h"
#include <cmath>

namespace ltc {

Matrix4x4 Matrix4x4::identity() {
    Matrix4x4 result{};
    result.m[0][0] = 1.0;
    result.m[1][1] = 1.0;
    result.m[2][2] = 1.0;
    result.m[3][3] = 1.0;
    return result;
}

Vec3 Matrix4x4::transform(const Vec3& p) const {
    return {
        m[0][0] * p.x + m[0][1] * p.y + m[0][2] * p.z + m[0][3],
        m[1][0] * p.x + m[1][1] * p.y + m[1][2] * p.z + m[1][3],
        m[2][0] * p.x + m[2][1] * p.y + m[2][2] * p.z + m[2][3]
    };
}

Vec3 Matrix4x4::transformDir(const Vec3& d) const {
    return {
        m[0][0] * d.x + m[0][1] * d.y + m[0][2] * d.z,
        m[1][0] * d.x + m[1][1] * d.y + m[1][2] * d.z,
        m[2][0] * d.x + m[2][1] * d.y + m[2][2] * d.z
    };
}

Matrix4x4 Matrix4x4::operator*(const Matrix4x4& o) const {
    Matrix4x4 result{};
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            for (int k = 0; k < 4; k++) {
                result.m[i][j] += m[i][k] * o.m[k][j];
            }
        }
    }
    return result;
}

Matrix4x4 Matrix4x4::inverse() const {
    // Gauss-Jordan elimination for 4x4
    double aug[4][8] = {};
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            aug[i][j] = m[i][j];
            aug[i][j + 4] = (i == j) ? 1.0 : 0.0;
        }
    }

    for (int col = 0; col < 4; col++) {
        // Find pivot
        int pivot = col;
        for (int row = col + 1; row < 4; row++) {
            if (std::abs(aug[row][col]) > std::abs(aug[pivot][col]))
                pivot = row;
        }
        if (pivot != col) {
            for (int j = 0; j < 8; j++)
                std::swap(aug[col][j], aug[pivot][j]);
        }

        double diag = aug[col][col];
        if (std::abs(diag) < 1e-15) {
            return identity();  // singular — return identity as fallback
        }

        for (int j = 0; j < 8; j++)
            aug[col][j] /= diag;

        for (int row = 0; row < 4; row++) {
            if (row == col) continue;
            double factor = aug[row][col];
            for (int j = 0; j < 8; j++)
                aug[row][j] -= factor * aug[col][j];
        }
    }

    Matrix4x4 result{};
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            result.m[i][j] = aug[i][j + 4];

    return result;
}

} // namespace ltc
