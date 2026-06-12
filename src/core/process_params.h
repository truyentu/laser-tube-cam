#pragma once

#include "types.h"
#include <optional>
#include <string>

namespace ltc {

struct KerfParams {
    double      width = 0.2;            // kerf width (mm)
    bool        autoDirection = true;
    OffsetSide  defaultSide = OffsetSide::Left;
};

struct LeadInOutParams {
    enum LeadType { Arc, Line, None };

    LeadType    leadInType = Arc;
    double      leadInRadius = 3.0;     // mm (for Arc)
    double      leadInAngle = 30.0;     // degrees (for Line)
    double      leadInLength = 3.0;     // mm (for Line)

    LeadType    leadOutType = None;
    double      overcut = 1.0;          // mm overlap
};

struct CuttingParams {
    double      feedrate = 3000.0;      // mm/min
    double      power = 1000.0;         // W
    double      pierceTime = 200.0;     // ms
    double      piercePower = 1200.0;   // W
    double      frequency = 0.0;        // Hz (0 = CW mode)
    double      dutyCycle = 100.0;      // %
};

struct ProcessParams {
    KerfParams          kerf;
    LeadInOutParams     leadInOut;
    CuttingParams       cutting;
    CuttingParams       engrave;        // separate params for engrave

    // Ordering
    bool                insideFirst = true;
    bool                optimizeTravel = true;
    bool                endCutLast = true;
    double              thermalMinDist = 0.0;   // mm, 0 = disable
};

struct FeatureOverride {
    std::optional<double>           feedrate;
    std::optional<double>           power;
    std::optional<LeadInOutParams>  leadIn;
    std::optional<int>              priority;
};

// --- Machine ---

struct AxisLimits {
    double maxVelocity = 0.0;   // mm/min or deg/min
    double maxAccel = 0.0;      // mm/s² or deg/s²
    double minPosition = 0.0;
    double maxPosition = 0.0;
};

struct MachineConfig {
    MachineType     type = MachineType::XYA;
    AxisLimits      xAxis;
    AxisLimits      aAxis;
    AxisLimits      yAxis;
    AxisLimits      zAxis;

    double          chuckGripLength = 80.0;     // mm
    double          tailstockOffset = 0.0;      // mm
    double          defaultStandoff = 1.0;      // mm
};

} // namespace ltc
