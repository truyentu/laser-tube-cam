#pragma once

#include "math_types.h"
#include "tube_profile.h"
#include <cstddef>
#include <string>
#include <variant>
#include <vector>

namespace ltc {

enum class SmartFeatureKind {
    BranchHole,
    SharpVGroove,
    PlaneCut,
    ArcEnd
};

enum class BranchShapeKind {
    Circle,
    Rectangle,
    Waist,
    Ellipse,
    NestedHole,
    RegularPolygon
};

enum class NestedHoleShapeKind {
    Circular,
    Square,
    Elliptical,
    Stadium
};

struct SmartNestedHoleItem {
    NestedHoleShapeKind kind = NestedHoleShapeKind::Circular;
    double centerXMm = 0.0;         // Transverse coordinate on 2D Nested Hole canvas (mm)
    double centerYMm = 0.0;         // Longitudinal coordinate on 2D Nested Hole canvas (mm)
    double diameterMm = 20.0;       // Used when kind == Circular
    double widthMm = 20.0;          // Used for Square / Elliptical / Stadium
    double heightMm = 12.0;         // Used for Square / Elliptical / Stadium
    double cornerRadiusMm = 0.0;    // Used when kind == Square
    double rotationDeg = 0.0;       // Local 2D canvas rotation [-360, 360]
    bool isMark = false;            // Per-item mark vs through-cut
    int parentIndex = -1;           // -1 = root outer contour; >= 0 = nested inside holes[parentIndex]
    bool operator==(const SmartNestedHoleItem &) const = default;
};

enum class VGrooveKind {
    Sharp,
    Round,
    Left90,
    Right90,
    CutBottom,
    BottomReleaseHole
};

struct SmartBranchHole {
    BranchShapeKind shape = BranchShapeKind::Circle;
    double diameterMm = 16.0;       // Used when shape == Circle (> 0)
    double widthMm = 20.0;          // Local axial/major dimension (> 0 for non-Circle)
    double heightMm = 12.0;         // Local transverse/minor dimension (> 0 for non-Circle)
    double cornerRadiusMm = 0.0;    // Used when shape == Rectangle (>= 0, < 0.5*min(width, height))
    bool throughAll = false;        // true = cut completely through both walls; false = single-direction depth
    double extrusionLengthMm = 50.0;// Used when !throughAll (> 0)
    bool reverseDirection = false;  // Reverses cutter extrusion direction along its local axis
    bool reverseCut = false;        // TubeKit "Reverse cut": boolean intersection keeping material inside cutter
    bool isMark = false;            // AP-02 Mark: non-penetrating surface intersection contour on Layer 8 (Mark)
    double xMm = 50.0;              // Longitudinal position along tube (+X)
    double yMm = 0.0;               // Transverse Y offset from tube centerline
    double zMm = 0.0;               // Transverse Z offset from tube centerline
    double rxDeg = 0.0;             // Rotation around tube +X axis (selects face / circumferential angle, [-360, 360])
    double ryDeg = 0.0;             // Oblique tilt around Y axis ([-75, 75])
    double rzDeg = 0.0;             // Oblique tilt around Z axis ([-75, 75])
    bool arrayEnabled = false;
    int axialCount = 1;             // [1..64]
    double axialPitchMm = 30.0;     // Finite; if axialCount > 1, |axialPitchMm| > tol::coincident
    int rotaryCount = 1;            // [1..36]
    double rotaryStepDeg = 90.0;    // Finite; if rotaryCount > 1, |rotaryStepDeg| > tol::angleDeg
    bool arrangeByXY = false;       // TubeKit local X/Y branch array mode (Arrange by X/Y branch)
    double arrayOffsetXMm = 30.0;   // Transverse X pitch
    int arrayCountX = 1;            // [1..32]
    double arrayOffsetYMm = 30.0;   // Longitudinal Y pitch
    int arrayCountY = 1;            // [1..64]
    std::vector<SmartNestedHoleItem> nestedHoles; // Populated when shape == NestedHole
    bool extrudeFromCenter = false; // TubeKit center-origin extrusion [0, ±extrusionLengthMm] & X_tk/Y_tk section basis
    bool globalXYArray = false;     // TubeKit global X/Y array when !arrangeByXY
    int polygonSides = 6;           // Used when shape == RegularPolygon: [3..12] (C187, default hexagon)
    double polygonRotationDeg = 0.0;// Used when shape == RegularPolygon: in-plane rotation [-360, 360]
    bool operator==(const SmartBranchHole &) const = default;
};

struct SmartSharpVGroove {
    VGrooveKind grooveKind = VGrooveKind::Sharp;
    double xMm = 50.0;              // V-tip longitudinal position along +X
    double vAngleDeg = 90.0;        // Included V opening angle in (10.0, 160.0)
    double bottomClearanceMm = 1.0; // Remaining uncut ligament thickness Z at bottom >= 0.0
    double faceRotationDeg = 0.0;   // Rotation around +X selecting which side of tube receives V-groove
    bool isMark = false;            // Optional mark-only mode
    bool arrayEnabled = false;
    int axialCount = 1;             // [1..32]
    double axialPitchMm = 50.0;     // If axialCount > 1, |axialPitchMm| > tol::coincident
    double bendRadiusMm = 1.0;      // Round V-groove tip bend radius R (> 0)
    double bendKFactor = 0.62;      // Bend K-factor (0, 2]
    bool useDefaultKFactor = false;
    bool offsetCut = false;         // 5-axis bevel option (rejected by ADR-001 4-axis guard when true)
    bool fmJoint = false;           // 5-axis F/M joint option (rejected by ADR-001 4-axis guard when true)
    bool bottomCut = false;         // CutBottom / BottomReleaseHole bottom relief toggle
    double leftAngleDeg = 45.0;     // Asymmetric left bevel angle A (5, 80)
    double rightAngleDeg = 45.0;    // Asymmetric right bevel angle B (5, 80)
    double bottomInnerWidthXMm = 0.1;
    double bottomInnerLengthYMm = 0.1;
    double bottomSideWidthWMm = 0.1;
    double bottomSideDepthDMm = 0.1;
    bool arcReleaseHole = false;
    double releaseWidthWMm = 1.0;
    double releaseHeightHMm = 1.0;
    double chamferRMm = 0.5;
    bool operator==(const SmartSharpVGroove &) const = default;
};

struct SmartPlaneCut {
    double xMm = 0.0;
    double yMm = 0.0;
    double zMm = 0.0;
    double rxDeg = 0.0;
    double ryDeg = 0.0;
    double rzDeg = 45.0;            // Normal begins as (+1, 0, 0), rotated by Rx * Ry * Rz; requires |nx| >= 0.25
    bool cutLeftSide = true;        // true = discard -X side (left cutting surface); false = discard +X side
    bool operator==(const SmartPlaneCut &) const = default;
};

enum class EndCutProfileKind {
    Arc,
    ConcaveRhombus,
    ConvexRhombus,
    ConvexArc
};

struct SmartArcEnd {
    bool rightEnd = false;          // false = left end near x=0; true = right end near x=L
    double radiusMm = 25.0;         // Mating/crown cylinder radius (> 1.0)
    double centerOffsetMm = 0.0;    // Transverse offset of cylinder axis from tube centerline
    double penetrationMm = 15.0;    // Axial interval L from tube end to cylinder center / chevron depth
    double rotateXDeg = 0.0;        // Rotation around tube longitudinal axis
    bool reverseAxis = false;       // TubeKit Reverse (180° around vertical Z_tk in crownCutMode)
    bool crownCutMode = false;      // TubeKit convex rounded crown (EndBox \ VerticalCylinder)
    double tiltDeg = 0.0;           // Mating cylinder axis tilt off perpendicular [-75, 75] deg
    EndCutProfileKind endProfileKind = EndCutProfileKind::Arc;
    bool operator==(const SmartArcEnd &) const = default;
};

using SmartFeaturePayload = std::variant<SmartBranchHole, SmartSharpVGroove, SmartPlaneCut, SmartArcEnd>;

struct SmartDrawFeature {
    std::string id;
    std::string name;
    bool hidden = false;
    SmartFeaturePayload data = SmartBranchHole{};
    SmartFeatureKind kind() const;
    bool isMarkFeature() const;
    bool operator==(const SmartDrawFeature &) const = default;
};

inline constexpr std::size_t kMaxSmartDrawExpandedInstances = 256;

std::size_t smartFeatureInstanceCount(const SmartDrawFeature &feature);
Vec3 smartPlaneCutNormal(const SmartPlaneCut &cut);
TubeProfile tubeProfileFromCam(const CamProfile &profile);
double nestedHoleArea2D(const SmartNestedHoleItem &item);
double nestedHoleSignedDistance2D(const SmartNestedHoleItem &item, double u, double v);
double nestedHoleBoundaryDistance2D(const SmartNestedHoleItem &item, double u, double v);
bool nestedHoleContainsPoint2D(const SmartNestedHoleItem &item, double u, double v, double eps = 1e-3);
bool nestedHoleContainsOther2D(const SmartNestedHoleItem &outer, const SmartNestedHoleItem &inner);
bool nestedHolesAreCoincidentDuplicate(const SmartNestedHoleItem &a, const SmartNestedHoleItem &b);
void recomputeNestedHoleContainment(std::vector<SmartNestedHoleItem> &items);
bool validateSmartDrawFeature(const SmartDrawFeature &feature, const TubeProfile &baseProfile, std::string *error = nullptr);
std::string defaultSmartFeatureName(const SmartFeaturePayload &payload);

} // namespace ltc
