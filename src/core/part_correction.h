#pragma once

#include "cam_ids.h"
#include "cam_profile.h"
#include "math_types.h"
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace ltc {

struct CamTwoDPrimitive {
  bool isArc = false;
  Vec2 start{0.0, 0.0};   // (xMm along tube, sMm around unwrapped perimeter)
  Vec2 end{0.0, 0.0};
  Vec2 center{0.0, 0.0};
  double radiusMm = 0.0;
  double sweepDeg = 0.0;
  bool operator==(const CamTwoDPrimitive &) const = default;
};

struct CamTwoDContour {
  std::string layerId = "layer-1";
  bool isMark = false;
  bool closed = true;
  std::vector<CamTwoDPrimitive> primitives;
  bool operator==(const CamTwoDContour &) const = default;
};

// 4-axis transverse normal vector control node on [0, 1] perimeter ratio.
// ADR-001 law: axialTiltDeg must be 0.0 (|normal.x| < 1e-9); non-zero fails closed.
struct ContourVectorNode {
  double sRatio = 0.0;
  double angleDeg = 0.0;
  double axialTiltDeg = 0.0;
  bool operator==(const ContourVectorNode &) const = default;
};

struct ContourVectorProfile {
  std::string headName = "BC.BM03E.1002";
  double followHeightMm = 1.0;
  double allowanceMm = 1.0;
  double deviationDistanceMm = 20.0;
  double smoothMaxAngleDeg = 30.0;
  std::vector<ContourVectorNode> nodes;
  bool hasInterference = false;
  bool operator==(const ContourVectorProfile &) const = default;
};

enum class PartCorrectionOpKind {
  RCornerAdjust,
  MirrorYoz,
  RotateSection,
  DrawText,
  WrappingLine,
  CurveSegment,
  MergeConnectingLine,
  BreakCurve,
  SplitLongHole,
  ReplaceAsLine,
  QuickSpecialToolpath,
  AutoAntiCollision,
  ManualContourVector
};

struct PartCorrectionStep {
  PartCorrectionOpKind kind = PartCorrectionOpKind::RCornerAdjust;

  // PC-01: R corner adjust
  double targetCornerRadiusMm = 0.0;
  double nominalCornerRadiusMm = 0.0;

  // PC-03: Rotate section / Re-rotate
  double rotateAngleDeg = 0.0;

  // PC-04: Draw text
  std::string fontFamily;
  std::string text;
  double textHeightMm = 20.0;
  std::string layerId = "layer-1";
  bool rotate90 = false;
  bool disruptText = false;
  Vec2 placementChart{0.0, 0.0};
  std::string groupId;
  std::vector<CamTwoDContour> glyphContours;

  // PC-05: Drawing wrapping line
  Vec2 startChart{0.0, 0.0};
  Vec2 endChart{0.0, 0.0};
  bool shiftAlternateRoute = false;

  // PC-06: Curve segment
  std::string targetLocalId;
  Vec2 splitChart{0.0, 0.0};
  double splitRatio = 0.5;
  bool ctrlReverse = false;

  // PC-07..11: Multi-contour / topological operations
  std::vector<std::string> targetLocalIds;
  double maxDistanceMm = 0.1;
  bool applyAll = false;
  bool onlyMergePath = true;
  std::map<std::string, std::string> fragmentLayers;
  std::map<std::string, std::string> fragmentIntersectTags;

  // PC-09: Split long hole
  bool equalParts = true;
  double segmentLengthMm = 20.0;
  double toleranceMm = 0.1;

  // PC-10: Replace as line
  double maxWidthMm = 0.1;

  // PC-11: Quick set special toolpath
  double overrunMm = 0.8;

  // PC-12 / PC-13: Toolpath anti-collision & Manual contour vector
  ContourVectorProfile vectorProfile;

  bool operator==(const PartCorrectionStep &) const = default;
};

} // namespace ltc
