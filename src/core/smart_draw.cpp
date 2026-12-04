#include "smart_draw.h"
#include "tolerances.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <numbers>

namespace ltc {
namespace {

bool failFeature(std::string *error, const char *message) {
    if (error) *error = message;
    return false;
}

bool allFinite(std::initializer_list<double> values) {
    for (double v : values) {
        if (!std::isfinite(v)) return false;
    }
    return true;
}

bool validBranchShape(BranchShapeKind kind) {
    switch (kind) {
    case BranchShapeKind::Circle:
    case BranchShapeKind::Rectangle:
    case BranchShapeKind::Waist:
    case BranchShapeKind::Ellipse:
    case BranchShapeKind::NestedHole:
    case BranchShapeKind::RegularPolygon:
        return true;
    }
    return false;
}

bool validNestedHoleShape(NestedHoleShapeKind kind) {
    switch (kind) {
    case NestedHoleShapeKind::Circular:
    case NestedHoleShapeKind::Square:
    case NestedHoleShapeKind::Elliptical:
    case NestedHoleShapeKind::Stadium:
        return true;
    }
    return false;
}

bool validVGrooveKind(VGrooveKind kind) {
    switch (kind) {
    case VGrooveKind::Sharp:
    case VGrooveKind::Round:
    case VGrooveKind::Left90:
    case VGrooveKind::Right90:
    case VGrooveKind::CutBottom:
    case VGrooveKind::BottomReleaseHole:
        return true;
    }
    return false;
}

} // namespace

SmartFeatureKind SmartDrawFeature::kind() const {
    if (std::holds_alternative<SmartBranchHole>(data)) return SmartFeatureKind::BranchHole;
    if (std::holds_alternative<SmartSharpVGroove>(data)) return SmartFeatureKind::SharpVGroove;
    if (std::holds_alternative<SmartPlaneCut>(data)) return SmartFeatureKind::PlaneCut;
    return SmartFeatureKind::ArcEnd;
}

bool SmartDrawFeature::isMarkFeature() const {
    if (const auto *b = std::get_if<SmartBranchHole>(&data)) {
        if (b->isMark) return true;
        if (b->shape == BranchShapeKind::NestedHole && !b->nestedHoles.empty()) {
            return std::all_of(b->nestedHoles.begin(), b->nestedHoles.end(),
                               [](const SmartNestedHoleItem &it) { return it.isMark; });
        }
        return false;
    }
    if (const auto *v = std::get_if<SmartSharpVGroove>(&data)) return v->isMark;
    return false;
}

std::size_t smartFeatureInstanceCount(const SmartDrawFeature &feature) {
    if (const auto *b = std::get_if<SmartBranchHole>(&feature.data)) {
        const std::size_t subCount = (b->shape == BranchShapeKind::NestedHole)
            ? std::max<std::size_t>(1, b->nestedHoles.size())
            : 1u;
        if (!b->arrayEnabled) return subCount;
        if (b->arrangeByXY || b->globalXYArray) {
            if (b->arrayCountX < 1 || b->arrayCountY < 1) return 0;
            return subCount * static_cast<std::size_t>(b->arrayCountX) *
                   static_cast<std::size_t>(b->arrayCountY);
        }
        if (b->axialCount < 1 || b->rotaryCount < 1) return 0;
        return subCount * static_cast<std::size_t>(b->axialCount) *
               static_cast<std::size_t>(b->rotaryCount);
    }
    if (const auto *v = std::get_if<SmartSharpVGroove>(&feature.data)) {
        if (!v->arrayEnabled) return 1;
        if (v->axialCount < 1) return 0;
        return static_cast<std::size_t>(v->axialCount);
    }
    return 1;
}

Vec3 smartPlaneCutNormal(const SmartPlaneCut &cut) {
    constexpr double kDegToRad = std::numbers::pi / 180.0;
    const double rx = cut.rxDeg * kDegToRad;
    const double ry = cut.ryDeg * kDegToRad;
    const double rz = cut.rzDeg * kDegToRad;

    const double x1 = std::cos(rz);
    const double y1 = std::sin(rz);

    const double x2 = std::cos(ry) * x1;
    const double y2 = y1;
    const double z2 = -std::sin(ry) * x1;

    const double x3 = x2;
    const double y3 = std::cos(rx) * y2 - std::sin(rx) * z2;
    const double z3 = std::sin(rx) * y2 + std::cos(rx) * z2;
    return Vec3{x3, y3, z3};
}

TubeProfile tubeProfileFromCam(const CamProfile &profile) {
    TubeProfile out;
    switch (profile.kind) {
    case CamProfileKind::Circle: out.type = ProfileType::Round; break;
    case CamProfileKind::Square: out.type = ProfileType::Square; break;
    case CamProfileKind::Rectangle: out.type = ProfileType::Rectangular; break;
    case CamProfileKind::Ellipse: out.type = ProfileType::Ellipse; break;
    case CamProfileKind::Stadium: out.type = ProfileType::Stadium; break;
    case CamProfileKind::Angle: out.type = ProfileType::Angle; break;
    case CamProfileKind::Channel: out.type = ProfileType::Channel; break;
    case CamProfileKind::HBeam: out.type = ProfileType::HBeam; break;
    case CamProfileKind::HotRolledAngle: out.type = ProfileType::HotRolledAngle; break;
    case CamProfileKind::HotRolledChannel: out.type = ProfileType::HotRolledChannel; break;
    case CamProfileKind::FlatSteel: out.type = ProfileType::FlatSteel; break;
    case CamProfileKind::CSteel: out.type = ProfileType::CSteel; break;
    case CamProfileKind::TSteel: out.type = ProfileType::TSteel; break;
    default: out.type = static_cast<ProfileType>(-1); break;
    }
    out.outerRadius = profile.diameterMm * 0.5;
    out.width = profile.widthMm;
    out.height = profile.heightMm;
    out.cornerRadius = profile.cornerRadiusMm;
    out.length = profile.lengthMm;
    out.wallThickness = profile.wallMm;
    out.webThickness = profile.webThicknessMm;
    out.tipRadius = profile.tipRadiusMm;
    out.flangeSlope = profile.flangeSlope;
    out.flangeLength = profile.flangeLengthMm;
    return out;
}

namespace {

template <typename Fn>
bool forAllNestedBoundaryPoints2D(const SmartNestedHoleItem &item, int angularSteps, Fn &&fn) {
    const double rad = item.rotationDeg * std::numbers::pi / 180.0;
    const double c = std::cos(rad);
    const double s = std::sin(rad);
    const auto emitLocal = [&](double ul, double vl) -> bool {
        return fn(item.centerXMm + ul * c - vl * s,
                  item.centerYMm + ul * s + vl * c);
    };

    const int nAng = std::max(24, angularSteps);
    if (item.kind == NestedHoleShapeKind::Circular) {
        const double r = 0.5 * item.diameterMm;
        for (int k = 0; k < nAng; ++k) {
            const double ang = (2.0 * std::numbers::pi * k) / nAng;
            if (!emitLocal(r * std::cos(ang), r * std::sin(ang))) return false;
        }
        return true;
    }
    if (item.kind == NestedHoleShapeKind::Elliptical) {
        const double rx = 0.5 * item.widthMm;
        const double ry = 0.5 * item.heightMm;
        for (int k = 0; k < nAng; ++k) {
            const double ang = (2.0 * std::numbers::pi * k) / nAng;
            if (!emitLocal(rx * std::cos(ang), ry * std::sin(ang))) return false;
        }
        return true;
    }

    const double hw = 0.5 * item.widthMm;
    const double hh = 0.5 * item.heightMm;
    const double cr = (item.kind == NestedHoleShapeKind::Stadium)
                          ? std::min(hw, hh)
                          : std::clamp(item.cornerRadiusMm, 0.0, std::min(hw, hh));
    const double ix = std::max(0.0, hw - cr);
    const double iy = std::max(0.0, hh - cr);
    const int qSteps = std::max(4, nAng / 8);
    const double signs[4][2] = {{+1.0, +1.0}, {-1.0, +1.0}, {-1.0, -1.0}, {+1.0, -1.0}};
    for (int q = 0; q < 4; ++q) {
        for (int k = 0; k <= qSteps; ++k) {
            const double ang = (0.5 * std::numbers::pi * q) + (0.5 * std::numbers::pi * k) / qSteps;
            if (!emitLocal(signs[q][0] * ix + cr * std::cos(ang),
                           signs[q][1] * iy + cr * std::sin(ang))) {
                return false;
            }
        }
    }
    const int eSteps = std::max(2, nAng / 16);
    for (int k = 1; k < eSteps; ++k) {
        const double t = -1.0 + (2.0 * k) / eSteps;
        if (ix > tol::coincident) {
            if (!emitLocal(t * ix, +hh) || !emitLocal(t * ix, -hh)) return false;
        }
        if (iy > tol::coincident) {
            if (!emitLocal(+hw, t * iy) || !emitLocal(-hw, t * iy)) return false;
        }
    }
    return true;
}

} // namespace

double nestedHoleArea2D(const SmartNestedHoleItem &item) {
    switch (item.kind) {
    case NestedHoleShapeKind::Circular: {
        const double r = std::max(0.0, 0.5 * item.diameterMm);
        return std::numbers::pi * r * r;
    }
    case NestedHoleShapeKind::Elliptical:
        return std::numbers::pi * std::max(0.0, 0.5 * item.widthMm) * std::max(0.0, 0.5 * item.heightMm);
    case NestedHoleShapeKind::Stadium: {
        const double w = std::max(0.0, item.widthMm);
        const double h = std::max(0.0, item.heightMm);
        const double r = 0.5 * std::min(w, h);
        const double span = std::max(0.0, std::max(w, h) - 2.0 * r);
        return std::numbers::pi * r * r + 2.0 * r * span;
    }
    case NestedHoleShapeKind::Square: {
        const double w = std::max(0.0, item.widthMm);
        const double h = std::max(0.0, item.heightMm);
        const double cr = std::clamp(item.cornerRadiusMm, 0.0, 0.5 * std::min(w, h));
        return w * h - (4.0 - std::numbers::pi) * cr * cr;
    }
    }
    return 0.0;
}

double nestedHoleSignedDistance2D(const SmartNestedHoleItem &item, double u, double v) {
    const double rad = item.rotationDeg * std::numbers::pi / 180.0;
    const double c = std::cos(rad);
    const double s = std::sin(rad);
    const double du = u - item.centerXMm;
    const double dv = v - item.centerYMm;
    const double ul = du * c + dv * s;
    const double vl = -du * s + dv * c;

    switch (item.kind) {
    case NestedHoleShapeKind::Circular:
        return std::hypot(ul, vl) - 0.5 * item.diameterMm;
    case NestedHoleShapeKind::Stadium: {
        if (item.widthMm >= item.heightMm) {
            const double r = 0.5 * item.heightMm;
            const double qx = std::max(0.0, std::abs(ul) - (0.5 * item.widthMm - r));
            return std::hypot(qx, vl) - r;
        }
        const double r = 0.5 * item.widthMm;
        const double qy = std::max(0.0, std::abs(vl) - (0.5 * item.heightMm - r));
        return std::hypot(ul, qy) - r;
    }
    case NestedHoleShapeKind::Square: {
        const double hw = 0.5 * item.widthMm;
        const double hh = 0.5 * item.heightMm;
        const double cr = std::clamp(item.cornerRadiusMm, 0.0, std::min(hw, hh));
        const double dx = std::abs(ul) - (hw - cr);
        const double dy = std::abs(vl) - (hh - cr);
        return std::hypot(std::max(dx, 0.0), std::max(dy, 0.0)) + std::min(std::max(dx, dy), 0.0) - cr;
    }
    case NestedHoleShapeKind::Elliptical: {
        const double rx = std::max(tol::coincident * 0.1, 0.5 * item.widthMm);
        const double ry = std::max(tol::coincident * 0.1, 0.5 * item.heightMm);
        double minDist = 1e30;
        constexpr int kSteps = 96;
        for (int k = 0; k < kSteps; ++k) {
            const double ang = (2.0 * std::numbers::pi * k) / kSteps;
            minDist = std::min(minDist, std::hypot(ul - rx * std::cos(ang), vl - ry * std::sin(ang)));
        }
        const double normSq = (ul * ul) / (rx * rx) + (vl * vl) / (ry * ry);
        return (normSq < 1.0) ? -minDist : minDist;
    }
    }
    return 1e30;
}

double nestedHoleBoundaryDistance2D(const SmartNestedHoleItem &item, double u, double v) {
    return std::abs(nestedHoleSignedDistance2D(item, u, v));
}

bool nestedHoleContainsPoint2D(const SmartNestedHoleItem &item, double u, double v, double eps) {
    if (item.kind == NestedHoleShapeKind::Elliptical) {
        const double rad = item.rotationDeg * std::numbers::pi / 180.0;
        const double c = std::cos(rad);
        const double s = std::sin(rad);
        const double du = u - item.centerXMm;
        const double dv = v - item.centerYMm;
        const double ul = du * c + dv * s;
        const double vl = -du * s + dv * c;
        const double rx = 0.5 * item.widthMm - eps;
        const double ry = 0.5 * item.heightMm - eps;
        if (rx <= 0.0 || ry <= 0.0) return false;
        const double nx = ul / rx;
        const double ny = vl / ry;
        return (nx * nx + ny * ny) <= 1.0;
    }
    return nestedHoleSignedDistance2D(item, u, v) <= -eps;
}

bool nestedHoleContainsOther2D(const SmartNestedHoleItem &outer, const SmartNestedHoleItem &inner) {
    if (nestedHoleArea2D(outer) <= nestedHoleArea2D(inner) + tol::coincident) {
        return false;
    }
    const double eps = tol::coincident;
    if (!nestedHoleContainsPoint2D(outer, inner.centerXMm, inner.centerYMm, eps)) {
        return false;
    }
    if (inner.kind == NestedHoleShapeKind::Circular && outer.kind != NestedHoleShapeKind::Elliptical) {
        return nestedHoleSignedDistance2D(outer, inner.centerXMm, inner.centerYMm) +
               0.5 * inner.diameterMm <= -eps;
    }
    return forAllNestedBoundaryPoints2D(inner, 180, [&](double uw, double vw) {
        return nestedHoleContainsPoint2D(outer, uw, vw, eps);
    });
}

bool nestedHolesAreCoincidentDuplicate(const SmartNestedHoleItem &a, const SmartNestedHoleItem &b) {
    if (std::hypot(a.centerXMm - b.centerXMm, a.centerYMm - b.centerYMm) > tol::gapClose) {
        return false;
    }
    if (std::abs(nestedHoleArea2D(a) - nestedHoleArea2D(b)) > 0.1) {
        return false;
    }
    const double dupTol = tol::duplicate * 2.5;
    const bool aOnB = forAllNestedBoundaryPoints2D(a, 72, [&](double uw, double vw) {
        return nestedHoleBoundaryDistance2D(b, uw, vw) <= dupTol;
    });
    if (!aOnB) return false;
    return forAllNestedBoundaryPoints2D(b, 72, [&](double uw, double vw) {
        return nestedHoleBoundaryDistance2D(a, uw, vw) <= dupTol;
    });
}

void recomputeNestedHoleContainment(std::vector<SmartNestedHoleItem> &items) {
    const int n = static_cast<int>(items.size());
    for (int i = 0; i < n; ++i) {
        int bestParent = -1;
        double bestArea = 1e30;
        for (int j = 0; j < n; ++j) {
            if (j == i) continue;
            if (nestedHoleContainsOther2D(items[static_cast<std::size_t>(j)],
                                          items[static_cast<std::size_t>(i)])) {
                const double a = nestedHoleArea2D(items[static_cast<std::size_t>(j)]);
                if (a < bestArea) {
                    bestArea = a;
                    bestParent = j;
                }
            }
        }
        items[static_cast<std::size_t>(i)].parentIndex = bestParent;
    }
}

std::string defaultSmartFeatureName(const SmartFeaturePayload &payload) {
    if (const auto *b = std::get_if<SmartBranchHole>(&payload)) {
        switch (b->shape) {
        case BranchShapeKind::Circle: return "Extrusion cut--Circle";
        case BranchShapeKind::Rectangle: return "Extrusion cut--Rectangle";
        case BranchShapeKind::Waist: return "Extrusion cut--Waist";
        case BranchShapeKind::Ellipse: return "Extrusion cut--Ellipse";
        case BranchShapeKind::NestedHole: return "Extrusion cut--Nested hole";
    case BranchShapeKind::RegularPolygon: return "Extrusion cut--Regular polygon";
        }
        return "Extrusion cut";
    }
    if (const auto *v = std::get_if<SmartSharpVGroove>(&payload)) {
        switch (v->grooveKind) {
        case VGrooveKind::Sharp: return "Extrusion cut--Sharp V-groove";
        case VGrooveKind::Round: return "Extrusion cut--Round V-groove";
        case VGrooveKind::Left90: return "Extrusion cut--Left 90 \xC2\xB0V groove";
        case VGrooveKind::Right90: return "Extrusion cut--Right 90 \xC2\xB0V groove";
        case VGrooveKind::CutBottom: return "Extrusion cut--Cut bottom V-groove";
        case VGrooveKind::BottomReleaseHole: return "Extrusion cut--Bottom release hole";
        }
        return "Extrusion cut--Sharp V-groove";
    }
    if (std::holds_alternative<SmartPlaneCut>(payload)) return "Extrusion cut--Cut";
    return "Extrusion cut--Arc tube top";
}

bool validateSmartDrawFeature(const SmartDrawFeature &feature,
                              const TubeProfile &baseProfile,
                              std::string *error) {
    if (error) error->clear();

    if (stockSectionKey(baseProfile).empty() ||
        !std::isfinite(baseProfile.length) || baseProfile.length <= 0.0) {
        return failFeature(error, "Base tube profile is invalid");
    }

    if (const auto *b = std::get_if<SmartBranchHole>(&feature.data)) {
        if (!allFinite({b->diameterMm, b->widthMm, b->heightMm, b->cornerRadiusMm,
                        b->extrusionLengthMm, b->xMm, b->yMm, b->zMm,
                        b->rxDeg, b->ryDeg, b->rzDeg,
                        b->axialPitchMm, b->rotaryStepDeg,
                        b->arrayOffsetXMm, b->arrayOffsetYMm})) {
            return failFeature(error, "Branch hole numeric parameters must be finite");
        }
        if (!validBranchShape(b->shape)) {
            return failFeature(error, "Unknown branch hole shape");
        }
        if (b->shape == BranchShapeKind::Circle) {
            if (b->diameterMm <= 0.0) {
                return failFeature(error, "Circle branch hole diameter must be positive");
            }
        } else if (b->shape == BranchShapeKind::RegularPolygon) {
            if (b->diameterMm <= 0.0) {
                return failFeature(error, "Regular polygon circumscribed diameter must be positive");
            }
            if (b->polygonSides < 3 || b->polygonSides > 12) {
                return failFeature(error, "Regular polygon sides must be in [3, 12]");
            }
            if (!std::isfinite(b->polygonRotationDeg) || std::abs(b->polygonRotationDeg) > 360.0) {
                return failFeature(error, "Regular polygon rotation must be within [-360, 360] deg");
            }
        } else if (b->shape == BranchShapeKind::NestedHole) {
            if (b->nestedHoles.empty() || b->nestedHoles.size() > 64) {
                return failFeature(error, "Nested hole feature requires 1..64 hole items");
            }
            for (std::size_t idx = 0; idx < b->nestedHoles.size(); ++idx) {
                const auto &item = b->nestedHoles[idx];
                if (!validNestedHoleShape(item.kind) ||
                    !allFinite({item.centerXMm, item.centerYMm, item.diameterMm,
                                item.widthMm, item.heightMm, item.cornerRadiusMm, item.rotationDeg}) ||
                    std::abs(item.rotationDeg) > 360.0 ||
                    item.parentIndex < -1 ||
                    item.parentIndex >= static_cast<int>(b->nestedHoles.size()) ||
                    item.parentIndex == static_cast<int>(idx)) {
                    return failFeature(error, "Nested hole item has invalid or non-finite parameters");
                }
                int walk = item.parentIndex;
                std::size_t steps = 0;
                while (walk >= 0 && steps <= b->nestedHoles.size()) {
                    if (walk == static_cast<int>(idx)) {
                        return failFeature(error, "Nested hole parent hierarchy contains a cycle");
                    }
                    walk = b->nestedHoles[static_cast<std::size_t>(walk)].parentIndex;
                    ++steps;
                }
                if (item.kind == NestedHoleShapeKind::Circular) {
                    if (item.diameterMm <= 0.0) {
                        return failFeature(error, "Nested circular hole diameter must be positive");
                    }
                } else {
                    if (item.widthMm <= 0.0 || item.heightMm <= 0.0) {
                        return failFeature(error, "Nested hole width and height must be positive");
                    }
                    if (item.kind == NestedHoleShapeKind::Square) {
                        const double maxC = 0.5 * std::min(item.widthMm, item.heightMm);
                        if (item.cornerRadiusMm < 0.0 || item.cornerRadiusMm >= maxC) {
                            return failFeature(error, "Nested square corner radius out of range");
                        }
                    }
                }
            }
            for (std::size_t i = 0; i < b->nestedHoles.size(); ++i) {
                for (std::size_t j = i + 1; j < b->nestedHoles.size(); ++j) {
                    if (nestedHolesAreCoincidentDuplicate(b->nestedHoles[i], b->nestedHoles[j])) {
                        return failFeature(error, "Duplicate coincident nested hole contours are not allowed");
                    }
                }
            }
        } else {
            if (b->widthMm <= 0.0 || b->heightMm <= 0.0) {
                return failFeature(error, "Branch hole width and height must be positive");
            }
            if (b->shape == BranchShapeKind::Rectangle) {
                const double maxCorner = 0.5 * std::min(b->widthMm, b->heightMm);
                if (b->cornerRadiusMm < 0.0 || b->cornerRadiusMm >= maxCorner) {
                    return failFeature(error, "Rectangle corner radius must be in [0, 0.5 * min(width, height))");
                }
            }
        }
        if (!b->throughAll && b->extrusionLengthMm <= 0.0) {
            return failFeature(error, "Extrusion length must be positive when Through all is disabled");
        }
        if (std::abs(b->rxDeg) > 360.0) {
            return failFeature(error, "Branch rotation Rx must be within [-360, 360] deg");
        }
        if (b->extrudeFromCenter) {
            if (std::abs(b->ryDeg) > 360.0 || std::abs(b->rzDeg) > 360.0) {
                return failFeature(error, "Branch rotation Ry/Rz must be within [-360, 360] deg");
            }
        } else if (std::abs(b->ryDeg) > 75.0 || std::abs(b->rzDeg) > 75.0) {
            return failFeature(error, "Oblique branch tilt Ry/Rz must be within [-75, 75] deg");
        }
        if (b->axialCount < 1 || b->axialCount > 64) {
            return failFeature(error, "Branch axial array count must be in [1, 64]");
        }
        if (b->rotaryCount < 1 || b->rotaryCount > 36) {
            return failFeature(error, "Branch rotary array count must be in [1, 36]");
        }
        if (b->arrayCountX < 1 || b->arrayCountX > 32 || b->arrayCountY < 1 || b->arrayCountY > 64) {
            return failFeature(error, "Branch X/Y array counts must be in [1, 32] and [1, 64]");
        }
        if (b->arrayEnabled) {
            if (b->arrangeByXY || b->globalXYArray) {
                if (b->arrayCountX > 1 && std::abs(b->arrayOffsetXMm) <= tol::coincident) {
                    return failFeature(error, "Branch X array offset must exceed coincidence tolerance");
                }
                if (b->arrayCountY > 1 && std::abs(b->arrayOffsetYMm) <= tol::coincident) {
                    return failFeature(error, "Branch Y array offset must exceed coincidence tolerance");
                }
            } else {
                if (b->axialCount > 1 && std::abs(b->axialPitchMm) <= tol::coincident) {
                    return failFeature(error, "Branch axial array pitch must exceed coincidence tolerance");
                }
                if (b->rotaryCount > 1 && std::abs(b->rotaryStepDeg) <= tol::angleDeg) {
                    return failFeature(error, "Branch rotary array step must exceed angular tolerance");
                }
            }
            if (smartFeatureInstanceCount(feature) > kMaxSmartDrawExpandedInstances) {
                return failFeature(error, "Expanded branch feature instances exceed 256");
            }
        }
        return true;
    }

    if (const auto *v = std::get_if<SmartSharpVGroove>(&feature.data)) {
        if (!validVGrooveKind(v->grooveKind)) {
            return failFeature(error, "Unknown V-groove kind");
        }
        if (!allFinite({v->xMm, v->vAngleDeg, v->bottomClearanceMm,
                        v->faceRotationDeg, v->axialPitchMm,
                        v->bendRadiusMm, v->bendKFactor,
                        v->leftAngleDeg, v->rightAngleDeg,
                        v->bottomInnerWidthXMm, v->bottomInnerLengthYMm,
                        v->bottomSideWidthWMm, v->bottomSideDepthDMm,
                        v->releaseWidthWMm, v->releaseHeightHMm, v->chamferRMm})) {
            return failFeature(error, "V-groove numeric parameters must be finite");
        }
        if (v->offsetCut || v->fmJoint) {
            return failFeature(error, "5-axis bevel/joint option (Offset cut / F/M joint) is unavailable in 4-axis mode (ADR-001)");
        }
        const double maxVAngle = (v->grooveKind == VGrooveKind::Sharp) ? 160.0 : 172.0 + 1e-9;
        if (v->vAngleDeg <= 10.0 || v->vAngleDeg >= maxVAngle) {
            return failFeature(error, "Sharp V-groove angle must be within valid 4-axis bounds");
        }
        if (v->bottomClearanceMm < 0.0 || (!v->isMark && v->bottomClearanceMm < 0.2 - 1e-9)) {
            return failFeature(error, "Cutting V-groove bottom clearance must be >= 0.2 mm (>= 0 mm for mark)");
        }
        if (std::abs(v->faceRotationDeg) > 360.0) {
            return failFeature(error, "Sharp V-groove face rotation must be within [-360, 360] deg");
        }
        if (v->bendKFactor <= 0.0 || v->bendKFactor > 1.0 + 1e-9) {
            return failFeature(error, "V-groove bend K-factor must be in (0, 1]");
        }
        if (v->grooveKind == VGrooveKind::Round && v->bendRadiusMm <= 0.0) {
            return failFeature(error, "Round V-groove bend radius must be positive");
        }
        if (v->grooveKind == VGrooveKind::CutBottom || v->grooveKind == VGrooveKind::BottomReleaseHole) {
            if (v->leftAngleDeg <= 0.0 || v->leftAngleDeg > 86.0 + 1e-9 ||
                v->rightAngleDeg <= 0.0 || v->rightAngleDeg > 86.0 + 1e-9) {
                return failFeature(error, "V-groove left/right angles must be within (0, 86] deg");
            }
            if (v->bottomInnerWidthXMm < 0.0 || v->bottomInnerLengthYMm < 0.0 ||
                v->bottomSideWidthWMm < 0.0 || v->bottomSideDepthDMm < 0.0) {
                return failFeature(error, "Bottom cut relief dimensions must be non-negative");
            }
        }
        if (v->grooveKind == VGrooveKind::BottomReleaseHole) {
            if ((!v->arcReleaseHole && v->releaseWidthWMm <= 0.0) ||
                v->releaseHeightHMm <= 0.0 || v->chamferRMm < 0.0) {
                return failFeature(error, "Bottom release hole width/height must be positive and chamfer >= 0");
            }
        }
        if (v->axialCount < 1 || v->axialCount > 32) {
            return failFeature(error, "Sharp V-groove axial array count must be in [1, 32]");
        }
        if (v->arrayEnabled && v->axialCount > 1 &&
            std::abs(v->axialPitchMm) <= tol::coincident) {
            return failFeature(error, "Sharp V-groove axial array pitch must exceed coincidence tolerance");
        }
        return true;
    }

    if (const auto *p = std::get_if<SmartPlaneCut>(&feature.data)) {
        if (!allFinite({p->xMm, p->yMm, p->zMm, p->rxDeg, p->ryDeg, p->rzDeg})) {
            return failFeature(error, "Plane cut numeric parameters must be finite");
        }
        if (std::abs(p->rxDeg) > 360.0 || std::abs(p->ryDeg) > 360.0 ||
            std::abs(p->rzDeg) > 360.0) {
            return failFeature(error, "Plane cut rotation angles must be within [-360, 360] deg");
        }
        const Vec3 normal = smartPlaneCutNormal(*p);
        if (!std::isfinite(normal.x) || std::abs(normal.x) < 0.25) {
            return failFeature(error, "Plane cut normal requires |nx| >= 0.25");
        }
        return true;
    }

    const auto &a = std::get<SmartArcEnd>(feature.data);
    if (!allFinite({a.radiusMm, a.centerOffsetMm, a.penetrationMm, a.rotateXDeg, a.tiltDeg})) {
        return failFeature(error, "Arc tube top numeric parameters must be finite");
    }
    if (std::abs(a.tiltDeg) > 75.0) {
        return failFeature(error, "Arc end mating tilt must be within [-75, 75] deg");
    }
    if (a.endProfileKind == EndCutProfileKind::ConcaveRhombus ||
        a.endProfileKind == EndCutProfileKind::ConvexRhombus) {
        if (a.penetrationMm <= tol::coincident) {
            return failFeature(error, "Rhombus end depth must be positive");
        }
    } else if (a.endProfileKind == EndCutProfileKind::ConvexArc) {
        if (a.radiusMm <= 1.0 || a.penetrationMm <= tol::coincident) {
            return failFeature(error, "Convex arc end radius and depth must be positive");
        }
    } else {
        if (a.radiusMm <= 1.0) {
            return failFeature(error, "Arc tube top radius must exceed 1.0 mm");
        }
        if (a.crownCutMode) {
            if (a.penetrationMm <= tol::coincident) {
                return failFeature(error, "Arc tube top interval L must be positive");
            }
        } else {
            // C187: an oblique mating cylinder (tilt off perpendicular) legitimately reaches deeper than -R:
            // its trace on the tube spans R / cos(tilt) axially, so the minimum interval is -R / cos(tilt) + 0.5 mm.
            const double cosTilt = std::cos(std::abs(a.tiltDeg) * std::numbers::pi / 180.0);
            const double reachMm = a.radiusMm / std::max(0.2588, cosTilt);
            if (a.penetrationMm <= -reachMm + 0.5) {
                return failFeature(error, "Arc tube top penetration must exceed -radius / cos(tilt) + 0.5 mm");
            }
            if (a.penetrationMm - reachMm >= baseProfile.length) {
                return failFeature(error, "Arc tube top cut would consume the whole tube length");
            }
        }
    }
    if (std::abs(a.rotateXDeg) > 360.0) {
        return failFeature(error, "Arc tube top rotation must be within [-360, 360] deg");
    }
    return true;
}

} // namespace ltc
