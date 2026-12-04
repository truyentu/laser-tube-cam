#include "CustomPostProcessor.h"
#include <core/cam_job_assembly.h>
#include <core/cam_job_checks.h>
#include <core/cam_path_sampling.h>
#include <core/cam_surface.h>
#include <core/process_differentiation.h>
#include <core/tolerances.h>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <map>
#include <numbers>
#include <set>
#include <sstream>
#include <variant>

namespace ltc {

namespace {

bool isAllowedFourAxisToken(const std::string &axis, PostControllerDialect dialect) {
    if (axis == "X" || axis == "Y" || axis == "Z" || axis == "A") return true;
    if (dialect == PostControllerDialect::Empower4AxisYXZU && axis == "U") return true;
    return false;
}

bool hasSafeMCodeSyntax(const std::string &code) {
    if (code.empty()) return false;
    for (char ch : code) {
        if (ch == '\n' || ch == '\r' || ch == '\0') return false;
    }
    return true;
}

struct Vec4Motion {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double a = 0.0;
};

double pointToSeg4DDistSq(const Vec4Motion &p, const Vec4Motion &p0, const Vec4Motion &p1, double degScaleMm) {
    const double dx = p1.x - p0.x;
    const double dy = p1.y - p0.y;
    const double dz = p1.z - p0.z;
    const double dw = (p1.a - p0.a) * degScaleMm;
    const double len2 = dx * dx + dy * dy + dz * dz + dw * dw;
    const double px = p.x - p0.x;
    const double py = p.y - p0.y;
    const double pz = p.z - p0.z;
    const double pw = (p.a - p0.a) * degScaleMm;
    if (len2 <= 1e-24) {
        return px * px + py * py + pz * pz + pw * pw;
    }
    const double t = std::clamp((px * dx + py * dy + pz * dz + pw * dw) / len2, 0.0, 1.0);
    const double rx = px - t * dx;
    const double ry = py - t * dy;
    const double rz = pz - t * dz;
    const double rw = pw - t * dw;
    return rx * rx + ry * ry + rz * rz + rw * rw;
}

Vec3 rotateXDeg(const Vec3 &v, double deg) {
    const double rad = deg * std::numbers::pi / 180.0;
    const double c = std::cos(rad);
    const double s = std::sin(rad);
    return {v.x, v.y * c - v.z * s, v.y * s + v.z * c};
}

double rawChuckDegForNormal(const Vec3 &n) {
    return std::atan2(-n.z, n.y) * 180.0 / std::numbers::pi;
}

double unwrapAngleDeg(double prevUnwrapped, double targetRawDeg) {
    const double diff = std::remainder(targetRawDeg - prevUnwrapped, 360.0);
    return prevUnwrapped + diff;
}

double interpolateVectorAngleDeg(const ContourVectorProfile &prof, bool closed, double ratio) {
    if (prof.nodes.empty()) return 0.0;
    if (prof.nodes.size() == 1) return prof.nodes.front().angleDeg;
    const double t = std::clamp(ratio, 0.0, 1.0);
    for (std::size_t i = 0; i + 1 < prof.nodes.size(); ++i) {
        const auto &a = prof.nodes[i];
        const auto &b = prof.nodes[i + 1];
        if (t >= a.sRatio - 1e-9 && t <= b.sRatio + 1e-9) {
            const double span = std::max(1e-9, b.sRatio - a.sRatio);
            const double u = std::clamp((t - a.sRatio) / span, 0.0, 1.0);
            const double diff = std::remainder(b.angleDeg - a.angleDeg, 360.0);
            return a.angleDeg + u * diff;
        }
    }
    if (closed) {
        const auto &last = prof.nodes.back();
        const auto &first = prof.nodes.front();
        const double span = std::max(1e-9, (1.0 - last.sRatio) + first.sRatio);
        const double u = (t >= last.sRatio) ? (t - last.sRatio) / span : (1.0 - last.sRatio + t) / span;
        const double diff = std::remainder(first.angleDeg - last.angleDeg, 360.0);
        return last.angleDeg + std::clamp(u, 0.0, 1.0) * diff;
    }
    return t < prof.nodes.front().sRatio ? prof.nodes.front().angleDeg : prof.nodes.back().angleDeg;
}

double pointSegDistSq(const Vec3 &p, const Vec3 &a, const Vec3 &b) {
    const Vec3 ab = b - a;
    const double l2 = ab.dot(ab);
    if (l2 <= 1e-18) return (p - a).dot(p - a);
    const double t = std::clamp((p - a).dot(ab) / l2, 0.0, 1.0);
    const Vec3 q = a + ab * t;
    return (p - q).dot(p - q);
}

double distToPolyline(const Vec3 &p, const std::vector<Vec3> &poly) {
    if (poly.empty()) return std::numeric_limits<double>::infinity();
    if (poly.size() == 1) return (p - poly.front()).length();
    double best = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i + 1 < poly.size(); ++i) {
        best = std::min(best, pointSegDistSq(p, poly[i], poly[i + 1]));
    }
    return std::sqrt(best);
}

std::vector<std::string> facingCutoffLocalIds(const JobSourceProvenance *prov,
                                              const ResultPlacement &pl,
                                              bool rightFacingOnStock) {
    std::vector<std::string> out;
    if (!prov) return out;
    const CutoffEnd wanted = rightFacingOnStock
        ? (pl.flipZ ? CutoffEnd::Start : CutoffEnd::End)
        : (pl.flipZ ? CutoffEnd::End : CutoffEnd::Start);
    for (const auto &c : prov->contours) {
        if (c.enabled && c.kind == ContourKind::Cutoff && c.cutoffEnd == wanted &&
            std::find(pl.contourIds.begin(), pl.contourIds.end(), c.ref.localId) != pl.contourIds.end()) {
            out.push_back(c.ref.localId);
        }
    }
    return out;
}

double sectionBoundingRadiusMm(const CamProfile &p) {
    switch (p.kind) {
    case CamProfileKind::Circle:
        return std::max(1.0, 0.5 * p.diameterMm);
    case CamProfileKind::Square: {
        const double w = p.widthMm > 0.0 ? p.widthMm : p.diameterMm;
        return std::max(1.0, std::hypot(0.5 * w, 0.5 * w));
    }
    default: {
        const double hw = 0.5 * std::max({p.widthMm, p.diameterMm, p.wallMm, 2.0});
        const double hh = 0.5 * std::max({p.heightMm, p.widthMm, p.diameterMm, p.wallMm, 2.0});
        return std::max(1.0, std::hypot(hw, hh));
    }
    }
}

struct PostSample {
    CamPathRole role = CamPathRole::Cut;
    Vec3 stockPos{};
    Vec3 stockNormal{};
    double localNormalAbsX = 0.0;
};

Result<std::vector<PostSample>, std::string> sampleContourInStockFrame(
    const ResultPlacement &placement,
    const CamContourPath &path,
    const CamProfile &profile,
    const ContourVectorProfile *vecProf,
    bool omitLeads = false) {
    std::vector<ContourVectorNode> sortedVecNodes;
    if (vecProf && !vecProf->nodes.empty()) {
        sortedVecNodes = vecProf->nodes;
        std::sort(sortedVecNodes.begin(), sortedVecNodes.end(),
                  [](const auto &a, const auto &b) { return a.sRatio < b.sRatio; });
    }

    std::vector<PostSample> out;
    for (const auto &seg : path.segments) {
        if (omitLeads && (seg.role == CamPathRole::LeadIn || seg.role == CamPathRole::LeadOut)) {
            continue;
        }
        const auto checkNormalNode = [](const SurfaceNode &n) -> bool {
            return std::isfinite(n.normalLocal.x) && std::isfinite(n.normalLocal.y) &&
                   std::isfinite(n.normalLocal.z) && std::abs(n.normalLocal.x) < 1e-9;
        };
        const bool curveNormalsValid = std::visit(
            [&](const auto &curve) { return checkNormalNode(curve.start) && checkNormalNode(curve.end); },
            seg.curve);
        if (!curveNormalsValid) {
            return Result<std::vector<PostSample>, std::string>::err(
                "4-axis ADR-001 violation: chart node normalLocal.x exceeds 1e-9 or is non-finite");
        }

        const auto sampled = sampleCamSegment(profile, seg, path.intent, jobdetail::expansionLimit);
        if (sampled.isErr()) {
            return Result<std::vector<PostSample>, std::string>::err(sampled.error().message);
        }

        const bool isCutRole = (seg.role == CamPathRole::Cut || seg.role == CamPathRole::Engrave);
        std::optional<Vec3> segFixedNormal;
        if (isCutRole) {
            if (seg.sourceKey.find(":pcinorm_v+") != std::string::npos) segFixedNormal = Vec3{0.0, 1.0, 0.0};
            else if (seg.sourceKey.find(":pcinorm_v-") != std::string::npos) segFixedNormal = Vec3{0.0, -1.0, 0.0};
            else if (seg.sourceKey.find(":pcinorm_h+") != std::string::npos) segFixedNormal = Vec3{0.0, 0.0, 1.0};
            else if (seg.sourceKey.find(":pcinorm_h-") != std::string::npos) segFixedNormal = Vec3{0.0, 0.0, -1.0};
            else if (const auto apos = seg.sourceKey.find(":pcinorm_a="); apos != std::string::npos) {
                const std::size_t vs = apos + 11;
                const std::size_t ve = seg.sourceKey.find(':', vs);
                const std::string sub = seg.sourceKey.substr(vs, ve == std::string::npos ? std::string::npos : (ve - vs));
                try {
                    const double rad = (std::stod(sub) * 1e-3) * std::numbers::pi / 180.0;
                    segFixedNormal = Vec3{0.0, std::cos(rad), std::sin(rad)};
                } catch (...) {
                }
            }
        }

        for (const auto &local : sampled.value().nodes) {
            Vec3 localPos = local.position;
            Vec3 localNormal = local.normal;
            if (!std::isfinite(localPos.x) || !std::isfinite(localPos.y) || !std::isfinite(localPos.z) ||
                !std::isfinite(localNormal.x) || !std::isfinite(localNormal.y) || !std::isfinite(localNormal.z)) {
                return Result<std::vector<PostSample>, std::string>::err(
                    "Non-finite local surface sample encountered during G4 post-processing");
            }
            if (segFixedNormal) {
                localNormal = *segFixedNormal;
            } else if (!sortedVecNodes.empty() && isCutRole) {
                ContourVectorProfile sortedProf = *vecProf;
                sortedProf.nodes = sortedVecNodes;
                if (camIsOpenProfile(profile)) {
                    localNormal = evaluateOpenProfileVectorNormal(profile, sortedProf, localPos, localNormal);
                } else {
                    double ratio = std::fmod(local.aDeg / 360.0, 1.0);
                    if (ratio < 0.0) ratio += 1.0;
                    const double deg = interpolateVectorAngleDeg(sortedProf, true, ratio);
                    const double rad = deg * std::numbers::pi / 180.0;
                    localNormal = {0.0, std::cos(rad), std::sin(rad)};
                }
            }

            const double absLocalNx = std::abs(localNormal.x);
            if (absLocalNx >= 1e-9) {
                return Result<std::vector<PostSample>, std::string>::err(
                    "4-axis ADR-001 violation: |localNormal.x| >= 1e-9 in G4 post-processor");
            }
            if (std::hypot(localNormal.y, localNormal.z) <= 1e-9) {
                return Result<std::vector<PostSample>, std::string>::err(
                    "Degenerate transverse normal encountered in G4 post-processor");
            }

            if (placement.flipZ) {
                localPos = {placement.lengthMm - localPos.x, -localPos.y, localPos.z};
                localNormal = {-localNormal.x, -localNormal.y, localNormal.z};
            }
            Vec3 stockPos = rotateXDeg(localPos, placement.rotationDeg);
            stockPos.x += placement.offsetMm;
            const Vec3 stockNormal = rotateXDeg(localNormal, placement.rotationDeg);
            if (!std::isfinite(stockPos.x) || !std::isfinite(stockPos.y) || !std::isfinite(stockPos.z) ||
                !std::isfinite(stockNormal.x) || !std::isfinite(stockNormal.y) || !std::isfinite(stockNormal.z)) {
                return Result<std::vector<PostSample>, std::string>::err(
                    "Non-finite stock-frame point encountered during G4 post-processing");
            }
            if (std::abs(stockNormal.x) >= 1e-9) {
                return Result<std::vector<PostSample>, std::string>::err(
                    "4-axis ADR-001 violation: |stockNormal.x| >= 1e-9 in G4 post-processor");
            }

            out.push_back({seg.role, stockPos, stockNormal, std::max(absLocalNx, std::abs(stockNormal.x))});
        }
    }
    return Result<std::vector<PostSample>, std::string>::ok(std::move(out));
}

struct ChartPoly2D {
    std::string localId;
    std::vector<Vec2> pts;
    double absArea = 0.0;
    double minX = 0.0, maxX = 0.0, minS = 0.0, maxS = 0.0;
};

double signedPolyArea(const std::vector<Vec2> &pts) {
    if (pts.size() < 3) return 0.0;
    double area2 = 0.0;
    for (std::size_t i = 0; i < pts.size(); ++i) {
        const Vec2 &a = pts[i];
        const Vec2 &b = pts[(i + 1) % pts.size()];
        area2 += a.x * b.y - b.x * a.y;
    }
    return 0.5 * area2;
}

bool pointInPoly2D(const Vec2 &pt, const std::vector<Vec2> &poly) {
    if (poly.size() < 3) return false;
    bool inside = false;
    for (std::size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) {
        const Vec2 &pi = poly[i];
        const Vec2 &pj = poly[j];
        const bool crosses = ((pi.y > pt.y) != (pj.y > pt.y));
        if (crosses) {
            const double xHit = (pj.x - pi.x) * (pt.y - pi.y) / (pj.y - pi.y) + pi.x;
            if (pt.x < xHit) inside = !inside;
        }
    }
    return inside;
}

std::set<std::string> detectNestedHoleLocalIds(const CamSourcePaths &srcPaths,
                                               const JobSourceProvenance *prov) {
    std::set<std::string> nested;
    std::map<std::string, ContourKind> kindByLocal;
    if (prov) {
        for (const auto &c : prov->contours) {
            kindByLocal[c.ref.localId] = c.kind;
        }
    }
    const bool periodic = !camIsOpenProfile(srcPaths.profile);
    double perim = 0.0;
    if (periodic) {
        const auto perimRes = camProfilePerimeter(srcPaths.profile);
        if (perimRes.isOk()) perim = perimRes.value();
    }

    std::vector<ChartPoly2D> holes;
    for (const auto &path : srcPaths.paths) {
        if (!path.closed || path.intent == LayerIntent::Engrave) continue;
        const auto kIt = kindByLocal.find(path.contour.localId);
        if (kIt != kindByLocal.end() && kIt->second != ContourKind::Hole) continue;

        std::vector<Vec2> pts;
        auto pushChartPt = [&](double x, double s) {
            if (periodic && perim > 1e-6 && !pts.empty()) {
                const double diff = std::remainder(s - pts.back().y, perim);
                s = pts.back().y + diff;
            }
            const Vec2 candidate{x, s};
            if (pts.empty() || (candidate - pts.back()).length() > 1e-4) {
                pts.push_back(candidate);
            }
        };

        for (const auto &seg : path.segments) {
            if (seg.role != CamPathRole::Cut) continue;
            std::visit(
                [&](const auto &curve) {
                    using T = std::decay_t<decltype(curve)>;
                    if constexpr (std::is_same_v<T, ChartLine>) {
                        pushChartPt(curve.start.chart.xMm, curve.start.chart.sMm);
                        pushChartPt(curve.end.chart.xMm, curve.end.chart.sMm);
                    } else {
                        const double a0 = std::atan2(curve.start.chart.sMm - curve.center.sMm,
                                                     curve.start.chart.xMm - curve.center.xMm);
                        const int steps = std::max(8, static_cast<int>(std::ceil(std::abs(curve.sweepDeg) / 15.0)));
                        const double sweepRad = curve.sweepDeg * std::numbers::pi / 180.0;
                        for (int k = 0; k <= steps; ++k) {
                            const double a = a0 + sweepRad * (static_cast<double>(k) / static_cast<double>(steps));
                            pushChartPt(curve.center.xMm + curve.radiusMm * std::cos(a),
                                        curve.center.sMm + curve.radiusMm * std::sin(a));
                        }
                    }
                },
                seg.curve);
        }
        if (pts.size() >= 3 && (pts.front() - pts.back()).length() <= 1e-3) {
            pts.pop_back();
        }
        if (pts.size() < 3) continue;
        const double area = std::abs(signedPolyArea(pts));
        if (area <= 1e-4) continue;
        ChartPoly2D poly;
        poly.localId = path.contour.localId;
        poly.absArea = area;
        poly.minX = poly.maxX = pts.front().x;
        poly.minS = poly.maxS = pts.front().y;
        for (const auto &pt : pts) {
            poly.minX = std::min(poly.minX, pt.x);
            poly.maxX = std::max(poly.maxX, pt.x);
            poly.minS = std::min(poly.minS, pt.y);
            poly.maxS = std::max(poly.maxS, pt.y);
        }
        poly.pts = std::move(pts);
        holes.push_back(std::move(poly));
    }

    const std::size_t shiftCount = (periodic && perim > 1e-6) ? 3u : 1u;

    for (std::size_t i = 0; i < holes.size(); ++i) {
        for (std::size_t j = 0; j < holes.size(); ++j) {
            if (i == j || holes[j].absArea <= holes[i].absArea * 1.02) continue;
            if (holes[i].minX < holes[j].minX - 1e-3 || holes[i].maxX > holes[j].maxX + 1e-3) continue;
            const double baseShift = (periodic && perim > 1e-6)
                ? std::round((0.5 * (holes[j].minS + holes[j].maxS) - 0.5 * (holes[i].minS + holes[i].maxS)) / perim) * perim
                : 0.0;
            const std::array<double, 3> shifts = (periodic && perim > 1e-6)
                ? std::array<double, 3>{baseShift, baseShift + perim, baseShift - perim}
                : std::array<double, 3>{0.0, 0.0, 0.0};
            bool inside = false;
            for (std::size_t sh = 0; sh < shiftCount && !inside; ++sh) {
                const double ds = shifts[sh];
                if (holes[i].minS + ds < holes[j].minS - 1e-3 ||
                    holes[i].maxS + ds > holes[j].maxS + 1e-3) {
                    continue;
                }
                inside = std::all_of(holes[i].pts.begin(), holes[i].pts.end(), [&](const Vec2 &p) {
                    return pointInPoly2D({p.x, p.y + ds}, holes[j].pts);
                });
            }
            if (inside) {
                nested.insert(holes[i].localId);
                break;
            }
        }
    }
    return nested;
}

} // namespace

