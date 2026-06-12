#pragma once

#include "types.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

struct TubeProfile {
    ProfileType type = ProfileType::Round;
    double      outerRadius = 0.0;      // R for round, 0 for rect
    double      width = 0.0;            // W for rect/square
    double      height = 0.0;           // H for rect (= W for square)
    double      cornerRadius = 0.0;     // r for rect corners
    double      wallThickness = 0.0;    // wall thickness (mm)
    double      length = 0.0;           // tube length (mm), max 6000

    double perimeter() const;
    bool isRound() const { return type == ProfileType::Round; }
    bool isRectangular() const {
        return type == ProfileType::Rectangular || type == ProfileType::Square;
    }
};

} // namespace ltc
