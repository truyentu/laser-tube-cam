#pragma once
#include <cmath>
#include <initializer_list>

namespace ltc {
struct ProcessLabelsConfig {
    bool hBeamCustom = false;
    double hBeamCoeffN = 2.0, hBeamExtraXMm = 6.0;
    double hotRolledUBoundaryMm = 10.0, hotRolledUWingMm = 5.0;
    double uBoundaryMm = 10.0, uWingMm = 5.0, angleBoundaryMm = 5.0;
    bool operator==(const ProcessLabelsConfig &) const = default;
    bool isValid() const {
        for(double v:{hBeamCoeffN,hBeamExtraXMm,hotRolledUBoundaryMm,hotRolledUWingMm,
                      uBoundaryMm,uWingMm,angleBoundaryMm})
            if(!std::isfinite(v) || v<0)return false;
        return true;
    }
};
}
