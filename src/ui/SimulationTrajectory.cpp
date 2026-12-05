#include "SimulationTrajectory.h"
#include "DocumentController.h"
#include <core/cam_surface.h>
#include <core/result_scene.h>
#include <core/tolerances.h>
#include <ordering/ResultOrderOptimizer.h>
#include <pipeline/SourceGeometry.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <numbers>

namespace ltc {
namespace {

Vec3 normalizeTransverse(Vec3 n) {
    n.x = 0.0;
    const double len = std::hypot(n.y, n.z);
    if (!std::isfinite(len) || len <= 1e-12) return {0.0, 1.0, 0.0};
    return {0.0, n.y / len, n.z / len};
}

Vec3 rotateXDeg(const Vec3 &v, double deg) {
    const double rad = deg * std::numbers::pi / 180.0;
    const double c = std::cos(rad), s = std::sin(rad);
    return {v.x, v.y * c - v.z * s, v.y * s + v.z * c};
}

double rawChuckDegForNormal(const Vec3 &n) {
    // R_x(theta) * (0, ny, nz) = (0, 1, 0) => theta = atan2(-nz, ny)
    return std::atan2(-n.z, n.y) * 180.0 / std::numbers::pi;
}

double unwrapAngleDeg(double prevUnwrapped, double targetRawDeg) {
    const double diff = std::remainder(targetRawDeg - prevUnwrapped, 360.0);
    return prevUnwrapped + diff;
}

std::vector<double> buildHeadProbeHeightsMm(const CuttingHeadPreset &preset) {
    std::vector<double> tierProbes;
    double cumH = 0.0;
    for (std::size_t rev = 0; rev < preset.tiers.size(); ++rev) {
        const auto &tier = preset.tiers[preset.tiers.size() - 1 - rev];
        const double h = std::max(1e-6, tier.heightMm);
        const double lo = cumH + std::min(0.25, 0.2 * h);
        const double mid = cumH + 0.5 * h;
        const double hi = cumH + h - std::min(0.25, 0.2 * h);
        for (double cand : {cumH, lo, mid, hi, cumH + h}) {
            if (cand >= 2.0) tierProbes.push_back(cand);
        }
        cumH += h;
    }
    std::sort(tierProbes.begin(), tierProbes.end());
    std::vector<double> dedup;
    dedup.reserve(tierProbes.size() + 16);
    for (double u : tierProbes) {
        if (dedup.empty() || u - dedup.back() > 1e-4) {
            dedup.push_back(u);
        }
    }
    for (double gridU : {4.0, 8.0, 14.0, 20.0, 28.0, 36.0, 45.0, 56.0, 68.0, 82.0, 96.0, 112.0, 128.0, 145.0}) {
        const bool nearExisting = std::any_of(dedup.begin(), dedup.end(),
                                              [gridU](double ex) { return std::abs(ex - gridU) <= 0.35; });
        if (!nearExisting) dedup.push_back(gridU);
    }
    std::sort(dedup.begin(), dedup.end());
    return dedup;
}

struct Seg2D {
    double y0, z0, y1, z1;
    const char *label = "wall";
};

double pointToSegDist2D(double py, double pz, const Seg2D &s, double *closestY = nullptr, double *closestZ = nullptr) {
    const double dy = s.y1 - s.y0;
    const double dz = s.z1 - s.z0;
    const double l2 = dy * dy + dz * dz;
    double t = 0.0;
    if (l2 > 1e-18) {
        t = std::clamp(((py - s.y0) * dy + (pz - s.z0) * dz) / l2, 0.0, 1.0);
    }
    const double qy = s.y0 + t * dy;
    const double qz = s.z0 + t * dz;
    if (closestY) *closestY = qy;
    if (closestZ) *closestZ = qz;
    return std::hypot(py - qy, pz - qz);
}

std::vector<Seg2D> buildSectionObstacleSegments2D(const CamProfile &p) {
    std::vector<Seg2D> segs;
    const double h = p.heightMm * 0.5;
    const double w = p.widthMm * 0.5;
    const double t = std::max(0.5, p.wallMm);
    const double tw = std::max(0.5, p.webThicknessMm > 0.0 ? p.webThicknessMm : p.wallMm);

    switch (p.kind) {
    case CamProfileKind::HBeam:
        // Top flange box: y in [h - t, h], z in [-w, w]
        segs.push_back({h, -w, h, w, "top flange"});
        segs.push_back({h - t, -w, h - t, w, "top flange inner"});
        segs.push_back({h - t, -w, h, -w, "top flange tip"});
        segs.push_back({h - t, w, h, w, "top flange tip"});
        // Bottom flange box: y in [-h, -h + t], z in [-w, w]
        segs.push_back({-h, -w, -h, w, "bottom flange"});
        segs.push_back({-h + t, -w, -h + t, w, "bottom flange inner"});
        segs.push_back({-h, -w, -h + t, -w, "bottom flange tip"});
        segs.push_back({-h, w, -h + t, w, "bottom flange tip"});
        // Web: y in [-h + t, h - t], z in [-tw/2, tw/2]
        segs.push_back({-h + t, tw * 0.5, h - t, tw * 0.5, "web"});
        segs.push_back({-h + t, -tw * 0.5, h - t, -tw * 0.5, "web"});
        break;
    case CamProfileKind::Channel:
    case CamProfileKind::HotRolledChannel:
    case CamProfileKind::CSteel:
        // Top web y = h, left flange z = -w, right flange z = +w (opening toward -Y)
        segs.push_back({h, -w, h, w, "channel web"});
        segs.push_back({h - tw, -w + t, h - tw, w - t, "channel inner web"});
        segs.push_back({-h, -w, h, -w, "left flange"});
        segs.push_back({-h, -w + t, h - tw, -w + t, "left flange inner"});
        segs.push_back({-h, w, h, w, "right flange"});
        segs.push_back({-h, w - t, h - tw, w - t, "right flange inner"});
        if (p.kind == CamProfileKind::CSteel && p.flangeLengthMm > 0.0) {
            const double lip = std::min(w - t, p.flangeLengthMm);
            segs.push_back({-h, -w, -h, -w + lip, "left C-lip"});
            segs.push_back({-h, w - lip, -h, w, "right C-lip"});
        }
        break;
    case CamProfileKind::Angle:
    case CamProfileKind::HotRolledAngle:
        // L-legs along z = -w (y in [-h, h]) and y = -h (z in [-w, w])
        segs.push_back({-h, -w, h, -w, "vertical leg"});
        segs.push_back({-h + t, -w + t, h, -w + t, "vertical leg inner"});
        segs.push_back({-h, -w, -h, w, "horizontal leg"});
        segs.push_back({-h + t, -w + t, -h + t, w, "horizontal leg inner"});
        break;
    case CamProfileKind::TSteel:
        segs.push_back({h, -w, h, w, "T-flange"});
        segs.push_back({h - t, -w, h - t, w, "T-flange underside"});
        segs.push_back({-h, -tw * 0.5, h - t, -tw * 0.5, "T-stem"});
        segs.push_back({-h, tw * 0.5, h - t, tw * 0.5, "T-stem"});
        break;
    case CamProfileKind::Square:
    case CamProfileKind::Rectangle:
    case CamProfileKind::FlatSteel:
        segs.push_back({h, -w, h, w, "top wall"});
        segs.push_back({-h, -w, -h, w, "bottom wall"});
        segs.push_back({-h, -w, h, -w, "left wall"});
        segs.push_back({-h, w, h, w, "right wall"});
        break;
    default:
        break;
    }
    return segs;
}

double interpolateContourVectorDeg(const ContourVectorProfile &prof, double aDeg) {
    if (prof.nodes.empty()) return aDeg;
    std::vector<ContourVectorNode> sorted = prof.nodes;
    std::sort(sorted.begin(), sorted.end(), [](const auto &a, const auto &b) { return a.sRatio < b.sRatio; });
    if (sorted.size() == 1) return sorted.front().angleDeg;
    double ratio = std::fmod(aDeg / 360.0, 1.0);
    if (ratio < 0.0) ratio += 1.0;
    for (std::size_t i = 0; i + 1 < sorted.size(); ++i) {
        if (ratio >= sorted[i].sRatio - 1e-9 && ratio <= sorted[i + 1].sRatio + 1e-9) {
            const double span = std::max(1e-9, sorted[i + 1].sRatio - sorted[i].sRatio);
            const double u = std::clamp((ratio - sorted[i].sRatio) / span, 0.0, 1.0);
            const double diff = std::remainder(sorted[i + 1].angleDeg - sorted[i].angleDeg, 360.0);
            return sorted[i].angleDeg + u * diff;
        }
    }
    const auto &last = sorted.back();
    const auto &first = sorted.front();
    const double span = std::max(1e-9, (1.0 - last.sRatio) + first.sRatio);
    const double u = (ratio >= last.sRatio) ? (ratio - last.sRatio) / span : (1.0 - last.sRatio + ratio) / span;
    const double diff = std::remainder(first.angleDeg - last.angleDeg, 360.0);
    return last.angleDeg + std::clamp(u, 0.0, 1.0) * diff;
}

Vec3 estimateOutwardNormalAt(const CamProfile &profile, const Vec3 &localPt) {
    if (profile.kind == CamProfileKind::Circle) {
        return normalizeTransverse({0.0, localPt.y, localPt.z});
    }
    if (profile.kind == CamProfileKind::Ellipse) {
        const double b = std::max(0.5, profile.heightMm * 0.5);
        const double a = std::max(0.5, profile.widthMm * 0.5);
        return normalizeTransverse({0.0, localPt.y / (b * b), localPt.z / (a * a)});
    }
    if (profile.kind == CamProfileKind::FlatSteel) {
        return {0.0, 1.0, 0.0};
    }
    if (profile.kind == CamProfileKind::HBeam) {
        const double hInner = std::max(1.0, profile.heightMm * 0.5 - profile.wallMm);
        const double twHalf = std::max(0.5, effectiveWebThicknessMm(profile) * 0.5);
        const double rFillet = camOpenWebFilletRadiusMm(profile);
        if (std::abs(localPt.y) <= hInner + 0.25 && std::abs(localPt.z) <= twHalf + rFillet + 1.5) {
            return {0.0, 0.0, localPt.z >= 0.0 ? 1.0 : -1.0};
        }
        return {0.0, localPt.y >= 0.0 ? 1.0 : -1.0, 0.0};
    }
    if (profile.kind == CamProfileKind::TSteel) {
        const double hHalf = profile.heightMm * 0.5;
        const double tFlange = std::max(0.5, profile.wallMm);
        if (localPt.y >= hHalf - 0.5 * tFlange) {
            return {0.0, 1.0, 0.0};
        }
        return {0.0, 0.0, localPt.z >= -1e-6 ? 1.0 : -1.0};
    }
    if (camIsChannelLike(profile.kind)) {
        const double hHalf = profile.heightMm * 0.5;
        const double wHalf = profile.widthMm * 0.5;
        const double tw = std::max(0.5, profile.webThicknessMm > 0.0 ? profile.webThicknessMm : profile.wallMm);
        if (localPt.y >= hHalf - tw - 0.5 && std::abs(localPt.z) <= wHalf - 0.5) {
            return {0.0, 1.0, 0.0};
        }
        return {0.0, 0.0, localPt.z >= 0.0 ? 1.0 : -1.0};
    }
    if (camIsAngleLike(profile.kind)) {
        const double hHalf = profile.heightMm * 0.5;
        const double wHalf = profile.widthMm * 0.5;
        const double tLeg = std::max(0.5, profile.wallMm);
        if (localPt.z <= -wHalf + tLeg + 0.8 && localPt.y > -hHalf + tLeg + 0.5) {
            return {0.0, 0.0, -1.0};
        }
        return {0.0, -1.0, 0.0};
    }
    const double h = std::max(1.0, profile.heightMm * 0.5);
    const double w = std::max(1.0, profile.widthMm * 0.5);
    const double r = (profile.kind == CamProfileKind::Stadium)
                         ? h
                         : std::clamp(profile.cornerRadiusMm, 0.0, std::min(h, w));
    if (r > 1e-4) {
        const double hy = std::max(0.0, h - r);
        const double hz = std::max(0.0, w - r);
        const double cy = std::clamp(localPt.y, -hy, hy);
        const double cz = std::clamp(localPt.z, -hz, hz);
        const double dy = localPt.y - cy;
        const double dz = localPt.z - cz;
        if (std::hypot(dy, dz) > 1e-4 && (std::abs(localPt.y) > hy + 1e-4 && (hz <= 1e-4 || std::abs(localPt.z) > hz + 1e-4))) {
            return normalizeTransverse({0.0, dy, dz});
        }
        if (profile.kind == CamProfileKind::Stadium && std::abs(localPt.z) > hz + 1e-4 && std::hypot(dy, dz) > 1e-4) {
            return normalizeTransverse({0.0, dy, dz});
        }
    }
    const double ny = localPt.y / h;
    const double nz = localPt.z / w;
    if (std::abs(ny) >= std::abs(nz)) {
        return {0.0, ny >= 0.0 ? 1.0 : -1.0, 0.0};
    }
    return {0.0, 0.0, nz >= 0.0 ? 1.0 : -1.0};
}

Vec3 evaluateContourVectorNormal(const CamProfile &profile,
                                 const ContourVectorProfile &prof,
                                 const Vec3 &localPt,
                                 double nodeADeg,
                                 const Vec3 &fallbackNormal) {
    if (camIsOpenProfile(profile)) {
        return evaluateOpenProfileVectorNormal(profile, prof, localPt, fallbackNormal);
    }
    const double deg = interpolateContourVectorDeg(prof, nodeADeg);
    const double rad = deg * std::numbers::pi / 180.0;
    return normalizeTransverse({0.0, std::cos(rad), std::sin(rad)});
}

double pointToPolylineDist(const Vec3 &p, const std::vector<Vec3> &poly) {
    if (poly.empty()) return std::numeric_limits<double>::infinity();
    if (poly.size() == 1) return (p - poly.front()).length();
    double bestSq = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i + 1 < poly.size(); ++i) {
        const Vec3 ab = poly[i + 1] - poly[i];
        const double l2 = ab.dot(ab);
        const double t = l2 > 1e-18 ? std::clamp((p - poly[i]).dot(ab) / l2, 0.0, 1.0) : 0.0;
        const Vec3 q = poly[i] + ab * t;
        bestSq = std::min(bestSq, (p - q).dot(p - q));
    }
    return std::sqrt(bestSq);
}

SimMotionRole toSimRole(CamPathRole r) {
    switch (r) {
    case CamPathRole::Cut: return SimMotionRole::Cut;
    case CamPathRole::Engrave: return SimMotionRole::Mark;
    case CamPathRole::LeadIn:
    case CamPathRole::LeadOut: return SimMotionRole::Lead;
    case CamPathRole::MicrojointGap: return SimMotionRole::MicrojointGap;
    }
    return SimMotionRole::Cut;
}

void appendSample(SimTrajectory4Axis &traj,
                  const CamProfile &profile,
                  const Vec3 &surfPos,
                  const Vec3 &rawNormal,
                  double liftMm,
                  SimMotionRole role,
                  int contourIndex,
                  const std::string &contourKey) {
    const Vec3 n = normalizeTransverse(rawNormal);
    const double rawTheta = rawChuckDegForNormal(n);
    const double prevTheta = traj.samples.empty() ? rawTheta : traj.samples.back().chuckRotationDeg;
    const double theta = traj.samples.empty() ? rawTheta : unwrapAngleDeg(prevTheta, rawTheta);
    const Vec3 localTip = surfPos + n * (traj.followHeightMm + liftMm);
    const Vec3 rotatedSurf = rotateXDeg(surfPos, theta);
    const Vec3 worldTip{rotatedSurf.x, rotatedSurf.y + traj.followHeightMm + liftMm, rotatedSurf.z};

    double stepDist = 0.0;
    if (!traj.samples.empty()) {
        const auto &prev = traj.samples.back();
        const double linearStep = (surfPos - prev.surfacePos).length();
        const double dThetaDeg = std::abs(theta - prev.chuckRotationDeg);
        // Give rotary chuck rotation true angular timeline weight (~1.15 mm/deg) independent of
        // linear rapid discount so 90°/180° H-beam flips animate smoothly across ~25-50 frames at 60 FPS.
        const double rotEquivStep = dThetaDeg * 1.15;
        const double linearWeight = (role == SimMotionRole::Travel || role == SimMotionRole::MicrojointGap) ? 0.55 : 1.0;
        stepDist = std::max(linearStep * linearWeight, rotEquivStep);
    }

    SimSample4Axis s;
    s.distMm = (traj.samples.empty() ? 0.0 : traj.samples.back().distMm) + stepDist;
    s.surfacePos = surfPos;
    s.localPos = localTip;
    s.localNormal = n;
    s.chuckRotationDeg = theta;
    s.worldHeadTip = worldTip;
    s.liftMm = liftMm;
    s.role = role;
    s.contourIndex = contourIndex;
    s.contourKey = contourKey;
    if (std::abs(theta) > 360.0 + 1e-6) {
        s.exceedsRotaryLimit = true;
        ++traj.rotaryLimitSampleCount;
    }
    if (traj.detectInterference && role != SimMotionRole::Travel) {
        std::string reason;
        if (checkCuttingHeadSectionCollision(profile, traj.headPreset, surfPos, n, traj.followHeightMm, liftMm, traj.allowanceMm, &reason)) {
            s.headCollision = true;
            s.collisionDetail = reason;
            ++traj.collisionSampleCount;
            if (traj.firstCollisionSummary.empty()) {
                traj.firstCollisionSummary = contourKey + ": " + reason;
            }
        }
    }
    traj.samples.push_back(std::move(s));
}

void appendTravelTransition(SimTrajectory4Axis &traj,
                            const CamProfile &profile,
                            const Vec3 &targetSurf,
                            const Vec3 &targetNormal,
                            int nextContourIndex,
                            const std::string &nextContourKey,
                            SimMotionRole linkRole = SimMotionRole::Travel) {
    if (traj.samples.empty()) return;
    const Vec3 startSurf = traj.samples.back().surfacePos;
    const Vec3 startNorm = traj.samples.back().localNormal;
    const double startTheta = traj.samples.back().chuckRotationDeg;
    const Vec3 endNorm = normalizeTransverse(targetNormal);
    const double endTheta = unwrapAngleDeg(startTheta, rawChuckDegForNormal(endNorm));

    const double chord = (targetSurf - startSurf).length();
    const double dTheta = std::abs(endTheta - startTheta);
    if (chord <= 0.15 && dTheta <= 1.5) return;

    const double peakLift = (linkRole == SimMotionRole::MicrojointGap || chord <= 4.0) ? 3.0 : 18.0;
    const int kSteps = std::clamp(
        static_cast<int>(std::ceil(std::max(dTheta / 6.0, chord / 15.0))),
        12, 32);
    SimPolylineChain linkChain;
    linkChain.role = linkRole;
    linkChain.contourIndex = nextContourIndex;
    linkChain.contourKey = nextContourKey;
    linkChain.points.reserve(static_cast<std::size_t>(kSteps) + 1);

    for (int i = 0; i <= kSteps; ++i) {
        const double t = static_cast<double>(i) / kSteps;
        // Smooth S-curve ease-in/ease-out for heavy chuck rotation & linear travel transition
        const double tSmooth = t * t * (3.0 - 2.0 * t);
        const double lift = peakLift * std::sin(std::numbers::pi * t);
        const double theta = startTheta + (endTheta - startTheta) * tSmooth;
        // Reconstruct transverse normal from interpolated chuck angle so head sweeps around exterior cleanly!
        const double rad = -theta * std::numbers::pi / 180.0;
        const Vec3 interpNorm{0.0, std::cos(rad), std::sin(rad)};
        const Vec3 interpSurf = startSurf + (targetSurf - startSurf) * tSmooth;
        linkChain.points.push_back(interpSurf + interpNorm * (traj.followHeightMm + lift));
        if (i > 0) {
            appendSample(traj, profile, interpSurf, interpNorm, lift, linkRole, nextContourIndex, nextContourKey);
        }
    }
    if (linkChain.points.size() >= 2) {
        traj.travelLinks.push_back(std::move(linkChain));
    }
}

bool isKerfMotionRole(SimMotionRole r) {
    return r == SimMotionRole::Cut || r == SimMotionRole::Mark || r == SimMotionRole::Lead;
}

void finalizeTrajectoryPercentages(SimTrajectory4Axis &traj) {
    if (traj.samples.empty()) {
        traj.valid = false;
        return;
    }
    traj.totalWeightedDistMm = traj.samples.back().distMm;
    if (traj.totalWeightedDistMm <= 1e-9) {
        const double denom = std::max<std::size_t>(1, traj.samples.size() - 1);
        for (std::size_t i = 0; i < traj.samples.size(); ++i) {
            traj.samples[i].pct = 100.0 * static_cast<double>(i) / static_cast<double>(denom);
        }
    } else {
        for (auto &s : traj.samples) {
            s.pct = std::clamp(100.0 * (s.distMm / traj.totalWeightedDistMm), 0.0, 100.0);
        }
        traj.samples.front().pct = 0.0;
        traj.samples.back().pct = 100.0;
    }

    // Precompute flat kerf segments & O(1) prefix counts for live zero-copy 2-VBO simulation rendering
    const std::size_t n = traj.samples.size();
    traj.precomputedKerfSegments.clear();
    traj.precomputedKerfSegments.reserve(n);
    traj.samplePrefixSegCount.assign(n, 0);
    traj.sampleCompletedContourSegCount.assign(n, 0);
    traj.samplePrefixChainCount.assign(n, 0);
    traj.sampleLastKerfPos.assign(n, Vec3{0.0, 0.0, 0.0});
    traj.sampleActiveKerfContour.assign(n, -1);
    traj.sampleActiveChainHasEdge.assign(n, 0);

    bool hasActivePoint = false;
    bool activeChainCounted = false;
    Vec3 activeBack{0.0, 0.0, 0.0};
    int activeContourIdx = -1;
    int chainCount = 0;
    std::size_t completedContourSegBase = 0;

    for (std::size_t i = 0; i < n; ++i) {
        const auto &smp = traj.samples[i];
        if (!isKerfMotionRole(smp.role)) {
            hasActivePoint = false;
            activeChainCounted = false;
            activeContourIdx = -1;
            completedContourSegBase = traj.precomputedKerfSegments.size();
        } else {
            if (hasActivePoint && smp.contourIndex != activeContourIdx) {
                hasActivePoint = false;
                activeChainCounted = false;
                completedContourSegBase = traj.precomputedKerfSegments.size();
            }
            activeContourIdx = smp.contourIndex;
            if (!hasActivePoint) {
                activeBack = smp.surfacePos;
                hasActivePoint = true;
                activeChainCounted = false;
            } else if ((smp.surfacePos - activeBack).length() > 1e-4) {
                traj.precomputedKerfSegments.push_back({activeBack, smp.surfacePos});
                activeBack = smp.surfacePos;
                if (!activeChainCounted) {
                    ++chainCount;
                    activeChainCounted = true;
                }
            }
        }
        traj.samplePrefixSegCount[i] = traj.precomputedKerfSegments.size();
        traj.sampleCompletedContourSegCount[i] = completedContourSegBase;
        traj.samplePrefixChainCount[i] = chainCount;
        traj.sampleLastKerfPos[i] = hasActivePoint ? activeBack : smp.surfacePos;
        traj.sampleActiveKerfContour[i] = hasActivePoint ? activeContourIdx : -1;
        traj.sampleActiveChainHasEdge[i] = activeChainCounted ? 1 : 0;
    }

    traj.valid = true;
}

} // namespace

