#pragma once

#include <core/cut_feature.h>
#include <core/contour.h>
#include <core/types.h>

namespace ltc {

class DirectionAssigner {
public:
    ContourDirection desiredDirection(const CutFeature& feature) const;
    ContourDirection detectDirection(const Contour2D& contour) const;
    void ensureDirection(Contour2D& contour, ContourDirection desired);
};

} // namespace ltc
