#pragma once

#include "types.h"
#include "cam_profile.h"
#include <cmath>
#include <string>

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
    double      webThickness = 0.0;
    double      tipRadius = 0.0;        // r2 toe radius for hot-rolled angle/channel
    double      flangeSlope = 0.0;      // fs slope for hot-rolled channel
    double      flangeLength = 0.0;     // b lip return length for C steel

    double perimeter() const;
    bool isRound() const { return type == ProfileType::Round; }
    bool isOpenProfile() const {
        return type==ProfileType::Angle || type==ProfileType::Channel || type==ProfileType::HBeam ||
               type==ProfileType::HotRolledAngle || type==ProfileType::HotRolledChannel ||
               type==ProfileType::FlatSteel || type==ProfileType::CSteel || type==ProfileType::TSteel;
    }
    bool isRectangular() const {
        return type == ProfileType::Rectangular || type == ProfileType::Square;
    }
};

// Conservative stock compatibility, independent of axial length/source labels.
// Empty means unsupported/invalid: callers must isolate that source.
std::string stockSectionKey(const TubeProfile &, bool differentiateThickness = true);
CamProfile camProfileFor(const TubeProfile &, double seamAngleDeg=0);

} // namespace ltc
