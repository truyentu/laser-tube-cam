#pragma once

#include <core/contour.h>
#include <core/tube_profile.h>

namespace ltc {

class StartPointSelector {
public:
    int selectStartPoint(const Contour2D& contour, const TubeProfile& profile);

private:
    double localCurvature(const Contour2D& contour, int idx) const;
    bool isOnFlatFace(double arcY, const TubeProfile& profile) const;
};

} // namespace ltc
