#pragma once

#include "types.h"
#include <optional>
#include <string>

namespace ltc {

struct KerfParams {
    double      width = 0.2;            // kerf width (mm). 0 = không bù kerf.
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

struct OrderingParams {
    bool    insideFirst = true;         // inner contours before outer
    bool    endCutLast = true;          // end cuts at end of sequence
    bool    optimizeTravel = true;      // enable NN + 2-opt
    bool    thermalAware = false;       // enable thermal penalty
    double  thermalMinDist = 8.0;       // mm — min distance between consecutive cuts
    double  thermalWeight = 50.0;       // β weight for thermal penalty
    double  travelWeight = 1.0;         // α weight for travel distance
    double  axialGroupThreshold = 50.0; // mm — bin size for axial grouping
    bool    clampZoneDefer = true;      // defer features in chuck clamp zone
    double  smallHoleThreshold = 20.0;  // mm — diameter below this = small hole
};

struct ProcessParams {
    KerfParams          kerf;
    LeadInOutParams     leadInOut;
    CuttingParams       cutting;
    CuttingParams       engrave;        // separate params for engrave
    OrderingParams      ordering;

    // Bên nào của contour là vật liệu phế. Điều khiển CẢ hướng bù kerf VÀ vị trí
    // mồi lead-in — hai thứ này buộc phải nhất quán, nên chỉ có đúng một field.
    // Auto = suy từ topology, xem resolveCutSide() trong core/cut_side.h.
    CutSide             cutSide = CutSide::Auto;

    // Legacy accessors (backward-compatible)
    bool optimizeTravel() const { return ordering.optimizeTravel; }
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
