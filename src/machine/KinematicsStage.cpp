#include "KinematicsStage.h"
#include <core/tolerances.h>
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

KinematicsOutput KinematicsStage::execute(const ToolpathSet& orderedPaths,
                                           const TubeProfile& profile,
                                           const MachineConfig& machine,
                                           ISurfaceMapper& mapper) {
    KinematicsOutput output;
    bool hasPrevAngle = false;
    double prevUnwrappedA = 0.0;

    for (const auto& path : orderedPaths.paths) {
        auto mpath = convertPath(path, profile, machine, mapper);
        if (!mpath.points.empty()) {
            if (!hasPrevAngle) {
                prevUnwrappedA = mpath.points.front().A;
                hasPrevAngle = true;
            }
            unwrapAngles(mpath, &prevUnwrappedA);
        }
        scaleFeedrates(mpath, profile, machine);
        output.machinePaths.paths.push_back(mpath);
    }

    validateChuckZone(output.machinePaths, machine, output.warnings);
    output.success = true;
    return output;
}

MachineToolpath KinematicsStage::convertPath(const Toolpath& path,
                                              const TubeProfile& profile,
                                              const MachineConfig& machine,
                                              ISurfaceMapper& /*mapper*/) {
    MachineToolpath mpath;
    mpath.featureId = path.featureId;
    mpath.totalLength = path.totalLength;
    mpath.estimatedTime = path.estimatedTime;

    for (const auto& cl : path.points) {
        MachinePoint mp;
        mp.X = cl.x;
        mp.A = cl.a;
        mp.F = cl.feedrate;
        mp.P = cl.power;
        mp.type = cl.pointType;

        if (machine.type == MachineType::XYA || machine.type == MachineType::XYZA) {
            if (profile.isRound()) {
                mp.Y = profile.outerRadius + machine.defaultStandoff;
            } else {
                mp.Y = std::max(profile.width, profile.height) / 2.0 + machine.defaultStandoff;
            }
        }

        if (machine.type == MachineType::XYZA) {
            mp.Z = machine.defaultStandoff;
        }

        mpath.points.push_back(mp);
    }
    return mpath;
}

void KinematicsStage::unwrapAngles(MachineToolpath& path, double* ioPrevUnwrappedDeg) {
    if (path.points.empty()) return;
    double prev = ioPrevUnwrappedDeg ? *ioPrevUnwrappedDeg : path.points.front().A;
    for (size_t i = 0; i < path.points.size(); i++) {
        if (i == 0 && !ioPrevUnwrappedDeg) {
            prev = path.points[0].A;
            continue;
        }
        const double diff = std::remainder(path.points[i].A - prev, 360.0);
        path.points[i].A = prev + diff;
        prev = path.points[i].A;
    }
    if (ioPrevUnwrappedDeg) *ioPrevUnwrappedDeg = prev;
}

void KinematicsStage::scaleFeedrates(MachineToolpath& path,
                                      const TubeProfile& profile,
                                      const MachineConfig& machine) {
    double R = profile.isRound() ? profile.outerRadius :
               std::max(profile.width, profile.height) / 2.0;

    for (size_t i = 1; i < path.points.size(); i++) {
        if (path.points[i].type == CLPoint::Rapid) continue;
        if (path.points[i].F < tol::velocityEps) continue;

        double dx = path.points[i].X - path.points[i-1].X;
        double da = path.points[i].A - path.points[i-1].A;
        double ds = std::sqrt(dx*dx + std::pow(da * M_PI / 180.0 * R, 2));
        if (ds < tol::velocityEps) continue;

        double requiredVx = path.points[i].F * std::abs(dx) / ds;
        double requiredVa = path.points[i].F * std::abs(da) / ds;

        double scaleX = (machine.xAxis.maxVelocity > tol::velocityEps && requiredVx > machine.xAxis.maxVelocity) ?
            machine.xAxis.maxVelocity / requiredVx : 1.0;
        double scaleA = (machine.aAxis.maxVelocity > tol::velocityEps && requiredVa > machine.aAxis.maxVelocity) ?
            machine.aAxis.maxVelocity / requiredVa : 1.0;

        double scale = std::min(scaleX, scaleA);
        if (scale < 1.0) {
            path.points[i].F *= scale;
        }
    }
}

void KinematicsStage::validateChuckZone(const MachineToolpathSet& paths,
                                         const MachineConfig& machine,
                                         std::vector<std::string>& warnings) {
    double minX = machine.chuckGripLength;
    for (const auto& path : paths.paths) {
        for (const auto& pt : path.points) {
            if (pt.X < minX && pt.type != CLPoint::Rapid) {
                warnings.push_back("Cut point in chuck zone at X=" +
                    std::to_string(pt.X) + "mm (grip=" +
                    std::to_string(minX) + "mm)");
                return;
            }
        }
    }
}

} // namespace ltc
