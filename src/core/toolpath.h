#pragma once

#include "math_types.h"
#include <vector>
#include <string>

namespace ltc {

struct CLPoint {
    double x = 0.0;        // axial position on tube (mm)
    double a = 0.0;        // angular position on tube (degrees)
    double feedrate = 0.0; // mm/min (0 = rapid)
    double power = 0.0;    // laser power (W or %)

    enum PointType {
        Rapid,
        Pierce,
        Cut,
        LeadIn,
        LeadOut,
        Engrave,
        MicroJointStart,
        MicroJointEnd,
        CoolingPoint
    };
    PointType pointType = Rapid;
};

struct Toolpath {
    int                  featureId = -1;
    std::vector<CLPoint> points;

    double              totalLength = 0.0;
    double              estimatedTime = 0.0;
    bool                isCompensated = false;
    bool                hasLeadIn = false;
    bool                hasLeadOut = false;
};

struct ToolpathSet {
    std::vector<Toolpath> paths;

    double totalCutLength() const {
        double sum = 0.0;
        for (const auto& p : paths) sum += p.totalLength;
        return sum;
    }
    double estimatedTotalTime() const {
        double sum = 0.0;
        for (const auto& p : paths) sum += p.estimatedTime;
        return sum;
    }
};

// --- Machine axis coordinates (post-kinematics) ---

struct MachinePoint {
    double X = 0.0;    // feed axis (mm)
    double A = 0.0;    // rotation axis (degrees, continuous)
    double Y = 0.0;    // head height (mm, for rect tube)
    double Z = 0.0;    // standoff (mm)
    double F = 0.0;    // feedrate (mm/min), 0 = rapid
    double P = 0.0;    // power (W or %)
    CLPoint::PointType type = CLPoint::Rapid;
};

struct MachineToolpath {
    int                         featureId = -1;
    std::vector<MachinePoint>   points;
    double                      totalLength = 0.0;
    double                      estimatedTime = 0.0;
};

struct MachineToolpathSet {
    std::vector<MachineToolpath> paths;

    double totalTime() const {
        double sum = 0.0;
        for (const auto& p : paths) sum += p.estimatedTime;
        return sum;
    }
};

struct GCodeProgram {
    std::string     content;
    std::string     postName;
    int             lineCount = 0;
    double          estimatedTime = 0.0;

    bool isEmpty() const { return content.empty(); }
};

} // namespace ltc