bool validatePostProcessorOptions(const PostProcessorOptions &opts, std::string *error) {
    auto fail = [&](const std::string &msg) {
        if (error) *error = msg;
        return false;
    };
    if (opts.dialect != PostControllerDialect::Standard4AxisXYZA &&
        opts.dialect != PostControllerDialect::Empower4AxisYXZU) {
        return fail("Unknown 4-axis post-processor controller dialect");
    }
    if (!isAllowedFourAxisToken(opts.axialAxis, opts.dialect) ||
        !isAllowedFourAxisToken(opts.verticalAxis, opts.dialect) ||
        !isAllowedFourAxisToken(opts.transverseAxis, opts.dialect) ||
        !isAllowedFourAxisToken(opts.rotaryAxis, opts.dialect)) {
        return fail("ADR-001 4-axis violation: only pure 4-axis tokens are permitted for selected dialect (5-axis B/C/V/W tilt prohibited)");
    }
    const std::set<std::string> distinct{
        opts.axialAxis, opts.verticalAxis, opts.transverseAxis, opts.rotaryAxis};
    if (distinct.size() != 4) {
        return fail("Post-processor axis mapping requires 4 distinct axes (axial, vertical, transverse, rotary)");
    }
    if (opts.rotarySign != 1 && opts.rotarySign != -1) {
        return fail("Post-processor rotarySign must be +1 or -1");
    }
    if (opts.decimals < 1 || opts.decimals > 6) {
        return fail("Post-processor decimal precision must be between 1 and 6");
    }
    if (!std::isfinite(opts.cuttingHeightMm) || !std::isfinite(opts.pierceHeightMm) ||
        !std::isfinite(opts.safeHeightMm)) {
        return fail("Post-processor standoff/pierce/safe heights must be finite numbers");
    }
    if (opts.cuttingHeightMm < 0.0 || opts.pierceHeightMm < opts.cuttingHeightMm ||
        opts.safeHeightMm < opts.pierceHeightMm || opts.safeHeightMm <= 0.0) {
        return fail("Post-processor heights must satisfy 0 <= cuttingHeight <= pierceHeight <= safeHeight and safeHeight > 0");
    }
    if (!std::isfinite(opts.headChuckDeadZoneMm) || opts.headChuckDeadZoneMm < 0.0 ||
        !std::isfinite(opts.tailChuckDeadZoneMm) || opts.tailChuckDeadZoneMm < 0.0) {
        return fail("Chuck dead-zone distances must be finite and non-negative");
    }
    if (!std::isfinite(opts.minRotaryDeg) || !std::isfinite(opts.maxRotaryDeg) ||
        opts.minRotaryDeg >= opts.maxRotaryDeg) {
        return fail("Rotary angle limits must be finite with minRotaryDeg < maxRotaryDeg");
    }
    if (!std::isfinite(opts.maxAxialXMm) || opts.maxAxialXMm <= 0.0 ||
        !std::isfinite(opts.maxVerticalYMm) || opts.maxVerticalYMm <= 0.0 ||
        !std::isfinite(opts.maxRotaryDegPerSec) || opts.maxRotaryDegPerSec <= 0.0) {
        return fail("Machine axis travel & rotary speed limits must be finite and positive");
    }
    if (!std::isfinite(opts.samePointTolMm) || opts.samePointTolMm < 0.0 ||
        !std::isfinite(opts.collinearTolMm) || opts.collinearTolMm < 0.0) {
        return fail("G-code point/collinear filter tolerances must be finite and non-negative");
    }
    if (opts.perBarProbingMacro.find('\0') != std::string::npos) {
        return fail("Per-bar probing macro cannot contain NUL bytes");
    }
    if (!hasSafeMCodeSyntax(opts.laserOnCode) || !hasSafeMCodeSyntax(opts.laserOffCode) ||
        !hasSafeMCodeSyntax(opts.gasCutOnCode) || !hasSafeMCodeSyntax(opts.gasMarkOnCode) ||
        !hasSafeMCodeSyntax(opts.gasOffCode) || !hasSafeMCodeSyntax(opts.gasMarkOffCode) ||
        !hasSafeMCodeSyntax(opts.programEndCode)) {
        return fail("Post-processor M-code strings must be non-empty single-line codes");
    }
    return true;
}

