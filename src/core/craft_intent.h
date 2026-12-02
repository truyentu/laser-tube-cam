#pragma once
#include "math_types.h"
#include "project_layers.h"
#include <map>
#include <variant>

namespace ltc {
enum class CraftOperation { Start, Lead, Compensation, Microjoint };
enum class StartMethod { Angle, Priority };
enum class StartPriority { Near, Far, LongSide, MaxZ };
enum class ClosureMode { Seal, Overcut, Gap };
struct StartIntent {
  double accuracy = .1, angle = 0;
  StartMethod method = StartMethod::Angle;
  std::array<StartPriority,4> priority{StartPriority::Near,StartPriority::Far,StartPriority::LongSide,StartPriority::MaxZ};
  std::array<bool,4> enabled{true,false,false,false};
  bool avoidCorner = false, avoidVertex = false;
  std::optional<double> manualPositionRatio;
  ClosureMode closureMode = ClosureMode::Seal;
  double closureLengthMm = 0.0;
  bool operator==(const StartIntent &) const = default;
};
enum class LeadType { None, Straight, Arc };
struct LeadEndIntent {
  LeadType type = LeadType::Straight;
  double angle = 90, length = 3, radius = 3;
  bool operator==(const LeadEndIntent &) const = default;
};
struct LeadIntent {
  LeadEndIntent in, out;
  bool sectionPosition = false, holePosition = false;
  double sectionAngle = 0;
  int holeSide = 0; // near, far, long side, vertex
  bool outerInnerFlip = false;
  double outsidePlateInMm = 0.0, outsidePlateOutMm = 0.0;
  bool operator==(const LeadIntent &) const = default;
};
enum class CompensationSide { Automatic, Inward, Outward };
enum class CompensationCorner { Sharp90, Round };
enum class ExtendedCompensationMode { MaxCutting, MinCutting };
struct CompensationIntent {
  double distance = 0;
  CompensationSide side = CompensationSide::Automatic;
  CompensationCorner corner = CompensationCorner::Sharp90;
  bool allowExtended = false;
  ExtendedCompensationMode extendedMode = ExtendedCompensationMode::MaxCutting;
  bool operator==(const CompensationIntent &) const = default;
};
enum class JointMethod { Count, Interval };
enum class PathRange { Any, Below, Above, Between };
struct ManualMicrojoint {
  double positionRatio = 0.0;
  double widthMm = 2.0;
  bool moveStart = false;
  bool operator==(const ManualMicrojoint &) const = default;
};
struct MicrojointIntent {
  JointMethod method = JointMethod::Count;
  double count = 5, interval = 10, width = 1;
  bool moveStart = true;
  PathRange range = PathRange::Any;
  double minimum = 0, maximum = 999;
  bool batchEnabled = true;
  std::vector<ManualMicrojoint> manualJoints;
  bool operator==(const MicrojointIntent &) const = default;
};
enum class WindingTarget { Toggle, Clockwise, CounterClockwise };
struct ReverseIntent {
  bool reversed = false;
  std::optional<WindingTarget> explicitWinding;
  bool operator==(const ReverseIntent &) const = default;
};
struct MoveIntent {
  double dxMm = 0.0, dyMm = 0.0;
  bool operator==(const MoveIntent &) const = default;
};
enum class IntersectHoleMode { Common, Vertical, Horizontal };
struct IntersectHoleIntent {
  IntersectHoleMode mode = IntersectHoleMode::Vertical;
  bool operator==(const IntersectHoleIntent &) const = default;
};
struct InnerContourIntent {
  bool enabled = true;
  bool operator==(const InnerContourIntent &) const = default;
};
enum class WeldseamMode { SectionAntiInterference, SeamAvoidance };
struct WeldseamCompensationIntent {
  WeldseamMode mode = WeldseamMode::SectionAntiInterference;
  double seamAngleDeg = 0.0;
  double seamWidthMm = 2.0;
  double offsetDepthMm = 1.0;
  bool operator==(const WeldseamCompensationIntent &) const = default;
};
enum class SplicingKind { Male, Female, HalfWeldHalfMale, HalfWeldHalfFemale };
struct MaleFemaleSplicingIntent {
  SplicingKind kind = SplicingKind::Male;
  double offsetCutMm = 1.0;
  bool operator==(const MaleFemaleSplicingIntent &) const = default;
};
enum class CutoffChopMode { Grid, Corner, Manual };
struct ManualChopChord {
  Vec2 start{0.0, 0.0};
  Vec2 end{0.0, 0.0};
  bool operator==(const ManualChopChord &) const = default;
};
struct CutoffChopIntent {
  CutoffChopMode mode = CutoffChopMode::Grid;
  bool offsetStart = false;
  double startOffsetMm = 0.0;
  int gridCountX = 1;
  int gridCountY = 1;
  bool cornerDouble = false;
  double cornerDistanceMm = 0.0;
  std::vector<ManualChopChord> manualLines;
  bool operator==(const CutoffChopIntent &) const = default;
};
enum class FlycutKind { Arc, SquareHole };
struct FlycutContourIntent {
  FlycutKind kind = FlycutKind::Arc;
  std::string groupId;
  int sequenceIndex = 0;
  int groupSize = 1;
  bool sortAlongY = false;
  bool bySegment = false;
  double segmentLengthMm = 200.0;
  bool bySurface = false;
  double fittingAccuracyMm = 0.001;
  double maxIntervalMm = 50.0;
  double allowableDeviationMm = 1.0;
  double entryAngleDeg = 0.0;
  bool operator==(const FlycutContourIntent &) const = default;
};
struct BridgeLinkSpec {
  std::string bridgeId;
  std::string partnerLocalId;
  bool isPrimary = true;
  Vec2 pickStart{0.0, 0.0};
  Vec2 pickEnd{0.0, 0.0};
  double maxDistanceMm = 10.0;
  double widthMm = 1.0;
  bool operator==(const BridgeLinkSpec &) const = default;
};
struct BridgeContourIntent {
  std::vector<BridgeLinkSpec> links;
  bool operator==(const BridgeContourIntent &) const = default;
};
using CraftSettings = std::variant<StartIntent, LeadIntent, CompensationIntent, MicrojointIntent>;
struct CraftRequest {
  bool all = false, cutoff = true, hole = true, pseudo = false;
  CraftSettings settings;
  bool operator==(const CraftRequest &) const = default;
};
struct CraftDraft { LayerToken token; CraftRequest request; };
struct ContourCraftIntent {
  std::optional<StartIntent> start;
  std::optional<LeadIntent> lead;
  std::optional<CompensationIntent> compensation;
  std::optional<MicrojointIntent> microjoint;
  std::optional<ReverseIntent> reverse;
  std::optional<MoveIntent> move;
  std::optional<IntersectHoleIntent> intersectHole;
  std::optional<InnerContourIntent> innerContour;
  std::optional<WeldseamCompensationIntent> weldseam;
  std::optional<MaleFemaleSplicingIntent> splicing;
  std::optional<CutoffChopIntent> cutoff;
  std::optional<FlycutContourIntent> flycut;
  std::optional<BridgeContourIntent> bridge;
  bool operator==(const ContourCraftIntent &) const = default;
};
inline bool hasAnyCraftIntent(const ContourCraftIntent &i) {
  return i.start || i.lead || i.compensation || i.microjoint || i.reverse || i.move ||
         i.intersectHole || i.innerContour || i.weldseam || i.splicing ||
         i.cutoff || i.flycut || i.bridge;
}
struct CraftState {
  std::uint64_t epoch = 1;
  std::map<std::string,ContourCraftIntent> contours;
  std::map<CraftOperation,CraftRequest> lastApplied;
  bool operator==(const CraftState &) const = default;
};
struct CraftContour {
  std::string localId;
  ContourKind kind = ContourKind::Cutoff;
  std::optional<double> pathLengthMm;
};

enum class CraftClearKind {
  StartClosure, LeadIn, LeadOut, Compensation,
  Microjoint, Reverse, Move,
  IntersectHole, InnerContour, WeldseamCompensation,
  Cutoff, ArcFlycut, SquareHoleFlycut, Bridge,
  All
};

// Small, side-effect-free domain operations used by both the UI staging layer
// and the persistent authoring model.  They return false for a true no-op.
bool applyCraftClear(ContourCraftIntent &, CraftClearKind);
bool applyCraftMove(ContourCraftIntent &, const MoveIntent &);
bool applyCraftReverse(ContourCraftIntent &, const ReverseIntent &);
bool applyCraftClosure(ContourCraftIntent &, ClosureMode, double closureLengthMm);
bool applyManualStart(ContourCraftIntent &, double positionRatio,
                      ClosureMode = ClosureMode::Seal, double closureLengthMm = 0.0);
bool applyManualMicrojoint(ContourCraftIntent &, const ManualMicrojoint &);
bool applyOuterInnerFlip(ContourCraftIntent &, bool enabled = true);
CraftDraft editCraft(const LayerProject &, const LayerWorkspace &, const CraftState &, CraftOperation);
LayerImpact previewCraft(const LayerProject &, const LayerWorkspace &, const CraftState &,
                         const CraftDraft &, const std::vector<CraftContour> &);
LayerImpact applyCraft(LayerProject &, const LayerWorkspace &, CraftState &,
                       const CraftDraft &, const std::vector<CraftContour> &);
void validateCraftState(const CraftState &, const LayerPart &);
} // namespace ltc