bool checkCuttingHeadSectionCollision(const CamProfile &profile,
                                      const CuttingHeadPreset &headPreset,
                                      const Vec3 &surfacePos,
                                      const Vec3 &localNormal,
                                      double followHeightMm,
                                      double liftMm,
                                      double allowanceMm,
                                      std::string *detail) {
    return checkCuttingHeadObstacleCollision(profile, headPreset, surfacePos, localNormal,
                                             followHeightMm, liftMm, allowanceMm, detail);
}

bool checkCuttingHeadSectionCollision(const CamProfile &profile,
                                      const Vec3 &surfacePos,
                                      const Vec3 &localNormal,
                                      double followHeightMm,
                                      double liftMm,
                                      double allowanceMm,
                                      std::string *detail) {
    return checkCuttingHeadSectionCollision(profile, builtinCuttingHeadPresets().front(),
                                            surfacePos, localNormal, followHeightMm, liftMm, allowanceMm, detail);
}

SimTrajectory4Axis buildPartSimTrajectory(const DocumentController &controller,
                                          const std::vector<ContourRef> &selectedSubset) {
    SimTrajectory4Axis traj;
    traj.resultContext = false;
    const auto ws = controller.layerWorkspace();
    if (ws.partId.empty()) return traj;
    traj.contextId = ws.partId;

    const auto srcIt = std::find_if(controller.doc().library.begin(), controller.doc().library.end(),
                                    [&](const auto &p) { return p.id == ws.partId; });
    if (srcIt == controller.doc().library.end()) return traj;

    traj.headPreset = controller.activeCuttingHeadPreset();
    traj.headModel = traj.headPreset.name;
    traj.detectInterference = controller.systemConfig().simulateHeadInterference;

    const auto &geom = (ws.partId == controller.layerWorkspace().partId && controller.doc().importedGeom.hasGeometry())
                           ? controller.doc().importedGeom
                           : srcIt->geometry;
    if (geom.contourVectors) {
        traj.followHeightMm = std::max(0.2, geom.contourVectors->followHeightMm);
        traj.allowanceMm = std::max(0.0, geom.contourVectors->allowanceMm);
    }

    std::shared_ptr<const CamPathScene> scenePtr = controller.camPathPresentation().scene;
    CamProfile camProf = geom.camProfile.value_or(camProfileFor(srcIt->profile, srcIt->seamAngle));
    if (!scenePtr) {
        try {
            const auto req = controller.snapshotCam(ws.partId);
            camProf = req.part.profile;
            const auto gen = generateCam(req);
            if (gen.isOk() && gen.value().cache && gen.value().cache->raw && gen.value().cache->crafted) {
                auto built = buildCamPathScene(req.part, req.layers, *gen.value().cache->raw, *gen.value().cache->crafted, 500000, &controller.doc().processLabels);
                if (built.isOk()) {
                    scenePtr = std::make_shared<const CamPathScene>(built.takeValue());
                }
            }
        } catch (...) {
        }
    }

    const auto partBindIt = std::find_if(controller.layerProject().parts.begin(),
                                         controller.layerProject().parts.end(),
                                         [&](const auto &lp) { return lp.id == ws.partId; });
    std::map<std::string, std::size_t> safeRankByLocalId;
    std::vector<int> safeFeatureIds;
    if (partBindIt != controller.layerProject().parts.end()) {
        LibraryPart effectiveSource = *srcIt;
        if (ws.partId == controller.layerWorkspace().partId && !controller.doc().features.features.empty()) {
            effectiveSource.features = controller.doc().features;
        }
        safeFeatureIds = sortPartFeaturesPhysicallySafe(
            effectiveSource, *partBindIt, &controller.layerProject().layers);
        for (std::size_t i = 0; i < safeFeatureIds.size(); ++i) {
            safeRankByLocalId.emplace(std::to_string(safeFeatureIds[i]), i);
        }
    }

    std::set<ContourRef> filterSet(selectedSubset.begin(), selectedSubset.end());
    if (scenePtr) {
        std::vector<ContourRef> contourOrder;
        for (const auto &seg : scenePtr->segments) {
            if (seg.rawReference) continue;
            if (!filterSet.empty() && !filterSet.contains(seg.contour)) continue;
            if (std::find(contourOrder.begin(), contourOrder.end(), seg.contour) == contourOrder.end()) {
                contourOrder.push_back(seg.contour);
            }
        }
        if (!safeRankByLocalId.empty()) {
            std::stable_sort(contourOrder.begin(), contourOrder.end(), [&](const ContourRef &a, const ContourRef &b) {
                const auto ia = safeRankByLocalId.find(a.localId);
                const auto ib = safeRankByLocalId.find(b.localId);
                const std::size_t ra = ia != safeRankByLocalId.end() ? ia->second : std::numeric_limits<std::size_t>::max();
                const std::size_t rb = ib != safeRankByLocalId.end() ? ib->second : std::numeric_limits<std::size_t>::max();
                return ra < rb;
            });
        }
        traj.totalContours = static_cast<int>(contourOrder.size());
        for (std::size_t cIdx = 0; cIdx < contourOrder.size(); ++cIdx) {
            const auto &cref = contourOrder[cIdx];
            const std::string cKey = cref.localId;
            bool firstSegOfContour = true;
            for (const auto &seg : scenePtr->segments) {
                if (seg.rawReference || seg.contour != cref || seg.nodes.empty()) continue;
                const SimMotionRole role = toSimRole(seg.role);
                const auto nodeNormalAt = [&](std::size_t k) -> Vec3 {
                    if (seg.displayNormalOverride) return normalizeTransverse(*seg.displayNormalOverride);
                    if (k < seg.perNodeDisplayNormals.size()) return normalizeTransverse(seg.perNodeDisplayNormals[k]);
                    if (geom.contourVectors && (role == SimMotionRole::Cut || role == SimMotionRole::Mark)) {
                        return evaluateContourVectorNormal(camProf, *geom.contourVectors,
                                                           seg.nodes[k].position, seg.nodes[k].aDeg, seg.nodes[k].normal);
                    }
                    return normalizeTransverse(seg.nodes[k].normal);
                };

                const Vec3 firstPos = seg.nodes.front().position;
                const Vec3 firstNorm = nodeNormalAt(0);
                if (!traj.samples.empty()) {
                    if (role == SimMotionRole::MicrojointGap) {
                        const Vec3 endPos = seg.nodes.back().position;
                        const Vec3 endNorm = nodeNormalAt(seg.nodes.size() - 1);
                        appendTravelTransition(traj, camProf, endPos, endNorm, static_cast<int>(cIdx), cKey, SimMotionRole::MicrojointGap);
                        firstSegOfContour = false;
                        continue;
                    }
                    if (firstSegOfContour || (firstPos - traj.samples.back().surfacePos).length() > 0.25) {
                        appendTravelTransition(traj, camProf, firstPos, firstNorm, static_cast<int>(cIdx), cKey, SimMotionRole::Travel);
                    }
                }
                firstSegOfContour = false;
                for (std::size_t k = 0; k < seg.nodes.size(); ++k) {
                    const Vec3 pos = seg.nodes[k].position;
                    const Vec3 norm = nodeNormalAt(k);
                    if (!traj.samples.empty() && k == 0 && (pos - traj.samples.back().surfacePos).length() <= 1e-5) {
                        // Still record exact Cut/Mark start state
                    }
                    appendSample(traj, camProf, pos, norm, 0.0, role, static_cast<int>(cIdx), cKey);
                }
            }
        }
    }

    // Fallback to raw feature 3D boundaries if CAM path compilation is unavailable
    if (traj.samples.empty()) {
        const auto &feats = controller.doc().features.features;
        std::vector<const CutFeature *> orderedFeats;
        orderedFeats.reserve(feats.size());
        for (const auto &f : feats) orderedFeats.push_back(&f);
        if (!safeRankByLocalId.empty()) {
            std::stable_sort(orderedFeats.begin(), orderedFeats.end(), [&](const CutFeature *a, const CutFeature *b) {
                const auto ia = safeRankByLocalId.find(std::to_string(a->id));
                const auto ib = safeRankByLocalId.find(std::to_string(b->id));
                const std::size_t ra = ia != safeRankByLocalId.end() ? ia->second : std::numeric_limits<std::size_t>::max();
                const std::size_t rb = ib != safeRankByLocalId.end() ? ib->second : std::numeric_limits<std::size_t>::max();
                return ra < rb;
            });
        }
        int cIdx = 0;
        for (const CutFeature *fp : orderedFeats) {
            const auto &f = *fp;
            if (!f.enabled || f.boundary3D.points.size() < 2) continue;
            const std::string lid = std::to_string(f.id);
            if (!filterSet.empty() &&
                std::none_of(filterSet.begin(), filterSet.end(), [&](const auto &r) { return r.localId == lid; }))
                continue;
            const SimMotionRole role = (f.type == FeatureType::Mark || f.type == FeatureType::Engrave)
                                           ? SimMotionRole::Mark
                                           : SimMotionRole::Cut;
            const auto fbNormAt = [&](const Vec3 &pt) -> Vec3 {
                const Vec3 est = estimateOutwardNormalAt(camProf, pt);
                if (geom.contourVectors && (role == SimMotionRole::Cut || role == SimMotionRole::Mark)) {
                    const double aEst = std::atan2(est.z, est.y) * 180.0 / std::numbers::pi;
                    return evaluateContourVectorNormal(camProf, *geom.contourVectors, pt, aEst, est);
                }
                return est;
            };
            const Vec3 firstNorm = fbNormAt(f.boundary3D.points.front());
            if (!traj.samples.empty()) {
                appendTravelTransition(traj, camProf, f.boundary3D.points.front(), firstNorm, cIdx, lid);
            }
            appendSample(traj, camProf, f.boundary3D.points.front(), firstNorm, 0.0, role, cIdx, lid);
            for (std::size_t pIdx = 0; pIdx + 1 < f.boundary3D.points.size(); ++pIdx) {
                const Vec3 a = f.boundary3D.points[pIdx];
                const Vec3 b = f.boundary3D.points[pIdx + 1];
                const double segLen = (b - a).length();
                const int divs = std::clamp(static_cast<int>(std::ceil(segLen / 4.0)), 1, 128);
                for (int d = 1; d <= divs; ++d) {
                    const Vec3 pt = a + (b - a) * (static_cast<double>(d) / divs);
                    appendSample(traj, camProf, pt, fbNormAt(pt), 0.0, role, cIdx, lid);
                }
            }
            ++cIdx;
        }
        traj.totalContours = cIdx;
    }

    finalizeTrajectoryPercentages(traj);
    return traj;
}

