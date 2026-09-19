#include "cut_side.h"

namespace ltc {

Vec2 wasteNormal(const Vec2& tangent, ContourDirection dir, CutSide side) {
    const Vec2 leftNormal{-tangent.y, tangent.x};

    // Với CW, leftNormal trỏ ra ngoài; với CCW nó trỏ vào trong.
    const bool leftIsOutward = (dir != ContourDirection::CCW);
    const bool wantOutward   = (side == CutSide::Outer);

    if (wantOutward == leftIsOutward) return leftNormal;
    return Vec2{-leftNormal.x, -leftNormal.y};
}

} // namespace ltc