CustomPostProcessor::CustomPostProcessor(PostProcessorOptions options)
    : options_(std::move(options)), decimals_(std::clamp(options_.decimals, 1, 6)) {
}

void CustomPostProcessor::setOptions(const PostProcessorOptions &options) {
    options_ = options;
    decimals_ = std::clamp(options_.decimals, 1, 6);
}

PostProcessorConfig CustomPostProcessor::config() const {
    return {
        "LinuxCNC Fiber Laser",
        ".ngc",
        decimals_,
        true,
        options_.includeComments,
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
    ss << "G64 P0.065 Q0.00001 (path blending - smooth corners, no full stop)\n";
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
    if (std::abs(target.Z) > 1e-6) ss << " " << formatCoord("Z", target.Z);
    ss << "\n";
    return ss.str();
}

std::string CustomPostProcessor::linearMove(const MachinePoint& target) {
    std::ostringstream ss;
    ss << "G1 " << formatCoord("X", target.X) << " " << formatCoord("A", target.A);
    if (std::abs(target.Y) > 1e-6) ss << " " << formatCoord("Y", target.Y);
    if (std::abs(target.Z) > 1e-6) ss << " " << formatCoord("Z", target.Z);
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

    for (const auto &mpath : paths.paths) {
        for (const auto &pt : mpath.points) {
            if (!std::isfinite(pt.X) || !std::isfinite(pt.Y) ||
                !std::isfinite(pt.Z) || !std::isfinite(pt.A) ||
                !std::isfinite(pt.F) || !std::isfinite(pt.P)) {
                return Result<std::string, std::string>::err(
                    "Non-finite MachinePoint coordinate encountered in post-processor");
            }
        }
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

Result<std::string, std::string> CustomPostProcessor::generateFromCamJob(
    const CamJob &job,
    PostProcessAuditReport *outAudit) const {
    return generateFromCamJob(job, options_, outAudit);
}

Result<std::string, std::string> CustomPostProcessor::generateFromCamJob(
    const CamJob &job,
    const PostProcessorOptions &opts,
    PostProcessAuditReport *outAudit) {
    std::string optErr;
    if (!validatePostProcessorOptions(opts, &optErr)) {
        return Result<std::string, std::string>::err(optErr);
    }
    const auto valid = validateCamJob(job);
    if (valid.isErr()) {
        return Result<std::string, std::string>::err(
            "Invalid G4 CamJob (" + valid.error().path + "): " + valid.error().message);
    }
    if (job.results.empty()) {
        return Result<std::string, std::string>::err("G4 CamJob contains no nesting results to post-process");
    }
    for (const auto &r : job.results) {
        if (!opts.enableMergedResultExport && !r.mergeGroups.empty()) {
            return Result<std::string, std::string>::err(
                "Grouped Result export requires enableMergedResultExport = true");
        }
    }

    std::map<PartId, const CamSourcePaths *> sourcePathsByPart;
    std::map<PartId, const JobSourceProvenance *> provByPart;
    std::map<ContourRef, const CamContourPath *> contourPathByRef;
    std::map<std::pair<PartId, std::string>, const CamContour *> camContourByKey;
    std::map<PartId, std::set<std::string>> nestedHolesByPart;
    std::map<LayerId, const CamLayer *> layerById;

    for (const auto &layer : job.layers) {
        layerById[layer.id] = &layer;
    }
    for (const auto &src : job.sources) {
        provByPart[src.captured.partId] = &src.captured;
        for (const auto &c : src.captured.contours) {
            camContourByKey[{src.captured.partId, c.ref.localId}] = &c;
        }
    }
    for (const auto &sp : job.paths) {
        sourcePathsByPart[sp.partId] = &sp;
        const JobSourceProvenance *prov = provByPart.contains(sp.partId) ? provByPart.at(sp.partId) : nullptr;
        nestedHolesByPart[sp.partId] = detectNestedHoleLocalIds(sp, prov);
        for (const auto &cp : sp.paths) {
            contourPathByRef[cp.contour] = &cp;
        }
    }

    PostProcessAuditReport audit;
    audit.allCoordinatesFinite = true;
    audit.pureFourAxisXYZA = (opts.dialect == PostControllerDialect::Standard4AxisXYZA &&
                              opts.axialAxis == "X" && opts.verticalAxis == "Y" &&
                              opts.transverseAxis == "Z" && opts.rotaryAxis == "A");
    audit.pureFourAxisNoTilt = true;

    const double rotSign = (opts.rotarySign < 0) ? -1.0 : 1.0;
    const double quantScale = std::pow(10.0, opts.decimals);
    const double halfLsb = 0.5 / quantScale;

    std::ostringstream out;
    int lineNo = 10;
    auto emitLine = [&](const std::string &text) {
        if (opts.includeLineNumbers && !text.empty() && text != "%") {
            out << "N" << lineNo << " ";
            lineNo += 10;
        }
        out << text << "\n";
        ++audit.totalLines;
    };
    auto emitComment = [&](const std::string &comment) {
        if (opts.includeComments) {
            emitLine("; " + comment);
        }
    };
    auto fmtAxis = [&](const std::string &axis, double v) {
        if (!std::isfinite(v)) audit.allCoordinatesFinite = false;
        if (std::abs(v) < 1e-12) v = 0.0;
        std::ostringstream s;
        s << axis << std::fixed << std::setprecision(opts.decimals) << v;
        return s.str();
    };
    auto fmtNum = [&](double v, int prec) {
        std::ostringstream s;
        s << std::fixed << std::setprecision(prec) << v;
        return s.str();
    };

    emitLine("%");
    emitLine("O1000 (G4-FOUR-AXIS-TUBE-LASER)");
    emitComment("PRODUCER=" + job.producerSignature + " PROJECT=" + job.projectId +
                " LAYER_REV=" + std::to_string(job.layerRevision));
    emitComment(opts.dialect == PostControllerDialect::Empower4AxisYXZU
                    ? "ADR-001 PURE 4-AXIS EMPOWER YXZU POST-PROCESSOR (5-AXIS TILT PROHIBITED)"
                    : "ADR-001 PURE 4-AXIS XYZA POST-PROCESSOR (5-AXIS TILT PROHIBITED)");
    emitLine("G21");
    emitLine("G90");
    emitLine("G94");
    emitLine("G64 P0.065 Q0.00001");
    if (opts.emitNoRetraceM311) {
        emitLine("M311");
    }
    emitLine("M64 P3");
    emitLine("M67 E0 Q0");

    bool hasCurrentA = false;
    double currentA = 0.0;
    bool isRetractedAtSafeY = false;
    double currentRetractedY = 0.0;
    double globalMaxSafeY = opts.safeHeightMm + 10.0;

    auto emitParkForBarReload = [&](double safeParkY, const std::string &pauseReason) -> std::optional<std::string> {
        const double transitionY = std::max(currentRetractedY, safeParkY);
        if (!isRetractedAtSafeY || std::abs(currentRetractedY - transitionY) > 1e-6) {
            emitLine("G0 " + fmtAxis(opts.verticalAxis, transitionY));
            isRetractedAtSafeY = true;
            currentRetractedY = transitionY;
        }
        double uprightA = hasCurrentA ? unwrapAngleDeg(currentA, 0.0) : 0.0;
        if (opts.enableRotaryAngleLimit) {
            if (opts.autoUnwindAtSafeY) {
                uprightA = 0.0;
            }
            const double cmdParkA = rotSign * uprightA;
            if (cmdParkA < opts.minRotaryDeg - 1e-6 || cmdParkA > opts.maxRotaryDeg + 1e-6) {
                return "RotaryAngleLimit safety gate: bar-reload park rotary angle " +
                       fmtNum(cmdParkA, 2) + " deg exceeds [" +
                       fmtNum(opts.minRotaryDeg, 1) + ", " + fmtNum(opts.maxRotaryDeg, 1) + "] deg";
            }
        }
        const double deltaParkA = uprightA - currentA;
        const int parkSteps = (hasCurrentA && std::abs(deltaParkA) > 45.0)
            ? std::max(2, static_cast<int>(std::ceil(std::abs(deltaParkA) / 45.0)))
            : 1;
        for (int s = 1; s < parkSteps; ++s) {
            const double midA = currentA + deltaParkA * (static_cast<double>(s) / static_cast<double>(parkSteps));
            emitLine("G0 " + fmtAxis(opts.verticalAxis, transitionY) + " " +
                     fmtAxis(opts.rotaryAxis, rotSign * midA));
        }
        currentA = uprightA;
        hasCurrentA = true;
        emitLine("G0 " + fmtAxis(opts.axialAxis, 0.0) + " " +
                 fmtAxis(opts.verticalAxis, transitionY) + " " +
                 fmtAxis(opts.transverseAxis, 0.0) + " " +
                 fmtAxis(opts.rotaryAxis, rotSign * currentA));
        emitComment(pauseReason);
        emitLine("M0");
        return std::nullopt;
    };

    auto injectMergeMicrojoints = [](std::vector<PostSample> &chain, const ResultMergeGroup &mg) {
        if (!mg.autoMicrojoint || mg.microjointSizeMm <= 1e-4 || chain.size() < 4) return;
        std::vector<double> cumArc(chain.size(), 0.0);
        for (std::size_t i = 1; i < chain.size(); ++i) {
            cumArc[i] = cumArc[i - 1] + (chain[i].stockPos - chain[i - 1].stockPos).length();
        }
        const double totalLen = cumArc.back();
        if (totalLen <= mg.microjointSizeMm * 2.5) return;

        std::vector<double> centers;
        if (mg.microjointByInterval && mg.microjointIntervalMm > 1.0) {
            const int nTabs = std::clamp(static_cast<int>(std::floor(totalLen / mg.microjointIntervalMm)), 1, 64);
            const double pitch = totalLen / static_cast<double>(nTabs + 1);
            for (int t = 1; t <= nTabs; ++t) centers.push_back(pitch * static_cast<double>(t));
        } else {
            const int nTabs = std::clamp(mg.microjointCount, 1, 32);
            const double pitch = totalLen / static_cast<double>(nTabs + 1);
            for (int t = 1; t <= nTabs; ++t) centers.push_back(pitch * static_cast<double>(t));
        }
        const double halfGap = 0.5 * mg.microjointSizeMm;
        for (std::size_t i = 1; i + 1 < chain.size(); ++i) {
            if (chain[i].role != CamPathRole::Cut) continue;
            const double s = cumArc[i];
            if (s <= halfGap + 0.2 || s >= totalLen - halfGap - 0.2) continue;
            for (double cPos : centers) {
                if (std::abs(s - cPos) <= halfGap) {
                    chain[i].role = CamPathRole::MicrojointGap;
                    break;
                }
            }
        }
    };

    for (std::size_t rIdx = 0; rIdx < job.results.size(); ++rIdx) {
        const auto &r = job.results[rIdx];
        double barMaxRadius = 1.0;
        std::map<std::string, std::size_t> placementIdx;
        for (std::size_t j = 0; j < r.placementItems.size(); ++j) {
            placementIdx.emplace(r.placementItems[j].id, j);
            const auto spIt = sourcePathsByPart.find(r.placementItems[j].partId);
            if (spIt != sourcePathsByPart.end()) {
                barMaxRadius = std::max(barMaxRadius, sectionBoundingRadiusMm(spIt->second->profile));
            }
        }
        const double barSafeY = barMaxRadius + opts.safeHeightMm;
        if (barSafeY > opts.maxVerticalYMm + 1e-6) {
            return Result<std::string, std::string>::err(
                "AxisLimits safety gate: barSafeY (" + fmtNum(barSafeY, 2) +
                " mm) exceeds maxVerticalYMm (" + fmtNum(opts.maxVerticalYMm, 2) + " mm)");
        }
        globalMaxSafeY = std::max(globalMaxSafeY, barSafeY);
        const double degScaleMm = std::max(1.0, barMaxRadius * std::numbers::pi / 180.0);

        // Index optional ResultMergeGroup internal & outer severing cutoffs
        std::map<std::pair<std::string, std::string>, const ResultMergeGroup *> internalMergeByKey;
        std::set<std::pair<std::string, std::string>> groupFinalCutoffKeys;
        std::map<std::string, const ResultMergeGroup *> groupByPlacement;
        for (const auto &mg : r.mergeGroups) {
            for (const auto &pid : mg.placementIds) {
                groupByPlacement[pid] = &mg;
            }
            for (const auto &ic : mg.internalCutoffs) {
                internalMergeByKey[{ic.placementId, ic.contour.localId}] = &mg;
            }
            if (!mg.placementIds.empty() && placementIdx.contains(mg.placementIds.back())) {
                const auto &lastPl = r.placementItems[placementIdx.at(mg.placementIds.back())];
                const JobSourceProvenance *lastProv =
                    provByPart.contains(lastPl.partId) ? provByPart.at(lastPl.partId) : nullptr;
                for (const auto &cid : facingCutoffLocalIds(lastProv, lastPl, true)) {
                    if (!internalMergeByKey.contains({lastPl.id, cid})) {
                        groupFinalCutoffKeys.insert({lastPl.id, cid});
                    }
                }
            }
        }

        std::vector<CamOrderEntry> effectiveOrder;
        if (r.mergeGroups.empty()) {
            effectiveOrder = r.order;
        } else {
            effectiveOrder.reserve(r.order.size());
            std::map<std::string, std::vector<CamOrderEntry>> deferredInternal;
            std::map<std::string, std::vector<CamOrderEntry>> deferredOuter;
            std::map<std::string, std::size_t> seenGroupEntries;
            std::map<std::string, std::size_t> totalGroupEntries;
            for (const auto &e : r.order) {
                if (const auto gIt = groupByPlacement.find(e.placementId); gIt != groupByPlacement.end()) {
                    ++totalGroupEntries[gIt->second->id];
                }
            }
            for (const auto &e : r.order) {
                const auto gIt = groupByPlacement.find(e.placementId);
                if (gIt == groupByPlacement.end()) {
                    effectiveOrder.push_back(e);
                    continue;
                }
                const std::string &gid = gIt->second->id;
                const std::pair<std::string, std::string> key{e.placementId, e.contour.localId};
                if (internalMergeByKey.contains(key)) {
                    deferredInternal[gid].push_back(e);
                } else if (groupFinalCutoffKeys.contains(key)) {
                    deferredOuter[gid].push_back(e);
                } else {
                    effectiveOrder.push_back(e);
                }
                if (++seenGroupEntries[gid] == totalGroupEntries[gid]) {
                    for (const auto &ie : deferredInternal[gid]) effectiveOrder.push_back(ie);
                    for (const auto &oe : deferredOuter[gid]) effectiveOrder.push_back(oe);
                }
            }
        }

        if (rIdx > 0) {
            if (const auto parkErr = emitParkForBarReload(barSafeY, "BAR CHANGE PAUSE BEFORE RESULT " + r.id)) {
                return Result<std::string, std::string>::err(*parkErr);
            }
        }

        emitComment("=== RESULT " + r.id + " STOCK_LEN=" + fmtNum(r.stock ? r.stock->lengthMm : 0.0, 2) +
                    " REPEATS=" + std::to_string(r.stock ? r.stock->repeats : 1) +
                    " SAFE_Y=" + fmtNum(barSafeY, 3) + " ===");
        if (!isRetractedAtSafeY || std::abs(currentRetractedY - barSafeY) > 1e-6) {
            emitLine("G0 " + fmtAxis(opts.verticalAxis, barSafeY));
            isRetractedAtSafeY = true;
            currentRetractedY = barSafeY;
        }

        const auto checkAxialChuckAndLimits = [&](double headX, double headY, const std::string &ctx) -> std::optional<std::string> {
            if (!std::isfinite(headX) || !std::isfinite(headY)) {
                return std::string("Non-finite coordinate at ") + ctx;
            }
            if (headX > opts.maxAxialXMm + 1e-6 || headX < -500.0) {
                return "AxisLimits safety gate: axial coordinate " + fmtNum(headX, 3) +
                       " mm exceeds maxAxialXMm (" + fmtNum(opts.maxAxialXMm, 2) + " mm) at " + ctx;
            }
            if (headY > opts.maxVerticalYMm + 1e-6) {
                return "AxisLimits safety gate: vertical coordinate " + fmtNum(headY, 3) +
                       " mm exceeds maxVerticalYMm (" + fmtNum(opts.maxVerticalYMm, 2) + " mm) at " + ctx;
            }
            if (opts.enableChuckAvoid) {
                if (opts.headChuckDeadZoneMm > 0.0 && headX < opts.headChuckDeadZoneMm - 1e-6) {
                    return "ChuckAvoid safety gate: toolpath X=" + fmtNum(headX, 3) +
                           " mm enters head chuck dead-zone [0, " + fmtNum(opts.headChuckDeadZoneMm, 2) + "] mm at " + ctx;
                }
                if (r.stock) {
                    if (opts.tailChuckDeadZoneMm > 0.0 &&
                        headX > r.stock->lengthMm - opts.tailChuckDeadZoneMm + 1e-6) {
                        return "ChuckAvoid safety gate: toolpath X=" + fmtNum(headX, 3) +
                               " mm enters tail chuck dead-zone [" +
                               fmtNum(r.stock->lengthMm - opts.tailChuckDeadZoneMm, 2) + ", " +
                               fmtNum(r.stock->lengthMm, 2) + "] mm at " + ctx;
                    }
                    if (headX > r.stock->lengthMm + 1e-3) {
                        return "ChuckAvoid safety gate: toolpath X=" + fmtNum(headX, 3) +
                               " mm exceeds stock bar length " + fmtNum(r.stock->lengthMm, 2) + " mm at " + ctx;
                    }
                }
            }
            return std::nullopt;
        };

        const int repeats = r.stock ? std::max(1, r.stock->repeats) : 1;
        for (int repeat = 0; repeat < repeats; ++repeat) {
            if (repeat > 0) {
                if (const auto parkErr = emitParkForBarReload(
                        barSafeY,
                        "BAR RELOAD PAUSE BEFORE REPEAT " + std::to_string(repeat + 1) + "/" +
                            std::to_string(repeats))) {
                    return Result<std::string, std::string>::err(*parkErr);
                }
            }
            emitComment("--- BAR REPEAT " + std::to_string(repeat + 1) + "/" + std::to_string(repeats) + " ---");
            if (!opts.perBarProbingMacro.empty()) {
                emitComment("CUSTOM BAR-START / PROBING MACRO");
                std::istringstream macroStream(opts.perBarProbingMacro);
                std::string macroLine;
                while (std::getline(macroStream, macroLine)) {
                    while (!macroLine.empty() && (macroLine.back() == '\r' || macroLine.back() == ' ')) {
                        macroLine.pop_back();
                    }
                    if (!macroLine.empty()) {
                        emitLine(macroLine);
                    }
                }
            }
            for (const auto &entry : effectiveOrder) {
                const std::size_t pIdx = placementIdx.at(entry.placementId);
                const auto &pl = r.placementItems[pIdx];
                const JobSourceProvenance *currProv =
                    provByPart.contains(entry.contour.partId) ? provByPart.at(entry.contour.partId) : nullptr;
                const auto &currPath = *contourPathByRef.at(entry.contour);
                const auto &profile = sourcePathsByPart.at(entry.contour.partId)->profile;
                const ContourVectorProfile *currVec =
                    (currProv && currProv->contourVectors) ? &*currProv->contourVectors : nullptr;
                const auto mergeIt = internalMergeByKey.find({pl.id, entry.contour.localId});
                const ResultMergeGroup *internalMergeGroup =
                    (mergeIt != internalMergeByKey.end()) ? mergeIt->second : nullptr;

                std::vector<std::vector<PostSample>> subChains;
                if (pIdx > 0 && (pl.coEdgeWithPrev || pl.islandCoEdgeWithPrev)) {
                    const auto currStartIds = facingCutoffLocalIds(currProv, pl, false);
                    if (std::find(currStartIds.begin(), currStartIds.end(), entry.contour.localId) != currStartIds.end()) {
                        if (pl.coEdgeWithPrev) {
                            ++audit.suppressedIdenticalCutoffs;
                            emitComment("CO-EDGE IDENTICAL SUPPRESSED: placement=" + pl.id +
                                        " contour=" + entry.contour.localId);
                            continue;
                        }
                        ++audit.decomposedIslandCutoffs;
                        const auto sampledCurr = sampleContourInStockFrame(pl, currPath, profile, currVec);
                        if (sampledCurr.isErr()) {
                            return Result<std::string, std::string>::err(sampledCurr.error());
                        }
                        const auto &prevPl = r.placementItems[pIdx - 1];
                        const JobSourceProvenance *prevProv =
                            provByPart.contains(prevPl.partId) ? provByPart.at(prevPl.partId) : nullptr;
                        const auto prevEndIds = facingCutoffLocalIds(prevProv, prevPl, true);
                        std::vector<std::vector<Vec3>> prevPolys;
                        if (!prevEndIds.empty() && prevProv) {
                            const ContourVectorProfile *prevVec =
                                prevProv->contourVectors ? &*prevProv->contourVectors : nullptr;
                            for (const auto &prevEndId : prevEndIds) {
                                const ContourRef prevRef{prevPl.partId, prevProv->topologyEpoch, prevEndId};
                                if (!contourPathByRef.contains(prevRef)) continue;
                                const auto sampledPrev = sampleContourInStockFrame(
                                    prevPl, *contourPathByRef.at(prevRef),
                                    sourcePathsByPart.at(prevPl.partId)->profile, prevVec);
                                if (sampledPrev.isErr()) {
                                    return Result<std::string, std::string>::err(sampledPrev.error());
                                }
                                std::vector<Vec3> poly;
                                for (const auto &ps : sampledPrev.value()) {
                                    if (ps.role == CamPathRole::Cut || ps.role == CamPathRole::Engrave) {
                                        poly.push_back(ps.stockPos);
                                    }
                                }
                                if (poly.size() >= 2) prevPolys.push_back(std::move(poly));
                            }
                        }
                        if (!prevPolys.empty()) {
                            const auto minDistToAnyPrev = [&](const Vec3 &pos) {
                                double best = std::numeric_limits<double>::infinity();
                                for (const auto &poly : prevPolys) {
                                    best = std::min(best, distToPolyline(pos, poly));
                                }
                                return best;
                            };
                            const double islandTol =
                                std::max(0.08, r.stock ? r.stock->coEdgeAccuracy.islandCoEdgeAccuracyMm : 0.08);
                            std::vector<std::vector<PostSample>> runs;
                            for (const auto &ps : sampledCurr.value()) {
                                if (ps.role != CamPathRole::Cut && ps.role != CamPathRole::Engrave &&
                                    ps.role != CamPathRole::MicrojointGap) {
                                    continue;
                                }
                                if (minDistToAnyPrev(ps.stockPos) <= islandTol) {
                                    if (!runs.empty() && !runs.back().empty()) runs.emplace_back();
                                    continue;
                                }
                                if (runs.empty()) runs.emplace_back();
                                runs.back().push_back(ps);
                            }
                            for (auto &run : runs) {
                                while (!run.empty() && run.front().role == CamPathRole::MicrojointGap) {
                                    run.erase(run.begin());
                                }
                                while (!run.empty() && run.back().role == CamPathRole::MicrojointGap) {
                                    run.pop_back();
                                }
                            }
                            std::erase_if(runs, [](const auto &v) { return v.size() < 2; });
                            if (currPath.closed && runs.size() >= 2 &&
                                (runs.back().back().stockPos - runs.front().front().stockPos).length() <= 0.25) {
                                auto merged = runs.back();
                                merged.insert(merged.end(), runs.front().begin() + 1, runs.front().end());
                                runs.front() = std::move(merged);
                                runs.pop_back();
                            }
                            if (pl.islandToolpath == IslandToolpathMode::TripleCut && !runs.empty()) {
                                while (runs.size() < 3) {
                                    std::size_t longestIdx = 0;
                                    double longestLen = 0.0;
                                    for (std::size_t k = 0; k < runs.size(); ++k) {
                                        double len = 0.0;
                                        for (std::size_t m = 0; m + 1 < runs[k].size(); ++m) {
                                            len += (runs[k][m + 1].stockPos - runs[k][m].stockPos).length();
                                        }
                                        if (len > longestLen) {
                                            longestLen = len;
                                            longestIdx = k;
                                        }
                                    }
                                    if (runs[longestIdx].size() < 3 || longestLen < 2.0) break;
                                    std::size_t mid = runs[longestIdx].size() / 2;
                                    while (mid + 1 < runs[longestIdx].size() &&
                                           runs[longestIdx][mid].role == CamPathRole::MicrojointGap) {
                                        ++mid;
                                    }
                                    if (runs[longestIdx][mid].role == CamPathRole::MicrojointGap) {
                                        mid = runs[longestIdx].size() / 2;
                                        while (mid > 1 && runs[longestIdx][mid].role == CamPathRole::MicrojointGap) {
                                            --mid;
                                        }
                                    }
                                    if (mid == 0 || mid + 1 >= runs[longestIdx].size() ||
                                        runs[longestIdx][mid].role == CamPathRole::MicrojointGap) {
                                        break;
                                    }
                                    std::vector<PostSample> firstHalf(
                                        runs[longestIdx].begin(), runs[longestIdx].begin() + mid + 1);
                                    std::vector<PostSample> secondHalf(
                                        runs[longestIdx].begin() + mid, runs[longestIdx].end());
                                    std::reverse(secondHalf.begin(), secondHalf.end());
                                    runs[longestIdx] = std::move(firstHalf);
                                    runs.insert(runs.begin() + longestIdx + 1, std::move(secondHalf));
                                }
                            } else if (pl.islandToolpath == IslandToolpathMode::ChainingCut && runs.size() >= 2) {
                                Vec3 cursor = prevPolys.back().back();
                                std::vector<bool> used(runs.size(), false);
                                std::vector<std::vector<PostSample>> ordered;
                                ordered.reserve(runs.size());
                                for (std::size_t s = 0; s < runs.size(); ++s) {
                                    std::size_t best = 0;
                                    bool rev = false;
                                    double bestD = std::numeric_limits<double>::infinity();
                                    for (std::size_t k = 0; k < runs.size(); ++k) {
                                        if (used[k]) continue;
                                        const double df = (runs[k].front().stockPos - cursor).length();
                                        const double db = (runs[k].back().stockPos - cursor).length();
                                        if (df < bestD) { bestD = df; best = k; rev = false; }
                                        if (db < bestD) { bestD = db; best = k; rev = true; }
                                    }
                                    used[best] = true;
                                    auto chosen = runs[best];
                                    if (rev) std::reverse(chosen.begin(), chosen.end());
                                    cursor = chosen.back().stockPos;
                                    ordered.push_back(std::move(chosen));
                                }
                                runs = std::move(ordered);
                            }
                            subChains = std::move(runs);
                            if (subChains.empty()) {
                                emitComment("CO-EDGE ISLAND FULLY SHARED (0 RESIDUAL): placement=" + pl.id +
                                            " contour=" + entry.contour.localId);
                                continue;
                            }
                        } else {
                            subChains.push_back(sampledCurr.value());
                        }
                    }
                }

                if (subChains.empty()) {
                    bool omitSharedRightLeads = false;
                    if (pIdx + 1 < r.placementItems.size() &&
                        (r.placementItems[pIdx + 1].coEdgeWithPrev || r.placementItems[pIdx + 1].islandCoEdgeWithPrev)) {
                        const auto currRightIds = facingCutoffLocalIds(currProv, pl, true);
                        omitSharedRightLeads =
                            (std::find(currRightIds.begin(), currRightIds.end(), entry.contour.localId) != currRightIds.end());
                    }
                    const auto sampled = sampleContourInStockFrame(pl, currPath, profile, currVec, omitSharedRightLeads);
                    if (sampled.isErr()) {
                        return Result<std::string, std::string>::err(sampled.error());
                    }
                    if (!sampled.value().empty()) {
                        subChains.push_back(sampled.value());
                    }
                }
                if (subChains.empty()) continue;

                std::string effectiveLayerId = currPath.layerId;
                if (internalMergeGroup) {
                    ++audit.mergedInternalCutoffs;
                    if (internalMergeGroup->changeCutoffLayer && !internalMergeGroup->cutoffLayerId.empty()) {
                        effectiveLayerId = internalMergeGroup->cutoffLayerId;
                    }
                    for (auto &sc : subChains) {
                        injectMergeMicrojoints(sc, *internalMergeGroup);
                    }
                }

                const CamLayer *layer =
                    layerById.contains(effectiveLayerId) ? layerById.at(effectiveLayerId) : nullptr;
                const CamContour *camContour =
                    camContourByKey.contains({entry.contour.partId, entry.contour.localId})
                        ? camContourByKey.at({entry.contour.partId, entry.contour.localId})
                        : nullptr;
                const bool isMark =
                    (!internalMergeGroup && currPath.intent == LayerIntent::Engrave) ||
                    (layer && layer->intent == LayerIntent::Engrave) ||
                    (!internalMergeGroup && camContour && camContour->kind == ContourKind::Mark);
                std::string roleTag = "HOLE";
                if (isMark) {
                    roleTag = "MARK";
                } else if (camContour && camContour->kind == ContourKind::Cutoff) {
                    roleTag = "OUTER_CUTOFF";
                } else if (nestedHolesByPart[entry.contour.partId].contains(entry.contour.localId)) {
                    roleTag = "INNER_HOLE";
                }

                const double baseFeedMmMin = std::max(
                    1.0, (layer && layer->suggested.feedMmMin) ? *layer->suggested.feedMmMin
                                                               : (isMark ? 4500.0 : 3000.0));
                const double basePowerW = std::max(
                    1.0, (layer && layer->suggested.powerW) ? *layer->suggested.powerW
                                                            : (isMark ? 300.0 : 2000.0));
                const double basePierceMs = isMark
                    ? 0.0
                    : std::max(0.0, (layer && layer->suggested.pierceMs) ? *layer->suggested.pierceMs : 150.0);

                // Synchronize thick flange root zone L_root = t_w + N*R + 2*x to Layer 2 for unsplit H-beam/T-steel with R > 0
                struct LayeredSubChain {
                    std::vector<PostSample> samples;
                    std::string layerId;
                };
                std::vector<LayeredSubChain> layeredChains;
                const CamLayer *rootLayer2Ptr =
                    layerById.contains(layerId(2))
                        ? layerById.at(layerId(2))
                        : (opts.hBeamRootLayer2 ? &*opts.hBeamRootLayer2 : nullptr);
                bool splitHBeamFlangeRoot = false;
                if (!internalMergeGroup && !isMark && roleTag == "OUTER_CUTOFF" &&
                    effectiveLayerId == layerId(1) &&
                    (profile.kind == CamProfileKind::HBeam || profile.kind == CamProfileKind::TSteel) &&
                    camOpenWebFilletRadiusMm(profile) > 0.0 &&
                    (!rootLayer2Ptr || rootLayer2Ptr->intent == LayerIntent::Cut) &&
                    !currPath.segments.empty()) {
                    const auto firstFace = std::visit([](const auto &c) { return c.start.face; },
                                                      currPath.segments.front().curve);
                    const bool isFlange = (firstFace == CamFace::Top || firstFace == CamFace::Bottom);
                    const bool alreadyDifferentiated = (currProv && currProv->hasAppliedProcessLabels);
                    splitHBeamFlangeRoot = isFlange && !alreadyDifferentiated;
                }

                if (splitHBeamFlangeRoot) {
                    const double rootHalfZ = 0.5 * hBeamRootZoneWidthMm(profile, opts.hBeamProcessLabels, true);
                    const auto sampleLocalZ = [&](const Vec3 &stockPt) -> double {
                        const Vec3 unshifted{stockPt.x - pl.offsetMm, stockPt.y, stockPt.z};
                        return rotateXDeg(unshifted, -pl.rotationDeg).z;
                    };
                    const auto lerpSample = [&](const PostSample &a, const PostSample &b, double t) -> PostSample {
                        PostSample s;
                        s.role = a.role;
                        s.stockPos = a.stockPos + (b.stockPos - a.stockPos) * t;
                        Vec3 n = a.stockNormal + (b.stockNormal - a.stockNormal) * t;
                        const double len = std::hypot(n.y, n.z);
                        s.stockNormal = len > 1e-12 ? Vec3{0.0, n.y / len, n.z / len} : a.stockNormal;
                        s.localNormalAbsX = std::max(a.localNormalAbsX, b.localNormalAbsX);
                        return s;
                    };
                    for (const auto &sc : subChains) {
                        if (sc.size() < 2 || rootHalfZ <= 1e-4) {
                            layeredChains.push_back({sc, effectiveLayerId});
                            continue;
                        }
                        auto appendSeg = [&](const PostSample &pA, const PostSample &pB, const std::string &lid) {
                            if ((pB.stockPos - pA.stockPos).length() < 1e-6) return;
                            if (!layeredChains.empty() && layeredChains.back().layerId == lid &&
                                !layeredChains.back().samples.empty() &&
                                (layeredChains.back().samples.back().stockPos - pA.stockPos).length() <= 1e-5) {
                                layeredChains.back().samples.push_back(pB);
                            } else {
                                layeredChains.push_back({{pA, pB}, lid});
                            }
                        };
                        for (std::size_t k = 1; k < sc.size(); ++k) {
                            const PostSample &a = sc[k - 1];
                            const PostSample &b = sc[k];
                            if (a.role != CamPathRole::Cut || b.role != CamPathRole::Cut) {
                                appendSeg(a, b, effectiveLayerId);
                                continue;
                            }
                            const double za = sampleLocalZ(a.stockPos);
                            const double zb = sampleLocalZ(b.stockPos);
                            const double dz = zb - za;
                            std::vector<double> cuts{0.0, 1.0};
                            if (std::abs(dz) > 1e-9) {
                                for (double bound : {-rootHalfZ, rootHalfZ}) {
                                    const double t = (bound - za) / dz;
                                    if (t > 1e-7 && t < 1.0 - 1e-7) cuts.push_back(t);
                                }
                            }
                            std::sort(cuts.begin(), cuts.end());
                            for (std::size_t ci = 1; ci < cuts.size(); ++ci) {
                                const double t0 = cuts[ci - 1], t1 = cuts[ci];
                                if (t1 - t0 <= 1e-8) continue;
                                const double zMid = za + dz * (0.5 * (t0 + t1));
                                const std::string lid = (std::abs(zMid) <= rootHalfZ + 1e-6)
                                    ? layerId(2)
                                    : effectiveLayerId;
                                const PostSample pA = (t0 <= 1e-9) ? a : lerpSample(a, b, t0);
                                const PostSample pB = (t1 >= 1.0 - 1e-9) ? b : lerpSample(a, b, t1);
                                appendSeg(pA, pB, lid);
                            }
                        }
                    }
                } else {
                    for (auto &sc : subChains) {
                        layeredChains.push_back({std::move(sc), effectiveLayerId});
                    }
                }

                std::size_t contourSamples = 0;
                for (std::size_t subIdx = 0; subIdx < layeredChains.size(); ++subIdx) {
                    const auto &chain = layeredChains[subIdx].samples;
                    const std::string &subLayerId = layeredChains[subIdx].layerId;
                    if (chain.empty()) continue;
                    const CamLayer *subLayer =
                        (subLayerId == layerId(2) && rootLayer2Ptr)
                            ? rootLayer2Ptr
                            : (layerById.contains(subLayerId) ? layerById.at(subLayerId) : layer);
                    const double feedMmMin = std::max(
                        1.0, (subLayer && subLayer->suggested.feedMmMin)
                                 ? *subLayer->suggested.feedMmMin
                                 : (subLayerId == layerId(2) ? std::max(1.0, baseFeedMmMin * 0.65) : baseFeedMmMin));
                    const double powerW = std::max(
                        1.0, (subLayer && subLayer->suggested.powerW)
                                 ? *subLayer->suggested.powerW
                                 : basePowerW);
                    const double pierceMs = isMark
                        ? 0.0
                        : std::max(0.0, (subLayer && subLayer->suggested.pierceMs)
                                            ? *subLayer->suggested.pierceMs
                                            : basePierceMs);
                    const double powerPct = std::clamp(powerW / 30.0, 1.0, 100.0);

                    if (internalMergeGroup) {
                        emitComment("MERGE GROUP INTERNAL CUTOFF: group=" + internalMergeGroup->id);
                    }
                    emitComment("CONTOUR result=" + r.id + " rep=" + std::to_string(repeat) +
                                " pl=" + pl.id + " id=" + entry.contour.localId +
                                (layeredChains.size() > 1 ? (" sub=" + std::to_string(subIdx + 1)) : "") +
                                " ROLE=" + roleTag + " LAYER=" + subLayerId +
                                " INTENT=" + (isMark ? "ENGRAVE" : "CUT") +
                                " FEED=" + fmtNum(feedMmMin, 1) +
                                " POWER_W=" + fmtNum(powerW, 1) +
                                " PIERCE_MS=" + fmtNum(pierceMs, 1));

                    const double rawStartA = rawChuckDegForNormal(chain.front().stockNormal);
                    const bool hadPrevRapidA = hasCurrentA;
                    const double prevRapidA = currentA;
                    double startA = hasCurrentA ? unwrapAngleDeg(currentA, rawStartA) : rawStartA;
                    if (hasCurrentA && std::abs(startA - currentA) > 180.0 + 1e-6) {
                        return Result<std::string, std::string>::err(
                            "Rotary unwrapping error on rapid transition");
                    }

                    // Pre-check continuous rotary excursion across this contour chain
                    if (opts.enableRotaryAngleLimit) {
                        double simA = startA;
                        double minDelta = 0.0;
                        double maxDelta = 0.0;
                        for (const auto &ps : chain) {
                            simA = unwrapAngleDeg(simA, rawChuckDegForNormal(ps.stockNormal));
                            const double rel = simA - startA;
                            minDelta = std::min(minDelta, rel);
                            maxDelta = std::max(maxDelta, rel);
                        }
                        auto fitsWindow = [&](double candStartA) -> bool {
                            const double c0 = rotSign * (candStartA + minDelta);
                            const double c1 = rotSign * (candStartA + maxDelta);
                            const double lo = std::min(c0, c1);
                            const double hi = std::max(c0, c1);
                            return lo >= opts.minRotaryDeg - 1e-6 && hi <= opts.maxRotaryDeg + 1e-6;
                        };
                        if (!fitsWindow(startA)) {
                            if (opts.autoUnwindAtSafeY) {
                                int bestTurns = 0;
                                bool foundTurn = false;
                                for (int turns = 1; turns <= 32 && !foundTurn; ++turns) {
                                    for (int sgn : {-1, 1}) {
                                        const double cand = startA + 360.0 * static_cast<double>(sgn * turns);
                                        if (fitsWindow(cand)) {
                                            bestTurns = sgn * turns;
                                            foundTurn = true;
                                            break;
                                        }
                                    }
                                }
                                if (!foundTurn) {
                                    return Result<std::string, std::string>::err(
                                        "RotaryAngleLimit safety gate: continuous contour sweep (" +
                                        fmtNum(maxDelta - minDelta, 1) +
                                        " deg) cannot fit within [" + fmtNum(opts.minRotaryDeg, 1) +
                                        ", " + fmtNum(opts.maxRotaryDeg, 1) + "] deg");
                                }
                                startA += 360.0 * static_cast<double>(bestTurns);
                                ++audit.rotaryUnwindCount;
                                emitComment("ROTARY AUTO-UNWIND AT SAFE_Y BY " +
                                            std::to_string(bestTurns * 360) + " DEG");
                            } else {
                                return Result<std::string, std::string>::err(
                                    "RotaryAngleLimit safety gate: commanded rotary angle exceeds [" +
                                    fmtNum(opts.minRotaryDeg, 1) + ", " + fmtNum(opts.maxRotaryDeg, 1) +
                                    "] deg on placement " + pl.id + " contour " + entry.contour.localId);
                            }
                        }
                    }

                    hasCurrentA = true;
                    currentA = startA;

                    const Vec3 startRot = rotateXDeg(chain.front().stockPos, currentA);
                    const double contourMaxR = std::max(
                        barMaxRadius, std::hypot(chain.front().stockPos.y, chain.front().stockPos.z));
                    const double safeY = std::max(barSafeY, contourMaxR + opts.safeHeightMm);
                    const bool startsWithGap = (chain.front().role == CamPathRole::MicrojointGap);
                    const double pierceY = startRot.y + ((isMark || startsWithGap) ? opts.cuttingHeightMm : opts.pierceHeightMm);
                    const double cutY0 = startRot.y + opts.cuttingHeightMm;

                    if (const auto limErr = checkAxialChuckAndLimits(startRot.x, std::max({safeY, pierceY, cutY0}),
                                                                     pl.id + "/" + entry.contour.localId + " entry")) {
                        return Result<std::string, std::string>::err(*limErr);
                    }

                    // Safe retract -> XYZA index above bounding cylinder (subdividing >45 deg rotary turns to avoid 180 deg ambiguity) -> descend to pierce/cut standoff
                    if (!isRetractedAtSafeY || std::abs(currentRetractedY - safeY) > 1e-6) {
                        emitLine("G0 " + fmtAxis(opts.verticalAxis, safeY));
                    }
                    const double rapidDeltaA = startA - prevRapidA;
                    const int rapidRotSteps = (hadPrevRapidA && std::abs(rapidDeltaA) > 45.0)
                        ? std::max(2, static_cast<int>(std::ceil(std::abs(rapidDeltaA) / 45.0)))
                        : 1;
                    for (int rStep = 1; rStep < rapidRotSteps; ++rStep) {
                        const double midA = prevRapidA + rapidDeltaA * (static_cast<double>(rStep) / static_cast<double>(rapidRotSteps));
                        emitLine("G0 " + fmtAxis(opts.verticalAxis, safeY) + " " +
                                 fmtAxis(opts.rotaryAxis, rotSign * midA));
                    }
                    emitLine("G0 " + fmtAxis(opts.axialAxis, startRot.x) + " " +
                             fmtAxis(opts.verticalAxis, safeY) + " " +
                             fmtAxis(opts.transverseAxis, startRot.z) + " " +
                             fmtAxis(opts.rotaryAxis, rotSign * currentA));
                    emitLine("G0 " + fmtAxis(opts.verticalAxis, pierceY));
                    isRetractedAtSafeY = false;

                    const std::string &gasOn = isMark ? opts.gasMarkOnCode : opts.gasCutOnCode;
                    const std::string &gasOff = isMark ? opts.gasMarkOffCode : opts.gasOffCode;
                    emitLine(gasOn);
                    if (opts.enableFlyCutFastSync && startsWithGap) {
                        emitLine("M64 P1");
                    }
                    bool beamGateOn = false;
                    if (startsWithGap) {
                        // Leading flycut link / gap starts at previous exit: position to cutY0 with gate OFF (never pierce previous kerf)
                        if (std::abs(pierceY - cutY0) > 1e-6) {
                            emitLine("G0 " + fmtAxis(opts.verticalAxis, cutY0));
                        }
                        emitLine("M67 E0 Q" + fmtNum(powerPct, 1));
                        beamGateOn = false;
                    } else if (!isMark && pierceMs > 1e-6) {
                        emitLine("M67 E0 Q100.0");
                        emitLine(opts.laserOnCode);
                        emitLine("G4 P" + fmtNum(pierceMs / 1000.0, 3));
                        if (std::abs(pierceY - cutY0) > 1e-6) {
                            emitLine("G1 " + fmtAxis(opts.verticalAxis, cutY0) +
                                     " F" + fmtNum(std::max(300.0, feedMmMin * 0.5), 1));
                        }
                        emitLine("M67 E0 Q" + fmtNum(powerPct, 1));
                        beamGateOn = true;
                    } else {
                        if (std::abs(pierceY - cutY0) > 1e-6) {
                            emitLine("G0 " + fmtAxis(opts.verticalAxis, cutY0));
                        }
                        emitLine("M67 E0 Q" + fmtNum(powerPct, 1));
                        emitLine(opts.laserOnCode);
                        beamGateOn = true;
                    }

                    bool emittedAnyContourG1 = false;
                    Vec4Motion lastEmitted{startRot.x, cutY0, startRot.z, rotSign * currentA};
                    std::vector<Vec4Motion> pendingRun{lastEmitted};
                    constexpr double kMaxRotaryStepDeg = 5.0;

                    auto flushPendingRun = [&](bool isContourFinalFlush) {
                        if (pendingRun.size() <= 1) {
                            pendingRun = {lastEmitted};
                            return;
                        }
                        // Step 1: Quantization + physical same-point deduplication (C1-05)
                        std::vector<Vec4Motion> dedup{pendingRun.front()};
                        dedup.reserve(pendingRun.size());
                        auto quantize = [&](double val) {
                            return std::round(val * quantScale) / quantScale;
                        };
                        for (std::size_t m = 1; m < pendingRun.size(); ++m) {
                            const Vec4Motion &prev = dedup.back();
                            const Vec4Motion &cand = pendingRun[m];
                            const bool isFinalContourPt = isContourFinalFlush && (m + 1 == pendingRun.size());
                            const bool sameQuant =
                                std::abs(quantize(cand.x) - quantize(prev.x)) < halfLsb &&
                                std::abs(quantize(cand.y) - quantize(prev.y)) < halfLsb &&
                                std::abs(quantize(cand.z) - quantize(prev.z)) < halfLsb &&
                                std::abs(quantize(cand.a) - quantize(prev.a)) < halfLsb;
                            const double dist3 = std::hypot(cand.x - prev.x, std::hypot(cand.y - prev.y, cand.z - prev.z));
                            const bool samePhys =
                                dist3 < std::max(1e-6, opts.samePointTolMm) &&
                                std::abs(cand.a - prev.a) < std::max(1e-5, halfLsb);
                            const bool forceKeepSingle = isFinalContourPt && !emittedAnyContourG1 && dedup.size() == 1;
                            if (!forceKeepSingle && (sameQuant || (!isFinalContourPt && samePhys))) {
                                ++audit.quantizedDuplicateFilteredMoves;
                                continue;
                            }
                            dedup.push_back(cand);
                        }

                        // Step 2: 4D Collinear Polyline Compression (C1-06, <= collinearTolMm)
                        std::vector<Vec4Motion> simplified;
                        if (!opts.enableCollinearFilter || opts.collinearTolMm <= 0.0 || dedup.size() <= 2) {
                            simplified = std::move(dedup);
                        } else {
                            const double tolSq = opts.collinearTolMm * opts.collinearTolMm;
                            simplified.push_back(dedup.front());
                            std::size_t anchor = 0;
                            while (anchor + 1 < dedup.size()) {
                                std::size_t bestEnd = anchor + 1;
                                const std::size_t maxProbe = std::min(dedup.size() - 1, anchor + 2048);
                                for (std::size_t probe = anchor + 2; probe <= maxProbe; ++probe) {
                                    // Never merge across > 45 deg rotary span so consecutive A words stay <= 45 deg
                                    if (std::abs(dedup[probe].a - dedup[anchor].a) > 45.0) break;
                                    bool allOnChord = true;
                                    for (std::size_t mid = anchor + 1; mid < probe; ++mid) {
                                        if (pointToSeg4DDistSq(dedup[mid], dedup[anchor], dedup[probe], degScaleMm) > tolSq) {
                                            allOnChord = false;
                                            break;
                                        }
                                    }
                                    if (allOnChord) {
                                        bestEnd = probe;
                                    } else {
                                        break;
                                    }
                                }
                                audit.collinearCollapsedMoves += (bestEnd - anchor - 1);
                                simplified.push_back(dedup[bestEnd]);
                                anchor = bestEnd;
                            }
                        }

                        // Step 3: Emit G1 with dynamic rotary angular velocity feed clamping (C1-02)
                        const double maxDegPerMin = opts.maxRotaryDegPerSec * 60.0;
                        for (std::size_t m = 1; m < simplified.size(); ++m) {
                            const Vec4Motion &prev = simplified[m - 1];
                            const Vec4Motion &cur = simplified[m];
                            const double ds = std::hypot(cur.x - prev.x, std::hypot(cur.y - prev.y, cur.z - prev.z));
                            const double dA = std::abs(cur.a - prev.a);
                            double effFeed = feedMmMin;
                            if (opts.maxRotaryDegPerSec > 0.0 && dA > 1e-6) {
                                if (ds > 1e-6) {
                                    const double rotLimitedFeed = ds * (maxDegPerMin / dA);
                                    if (rotLimitedFeed < effFeed - 1e-6) {
                                        effFeed = std::max(1.0, rotLimitedFeed);
                                        ++audit.rotaryFeedClampedMoves;
                                    }
                                } else if (maxDegPerMin < effFeed - 1e-6) {
                                    effFeed = std::max(1.0, maxDegPerMin);
                                    ++audit.rotaryFeedClampedMoves;
                                }
                            }
                            emitLine("G1 " + fmtAxis(opts.axialAxis, cur.x) + " " +
                                     fmtAxis(opts.verticalAxis, cur.y) + " " +
                                     fmtAxis(opts.transverseAxis, cur.z) + " " +
                                     fmtAxis(opts.rotaryAxis, cur.a) +
                                     " F" + fmtNum(effFeed, 1));
                            emittedAnyContourG1 = true;
                            lastEmitted = cur;
                        }
                        pendingRun = {lastEmitted};
                    };

                    for (std::size_t k = 0; k < chain.size(); ++k) {
                        const auto &ps = chain[k];
                        audit.maxAbsLocalNormalX = std::max(audit.maxAbsLocalNormalX, ps.localNormalAbsX);
                        ++audit.totalEvaluatedPoints;
                        ++contourSamples;

                        const bool gapSample = (ps.role == CamPathRole::MicrojointGap);
                        if (gapSample && beamGateOn) {
                            flushPendingRun(false);
                            emitComment("MICROJOINT GAP START");
                            if (opts.enableFlyMicrojoint) {
                                emitLine("M63 P5");
                            }
                            emitLine(opts.laserOffCode);
                            beamGateOn = false;
                        } else if (!gapSample && !beamGateOn) {
                            flushPendingRun(false);
                            emitComment("MICROJOINT GAP END");
                            emitLine(opts.laserOnCode);
                            if (opts.enableFlyMicrojoint) {
                                emitLine("M62 P5");
                            }
                            beamGateOn = true;
                        }

                        const double rawTargetA = rawChuckDegForNormal(ps.stockNormal);
                        const double targetA = unwrapAngleDeg(currentA, rawTargetA);
                        const double deltaA = targetA - currentA;
                        if (std::abs(deltaA) > 180.0 + 1e-6) {
                            return Result<std::string, std::string>::err(
                                "Rotary unwrapping step exceeded 180 deg");
                        }

                        // Subdivide sharp corner rotary sweeps (> 5 deg) into tight arc-locked steps (<0.14 mm chord sagitta)
                        const Vec3 prevStockPos = (k > 0) ? chain[k - 1].stockPos : ps.stockPos;
                        const int rotSteps = (k > 0 && std::abs(deltaA) > kMaxRotaryStepDeg)
                            ? std::max(2, static_cast<int>(std::ceil(std::abs(deltaA) / kMaxRotaryStepDeg)))
                            : 1;
                        const double prevStepA = currentA;
                        for (int step = 1; step <= rotSteps; ++step) {
                            const double u = static_cast<double>(step) / static_cast<double>(rotSteps);
                            const double interpA = prevStepA + u * deltaA;
                            const Vec3 interpStock = prevStockPos + (ps.stockPos - prevStockPos) * u;
                            const Vec3 rotPos = rotateXDeg(interpStock, interpA);
                            const double headX = rotPos.x;
                            const double headY = rotPos.y + opts.cuttingHeightMm;
                            const double headZ = rotPos.z;
                            const double cmdA = rotSign * interpA;
                            if (!std::isfinite(headX) || !std::isfinite(headY) ||
                                !std::isfinite(headZ) || !std::isfinite(cmdA)) {
                                audit.allCoordinatesFinite = false;
                                return Result<std::string, std::string>::err(
                                    "Non-finite 4-axis coordinate generated during G4 post-processing");
                            }
                            if (const auto limErr = checkAxialChuckAndLimits(
                                    headX, headY, pl.id + "/" + entry.contour.localId)) {
                                return Result<std::string, std::string>::err(*limErr);
                            }
                            if (opts.enableRotaryAngleLimit &&
                                (cmdA < opts.minRotaryDeg - 1e-6 || cmdA > opts.maxRotaryDeg + 1e-6)) {
                                return Result<std::string, std::string>::err(
                                    "RotaryAngleLimit safety gate: commanded rotary angle " + fmtNum(cmdA, 2) +
                                    " deg exceeds [" + fmtNum(opts.minRotaryDeg, 1) + ", " +
                                    fmtNum(opts.maxRotaryDeg, 1) + "] deg");
                            }
                            const double stepAbsDA = std::abs(interpA - currentA);
                            audit.maxAdjacentRotaryStepDeg =
                                std::max(audit.maxAdjacentRotaryStepDeg, stepAbsDA);
                            currentA = interpA;
                            pendingRun.push_back({headX, headY, headZ, cmdA});
                        }
                    }

                    flushPendingRun(true);

                    if (beamGateOn) {
                        emitLine(opts.laserOffCode);
                    }
                    if (opts.enableFlyCutFastSync && startsWithGap) {
                        emitLine("M65 P1");
                    }
                    emitLine("M67 E0 Q0");
                    emitLine(gasOff);
                    emitLine("G0 " + fmtAxis(opts.verticalAxis, safeY));
                    isRetractedAtSafeY = true;
                    currentRetractedY = safeY;
                }

                ++audit.emittedContours;
                if (splitHBeamFlangeRoot) {
                    for (const auto &lc : layeredChains) {
                        const CamLayer *subLayer =
                            (lc.layerId == layerId(2) && rootLayer2Ptr)
                                ? rootLayer2Ptr
                                : (layerById.contains(lc.layerId) ? layerById.at(lc.layerId) : layer);
                        const double subFeed = std::max(
                            1.0, (subLayer && subLayer->suggested.feedMmMin)
                                     ? *subLayer->suggested.feedMmMin
                                     : (lc.layerId == layerId(2) ? std::max(1.0, baseFeedMmMin * 0.65) : baseFeedMmMin));
                        const double subPower = std::max(
                            1.0, (subLayer && subLayer->suggested.powerW) ? *subLayer->suggested.powerW : basePowerW);
                        const double subPierce = isMark
                            ? 0.0
                            : std::max(0.0, (subLayer && subLayer->suggested.pierceMs) ? *subLayer->suggested.pierceMs : basePierceMs);
                        audit.contourRecords.push_back({
                            r.id,
                            repeat,
                            pl.id,
                            entry.contour.localId,
                            lc.layerId,
                            roleTag,
                            isMark ? LayerIntent::Engrave : LayerIntent::Cut,
                            subFeed,
                            subPower,
                            subPierce,
                            lc.samples.size()
                        });
                    }
                } else {
                    audit.contourRecords.push_back({
                        r.id,
                        repeat,
                        pl.id,
                        entry.contour.localId,
                        effectiveLayerId,
                        roleTag,
                        isMark ? LayerIntent::Engrave : LayerIntent::Cut,
                        baseFeedMmMin,
                        basePowerW,
                        basePierceMs,
                        contourSamples
                    });
                }
            }
        }
    }

    if (audit.emittedContours == 0) {
        return Result<std::string, std::string>::err(
            "G4 CamJob produced zero executable contours for NC post-processing");
    }
    if (!audit.allCoordinatesFinite || audit.maxAbsLocalNormalX >= 1e-9) {
        return Result<std::string, std::string>::err(
            "G4 post-processor pre-hardware gate failed coordinate/normal validation");
    }

    emitComment("PROGRAM END - SAFE RETRACT");
    emitLine(opts.laserOffCode);
    emitLine(opts.gasOffCode);
    if (opts.gasMarkOffCode != opts.gasOffCode) {
        emitLine(opts.gasMarkOffCode);
    }
    emitLine("M67 E0 Q0");
    emitLine("M65 P3");
    if (!isRetractedAtSafeY || std::abs(currentRetractedY - globalMaxSafeY) > 1e-6) {
        emitLine("G0 " + fmtAxis(opts.verticalAxis, globalMaxSafeY));
    }
    emitLine("G0 " + fmtAxis(opts.axialAxis, 0.0) + " " +
             fmtAxis(opts.verticalAxis, globalMaxSafeY) + " " +
             fmtAxis(opts.transverseAxis, 0.0));
    emitLine(opts.programEndCode);
    emitLine("%");

    if (outAudit) {
        *outAudit = std::move(audit);
    }
    return Result<std::string, std::string>::ok(out.str());
}

} // namespace ltc