SimTrajectory4Axis buildResultSimTrajectory(const DocumentController &controller,
                                            const std::string &resultId,
                                            const std::set<std::string> &selectedSubset) {
    SimTrajectory4Axis traj;
    traj.resultContext = true;
    traj.contextId = resultId;
    if (resultId.empty()) return traj;

    std::string sceneErr;
    const auto rScene = buildResultScene(controller.doc(), resultId, &sceneErr);
    if (!rScene) return traj;

    const auto resIt = std::find_if(controller.layerProject().results.begin(),
                                    controller.layerProject().results.end(),
                                    [&](const auto &r) { return r.id == resultId; });
    if (resIt == controller.layerProject().results.end()) return traj;

    traj.headPreset = controller.activeCuttingHeadPreset();
    traj.headModel = traj.headPreset.name;
    traj.detectInterference = controller.systemConfig().simulateHeadInterference;

    const CamProfile stockCamProf = camProfileFor(rScene->profile, 0.0);

    // Pre-compile read-only CamPathScene per unique source part for full crafted Fidelity (Flycut/Bridge/SP-01/PC-12..13)
    struct CompiledPartData {
        std::shared_ptr<const CamPathScene> scene;
        std::optional<ContourVectorProfile> vectors;
    };
    std::map<std::string, CompiledPartData> partScenes;
    for (const auto &pl : resIt->placementItems) {
        if (partScenes.contains(pl.partId)) continue;
        CompiledPartData data;
        const auto libIt = std::find_if(controller.doc().library.begin(), controller.doc().library.end(),
                                        [&](const auto &s) { return s.id == pl.partId; });
        if (libIt != controller.doc().library.end()) {
            data.vectors = libIt->geometry.contourVectors;
            if (data.vectors) {
                traj.followHeightMm = std::max(0.2, data.vectors->followHeightMm);
                traj.allowanceMm = std::max(0.0, data.vectors->allowanceMm);
            }
        }
        try {
            const auto req = controller.snapshotCam(pl.partId);
            const auto gen = generateCam(req);
            if (gen.isOk() && gen.value().cache && gen.value().cache->raw && gen.value().cache->crafted) {
                auto built = buildCamPathScene(req.part, req.layers, *gen.value().cache->raw, *gen.value().cache->crafted, 500000, &controller.doc().processLabels);
                if (built.isOk()) {
                    data.scene = std::make_shared<const CamPathScene>(built.takeValue());
                }
            }
        } catch (...) {
        }
        partScenes.emplace(pl.partId, std::move(data));
    }

    // Index ResultScene placements & contours by qualified key "placementId/localId"
    struct PlacedContourRef {
        const ResultScenePlacement *scenePl = nullptr;
        const ResultPlacement *modelPl = nullptr;
        const ResultSceneContour *sceneContour = nullptr;
        std::size_t placementIndex = 0;
        std::string localId;
    };
    std::map<std::string, PlacedContourRef> contourMap;
    for (std::size_t j = 0; j < rScene->placements.size() && j < resIt->placementItems.size(); ++j) {
        const auto &spl = rScene->placements[j];
        const auto &mpl = resIt->placementItems[j];
        for (const auto &sc : spl.contours) {
            const auto slash = sc.id.rfind('/');
            const std::string lid = slash == std::string::npos ? sc.id : sc.id.substr(slash + 1);
            contourMap[sc.id] = {&spl, &mpl, &sc, j, lid};
        }
    }

    std::vector<std::string> orderedKeys;
    for (const auto &key : resIt->order) {
        if (!selectedSubset.empty() && !selectedSubset.contains(key)) continue;
        if (contourMap.contains(key)) orderedKeys.push_back(key);
    }
    traj.totalContours = static_cast<int>(orderedKeys.size());

    for (std::size_t ordIdx = 0; ordIdx < orderedKeys.size(); ++ordIdx) {
        const std::string &key = orderedKeys[ordIdx];
        const auto &entry = contourMap.at(key);
        const auto &sc = *entry.sceneContour;
        const auto &mpl = *entry.modelPl;

        if (sc.suppressedByCoEdge && selectedSubset.empty()) {
            // Identical shared cutoff is already traversed by the preceding placement's end cutoff!
            continue;
        }

        const auto &partData = partScenes[mpl.partId];
        const auto invXformPoint = [&](Vec3 stockPt) -> Vec3 {
            stockPt.x -= mpl.offsetMm;
            Vec3 p = rotateXDeg(stockPt, -mpl.rotationDeg);
            if (mpl.flipZ) p = {mpl.lengthMm - p.x, -p.y, p.z};
            return p;
        };
        const auto xformNormalFromLocal = [&](Vec3 n) -> Vec3 {
            if (mpl.flipZ) n = {-n.x, -n.y, n.z};
            return normalizeTransverse(rotateXDeg(n, mpl.rotationDeg));
        };
        const auto stockFallbackNormalAt = [&](const Vec3 &stockPt, SimMotionRole mRole) -> Vec3 {
            if (partData.vectors && (mRole == SimMotionRole::Cut || mRole == SimMotionRole::Mark)) {
                const Vec3 locPt = invXformPoint(stockPt);
                const Vec3 locEst = estimateOutwardNormalAt(stockCamProf, locPt);
                const double aEst = std::atan2(locEst.z, locEst.y) * 180.0 / std::numbers::pi;
                const Vec3 locVec = evaluateContourVectorNormal(stockCamProf, *partData.vectors, locPt, aEst, locEst);
                return xformNormalFromLocal(locVec);
            }
            return estimateOutwardNormalAt(stockCamProf, stockPt);
        };

        // If Island co-edge decomposed this facing cutoff into residual non-overlapping island sub-chains,
        // traverse ONLY those decomposed sub-chains so zero shared segments are double-cut!
        if (!sc.islandSubs.empty()) {
            const SimMotionRole islandRole = (sc.intent == LayerIntent::Engrave || sc.kind == ContourKind::Mark)
                                                 ? SimMotionRole::Mark
                                                 : SimMotionRole::Cut;
            for (const auto &sub : sc.islandSubs) {
                if (sub.boundary.points.size() < 2) continue;
                const Vec3 startN = stockFallbackNormalAt(sub.boundary.points.front(), islandRole);
                if (!traj.samples.empty()) {
                    appendTravelTransition(traj, stockCamProf, sub.boundary.points.front(), startN,
                                           static_cast<int>(ordIdx), key);
                }
                appendSample(traj, stockCamProf, sub.boundary.points.front(), startN,
                             0.0, islandRole, static_cast<int>(ordIdx), key);
                for (std::size_t pIdx = 0; pIdx + 1 < sub.boundary.points.size(); ++pIdx) {
                    const Vec3 a = sub.boundary.points[pIdx];
                    const Vec3 b = sub.boundary.points[pIdx + 1];
                    const double segLen = (b - a).length();
                    const int divs = std::clamp(static_cast<int>(std::ceil(segLen / 4.0)), 1, 128);
                    for (int d = 1; d <= divs; ++d) {
                        const Vec3 pt = a + (b - a) * (static_cast<double>(d) / divs);
                        appendSample(traj, stockCamProf, pt, stockFallbackNormalAt(pt, islandRole),
                                     0.0, islandRole, static_cast<int>(ordIdx), key);
                    }
                }
            }
            continue;
        }

        bool emittedFromCamScene = false;
        if (partData.scene) {
            const double rotDeg = mpl.rotationDeg;
            const bool flipZ = mpl.flipZ;
            const double lenMm = mpl.lengthMm;
            const double offMm = mpl.offsetMm;
            const auto xformPoint = [&](Vec3 p) -> Vec3 {
                if (flipZ) p = {lenMm - p.x, -p.y, p.z};
                p = rotateXDeg(p, rotDeg);
                p.x += offMm;
                return p;
            };
            const auto xformNormal = [&](Vec3 n) -> Vec3 {
                if (flipZ) n = {-n.x, -n.y, n.z};
                return normalizeTransverse(rotateXDeg(n, rotDeg));
            };

            bool suppressSharedEndLeads = false;
            if (sc.kind == ContourKind::Cutoff && entry.placementIndex + 1 < resIt->placementItems.size()) {
                const auto &nextPl = resIt->placementItems[entry.placementIndex + 1];
                if (nextPl.coEdgeWithPrev || nextPl.islandCoEdgeWithPrev) {
                    const auto pPartIt = std::find_if(controller.layerProject().parts.begin(),
                                                      controller.layerProject().parts.end(),
                                                      [&](const auto &lp) { return lp.id == mpl.partId; });
                    if (pPartIt != controller.layerProject().parts.end()) {
                        const CutoffEnd rightEnd = mpl.flipZ ? CutoffEnd::Start : CutoffEnd::End;
                        const auto bIt = std::find_if(pPartIt->contours.begin(), pPartIt->contours.end(),
                                                      [&](const auto &cb) { return cb.localId == entry.localId; });
                        if (bIt != pPartIt->contours.end() && bIt->cutoffEnd == rightEnd) {
                            suppressSharedEndLeads = true;
                        }
                    }
                }
            }

            bool firstSeg = true;
            for (const auto &seg : partData.scene->segments) {
                if (seg.rawReference || seg.contour.localId != entry.localId || seg.nodes.empty()) continue;
                if (suppressSharedEndLeads &&
                    (seg.role == CamPathRole::LeadIn || seg.role == CamPathRole::LeadOut)) {
                    continue;
                }
                emittedFromCamScene = true;
                SimMotionRole role = toSimRole(seg.role);
                if (sc.intent == LayerIntent::Engrave) role = SimMotionRole::Mark;

                const auto placedNormAt = [&](std::size_t k) -> Vec3 {
                    Vec3 localN = seg.nodes[k].normal;
                    if (seg.displayNormalOverride) localN = *seg.displayNormalOverride;
                    else if (k < seg.perNodeDisplayNormals.size()) localN = seg.perNodeDisplayNormals[k];
                    else if (partData.vectors && (role == SimMotionRole::Cut || role == SimMotionRole::Mark)) {
                        localN = evaluateContourVectorNormal(stockCamProf, *partData.vectors,
                                                             seg.nodes[k].position, seg.nodes[k].aDeg, seg.nodes[k].normal);
                    }
                    return xformNormal(localN);
                };

                if (!traj.samples.empty() && role == SimMotionRole::MicrojointGap) {
                    appendTravelTransition(traj, stockCamProf,
                                           xformPoint(seg.nodes.back().position),
                                           placedNormAt(seg.nodes.size() - 1),
                                           static_cast<int>(ordIdx), key, SimMotionRole::MicrojointGap);
                    firstSeg = false;
                    continue;
                }

                const Vec3 p0 = xformPoint(seg.nodes.front().position);
                const Vec3 n0 = placedNormAt(0);
                if (!traj.samples.empty() && (firstSeg || (p0 - traj.samples.back().surfacePos).length() > 0.25)) {
                    appendTravelTransition(traj, stockCamProf, p0, n0, static_cast<int>(ordIdx), key);
                }
                firstSeg = false;
                for (std::size_t k = 0; k < seg.nodes.size(); ++k) {
                    appendSample(traj, stockCamProf, xformPoint(seg.nodes[k].position), placedNormAt(k),
                                 0.0, role, static_cast<int>(ordIdx), key);
                }
            }
        }

        if (!emittedFromCamScene && sc.boundary.points.size() >= 2) {
            const SimMotionRole role = (sc.intent == LayerIntent::Engrave || sc.kind == ContourKind::Mark)
                                           ? SimMotionRole::Mark
                                           : SimMotionRole::Cut;
            const Vec3 n0 = stockFallbackNormalAt(sc.boundary.points.front(), role);
            if (!traj.samples.empty()) {
                appendTravelTransition(traj, stockCamProf, sc.boundary.points.front(), n0,
                                       static_cast<int>(ordIdx), key);
            }
            appendSample(traj, stockCamProf, sc.boundary.points.front(), n0,
                         0.0, role, static_cast<int>(ordIdx), key);
            for (std::size_t pIdx = 0; pIdx + 1 < sc.boundary.points.size(); ++pIdx) {
                const Vec3 a = sc.boundary.points[pIdx];
                const Vec3 b = sc.boundary.points[pIdx + 1];
                const double segLen = (b - a).length();
                const int divs = std::clamp(static_cast<int>(std::ceil(segLen / 4.0)), 1, 128);
                for (int d = 1; d <= divs; ++d) {
                    const Vec3 pt = a + (b - a) * (static_cast<double>(d) / divs);
                    appendSample(traj, stockCamProf, pt, stockFallbackNormalAt(pt, role),
                                 0.0, role, static_cast<int>(ordIdx), key);
                }
            }
        }
    }

    finalizeTrajectoryPercentages(traj);
    return traj;
}

