#include "railing_authoring.h"
#include "cam_surface.h"
#include "tolerances.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <sstream>

namespace ltc {
namespace {

constexpr double kDegToRad = std::numbers::pi / 180.0;
constexpr double kRadToDeg = 180.0 / std::numbers::pi;

bool setErr(std::string *err, const std::string &msg) {
    if (err) *err = msg;
    return false;
}

std::string formatRefNumber(double v) {
    if (!std::isfinite(v)) return "0";
    const double rounded = std::round(v * 100.0) / 100.0;
    char buf[64]{};
    std::snprintf(buf, sizeof(buf), "%.2f", rounded);
    std::string s(buf);
    while (s.size() > 1 && s.find('.') != std::string::npos && s.back() == '0') {
        s.pop_back();
    }
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}

double quickSectionSpanForEnd(const QuickCreateTubeSpec &tube) {
    if (tube.isCircle) return std::max(1.0, tube.diameterMm);
    return std::max(1.0, std::max(tube.widthMm, tube.heightMm));
}

double computeSingleEndDepth(const QuickCreateTubeSpec &tube,
                             QuickEndCutKind kind,
                             double bevelXDeg,
                             double bevelZDeg,
                             double arcDiaMm,
                             double explicitDepthMm) {
    const double span = quickSectionSpanForEnd(tube);
    const double ax = std::clamp(std::abs(bevelXDeg), 0.0, 75.0) * kDegToRad;
    const double az = std::clamp(std::abs(bevelZDeg), 0.0, 75.0) * kDegToRad;
    const double w = tube.isCircle ? tube.diameterMm : tube.widthMm;
    const double h = tube.isCircle ? tube.diameterMm : tube.heightMm;
    if (kind == QuickEndCutKind::StraightCut) {
        return h * std::tan(ax) + w * std::tan(az);
    }
    if (kind == QuickEndCutKind::ConcaveArc || kind == QuickEndCutKind::ConvexArc) {
        if (arcDiaMm >= span - tol::coincident) {
            const double rArc = 0.5 * arcDiaMm;
            const double rHalf = 0.5 * span;
            const double dArc = rArc - std::sqrt(std::max(0.0, rArc * rArc - rHalf * rHalf));
            return dArc + h * std::tan(ax);
        }
        if (explicitDepthMm > tol::coincident) return explicitDepthMm;
        const double rArc = 0.5 * (span + 0.10);
        const double rHalf = 0.5 * span;
        return rArc - std::sqrt(std::max(0.0, rArc * rArc - rHalf * rHalf)) + h * std::tan(ax);
    }
    if (explicitDepthMm > tol::coincident) return explicitDepthMm;
    return std::max(2.0, 0.25 * span);
}

// Single-stroke Hershey-like normalized glyph segments in [0, 1] x [0, 1]
// (x_glyph horizontal left-to-right, y_glyph bottom-to-top).
struct GlyphStroke {
    std::vector<Vec2> pts;
    bool closed = false;
};

std::vector<GlyphStroke> glyphStrokesForChar(unsigned char ch) {
    const char c = static_cast<char>(std::toupper(ch));
    switch (c) {
    case ' ': return {};
    case '-': return {{{{0.15, 0.5}, {0.85, 0.5}}, false}};
    case '_': return {{{{0.05, 0.0}, {0.95, 0.0}}, false}};
    case '+': return {{{{0.15, 0.5}, {0.85, 0.5}}, false}, {{{0.5, 0.15}, {0.5, 0.85}}, false}};
    case '.': return {{{{0.45, 0.0}, {0.55, 0.0}, {0.55, 0.1}, {0.45, 0.1}, {0.45, 0.0}}, true}};
    case '/': return {{{{0.15, 0.0}, {0.85, 1.0}}, false}};
    case '#':
        return {{{{0.3, 0.0}, {0.35, 1.0}}, false},
                {{{0.65, 0.0}, {0.7, 1.0}}, false},
                {{{0.1, 0.35}, {0.9, 0.35}}, false},
                {{{0.1, 0.65}, {0.9, 0.65}}, false}};
    case '0':
    case 'O':
        return {{{{0.2, 0.0}, {0.8, 0.0}, {0.95, 0.2}, {0.95, 0.8}, {0.8, 1.0},
                  {0.2, 1.0}, {0.05, 0.8}, {0.05, 0.2}, {0.2, 0.0}}, true}};
    case '1':
        return {{{{0.25, 0.8}, {0.5, 1.0}, {0.5, 0.0}}, false},
                {{{0.2, 0.0}, {0.8, 0.0}}, false}};
    case '2':
        return {{{{0.1, 0.75}, {0.25, 1.0}, {0.75, 1.0}, {0.9, 0.75}, {0.1, 0.0}, {0.9, 0.0}}, false}};
    case '3':
        return {{{{0.1, 0.85}, {0.3, 1.0}, {0.75, 1.0}, {0.9, 0.75}, {0.5, 0.5},
                  {0.9, 0.25}, {0.75, 0.0}, {0.3, 0.0}, {0.1, 0.15}}, false}};
    case '4':
        return {{{{0.7, 0.0}, {0.7, 1.0}, {0.1, 0.3}, {0.9, 0.3}}, false}};
    case '5':
        return {{{{0.85, 1.0}, {0.15, 1.0}, {0.15, 0.55}, {0.75, 0.55},
                  {0.9, 0.3}, {0.75, 0.0}, {0.15, 0.0}}, false}};
    case '6':
        return {{{{0.8, 1.0}, {0.2, 1.0}, {0.1, 0.2}, {0.25, 0.0}, {0.75, 0.0},
                  {0.9, 0.25}, {0.75, 0.5}, {0.15, 0.5}}, false}};
    case '7':
        return {{{{0.1, 1.0}, {0.9, 1.0}, {0.35, 0.0}}, false}};
    case '8':
        return {{{{0.25, 0.5}, {0.1, 0.75}, {0.25, 1.0}, {0.75, 1.0}, {0.9, 0.75},
                  {0.75, 0.5}, {0.25, 0.5}, {0.1, 0.25}, {0.25, 0.0}, {0.75, 0.0},
                  {0.9, 0.25}, {0.75, 0.5}}, false}};
    case '9':
        return {{{{0.85, 0.5}, {0.25, 0.5}, {0.1, 0.75}, {0.25, 1.0}, {0.75, 1.0},
                  {0.9, 0.8}, {0.8, 0.0}, {0.2, 0.0}}, false}};
    case 'A':
        return {{{{0.08, 0.0}, {0.5, 1.0}, {0.92, 0.0}}, false},
                {{{0.24, 0.38}, {0.76, 0.38}}, false}};
    case 'B':
        return {{{{0.12, 0.0}, {0.12, 1.0}, {0.72, 1.0}, {0.88, 0.76}, {0.72, 0.52},
                  {0.88, 0.26}, {0.72, 0.0}, {0.12, 0.0}}, true},
                {{{0.12, 0.52}, {0.72, 0.52}}, false}};
    case 'C':
        return {{{{0.88, 0.82}, {0.7, 1.0}, {0.25, 1.0}, {0.1, 0.78}, {0.1, 0.22},
                  {0.25, 0.0}, {0.7, 0.0}, {0.88, 0.18}}, false}};
    case 'D':
        return {{{{0.12, 0.0}, {0.12, 1.0}, {0.68, 1.0}, {0.9, 0.75}, {0.9, 0.25},
                  {0.68, 0.0}, {0.12, 0.0}}, true}};
    case 'E':
        return {{{{0.86, 1.0}, {0.12, 1.0}, {0.12, 0.0}, {0.86, 0.0}}, false},
                {{{0.12, 0.5}, {0.7, 0.5}}, false}};
    case 'F':
        return {{{{0.86, 1.0}, {0.12, 1.0}, {0.12, 0.0}}, false},
                {{{0.12, 0.5}, {0.7, 0.5}}, false}};
    case 'G':
        return {{{{0.88, 0.82}, {0.7, 1.0}, {0.24, 1.0}, {0.1, 0.75}, {0.1, 0.25},
                  {0.24, 0.0}, {0.85, 0.0}, {0.85, 0.45}, {0.52, 0.45}}, false}};
    case 'H':
        return {{{{0.12, 0.0}, {0.12, 1.0}}, false},
                {{{0.88, 0.0}, {0.88, 1.0}}, false},
                {{{0.12, 0.5}, {0.88, 0.5}}, false}};
    case 'I':
        return {{{{0.25, 1.0}, {0.75, 1.0}}, false},
                {{{0.5, 1.0}, {0.5, 0.0}}, false},
                {{{0.25, 0.0}, {0.75, 0.0}}, false}};
    case 'J':
        return {{{{0.78, 1.0}, {0.78, 0.22}, {0.6, 0.0}, {0.28, 0.0}, {0.12, 0.2}}, false}};
    case 'K':
        return {{{{0.14, 0.0}, {0.14, 1.0}}, false},
                {{{0.86, 1.0}, {0.14, 0.48}, {0.86, 0.0}}, false}};
    case 'L':
        return {{{{0.14, 1.0}, {0.14, 0.0}, {0.86, 0.0}}, false}};
    case 'M':
        return {{{{0.1, 0.0}, {0.1, 1.0}, {0.5, 0.35}, {0.9, 1.0}, {0.9, 0.0}}, false}};
    case 'N':
        return {{{{0.12, 0.0}, {0.12, 1.0}, {0.88, 0.0}, {0.88, 1.0}}, false}};
    case 'P':
        return {{{{0.12, 0.0}, {0.12, 1.0}, {0.74, 1.0}, {0.9, 0.76}, {0.74, 0.52}, {0.12, 0.52}}, false}};
    case 'Q':
        return {{{{0.2, 0.0}, {0.8, 0.0}, {0.92, 0.22}, {0.92, 0.78}, {0.8, 1.0},
                  {0.2, 1.0}, {0.08, 0.78}, {0.08, 0.22}, {0.2, 0.0}}, true},
                {{{0.58, 0.3}, {0.94, 0.0}}, false}};
    case 'R':
        return {{{{0.12, 0.0}, {0.12, 1.0}, {0.74, 1.0}, {0.9, 0.76}, {0.74, 0.52}, {0.12, 0.52}}, false},
                {{{0.52, 0.52}, {0.9, 0.0}}, false}};
    case 'S':
        return {{{{0.86, 0.84}, {0.7, 1.0}, {0.26, 1.0}, {0.12, 0.78}, {0.26, 0.54},
                  {0.74, 0.46}, {0.88, 0.22}, {0.72, 0.0}, {0.24, 0.0}, {0.1, 0.16}}, false}};
    case 'T':
        return {{{{0.08, 1.0}, {0.92, 1.0}}, false},
                {{{0.5, 1.0}, {0.5, 0.0}}, false}};
    case 'U':
        return {{{{0.12, 1.0}, {0.12, 0.22}, {0.28, 0.0}, {0.72, 0.0}, {0.88, 0.22}, {0.88, 1.0}}, false}};
    case 'V':
        return {{{{0.1, 1.0}, {0.5, 0.0}, {0.9, 1.0}}, false}};
    case 'W':
        return {{{{0.06, 1.0}, {0.28, 0.0}, {0.5, 0.65}, {0.72, 0.0}, {0.94, 1.0}}, false}};
    case 'X':
        return {{{{0.1, 1.0}, {0.9, 0.0}}, false},
                {{{0.1, 0.0}, {0.9, 1.0}}, false}};
    case 'Y':
        return {{{{0.1, 1.0}, {0.5, 0.48}, {0.9, 1.0}}, false},
                {{{0.5, 0.48}, {0.5, 0.0}}, false}};
    case 'Z':
        return {{{{0.1, 1.0}, {0.9, 1.0}, {0.1, 0.0}, {0.9, 0.0}}, false}};
    default:
        // Deterministic readable glyph emblem for non-ASCII / CJK characters
        return {{{{0.12, 0.08}, {0.88, 0.08}, {0.88, 0.92}, {0.12, 0.92}, {0.12, 0.08}}, true},
                {{{0.25, 0.5}, {0.75, 0.5}}, false}};
    }
}

TubeProfile makeMemberTubeProfile(const StairMemberSection &s, double lengthMm) {
    TubeProfile p;
    if (s.isRectangle) {
        p.type = (std::abs(s.widthMm - s.heightMm) <= tol::coincident)
                     ? ProfileType::Square
                     : ProfileType::Rectangular;
        p.width = s.widthMm;
        p.height = s.heightMm;
        p.cornerRadius = std::clamp(s.cornerRadiusMm, 0.0, 0.48 * std::min(s.widthMm, s.heightMm));
        p.outerRadius = 0.0;
    } else {
        p.type = ProfileType::Round;
        p.outerRadius = 0.5 * s.diameterMm;
        p.width = 0.0;
        p.height = 0.0;
        p.cornerRadius = 0.0;
    }
    p.wallThickness = s.wallMm;
    p.length = lengthMm;
    return p;
}

double memberHorizWidth(const StairMemberSection &s) {
    return s.isRectangle ? s.widthMm : s.diameterMm;
}

double memberHeight(const StairMemberSection &s) {
    return s.isRectangle ? s.heightMm : s.diameterMm;
}

SmartDrawFeature makeMatingBranchFeature(int idNum,
                                         const StairMemberSection &mating,
                                         double xCenterMm,
                                         double rxFaceDeg,
                                         double rzSlopeDeg,
                                         bool throughBothWalls,
                                         bool isMark,
                                         double hostSpanMm,
                                         bool swapAxialTransverse = true) {
    SmartBranchHole bh;
    bh.extrudeFromCenter = true;
    bh.globalXYArray = true;
    bh.throughAll = throughBothWalls;
    bh.extrusionLengthMm = std::max(25.0, hostSpanMm * 1.2);
    bh.isMark = isMark;
    bh.xMm = xCenterMm;
    bh.yMm = 0.0;
    bh.zMm = 0.0;
    bh.rxDeg = rxFaceDeg;
    bh.ryDeg = 0.0;
    bh.rzDeg = rzSlopeDeg;
    if (mating.isRectangle) {
        bh.shape = BranchShapeKind::Rectangle;
        // With extrudeFromCenter=true, OcctPartBuilder maps heightMm -> dimX (axial) and widthMm -> dimZ (transverse)
        bh.heightMm = swapAxialTransverse ? mating.widthMm : mating.heightMm;
        bh.widthMm = swapAxialTransverse ? mating.heightMm : mating.widthMm;
        bh.cornerRadiusMm = std::clamp(mating.cornerRadiusMm, 0.0,
                                       0.45 * std::min(mating.widthMm, mating.heightMm));
    } else {
        bh.shape = BranchShapeKind::Circle;
        bh.diameterMm = mating.diameterMm;
    }
    SmartDrawFeature feat;
    feat.id = "feat-" + std::to_string(idNum);
    feat.name = defaultSmartFeatureName(bh);
    feat.data = bh;
    return feat;
}

} // namespace

// ============================================================================
// AP-06: Quick create part implementation
// ============================================================================

double quickHoleAxialSpanMm(const QuickHoleRow &row) {
    switch (row.shape) {
    case QuickHoleShape::Circular:
        return std::max(0.0, row.diameterMm);
    case QuickHoleShape::Square:
    case QuickHoleShape::Waist: {
        const double rot = row.holeRotationDeg * kDegToRad;
        return std::abs(row.widthMm * std::cos(rot)) + std::abs(row.heightMm * std::sin(rot));
    }
    case QuickHoleShape::Rhombus: {
        // Rhombus is a 45°-rotated square/diamond
        const double rot = (45.0 + row.holeRotationDeg) * kDegToRad;
        return std::abs(row.widthMm * std::cos(rot)) + std::abs(row.heightMm * std::sin(rot));
    }
    }
    return 0.0;
}

QuickSpacingResult computeQuickHoleSpacing(double referenceLengthMm, const QuickHoleRow &row) {
    QuickSpacingResult out;
    if (!std::isfinite(referenceLengthMm) || referenceLengthMm <= tol::coincident) {
        out.error = "Part length must be positive and finite.";
        return out;
    }
    if (row.holeCount < 0 || row.holeCount > 256) {
        out.error = "Hole count must be between 0 and 256.";
        return out;
    }
    if (row.holeCount == 0) {
        out.valid = true;
        return out;
    }

    const double w = quickHoleAxialSpanMm(row);
    if (!std::isfinite(w) || w <= tol::coincident) {
        out.error = "Hole size must be positive and finite.";
        return out;
    }
    out.axialHoleSpanMm = w;
    const int n = row.holeCount;
    const double totalHoleSpan = static_cast<double>(n) * w;
    if (totalHoleSpan >= referenceLengthMm - tol::coincident) {
        out.error = "Total hole span exceeds part length.";
        return out;
    }

    switch (row.distribution) {
    case QuickHoleDistribution::EqualSpacing: {
        const double g = (referenceLengthMm - totalHoleSpan) / static_cast<double>(n + 1);
        if (g < -tol::coincident) {
            out.error = "Insufficient length for equal hole spacing.";
            return out;
        }
        out.intervalMm = std::max(0.0, g);
        out.headLengthMm = out.intervalMm;
        out.tailLengthMm = out.intervalMm;
        for (int k = 0; k < n; ++k) {
            out.centersMm.push_back(out.headLengthMm + 0.5 * w + k * (w + out.intervalMm));
        }
        out.valid = true;
        return out;
    }
    case QuickHoleDistribution::MiddleFixed: {
        const double gm = (n >= 2) ? row.holeIntervalMm : 0.0;
        if (!std::isfinite(gm) || gm < 0.0) {
            out.error = "Middle hole interval must be non-negative.";
            return out;
        }
        const double rem = referenceLengthMm - totalHoleSpan - static_cast<double>(n - 1) * gm;
        if (rem < -tol::coincident) {
            out.error = "Middle interval exceeds available part length.";
            return out;
        }
        out.intervalMm = gm;
        out.headLengthMm = std::max(0.0, 0.5 * rem);
        out.tailLengthMm = out.headLengthMm;
        for (int k = 0; k < n; ++k) {
            out.centersMm.push_back(out.headLengthMm + 0.5 * w + k * (w + gm));
        }
        out.valid = true;
        return out;
    }
    case QuickHoleDistribution::BothEndsFixed: {
        const double gHead = row.headLengthMm;
        const double gTail = (n >= 2) ? row.tailLengthMm : (referenceLengthMm - w - gHead);
        if (!std::isfinite(gHead) || !std::isfinite(gTail) || gHead < 0.0 || gTail < -tol::coincident) {
            out.error = "Head and tail lengths must be non-negative and fit inside part length.";
            return out;
        }
        if (n == 1) {
            out.headLengthMm = gHead;
            out.tailLengthMm = std::max(0.0, gTail);
            out.intervalMm = 0.0;
            out.centersMm.push_back(gHead + 0.5 * w);
            out.valid = true;
            return out;
        }
        const double rem = referenceLengthMm - totalHoleSpan - gHead - gTail;
        if (rem < -tol::coincident) {
            out.error = "Head and tail lengths exceed available part length.";
            return out;
        }
        out.headLengthMm = gHead;
        out.tailLengthMm = gTail;
        out.intervalMm = std::max(0.0, rem / static_cast<double>(n - 1));
        for (int k = 0; k < n; ++k) {
            out.centersMm.push_back(gHead + 0.5 * w + k * (w + out.intervalMm));
        }
        out.valid = true;
        return out;
    }
    case QuickHoleDistribution::UnequalSpacing: {
        const double gHead = std::max(0.0, row.headLengthMm);
        std::vector<double> gaps;
        gaps.reserve(static_cast<std::size_t>(std::max(0, n - 1)));
        for (int k = 0; k < n - 1; ++k) {
            double gk = row.holeIntervalMm;
            if (static_cast<std::size_t>(k) < row.unequalIntervalsMm.size()) {
                gk = row.unequalIntervalsMm[static_cast<std::size_t>(k)];
            } else if (!row.unequalIntervalsMm.empty()) {
                gk = row.unequalIntervalsMm.back();
            }
            if (!std::isfinite(gk) || gk < 0.0) {
                out.error = "Unequal hole intervals must be finite and non-negative.";
                return out;
            }
            gaps.push_back(gk);
        }
        double sumGaps = 0.0;
        for (double gk : gaps) sumGaps += gk;
        const double gTail = referenceLengthMm - totalHoleSpan - gHead - sumGaps;
        if (gTail < -tol::coincident) {
            out.error = "Unequal hole intervals plus head length exceed part length.";
            return out;
        }
        out.headLengthMm = gHead;
        out.tailLengthMm = std::max(0.0, gTail);
        out.intervalMm = gaps.empty() ? 0.0 : gaps.front();
        double cursor = gHead + 0.5 * w;
        out.centersMm.push_back(cursor);
        for (int k = 0; k < n - 1; ++k) {
            cursor += w + gaps[static_cast<std::size_t>(k)];
            out.centersMm.push_back(cursor);
        }
        out.valid = true;
        return out;
    }
    }
    return out;
}

void syncQuickTabLengthsFromBasic(const QuickCreateTubeSpec &tube, QuickPartTabSpec &tab) {
    const double lx = (tab.leftEnd == QuickEndCutKind::StraightCut || tab.leftBevelXEnabled) ? tab.leftBevelXDeg : 0.0;
    const double lz = (tab.leftEnd == QuickEndCutKind::StraightCut || tab.leftBevelZEnabled) ? tab.leftBevelZDeg : 0.0;
    const double rx = (tab.rightEnd == QuickEndCutKind::StraightCut || tab.rightBevelXEnabled) ? tab.rightBevelXDeg : 0.0;
    const double rz = (tab.rightEnd == QuickEndCutKind::StraightCut || tab.rightBevelZEnabled) ? tab.rightBevelZDeg : 0.0;
    tab.leftEndDepthMm = computeSingleEndDepth(
        tube, tab.leftEnd, lx, lz, tab.leftArcDiaMm, tab.leftEndDepthMm);
    tab.rightEndDepthMm = computeSingleEndDepth(
        tube, tab.rightEnd, rx, rz, tab.rightArcDiaMm, tab.rightEndDepthMm);
    const double leftAsym = computeSingleEndDepth(tube, QuickEndCutKind::StraightCut, lx, lz, 0.0, 0.0);
    const double rightAsym = computeSingleEndDepth(tube, QuickEndCutKind::StraightCut, rx, rz, 0.0, 0.0);
    tab.singleSideLengthMm = tab.basicLengthMm + 0.5 * (leftAsym + rightAsym);
    tab.totalLengthMm = tab.basicLengthMm + tab.leftEndDepthMm + tab.rightEndDepthMm;
}

std::vector<CamTwoDContour> buildVectorTextContours2D(
    const std::string &text,
    double startXMm,
    double centerSMm,
    double charHeightMm,
    double charWidthMm,
    double directionDeg,
    double perimeterMm,
    const std::string &layerId,
    int exteriorChirality) {
    std::vector<CamTwoDContour> contours;
    if (text.empty() || charHeightMm <= tol::coincident || charWidthMm <= tol::coincident ||
        perimeterMm <= tol::coincident) {
        return contours;
    }
    const double chir = (exteriorChirality < 0) ? -1.0 : 1.0;
    const double rad = directionDeg * kDegToRad;
    const double c = std::cos(rad);
    const double s = std::sin(rad);
    const double advance = charWidthMm * 1.22;

    std::size_t glyphIdx = 0;
    for (std::size_t i = 0; i < text.size();) {
        unsigned char b = static_cast<unsigned char>(text[i]);
        // Advance full UTF-8 codepoint cleanly if multibyte
        std::size_t cpLen = 1;
        if ((b & 0xE0) == 0xC0) cpLen = 2;
        else if ((b & 0xF0) == 0xE0) cpLen = 3;
        else if ((b & 0xF8) == 0xF0) cpLen = 4;
        i += std::min(cpLen, text.size() - i);

        const auto strokes = glyphStrokesForChar(cpLen == 1 ? b : static_cast<unsigned char>(0x80));
        const double localOriginU = static_cast<double>(glyphIdx) * advance;
        ++glyphIdx;

        double baseS = std::fmod(centerSMm + chir * localOriginU * s, perimeterMm);
        if (baseS < 0.0) baseS += perimeterMm;

        for (const auto &stroke : strokes) {
            if (stroke.pts.size() < 2) continue;
            CamTwoDContour contour;
            contour.layerId = layerId.empty() ? "layer-8" : layerId;
            contour.isMark = true;
            contour.closed = stroke.closed;

            const auto mapPt = [&](Vec2 gp) -> Vec2 {
                // Keep all vertices of a stroke on one continuous unwrapped chart branch
                const double du = gp.x * charWidthMm;
                const double v = (gp.y - 0.5) * charHeightMm;
                const double x = startXMm + (localOriginU + du) * c - v * s;
                const double sCoord = baseS + chir * (du * s + v * c);
                return {x, sCoord};
            };

            for (std::size_t k = 1; k < stroke.pts.size(); ++k) {
                CamTwoDPrimitive prim;
                prim.isArc = false;
                prim.start = mapPt(stroke.pts[k - 1]);
                prim.end = mapPt(stroke.pts[k]);
                if (std::hypot(prim.end.x - prim.start.x, prim.end.y - prim.start.y) <= tol::coincident) {
                    continue;
                }
                contour.primitives.push_back(prim);
            }
            if (!contour.primitives.empty()) {
                if (contour.closed) {
                    contour.primitives.back().end = contour.primitives.front().start;
                }
                contours.push_back(std::move(contour));
            }
        }
    }
    return contours;
}

bool compileQuickCreatePartTab(
    const QuickCreateTubeSpec &tube,
    const QuickPartTabSpec &tab,
    CompiledAuthoringPart *outPart,
    std::string *error) {
    if (!outPart) return setErr(error, "Missing output part destination");
    if (tab.tubeCount < 1 || tab.tubeCount > 9999) {
        return setErr(error, "Tube count must be between 1 and 9999.");
    }
    if (!std::isfinite(tab.basicLengthMm) || tab.basicLengthMm <= 1.0) {
        return setErr(error, "Basic length must exceed 1.0 mm.");
    }
    if (!std::isfinite(tube.wallThicknessMm) || tube.wallThicknessMm <= 0.0) {
        return setErr(error, "Tube thickness must be positive.");
    }

    QuickPartTabSpec synced = tab;
    syncQuickTabLengthsFromBasic(tube, synced);
    if (!std::isfinite(synced.totalLengthMm) || synced.totalLengthMm <= 1.0 ||
        synced.totalLengthMm > std::max(12000.0, tube.stockLengthMm * 2.0)) {
        return setErr(error, "Total part length is out of supported range.");
    }

    constexpr double kConcaveTrimMm = 0.02;
    const double leftTrim = (tube.isCircle && synced.leftEnd == QuickEndCutKind::ConcaveArc) ? kConcaveTrimMm : 0.0;
    const double rightTrim = (tube.isCircle && synced.rightEnd == QuickEndCutKind::ConcaveArc) ? kConcaveTrimMm : 0.0;
    const double rawLengthMm = synced.totalLengthMm + leftTrim + rightTrim;

    PartDrawSpec spec;
    spec.authoredInSmartDraw = false; // Matches TubeKit AP-06: Quick create card has no Smart-Draw pen
    if (tube.isCircle) {
        if (!std::isfinite(tube.diameterMm) || tube.diameterMm <= 2.0 * tube.wallThicknessMm) {
            return setErr(error, "Circle diameter must exceed 2 * wall thickness.");
        }
        spec.profile.type = ProfileType::Round;
        spec.profile.outerRadius = 0.5 * tube.diameterMm;
    } else {
        if (!std::isfinite(tube.widthMm) || !std::isfinite(tube.heightMm) ||
            tube.widthMm <= 2.0 * tube.wallThicknessMm ||
            tube.heightMm <= 2.0 * tube.wallThicknessMm) {
            return setErr(error, "Rectangle width and height must exceed 2 * wall thickness.");
        }
        const double maxR = 0.5 * std::min(tube.widthMm, tube.heightMm);
        if (!std::isfinite(tube.cornerRadiusMm) || tube.cornerRadiusMm < 0.0 || tube.cornerRadiusMm > maxR) {
            return setErr(error, "R-angle radius must be in [0, 0.5 * min(width, height)].");
        }
        spec.profile.type = (std::abs(tube.widthMm - tube.heightMm) <= tol::coincident)
                                ? ProfileType::Square
                                : ProfileType::Rectangular;
        spec.profile.width = tube.widthMm;
        spec.profile.height = tube.heightMm;
        spec.profile.cornerRadius = tube.cornerRadiusMm;
    }
    spec.profile.wallThickness = tube.wallThicknessMm;
    spec.profile.length = rawLengthMm;

    int nextFeatId = 1;
    const double sectionSpan = quickSectionSpanForEnd(tube);

    // End cuts (Left & Right)
    const auto appendEndCut = [&](bool rightEnd, QuickEndCutKind kind,
                                  double angXDeg, double angZDeg, double arcDiaMm, double depthMm) -> bool {
        if (std::abs(angXDeg) >= 75.0 || std::abs(angZDeg) >= 75.0) {
            return setErr(error, "End bevel angles must be strictly within (-75, 75) deg.");
        }
        if (kind == QuickEndCutKind::StraightCut) {
            if (std::abs(angXDeg) <= tol::angleDeg && std::abs(angZDeg) <= tol::angleDeg) {
                return true;
            }
            SmartPlaneCut pc;
            pc.xMm = rightEnd ? (rawLengthMm - rightTrim - 0.5 * depthMm) : (leftTrim + 0.5 * depthMm);
            pc.ryDeg = -angZDeg;
            pc.rzDeg = angXDeg;
            pc.cutLeftSide = !rightEnd;
            SmartDrawFeature f;
            f.id = "qend-" + std::to_string(nextFeatId++);
            f.name = defaultSmartFeatureName(pc);
            f.data = pc;
            spec.smartFeatures.push_back(std::move(f));
            return true;
        }
        SmartArcEnd ae;
        ae.rightEnd = rightEnd;
        ae.centerOffsetMm = 0.0;
        ae.rotateXDeg = angZDeg;
        const double d = std::max(0.5, depthMm);
        const double rHalf = 0.5 * sectionSpan;
        if (kind == QuickEndCutKind::ConcaveArc) {
            if (arcDiaMm > 0.0 && arcDiaMm < sectionSpan - tol::coincident) {
                return setErr(error, "Concave arc diameter must be at least the tube outer section size.");
            }
            ae.crownCutMode = false;
            ae.endProfileKind = EndCutProfileKind::Arc;
            ae.reverseAxis = true; // Cylinder axis along vertical Z_tk (Y_cam) matching TubeKit AP-06
            ae.tiltDeg = angXDeg;
            const double dArcOnly = (arcDiaMm >= sectionSpan - tol::coincident)
                ? (0.5 * arcDiaMm - std::sqrt(std::max(0.0, 0.25 * arcDiaMm * arcDiaMm - rHalf * rHalf)))
                : d;
            const double minSafeR = tube.isCircle ? (rHalf + 0.05) : rHalf;
            ae.radiusMm = (arcDiaMm >= sectionSpan - tol::coincident)
                ? std::max(0.5 * arcDiaMm, minSafeR)
                : std::max(minSafeR, 0.5 * dArcOnly + (sectionSpan * sectionSpan) / (8.0 * dArcOnly));
            const double trim = rightEnd ? rightTrim : leftTrim;
            ae.penetrationMm = trim + dArcOnly - ae.radiusMm;
        } else if (kind == QuickEndCutKind::ConvexArc) {
            if (arcDiaMm > 0.0 && arcDiaMm < sectionSpan - tol::coincident) {
                return setErr(error, "Convex arc diameter must be at least the tube outer section size.");
            }
            ae.crownCutMode = false;
            ae.endProfileKind = EndCutProfileKind::ConvexArc;
            ae.radiusMm = (arcDiaMm >= sectionSpan - tol::coincident)
                ? std::max(0.5 * arcDiaMm, rHalf + 0.02)
                : std::max(rHalf + 0.05, 0.5 * d + (sectionSpan * sectionSpan) / (8.0 * d));
            ae.penetrationMm = d;
        } else if (kind == QuickEndCutKind::ConcaveRhombus) {
            ae.crownCutMode = false;
            ae.endProfileKind = EndCutProfileKind::ConcaveRhombus;
            ae.radiusMm = std::max(10.0, sectionSpan * 0.5);
            ae.penetrationMm = d;
        } else {
            ae.crownCutMode = false;
            ae.endProfileKind = EndCutProfileKind::ConvexRhombus;
            ae.radiusMm = std::max(10.0, sectionSpan * 0.5);
            ae.penetrationMm = d;
        }
        SmartDrawFeature f;
        f.id = "qend-" + std::to_string(nextFeatId++);
        f.name = defaultSmartFeatureName(ae);
        f.data = ae;
        spec.smartFeatures.push_back(std::move(f));
        return true;
    };

    const double lx = (synced.leftEnd == QuickEndCutKind::StraightCut || synced.leftBevelXEnabled) ? synced.leftBevelXDeg : 0.0;
    const double lz = (synced.leftEnd == QuickEndCutKind::StraightCut || synced.leftBevelZEnabled) ? synced.leftBevelZDeg : 0.0;
    const double rx = (synced.rightEnd == QuickEndCutKind::StraightCut || synced.rightBevelXEnabled) ? synced.rightBevelXDeg : 0.0;
    const double rz = (synced.rightEnd == QuickEndCutKind::StraightCut || synced.rightBevelZEnabled) ? synced.rightBevelZDeg : 0.0;

    if (!appendEndCut(false, synced.leftEnd, lx, lz, synced.leftArcDiaMm, synced.leftEndDepthMm)) {
        return false;
    }
    if (!appendEndCut(true, synced.rightEnd, rx, rz, synced.rightArcDiaMm, synced.rightEndDepthMm)) {
        return false;
    }

    // Hole rows
    const double xOriginOffset = leftTrim + synced.leftEndDepthMm;
    for (const auto &row : synced.holes) {
        if (row.holeCount <= 0) continue;
        const auto spacing = computeQuickHoleSpacing(synced.basicLengthMm, row);
        if (!spacing.valid) {
            return setErr(error, spacing.error);
        }
        for (double cxLocal : spacing.centersMm) {
            const double cx = xOriginOffset + cxLocal;
            if (cx <= leftTrim + tol::coincident || cx >= leftTrim + synced.totalLengthMm - tol::coincident) {
                if (tube.deleteInterference) continue;
            }
            SmartBranchHole bh;
            bh.extrudeFromCenter = true;
            bh.globalXYArray = true;
            bh.throughAll = (row.depth == QuickHoleDepth::ThroughHole);
            bh.reverseDirection = (row.depth == QuickHoleDepth::ReverseHole);
            bh.extrusionLengthMm = std::max(25.0, sectionSpan * 1.2);
            bh.isMark = row.isMark;
            bh.xMm = cx;
            bh.yMm = 0.0;
            bh.zMm = 0.0;
            bh.rxDeg = row.faceTubeAngleDeg;
            bh.ryDeg = row.holeRotationDeg;
            bh.rzDeg = std::clamp(row.intersectionAngleDeg, -70.0, 70.0);
            switch (row.shape) {
            case QuickHoleShape::Circular:
                bh.shape = BranchShapeKind::Circle;
                bh.diameterMm = row.diameterMm;
                break;
            case QuickHoleShape::Square:
                bh.shape = BranchShapeKind::Rectangle;
                // With extrudeFromCenter=true, heightMm is axial (X) and widthMm is transverse (Z)
                bh.heightMm = row.widthMm;
                bh.widthMm = row.heightMm;
                bh.cornerRadiusMm = std::clamp(row.chamferRMm, 0.0,
                                               0.48 * std::min(row.widthMm, row.heightMm));
                break;
            case QuickHoleShape::Rhombus:
                bh.shape = BranchShapeKind::Rectangle;
                bh.heightMm = row.widthMm;
                bh.widthMm = row.heightMm;
                bh.cornerRadiusMm = 0.0;
                bh.ryDeg = 45.0 + row.holeRotationDeg;
                break;
            case QuickHoleShape::Waist: {
                bh.shape = BranchShapeKind::Waist;
                bh.heightMm = row.widthMm;
                bh.widthMm = row.heightMm;
                break;
            }
            }
            SmartDrawFeature f;
            f.id = "qhole-" + std::to_string(nextFeatId++);
            f.name = defaultSmartFeatureName(bh);
            f.data = bh;
            spec.smartFeatures.push_back(std::move(f));
        }
    }

    if (!spec.isValid()) {
        return setErr(error, "Quick create part parameters failed 4-axis geometry validation.");
    }

    // Text label rows -> unwrapped 2D Mark strokes on Layer 8
    std::vector<CamTwoDContour> textContours;
    const double perim = spec.profile.perimeter();
    const int targetMarkSlot = std::clamp(tube.markingLayerSlot, 1, 8);
    // Open text strokes require an Engrave-intent layer (Layer 8 by default)
    const std::string textLayer = "layer-8";
    for (const auto &trow : synced.texts) {
        if (!trow.isMark || trow.content.empty()) continue;
        const double xStart = std::clamp(xOriginOffset + std::max(2.0, trow.headLengthMm),
                                         1.0, std::max(1.5, synced.totalLengthMm - 2.0));
        const double faceS = std::fmod((trow.faceTubeAngleDeg / 360.0) * perim + 0.125 * perim, perim);
        auto strokes = buildVectorTextContours2D(
            trow.content,
            xStart,
            faceS < 0.0 ? faceS + perim : faceS,
            std::max(1.5, trow.heightMm),
            std::max(1.0, trow.widthMm),
            trow.directionDeg,
            perim,
            textLayer,
            tube.isCircle ? -1 : 1);
        textContours.insert(textContours.end(), strokes.begin(), strokes.end());
    }

    outPart->name = synced.name.empty() ? "Part1#" : synced.name;
    outPart->demand = synced.tubeCount;
    outPart->drawSpec = std::move(spec);
    outPart->twoDEdits = std::move(textContours);
    outPart->markingLayerSlot = targetMarkSlot;
    outPart->autoWeldseamAvoidance = synced.enableWeldseam;
    outPart->autoWeldseamAngleDeg = synced.weldseamAngleDeg;
    return true;
}

// ============================================================================
// RS-01: Add railing part implementation
// ============================================================================

double effectiveRailingAngleDeg(const RailingPartSpec &spec) {
    if (spec.useRatio && spec.railingWMm > tol::coincident && std::isfinite(spec.railingHMm)) {
        const double slope = std::atan2(spec.railingHMm, spec.railingWMm) * kRadToDeg;
        return std::clamp(90.0 - slope, 15.0, 165.0);
    }
    return std::clamp(spec.angleDeg, 15.0, 165.0);
}

RailingHoleLayout computeRailingHoleLayout(const RailingPartSpec &spec) {
    RailingHoleLayout out;
    if (spec.component != RailingComponentKind::HorizontalRail || !spec.surfaceHoleEnabled) {
        return out;
    }
    const double thetaDeg = effectiveRailingAngleDeg(spec);
    const double sinTheta = std::sin(thetaDeg * kDegToRad);
    if (sinTheta <= 0.15 || spec.measureLengthMm <= tol::coincident) {
        out.valid = false;
        out.error = "Railing angle and measure length must be in valid positive range.";
        return out;
    }
    const double horizClear = spec.measureLengthMm * sinTheta;
    const double postHorizSpan = spec.splicingIsCircle ? spec.splicingDiameterMm : spec.sideAMm;
    if (!std::isfinite(postHorizSpan) || postHorizSpan <= tol::coincident) {
        out.valid = false;
        out.error = "Tube splicing size must be positive.";
        return out;
    }

    int count = 0;
    double gapH = 0.0;
    double endGapH = 0.0;

    if (!spec.customEndGap) {
        if (spec.useHoleCount) {
            count = spec.holeCount;
            if (count < 1 || count > 128) {
                out.valid = false;
                out.error = "Hole count must be in [1, 128].";
                return out;
            }
        } else {
            if (!std::isfinite(spec.maxIntervalMm) || spec.maxIntervalMm <= tol::coincident) {
                out.valid = false;
                out.error = "Max interval must be positive.";
                return out;
            }
            const double raw = (horizClear - spec.maxIntervalMm) / (postHorizSpan + spec.maxIntervalMm);
            count = std::max(1, static_cast<int>(std::ceil(raw - 1e-9)));
        }
        gapH = (horizClear - static_cast<double>(count) * postHorizSpan) / static_cast<double>(count + 1);
        endGapH = gapH;
    } else {
        endGapH = spec.customEndGapMm;
        if (!std::isfinite(endGapH) || endGapH < 0.0) {
            out.valid = false;
            out.error = "Custom end gap must be non-negative.";
            return out;
        }
        if (spec.useHoleCount) {
            count = spec.holeCount;
            if (count < 1 || count > 128) {
                out.valid = false;
                out.error = "Hole count must be in [1, 128].";
                return out;
            }
        } else {
            if (!std::isfinite(spec.maxIntervalMm) || spec.maxIntervalMm <= tol::coincident) {
                out.valid = false;
                out.error = "Max interval must be positive.";
                return out;
            }
            const double innerSpan = horizClear - 2.0 * endGapH;
            if (innerSpan <= postHorizSpan + tol::coincident) {
                count = 1;
            } else {
                count = 1 + std::max(1, static_cast<int>(
                    std::ceil((innerSpan - postHorizSpan) / (postHorizSpan + spec.maxIntervalMm) - 1e-9)));
            }
        }
        if (count == 1) {
            gapH = 0.0;
            endGapH = 0.5 * (horizClear - postHorizSpan);
        } else {
            gapH = (horizClear - 2.0 * endGapH - static_cast<double>(count) * postHorizSpan) /
                   static_cast<double>(count - 1);
        }
    }

    if (gapH < -tol::coincident || endGapH < -tol::coincident) {
        out.valid = false;
        out.error = "Surface holes do not fit within the railing measure length.";
        return out;
    }

    out.holeCount = count;
    out.actualHorizontalGapMm = std::max(0.0, count == 1 ? endGapH : gapH);
    out.effectiveEndGapMm = std::max(0.0, endGapH);
    for (int k = 0; k < count; ++k) {
        const double xh = out.effectiveEndGapMm + 0.5 * postHorizSpan +
                          static_cast<double>(k) * (postHorizSpan + std::max(0.0, gapH));
        out.centersAlongTubeMm.push_back(xh / sinTheta);
    }
    return out;
}

bool compileRailingPart(
    const RailingPartSpec &spec,
    CompiledAuthoringPart *outPart,
    std::string *error) {
    if (!outPart) return setErr(error, "Missing output part destination");
    if (!std::isfinite(spec.measureLengthMm) || spec.measureLengthMm <= 10.0) {
        return setErr(error, "Measure length must exceed 10 mm.");
    }
    if (!std::isfinite(spec.wallThicknessMm) || spec.wallThicknessMm <= 0.0) {
        return setErr(error, "Thickness must be positive.");
    }

    PartDrawSpec draw;
    draw.authoredInSmartDraw = true; // Matches TubeKit RS-01: Railing card exposes pen re-edit
    double mainDepthSpan = 0.0;
    if (spec.mainIsRectangle) {
        if (!std::isfinite(spec.widthMm) || !std::isfinite(spec.heightMm) ||
            spec.widthMm <= 2.0 * spec.wallThicknessMm ||
            spec.heightMm <= 2.0 * spec.wallThicknessMm) {
            return setErr(error, "Main rectangle dimensions must exceed 2 * wall thickness.");
        }
        draw.profile.type = (std::abs(spec.widthMm - spec.heightMm) <= tol::coincident)
                                ? ProfileType::Square
                                : ProfileType::Rectangular;
        draw.profile.width = spec.widthMm;
        draw.profile.height = spec.heightMm;
        draw.profile.cornerRadius = std::clamp(spec.cornerRadiusMm, 0.0,
                                               0.48 * std::min(spec.widthMm, spec.heightMm));
        mainDepthSpan = spec.heightMm;
    } else {
        if (!std::isfinite(spec.diameterMm) || spec.diameterMm <= 2.0 * spec.wallThicknessMm) {
            return setErr(error, "Main circle diameter must exceed 2 * wall thickness.");
        }
        draw.profile.type = ProfileType::Round;
        draw.profile.outerRadius = 0.5 * spec.diameterMm;
        mainDepthSpan = spec.diameterMm;
    }
    draw.profile.wallThickness = spec.wallThicknessMm;

    const double thetaDeg = effectiveRailingAngleDeg(spec);
    const double betaDeg = std::clamp(90.0 - thetaDeg, -70.0, 70.0);
    const double absBetaRad = std::abs(betaDeg) * kDegToRad;
    const bool bothEndsAngled = (spec.component != RailingComponentKind::Column);
    const double endAllowance = mainDepthSpan * std::tan(absBetaRad);
    const double leftShift = bothEndsAngled ? 0.5 * endAllowance : 0.0;
    const double rightShift = 0.5 * endAllowance;
    draw.profile.length = spec.measureLengthMm + leftShift + rightShift;

    int featIdx = 1;
    if (spec.endIsCircle) {
        if (!std::isfinite(spec.endDiameterMm) || spec.endDiameterMm <= 4.0) {
            return setErr(error, "End surface circle diameter must exceed 4 mm.");
        }
        const double maxCornerR = spec.mainIsRectangle
            ? (0.5 * std::hypot(spec.widthMm, spec.heightMm))
            : (0.5 * spec.diameterMm);
        const double rEnd = std::max(0.5 * spec.endDiameterMm, maxCornerR + 1.0);
        const double xClearance = std::sqrt(std::max(0.0, rEnd * rEnd - maxCornerR * maxCornerR));
        draw.profile.length = spec.measureLengthMm + (bothEndsAngled ? 2.0 * xClearance : xClearance);
        const double xStart = bothEndsAngled ? xClearance : 0.0;
        if (bothEndsAngled) {
            SmartArcEnd leftArc;
            leftArc.rightEnd = false;
            leftArc.crownCutMode = false;
            leftArc.radiusMm = rEnd;
            leftArc.penetrationMm = 0.0;
            leftArc.tiltDeg = betaDeg;
            SmartDrawFeature fl;
            fl.id = "rail-end-" + std::to_string(featIdx++);
            fl.name = defaultSmartFeatureName(leftArc);
            fl.data = leftArc;
            draw.smartFeatures.push_back(std::move(fl));
        }
        SmartArcEnd rightArc;
        rightArc.rightEnd = true;
        rightArc.crownCutMode = false;
        rightArc.radiusMm = rEnd;
        rightArc.penetrationMm = 0.0;
        rightArc.tiltDeg = betaDeg;
        SmartDrawFeature fr;
        fr.id = "rail-end-" + std::to_string(featIdx++);
        fr.name = defaultSmartFeatureName(rightArc);
        fr.data = rightArc;
        draw.smartFeatures.push_back(std::move(fr));

        if (spec.component == RailingComponentKind::HorizontalRail && spec.surfaceHoleEnabled) {
            const auto holes = computeRailingHoleLayout(spec);
            if (!holes.valid) return setErr(error, holes.error);
            StairMemberSection spliceSec;
            spliceSec.isRectangle = !spec.splicingIsCircle;
            spliceSec.widthMm = spec.sideAMm;
            spliceSec.heightMm = spec.sideBMm;
            spliceSec.cornerRadiusMm = spec.splicingCornerRMm;
            spliceSec.diameterMm = spec.splicingDiameterMm;
            for (double sPos : holes.centersAlongTubeMm) {
                draw.smartFeatures.push_back(makeMatingBranchFeature(
                    featIdx++, spliceSec, xStart + sPos, 0.0, betaDeg,
                    spec.twoSide, !spec.insertAssembly, mainDepthSpan));
            }
        }
    } else {
        if (std::abs(betaDeg) > tol::angleDeg) {
            if (bothEndsAngled) {
                SmartPlaneCut leftCut;
                leftCut.xMm = leftShift;
                leftCut.rzDeg = betaDeg;
                leftCut.cutLeftSide = true;
                SmartDrawFeature fl;
                fl.id = "rail-end-" + std::to_string(featIdx++);
                fl.name = defaultSmartFeatureName(leftCut);
                fl.data = leftCut;
                draw.smartFeatures.push_back(std::move(fl));
            }
            SmartPlaneCut rightCut;
            rightCut.xMm = leftShift + spec.measureLengthMm;
            rightCut.rzDeg = betaDeg;
            rightCut.cutLeftSide = false;
            SmartDrawFeature fr;
            fr.id = "rail-end-" + std::to_string(featIdx++);
            fr.name = defaultSmartFeatureName(rightCut);
            fr.data = rightCut;
            draw.smartFeatures.push_back(std::move(fr));
        }

        if (spec.component == RailingComponentKind::HorizontalRail && spec.surfaceHoleEnabled) {
            const auto holes = computeRailingHoleLayout(spec);
            if (!holes.valid) return setErr(error, holes.error);
            StairMemberSection spliceSec;
            spliceSec.isRectangle = !spec.splicingIsCircle;
            spliceSec.widthMm = spec.sideAMm;
            spliceSec.heightMm = spec.sideBMm;
            spliceSec.cornerRadiusMm = spec.splicingCornerRMm;
            spliceSec.diameterMm = spec.splicingDiameterMm;
            for (double sPos : holes.centersAlongTubeMm) {
                draw.smartFeatures.push_back(makeMatingBranchFeature(
                    featIdx++, spliceSec, leftShift + sPos, 0.0, betaDeg,
                    spec.twoSide, !spec.insertAssembly, mainDepthSpan));
            }
        }
    }

    if (!draw.isValid()) {
        return setErr(error, "Railing part parameters failed 4-axis validation.");
    }

    std::ostringstream nm;
    if (spec.mainIsRectangle) {
        nm << (std::abs(spec.widthMm - spec.heightMm) <= tol::coincident ? "Square " : "Rectangle ")
           << spec.widthMm << "x" << spec.heightMm;
    } else {
        nm << "Circle D" << spec.diameterMm;
    }
    outPart->name = nm.str();
    outPart->demand = 1;
    outPart->drawSpec = std::move(draw);
    outPart->twoDEdits.clear();
    outPart->markingLayerSlot = 8;
    return true;
}

// ============================================================================
// RS-02: Dismantling of stair railings implementation
// ============================================================================

StairAssemblyMetrics computeStairAssemblyMetrics(const StairRailingSpec &spec) {
    StairAssemblyMetrics m;
    if (spec.sectionCount < 1 || spec.sectionCount > 3 || spec.armrestNumber < 1 || spec.armrestNumber > 999) {
        m.error = "Invalid section count or armrest set quantity.";
        return m;
    }
    if (!std::isfinite(spec.faceLengthMm) || spec.faceLengthMm <= 100.0 ||
        !std::isfinite(spec.columnLengthMm) || spec.columnLengthMm <= 80.0) {
        m.error = "Face tube and column lengths must be positive.";
        return m;
    }

    if (spec.style == StairStyleKind::Guardrail) {
        m.slopeDeg = 0.0;
    } else if (spec.useStepWH) {
        if (!std::isfinite(spec.stepWMm) || spec.stepWMm <= 1.0 || !std::isfinite(spec.stepHMm) || spec.stepHMm < 0.0) {
            m.error = "Step W and Step H must be valid positive numbers.";
            return m;
        }
        m.slopeDeg = std::clamp(std::atan2(spec.stepHMm, spec.stepWMm) * kRadToDeg, 0.0, 65.0);
    } else {
        m.slopeDeg = std::clamp(spec.angleDeg, 0.0, 65.0);
    }

    const double alphaRad = m.slopeDeg * kDegToRad;
    const double cosA = std::cos(alphaRad);
    const double tanA = std::tan(alphaRad);

    const bool doubleMid = (spec.sectionCount >= 2 && spec.midPillar != StairMidPillarKind::SingleColumn);
    const int nJoints = spec.sectionCount - 1;
    m.columnCountPerSet = 2 + nJoints * (doubleMid ? 2 : 1);

    const double wCol = memberHorizWidth(spec.column);
    const double hFace = memberHeight(spec.faceTube);
    const double hRail = memberHeight(spec.horizontalRail);
    const double wPost = memberHorizWidth(spec.verticalPost);

    const double fixedHorizProjection =
        spec.leftVisibleLightMm + spec.rightVisibleLightMm +
        static_cast<double>(m.columnCountPerSet) * wCol +
        (doubleMid ? static_cast<double>(nJoints) * spec.midColumnGapMm : 0.0);
    const double totalClearAlongFace = spec.faceLengthMm - (fixedHorizProjection / cosA);
    if (totalClearAlongFace <= static_cast<double>(spec.sectionCount) * 20.0) {
        m.error = "Face tube length is too short for the columns and visible overhangs.";
        return m;
    }

    if (!spec.manualSectionLengths || spec.sectionCount == 1) {
        const double each = totalClearAlongFace / static_cast<double>(spec.sectionCount);
        for (int i = 0; i < spec.sectionCount; ++i) m.effectiveSectionLengthsMm[static_cast<std::size_t>(i)] = each;
    } else {
        double sumPrev = 0.0;
        for (int i = 0; i < spec.sectionCount - 1; ++i) {
            const double si = spec.sectionLengthsMm[static_cast<std::size_t>(i)];
            if (!std::isfinite(si) || si <= 20.0) {
                m.error = "Manual section length must exceed 20 mm.";
                return m;
            }
            m.effectiveSectionLengthsMm[static_cast<std::size_t>(i)] = si;
            sumPrev += si;
        }
        const double rem = totalClearAlongFace - sumPrev;
        if (rem <= 20.0) {
            m.error = "Manual section lengths exceed available face tube clear span.";
            return m;
        }
        m.effectiveSectionLengthsMm[static_cast<std::size_t>(spec.sectionCount - 1)] = rem;
    }

    // Vertical post count per section
    m.totalPostsPerSet = 0;
    for (int i = 0; i < spec.sectionCount; ++i) {
        const double secHorizClear = m.effectiveSectionLengthsMm[static_cast<std::size_t>(i)] * cosA;
        int nPosts = 0;
        double gapH = 0.0;
        if (spec.usePostQuantity) {
            nPosts = std::clamp(spec.postQuantity, 1, 128);
        } else {
            const double maxG = std::max(10.0, spec.postMaxGapMm);
            if (!spec.customPostEndGap) {
                nPosts = std::max(1, static_cast<int>(std::ceil((secHorizClear - maxG) / (wPost + maxG) - 1e-9)));
            } else {
                const double eG = std::max(0.0, spec.postEndGapMm);
                const double inner = secHorizClear - 2.0 * eG;
                nPosts = (inner <= wPost + tol::coincident)
                             ? 1
                             : (1 + std::max(1, static_cast<int>(std::ceil((inner - wPost) / (wPost + maxG) - 1e-9))));
            }
        }
        if (!spec.customPostEndGap) {
            gapH = (secHorizClear - nPosts * wPost) / static_cast<double>(nPosts + 1);
        } else if (nPosts == 1) {
            gapH = 0.5 * (secHorizClear - wPost);
        } else {
            gapH = (secHorizClear - 2.0 * spec.postEndGapMm - nPosts * wPost) / static_cast<double>(nPosts - 1);
        }
        if (gapH < -tol::coincident) {
            m.error = "Vertical posts do not fit inside section clear span.";
            return m;
        }
        m.postsPerSection[static_cast<std::size_t>(i)] = nPosts;
        m.postHorizGapsMm[static_cast<std::size_t>(i)] = std::max(0.0, gapH);
        m.totalPostsPerSet += nPosts;
    }

    const int barsPerSec = spec.doubleHorizontalBar ? 2 : 1;
    m.railCountPerSet = spec.sectionCount * barsPerSec;

    // Vertical post center-to-center height (matches 392.38 mm in RS-02)
    if (spec.doubleHorizontalBar) {
        m.postCenterToCenterVerticalMm =
            spec.columnLengthMm + wCol * tanA -
            spec.upperCrossbarSpacingMm - spec.lowerCrossbarSpacingMm - (hRail / cosA);
    } else {
        m.postCenterToCenterVerticalMm =
            spec.columnLengthMm + wCol * tanA -
            spec.lowerCrossbarSpacingMm - (0.5 * hRail / cosA);
    }
    if (m.postCenterToCenterVerticalMm <= 30.0) {
        m.error = "Crossbar spacings exceed column height.";
        return m;
    }

    // BOM row summaries (matching RS-02/11-processing.png & 12-insert-depth.png)
    const auto makeDefaultName = [](const char *prefix, const StairMemberSection &sec) {
        std::ostringstream os;
        os << prefix << " ";
        if (sec.isRectangle) os << "W" << sec.widthMm << " H" << sec.heightMm;
        else os << "D" << sec.diameterMm;
        return os.str();
    };

    const double faceExtra = spec.extendFaceEnds ? (2.0 * std::max(0.0, spec.faceExtendMm)) : 0.0;
    const double colExtra = spec.extendColBottom ? std::max(0.0, spec.colExtendMm) : 0.0;

    const double faceRefLen = spec.faceLengthMm + faceExtra;
    const double colRefLen = spec.locAInsert
        ? (spec.columnLengthMm + colExtra + wCol * tanA + std::max(0.0, spec.colTenonDepthMm))
        : (spec.columnLengthMm + colExtra + 0.5 * wCol * tanA + (0.5 * hFace / cosA));
    const double railRefLen = m.effectiveSectionLengthsMm[0] + (wCol / cosA);
    const double postRefLen = m.postCenterToCenterVerticalMm +
        (spec.locCInsert ? (2.0 * std::max(0.0, spec.postTenonDepthMm)) : 0.0);

    const int sets = spec.armrestNumber;
    m.bomRows[0] = {makeDefaultName("Face tube", spec.faceTube),
                    1 * sets, faceRefLen,
                    formatRefNumber(faceRefLen) + "*" + std::to_string(1 * sets)};
    m.bomRows[1] = {makeDefaultName("Column", spec.column),
                    m.columnCountPerSet * sets, colRefLen,
                    formatRefNumber(colRefLen) + "*" + std::to_string(m.columnCountPerSet * sets)};
    m.bomRows[2] = {makeDefaultName("Horizontal rail", spec.horizontalRail),
                    m.railCountPerSet * sets, railRefLen,
                    formatRefNumber(railRefLen) + "*" + std::to_string(m.railCountPerSet * sets)};
    m.bomRows[3] = {makeDefaultName("Vertical post", spec.verticalPost),
                    m.totalPostsPerSet * sets, postRefLen,
                    formatRefNumber(postRefLen) + "*" + std::to_string(m.totalPostsPerSet * sets)};

    m.valid = true;
    return m;
}

bool compileStairAssemblyParts(
    const StairRailingSpec &spec,
    std::vector<CompiledAuthoringPart> *outParts,
    std::string *error) {
    if (!outParts) return setErr(error, "Missing output parts vector");
    outParts->clear();

    const auto m = computeStairAssemblyMetrics(spec);
    if (!m.valid) return setErr(error, m.error);

    const bool anyChecked = spec.bomChecked[0] || spec.bomChecked[1] ||
                            spec.bomChecked[2] || spec.bomChecked[3];
    if (!anyChecked) {
        return true; // Bounded empty-BOM no-op per RS-02/14-empty-generate
    }

    const double alphaDeg = m.slopeDeg;
    const double alphaRad = alphaDeg * kDegToRad;
    const double cosA = std::cos(alphaRad);
    const double tanA = std::tan(alphaRad);
    const int sets = spec.armrestNumber;

    const auto nameOr = [&](int idx) -> std::string {
        const auto &custom = spec.bomNames[static_cast<std::size_t>(idx)];
        return custom.empty() ? m.bomRows[static_cast<std::size_t>(idx)].defaultName : custom;
    };

    const double wCol = memberHorizWidth(spec.column);
    const double hFace = memberHeight(spec.faceTube);
    const double hRail = memberHeight(spec.horizontalRail);
    const double wPost = memberHorizWidth(spec.verticalPost);
    const bool doubleMid = (spec.sectionCount >= 2 && spec.midPillar != StairMidPillarKind::SingleColumn);

    // Compute exact column center positions along face tube axis [0, faceLen]
    const double faceExt = spec.extendFaceEnds ? std::max(0.0, spec.faceExtendMm) : 0.0;
    const double totalFaceLen = spec.faceLengthMm + 2.0 * faceExt;
    std::vector<double> colAlongFace;
    struct ColRole { bool hasLeftRail = false; bool hasRightRail = false; double extraDropMm = 0.0; };
    std::vector<ColRole> colRoles;

    double cursorAlongFace = faceExt + (spec.leftVisibleLightMm + 0.5 * wCol) / cosA;
    colAlongFace.push_back(cursorAlongFace);
    colRoles.push_back({false, true, 0.0});

    for (int s = 0; s < spec.sectionCount; ++s) {
        const double secLen = m.effectiveSectionLengthsMm[static_cast<std::size_t>(s)];
        cursorAlongFace += secLen + (wCol / cosA);
        if (s < spec.sectionCount - 1 && doubleMid) {
            // Left of double middle pair receives left section rail; right receives right section rail
            colAlongFace.push_back(cursorAlongFace);
            colRoles.push_back({true, false, 0.0});
            cursorAlongFace += (spec.midColumnGapMm + wCol) / cosA;
            const double stepDiffDrop = (spec.midPillar == StairMidPillarKind::DoubleDiffStep)
                                            ? (spec.useStepWH ? spec.stepHMm : std::max(0.0, (spec.midColumnGapMm + wCol) * tanA))
                                            : 0.0;
            colAlongFace.push_back(cursorAlongFace);
            colRoles.push_back({false, true, stepDiffDrop});
        } else {
            const bool isLast = (s == spec.sectionCount - 1);
            colAlongFace.push_back(cursorAlongFace);
            colRoles.push_back({true, !isLast, 0.0});
        }
    }

    // 1. Face tube (Category 0)
    if (spec.bomChecked[0]) {
        PartDrawSpec draw;
        draw.authoredInSmartDraw = false;
        draw.profile = makeMemberTubeProfile(spec.faceTube, totalFaceLen);
        int fid = 1;
        for (double cx : colAlongFace) {
            auto f = makeMatingBranchFeature(
                fid++, spec.column, cx, 180.0, -alphaDeg,
                false, !spec.locAInsert, hFace);
            draw.smartFeatures.push_back(std::move(f));
        }
        if (!draw.isValid()) return setErr(error, "Face tube validation failed.");
        outParts->push_back({nameOr(0), 1 * sets, std::move(draw), {}, 8});
    }

    // 2. Columns (Category 1 — distinct part per column role matching RS-02/24-after-refresh)
    if (spec.bomChecked[1]) {
        const double colBaseExtra = spec.extendColBottom ? std::max(0.0, spec.colExtendMm) : 0.0;
        for (std::size_t ci = 0; ci < colRoles.size(); ++ci) {
            const auto &role = colRoles[ci];
            const double baseL = spec.columnLengthMm + colBaseExtra + role.extraDropMm;
            PartDrawSpec draw;
            draw.authoredInSmartDraw = false;
            int fid = 1;
            double totalColLen = baseL;

            if (spec.locAInsert || spec.faceTube.isRectangle) {
                const double tenon = spec.locAInsert ? std::max(0.0, spec.colTenonDepthMm) : 0.0;
                totalColLen = baseL + wCol * tanA + tenon;
                draw.profile = makeMemberTubeProfile(spec.column, totalColLen);
                if (std::abs(alphaDeg) > tol::angleDeg) {
                    SmartPlaneCut topCut;
                    topCut.xMm = totalColLen - 0.5 * wCol * tanA;
                    topCut.rzDeg = alphaDeg;
                    topCut.cutLeftSide = false;
                    SmartDrawFeature fc;
                    fc.id = "col-top-" + std::to_string(fid++);
                    fc.name = defaultSmartFeatureName(topCut);
                    fc.data = topCut;
                    draw.smartFeatures.push_back(std::move(fc));
                }
            } else {
                const double maxColCornerR = spec.column.isRectangle
                    ? (0.5 * std::hypot(spec.column.widthMm, spec.column.heightMm))
                    : (0.5 * spec.column.diameterMm);
                const double rFace = std::max(0.5 * spec.faceTube.diameterMm, maxColCornerR + 1.0);
                totalColLen = baseL + 0.5 * wCol * tanA + rFace;
                draw.profile = makeMemberTubeProfile(spec.column, totalColLen);
                SmartArcEnd topSaddle;
                topSaddle.rightEnd = true;
                topSaddle.crownCutMode = false;
                topSaddle.radiusMm = rFace;
                topSaddle.penetrationMm = 0.0;
                topSaddle.tiltDeg = alphaDeg;
                SmartDrawFeature fs;
                fs.id = "col-top-" + std::to_string(fid++);
                fs.name = defaultSmartFeatureName(topSaddle);
                fs.data = topSaddle;
                draw.smartFeatures.push_back(std::move(fs));
            }

            // Rail side holes/marks on column (+Y / 0° up-stair right side, -Y / 180° down-stair left side)
            const double zLower = colBaseExtra + spec.lowerCrossbarSpacingMm + 0.5 * (hRail / cosA);
            const double zUpper = colBaseExtra + spec.columnLengthMm + 0.5 * wCol * tanA -
                                  spec.upperCrossbarSpacingMm - 0.5 * (hRail / cosA);
            const auto addColRailJoint = [&](double zPos, bool rightSide) {
                if (zPos <= 15.0 || zPos >= draw.profile.length - 15.0) return;
                draw.smartFeatures.push_back(makeMatingBranchFeature(
                    fid++, spec.horizontalRail, zPos, rightSide ? 0.0 : 180.0,
                    rightSide ? -alphaDeg : alphaDeg,
                    false, !spec.locBInsert, wCol, /*swapAxialTransverse=*/false));
            };
            if (role.hasLeftRail) {
                addColRailJoint(zLower, false);
                if (spec.doubleHorizontalBar) addColRailJoint(zUpper, false);
            }
            if (role.hasRightRail) {
                addColRailJoint(zLower, true);
                if (spec.doubleHorizontalBar) addColRailJoint(zUpper, true);
            }
            if (!draw.isValid()) return setErr(error, "Column part validation failed.");
            outParts->push_back({nameOr(1), 1 * sets, std::move(draw), {}, 8});
        }
    }

    // 3. Horizontal rails (Category 2 — per section x upper/lower bar matching RS-02)
    if (spec.bomChecked[2]) {
        const int barsPerSec = spec.doubleHorizontalBar ? 2 : 1;
        for (int s = 0; s < spec.sectionCount; ++s) {
            const double clearLen = m.effectiveSectionLengthsMm[static_cast<std::size_t>(s)];
            const int nPosts = m.postsPerSection[static_cast<std::size_t>(s)];
            const double gapH = m.postHorizGapsMm[static_cast<std::size_t>(s)];
            const double endGapH = spec.customPostEndGap
                                       ? (nPosts == 1 ? gapH : std::max(0.0, spec.postEndGapMm))
                                       : gapH;
            for (int b = 0; b < barsPerSec; ++b) {
                const bool isUpperBar = (barsPerSec == 2 && b == 0);
                PartDrawSpec draw;
                draw.authoredInSmartDraw = false;
                int fid = 1;
                const double endAllow = hRail * tanA;
                const double tenonAdd = spec.locBInsert ? (2.0 * std::max(0.0, spec.railTenonDepthMm)) : 0.0;
                const double railTotal = clearLen + endAllow + tenonAdd;
                draw.profile = makeMemberTubeProfile(spec.horizontalRail, railTotal);
                const double xOrigin = 0.5 * endAllow + 0.5 * tenonAdd;

                if (std::abs(alphaDeg) > tol::angleDeg) {
                    SmartPlaneCut lc;
                    lc.xMm = 0.5 * endAllow;
                    lc.rzDeg = alphaDeg;
                    lc.cutLeftSide = true;
                    SmartDrawFeature fl;
                    fl.id = "rail-l-" + std::to_string(fid++);
                    fl.name = defaultSmartFeatureName(lc);
                    fl.data = lc;
                    draw.smartFeatures.push_back(std::move(fl));

                    SmartPlaneCut rc;
                    rc.xMm = railTotal - 0.5 * endAllow;
                    rc.rzDeg = alphaDeg;
                    rc.cutLeftSide = false;
                    SmartDrawFeature fr;
                    fr.id = "rail-r-" + std::to_string(fid++);
                    fr.name = defaultSmartFeatureName(rc);
                    fr.data = rc;
                    draw.smartFeatures.push_back(std::move(fr));
                }

                // Vertical post joints: underside (180°) on upper bar; topside (0°) on lower bar
                const double faceAngle = isUpperBar ? 180.0 : 0.0;
                for (int k = 0; k < nPosts; ++k) {
                    const double xh = endGapH + 0.5 * wPost + k * (wPost + gapH);
                    const double sAlong = xOrigin + (xh / cosA);
                    if (sAlong <= 8.0 || sAlong >= railTotal - 8.0) continue;
                    draw.smartFeatures.push_back(makeMatingBranchFeature(
                        fid++, spec.verticalPost, sAlong, faceAngle,
                        isUpperBar ? -alphaDeg : alphaDeg,
                        false, !spec.locCInsert, hRail));
                }
                if (!draw.isValid()) return setErr(error, "Horizontal rail validation failed.");
                outParts->push_back({nameOr(2), 1 * sets, std::move(draw), {}, 8});
            }
        }
    }

    // 4. Vertical posts (Category 3 — 1 unified part type with demand = totalPostsPerSet * sets)
    if (spec.bomChecked[3] && m.totalPostsPerSet > 0) {
        PartDrawSpec draw;
        draw.authoredInSmartDraw = false;
        int fid = 1;
        if (!spec.locCInsert && !spec.horizontalRail.isRectangle && !spec.verticalPost.isRectangle &&
            spec.horizontalRail.diameterMm > spec.verticalPost.diameterMm + 0.5) {
            // Exact 3D cylinder-cylinder saddle cope matching RS-02/25-vertical-group (382.425 mm)
            const double rRail = 0.5 * spec.horizontalRail.diameterMm;
            draw.profile = makeMemberTubeProfile(spec.verticalPost, m.postCenterToCenterVerticalMm);
            SmartArcEnd botSaddle;
            botSaddle.rightEnd = false;
            botSaddle.crownCutMode = false;
            botSaddle.radiusMm = rRail;
            botSaddle.penetrationMm = 0.0;
            botSaddle.tiltDeg = alphaDeg;
            SmartDrawFeature fb;
            fb.id = "post-bot-" + std::to_string(fid++);
            fb.name = defaultSmartFeatureName(botSaddle);
            fb.data = botSaddle;
            draw.smartFeatures.push_back(std::move(fb));

            if (spec.doubleHorizontalBar || spec.style == StairStyleKind::Guardrail) {
                SmartArcEnd topSaddle = botSaddle;
                topSaddle.rightEnd = true;
                SmartDrawFeature ft;
                ft.id = "post-top-" + std::to_string(fid++);
                ft.name = defaultSmartFeatureName(topSaddle);
                ft.data = topSaddle;
                draw.smartFeatures.push_back(std::move(ft));
            }
        } else {
            const double tenon = spec.locCInsert ? (2.0 * std::max(0.0, spec.postTenonDepthMm)) : 0.0;
            const double clearClear = std::max(30.0, m.postCenterToCenterVerticalMm - (hRail / cosA) + tenon);
            const double endAllow = wPost * tanA;
            const double postTotal = clearClear + endAllow;
            draw.profile = makeMemberTubeProfile(spec.verticalPost, postTotal);
            if (std::abs(alphaDeg) > tol::angleDeg) {
                SmartPlaneCut bc;
                bc.xMm = 0.5 * endAllow;
                bc.rzDeg = alphaDeg;
                bc.cutLeftSide = true;
                SmartDrawFeature fb;
                fb.id = "post-bot-" + std::to_string(fid++);
                fb.name = defaultSmartFeatureName(bc);
                fb.data = bc;
                draw.smartFeatures.push_back(std::move(fb));

                SmartPlaneCut tc;
                tc.xMm = postTotal - 0.5 * endAllow;
                tc.rzDeg = alphaDeg;
                tc.cutLeftSide = false;
                SmartDrawFeature ft;
                ft.id = "post-top-" + std::to_string(fid++);
                ft.name = defaultSmartFeatureName(tc);
                ft.data = tc;
                draw.smartFeatures.push_back(std::move(ft));
            }
        }
        if (!draw.isValid()) return setErr(error, "Vertical post validation failed.");
        outParts->push_back({nameOr(3), m.totalPostsPerSet * sets, std::move(draw), {}, 8});
    }

    for (auto &pt : *outParts) {
        pt.autoCuttingLineProcess = spec.cuttingLineProcess;
        pt.autoPipeFaceProcess = spec.pipeFaceProcess;
    }

    return true;
}

} // namespace ltc
