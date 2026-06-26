#include "CustomPostProcessor.h"
#include <sstream>
#include <iomanip>
#include <cmath>

namespace ltc {

PostProcessorConfig CustomPostProcessor::config() const {
    return {
        "Custom Tube Laser",
        ".nc",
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
    ss << "O1000 (TUBE-CUT-JOB)\n";
    ss << "G21 (metric)\n";
    ss << "G90 (absolute)\n";
    ss << "G94 (feed per minute)\n";
    ss << "; TUBE: " << (tube.isRound() ? "ROUND" : "RECT");
    ss << " R=" << std::fixed << std::setprecision(3) << tube.outerRadius;
    ss << " L=" << tube.length;
    ss << " WALL=" << tube.wallThickness << "\n";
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
    std::ostringstream ss;
    ss << "M10\n";
    ss << "G4 P" << static_cast<int>(pierceTime) << "\n";
    ss << "M3 S" << static_cast<int>(pos.P) << "\n";
    ss << "G4 P50\n";
    return ss.str();
}

std::string CustomPostProcessor::laserOn(double power) {
    std::ostringstream ss;
    ss << "M3 S" << static_cast<int>(power) << "\n";
    return ss.str();
}

std::string CustomPostProcessor::laserOff() {
    return "M5\nM11\n";
}

std::string CustomPostProcessor::footer() {
    return "M30\n%\n";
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
        ss << "; FEATURE: " << mpath.featureId << "\n";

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
                            // Reduce feed at corner
                            MachinePoint cornerPt = pt;
                            cornerPt.F = pt.F * 0.5;
                            ss << "; CORNER SLOW\n";
                            ss << linearMove(cornerPt);
                            break;
                        }
                    }
                }
                ss << linearMove(pt);
                break;

            case CLPoint::MicroJointStart:
                // Laser off, traverse gap
                if (laserIsOn) { ss << laserOff(); laserIsOn = false; }
                ss << "; MICRO-JOINT START\n";
                ss << linearMove(pt);
                break;

            case CLPoint::MicroJointEnd:
                // Laser back on after gap
                ss << "; MICRO-JOINT END\n";
                ss << laserOn(pt.P);
                laserIsOn = true;
                ss << linearMove(pt);
                break;

            case CLPoint::CoolingPoint:
                // Dwell for cooling
                if (laserIsOn) { ss << laserOff(); laserIsOn = false; }
                ss << "; COOLING POINT\n";
                ss << "G4 P500\n";  // 500ms dwell
                ss << laserOn(pt.P);
                laserIsOn = true;
                break;
            }
        }

        if (laserIsOn) { ss << laserOff(); laserIsOn = false; }
    }

    ss << footer();
    return Result<std::string, std::string>::ok(ss.str());
}

} // namespace ltc