SimPose4Axis evaluateSimPose(const SimTrajectory4Axis &traj, double progressPct,
                             bool includeCompletedTrails) {
    SimPose4Axis pose;
    if (!traj.valid || traj.samples.empty()) return pose;
    pose.valid = true;
    const double clampedPct = std::clamp(progressPct, 0.0, 100.0);
    pose.pct = clampedPct;

    // Locate surrounding sample pair [idx, idx + 1]
    std::size_t idx = 0;
    double alpha = 0.0;
    if (clampedPct >= 100.0) {
        idx = traj.samples.size() - 1;
        alpha = 0.0;
    } else if (clampedPct > 0.0) {
        auto upper = std::lower_bound(traj.samples.begin(), traj.samples.end(), clampedPct,
                                      [](const SimSample4Axis &s, double val) { return s.pct < val; });
        if (upper == traj.samples.begin()) {
            idx = 0;
            alpha = 0.0;
        } else if (upper == traj.samples.end()) {
            idx = traj.samples.size() - 1;
            alpha = 0.0;
        } else {
            std::size_t hi = static_cast<std::size_t>(std::distance(traj.samples.begin(), upper));
            if (clampedPct >= traj.samples[hi].pct - 1e-12) {
                while (hi + 1 < traj.samples.size() && traj.samples[hi + 1].pct <= clampedPct + 1e-12) {
                    ++hi;
                }
                idx = hi;
                alpha = 0.0;
            } else {
                idx = hi - 1;
                const double span = traj.samples[hi].pct - traj.samples[idx].pct;
                alpha = span > 1e-12 ? std::clamp((clampedPct - traj.samples[idx].pct) / span, 0.0, 1.0) : 0.0;
            }
        }
    }

    const auto &s0 = traj.samples[idx];
    const auto &s1 = (idx + 1 < traj.samples.size() && alpha > 0.0) ? traj.samples[idx + 1] : s0;

    pose.sampleIndex = idx;
    pose.sampleAlpha = alpha;
    pose.surfacePos = s0.surfacePos + (s1.surfacePos - s0.surfacePos) * alpha;
    pose.localNormal = normalizeTransverse(s0.localNormal + (s1.localNormal - s0.localNormal) * alpha);
    pose.chuckRotationDeg = s0.chuckRotationDeg + (s1.chuckRotationDeg - s0.chuckRotationDeg) * alpha;
    pose.liftMm = s0.liftMm + (s1.liftMm - s0.liftMm) * alpha;
    const Vec3 rotSurf = rotateXDeg(pose.surfacePos, pose.chuckRotationDeg);
    pose.worldHeadTip = {rotSurf.x, rotSurf.y + traj.followHeightMm + pose.liftMm, rotSurf.z};
    pose.role = alpha > 0.5 ? s1.role : s0.role;
    pose.contourIndex = alpha > 0.5 ? s1.contourIndex : s0.contourIndex;
    pose.contourKey = alpha > 0.5 ? s1.contourKey : s0.contourKey;
    pose.headCollision = s0.headCollision || (alpha > 0.15 && s1.headCollision);
    pose.exceedsRotaryLimit = std::abs(pose.chuckRotationDeg) > 360.0 + 1e-6;
    pose.collisionDetail = s0.headCollision ? s0.collisionDetail : s1.collisionDetail;

    const bool hasPrecomputed =
        traj.samplePrefixSegCount.size() == traj.samples.size() &&
        traj.samplePrefixChainCount.size() == traj.samples.size() &&
        traj.sampleLastKerfPos.size() == traj.samples.size() &&
        traj.sampleActiveKerfContour.size() == traj.samples.size() &&
        traj.sampleActiveChainHasEdge.size() == traj.samples.size();

    if (hasPrecomputed) {
        pose.completedTrailCount = traj.samplePrefixChainCount[idx];
        if (alpha > 1e-5 && isKerfMotionRole(s1.role)) {
            const bool continueChain =
                traj.sampleActiveKerfContour[idx] >= 0 &&
                traj.sampleActiveKerfContour[idx] == s1.contourIndex;
            const Vec3 tipStart = continueChain ? traj.sampleLastKerfPos[idx] : s0.surfacePos;
            if ((pose.surfacePos - tipStart).length() > 1e-5) {
                pose.hasPartialTrailSegment = true;
                pose.partialTrailStart = tipStart;
            }
            if (!continueChain || traj.sampleActiveChainHasEdge[idx] == 0) {
                ++pose.completedTrailCount;
            }
        }
    }

    if (!includeCompletedTrails && hasPrecomputed) {
        return pose;
    }

    // Collect completed Cut / Mark / Lead trails up to (idx, alpha) in local coordinates
    std::vector<Vec3> activeChain;
    int activeContourIdx = -1;
    for (std::size_t i = 0; i <= idx; ++i) {
        const auto &smp = traj.samples[i];
        const bool isKerf = isKerfMotionRole(smp.role);
        if (!isKerf) {
            if (activeChain.size() >= 2) pose.completedCutTrails.push_back(std::move(activeChain));
            activeChain.clear();
            activeContourIdx = -1;
            continue;
        }
        if (!activeChain.empty() && smp.contourIndex != activeContourIdx) {
            if (activeChain.size() >= 2) pose.completedCutTrails.push_back(std::move(activeChain));
            activeChain.clear();
        }
        activeContourIdx = smp.contourIndex;
        if (activeChain.empty() || (smp.surfacePos - activeChain.back()).length() > 1e-4) {
            activeChain.push_back(smp.surfacePos);
        }
    }
    if (alpha > 1e-5 && isKerfMotionRole(s1.role)) {
        if (activeChain.empty() || s1.contourIndex != activeContourIdx) {
            if (activeChain.size() >= 2) pose.completedCutTrails.push_back(std::move(activeChain));
            activeChain.clear();
            activeChain.push_back(s0.surfacePos);
        }
        activeChain.push_back(pose.surfacePos);
    }
    if (activeChain.size() >= 2) {
        pose.completedCutTrails.push_back(std::move(activeChain));
    }
    pose.completedTrailCount = static_cast<int>(pose.completedCutTrails.size());

    return pose;
}

} // namespace ltc
