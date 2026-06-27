#include "CustomPostProcessor.h"
#include <sstream>
#include <iomanip>
#include <cmath>

namespace ltc {

PostProcessorConfig CustomPostProcessor::config() const {
    return {
        "LinuxCNC Fiber Laser",
        ".ngc",
        3,
        true,
        true,
        "\n"
    };
}

std::string CustomPostProcessor::formatCoord(const char* axis, double value) const {
    std::ostringstream ss;
    ss << axis << std::fixed << std::setprecision(decimals_) << value;
    return ss.str();
}

std::string CustomPostProcessor::header(const TubeProfile& tube) {
    std::ostringstream ss;
    ss << "%\n";
    ss << "O1000 (TUBE-LASER-JOB)\n";
    ss << "G21 (metric)\n";
    ss << "G90 (absolute)\n";
    ss << "G94 (feed per minute)\n";
    ss << "; TUBE: " << (tube.isRound() ? "ROUND" : "RECT");
    ss << " R=" << std::fixed << std::setprecision(3) << tube.outerRadius;
    ss << " L=" << tube.length;
    ss << " WALL=" << tube.wallThickness << "\n";
    ss << "\n";
    ss << "M64 P3 (laser enable - arm source)\n";
    ss << "M67 E0 Q0 (power to 0)\n";
    ss << "G0 X0 A0 (home position)\n";
    return ss.str();
}

std::string CustomPostProcessor::rapidMove(const MachinePoint& target) {
    std::ostringstream ss;
    ss << "G0 " << formatCoord("X", target.X) << " " << formatCoord("A", target.A);
    if (std::abs(target.Y) > 1e-6) ss << " " << formatCoord("Y", target.Y);
    ss << "\n";
    return ss.str();
}

std::string CustomPostProcessor::linearMove(const MachinePoint& target) {
    std::ostringstream ss;
    ss << "G1 " << formatCoord("X", target.X) << " " << formatCoord("A", target.A);
    if (std::abs(target.Y) > 1e-6) ss << " " << formatCoord("Y", target.Y);
    if (target.F > 0) ss << " F" << static_cast<int>(std::round(target.F));
    ss << "\n";
    return ss.str();
}

std::string CustomPostProcessor::pierceSequence(const MachinePoint& pos,
                                                  double pierceTime) {
    // Fiber laser pierce: power 100%, gas ON, modulation ON, dwell, reduce to cut power
    std::ostringstream ss;
    ss << "; PIERCE\n";
    ss << "M67 E0 Q100 (pierce power 100%)\n";
    ss << "M62 P1 (gas O2 ON - sync)\n";
    ss << "M62 P0 (laser modulation ON - sync)\n";
    ss << "G4 P" << std::fixed << std::setprecision(3) << (pierceTime / 1000.0)
       << " (pierce dwell)\n";
    // Reduce to cutting power
    int cutPower = static_cast<int>(std::round(pos.P / 10.0));  // P in W → scale to %
    if (cutPower <= 0) cutPower = 80;
    if (cutPower > 100) cutPower = 100;
    ss << "M67 E0 Q" << cutPower << " (cutting power)\n";
    return ss.str();
}

std::string CustomPostProcessor::laserOn(double power) {
    // Motion-synchronized: set power + gate ON
    std::ostringstream ss;
    int pct = static_cast<int>(std::round(power / 10.0));  // W → %
    if (pct <= 0) pct = 80;
    if (pct > 100) pct = 100;
    ss << "M67 E0 Q" << pct << " (laser power)\n";
    ss << "M62 P0 (modulation ON - sync)\n";
    return ss.str();
}

std::string CustomPostProcessor::laserOff() {
    std::ostringstream ss;
    ss << "M63 P0 (modulation OFF - sync)\n";
    ss << "M67 E0 Q0 (power to 0)\n";
    return ss.str();
}

std::string CustomPostProcessor::footer() {
    std::ostringstream ss;
    ss << "\n";
    ss << "; END\n";
    ss << "M63 P0 (modulation OFF)\n";
    ss << "M63 P1 (gas O2 OFF)\n";
    ss << "M63 P2 (gas Air OFF)\n";
    ss << "M67 E0 Q0 (power to 0)\n";
    ss << "M65 P3 (laser disable - disarm source)\n";
    ss << "G0 X0 A0 (return home)\n";
    ss << "M2\n";
    ss << "%\n";
    return ss.str();
}

Result<std::string, std::string> CustomPostProcessor::generate(
    const MachineToolpathSet& paths,
    const MachineConfig& /*machine*/,
    const TubeProfile& tube) {

    if (paths.paths.empty()) {
        return Result<std::string, std::string>::err("No toolpaths to post-process");
    }

    std::ostringstream ss;
    ss << header(tube);

    for (const auto& mpath : paths.paths) {
        ss << "\n; --- FEATURE " << mpath.featureId << " ---\n";

        bool laserIsOn = false;
        for (size_t i = 0; i < mpath.points.size(); i++) {
            const auto& pt = mpath.points[i];
            switch (pt.type) {
            case CLPoint::Rapid:
                if (laserIsOn) { ss << laserOff(); laserIsOn = false; }
                ss << rapidMove(pt);
                break;

            case CLPoint::Pierce:
                ss << rapidMove(pt);
                ss << pierceSequence(pt, 200);
                laserIsOn = true;
                break;

            case CLPoint::LeadIn:
            case CLPoint::Cut:
            case CLPoint::LeadOut:
            case CLPoint::Engrave:
                if (!laserIsOn) { ss << laserOn(pt.P); laserIsOn = true; }
                // Corner slow-down: detect angle change > 45 deg
                if (i > 0 && i < mpath.points.size() - 1 && pt.type == CLPoint::Cut) {
                    const auto& prev = mpath.points[i-1];
                    const auto& next = mpath.points[i+1];
                    double dx1 = pt.X - prev.X, da1 = pt.A - prev.A;
                    double dx2 = next.X - pt.X, da2 = next.A - pt.A;
                    double len1 = std::sqrt(dx1*dx1 + da1*da1);
                    double len2 = std::sqrt(dx2*dx2 + da2*da2);
                    if (len1 > 1e-6 && len2 > 1e-6) {
                        double dot = (dx1*dx2 + da1*da2) / (len1*len2);
                        if (dot < 0.707) { // angle > 45 deg
                            // Reduce power + feed at corner
                            int cornerPower = static_cast<int>(std::round(pt.P / 10.0 * 0.5));
                            if (cornerPower <= 0) cornerPower = 40;
                            ss << "; CORNER SLOW\n";
                            ss << "M67 E0 Q" << cornerPower << " (corner power)\n";
                            MachinePoint cornerPt = pt;
                            cornerPt.F = pt.F * 0.5;
                            ss << linearMove(cornerPt);
                            // Restore power
                            int cutPower = static_cast<int>(std::round(pt.P / 10.0));
                            if (cutPower <= 0) cutPower = 80;
                            ss << "M67 E0 Q" << cutPower << " (restore power)\n";
                            break;
                        }
                    }
                }
                ss << linearMove(pt);
                break;

            case CLPoint::MicroJointStart:
                // Gate OFF, traverse gap (no cutting)
                if (laserIsOn) {
                    ss << "; MICRO-JOINT START\n";
                    ss << "M63 P0 (modulation OFF - gap)\n";
                    laserIsOn = false;
                }
                ss << linearMove(pt);
                break;

            case CLPoint::MicroJointEnd:
                // Gate ON, resume cutting
                ss << "; MICRO-JOINT END\n";
                ss << "M62 P0 (modulation ON - resume)\n";
                laserIsOn = true;
                ss << linearMove(pt);
                break;

            case CLPoint::CoolingPoint:
                // Gate OFF, dwell for cooling, gate ON
                if (laserIsOn) {
                    ss << "; COOLING POINT\n";
                    ss << "M63 P0 (modulation OFF - cool)\n";
                    ss << "G4 P0.5 (cooling dwell 500ms)\n";
                    ss << "M62 P0 (modulation ON - resume)\n";
                }
                break;
            }
        }

        if (laserIsOn) {
            ss << laserOff();
            ss << "M63 P1 (gas OFF after feature)\n";
            laserIsOn = false;
        }
    }

    ss << footer();
    return Result<std::string, std::string>::ok(ss.str());
}

} // namespace ltc
