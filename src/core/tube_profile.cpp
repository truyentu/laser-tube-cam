#include "tube_profile.h"

namespace ltc {

double TubeProfile::perimeter() const {
    if (isRound()) {
        return 2.0 * M_PI * outerRadius;
    }

    // Rectangular/Square: 2*(W + H) - 8*r + 2*pi*r
    if (cornerRadius <= 0.0) {
        return 2.0 * (width + height);
    }
    return 2.0 * (width + height) - 8.0 * cornerRadius + 2.0 * M_PI * cornerRadius;
}

} // namespace ltc
