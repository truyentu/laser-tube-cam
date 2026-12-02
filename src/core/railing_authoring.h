#pragma once

#include "cam_part.h"
#include "part_draw_spec.h"
#include <array>
#include <string>
#include <vector>

namespace ltc {

struct CompiledAuthoringPart {
    std::string name;
    int demand = 1;
    PartDrawSpec drawSpec;
    std::vector<CamTwoDContour> twoDEdits;
    int markingLayerSlot = 8; // 1..8 target layer for Mark contours (default Layer 8)
    bool autoWeldseamAvoidance = false;
    double autoWeldseamAngleDeg = 0.0;
    int autoCuttingLineProcess = 0; // 0 = No process, 1 = Weldseam compensation
    int autoPipeFaceProcess = 0;    // 0 = No process, 1 = Intersect hole, 2 = Max cutting
};

// ============================================================================
// AP-06: Quick create part
// ============================================================================

enum class QuickEndCutKind {
    StraightCut = 0,
    ConcaveArc = 1,
    ConvexArc = 2,
    ConcaveRhombus = 3,
    ConvexRhombus = 4
};

enum class QuickHoleShape {
    Square = 0,
    Circular = 1,
    Rhombus = 2,
    Waist = 3
};

enum class QuickHoleDistribution {
    EqualSpacing = 0,
    MiddleFixed = 1,
    BothEndsFixed = 2,
    UnequalSpacing = 3
};

enum class QuickHoleDepth {
    SingleHole = 0,
    ReverseHole = 1,
    ThroughHole = 2
};

struct QuickHoleRow {
    QuickHoleShape shape = QuickHoleShape::Square;
    double widthMm = 0.2;
    double heightMm = 0.2;
    double chamferRMm = 0.0;
    double diameterMm = 0.1;
    QuickHoleDistribution distribution = QuickHoleDistribution::EqualSpacing;
    int holeCount = 0;
    double holeIntervalMm = 0.0;
    std::vector<double> unequalIntervalsMm;
    double headLengthMm = 0.0;
    double tailLengthMm = 0.0;
    QuickHoleDepth depth = QuickHoleDepth::SingleHole;
    double intersectionAngleDeg = 0.0;
    double faceTubeAngleDeg = 0.0;
    double holeRotationDeg = 0.0;
    bool isMark = false;
};

struct QuickTextRow {
    std::string content = "Text";
    std::string fontName = "SimSun";
    double heightMm = 10.0;
    double widthMm = 8.0;
    double directionDeg = 0.0;
    double headLengthMm = 15.0;
    double faceTubeAngleDeg = 0.0;
    bool isMark = true;
};

struct QuickPartTabSpec {
    std::string name = "Part1#";
    double basicLengthMm = 100.0;
    double singleSideLengthMm = 100.0;
    double totalLengthMm = 100.0;
    int tubeCount = 1;
    QuickEndCutKind leftEnd = QuickEndCutKind::StraightCut;
    bool leftBevelXEnabled = true;
    double leftBevelXDeg = 0.0;
    bool leftBevelZEnabled = false;
    double leftBevelZDeg = 0.0;
    double leftArcDiaMm = 0.0;
    double leftEndDepthMm = 0.0;
    QuickEndCutKind rightEnd = QuickEndCutKind::StraightCut;
    bool rightBevelXEnabled = true;
    double rightBevelXDeg = 0.0;
    bool rightBevelZEnabled = false;
    double rightBevelZDeg = 0.0;
    double rightArcDiaMm = 0.0;
    double rightEndDepthMm = 0.0;
    bool enableWeldseam = false;
    double weldseamAngleDeg = 0.0;
    bool nestedHoleRecognition = true;
    std::vector<QuickHoleRow> holes;
    std::vector<QuickTextRow> texts;
};

struct QuickCreateTubeSpec {
    bool isCircle = false; // false = Rectangle, true = Circle
    double cornerRadiusMm = 1.5;
    double heightMm = 50.0;
    double widthMm = 50.0;
    double diameterMm = 50.0;
    double stockLengthMm = 6000.0;
    double wallThicknessMm = 1.0;
    bool deleteInterference = true;
    int markingLayerSlot = 8; // Default Layer 8 (Engrave/Mark)
};

struct QuickSpacingResult {
    bool valid = false;
    std::string error;
    double axialHoleSpanMm = 0.0;
    double intervalMm = 0.0;
    double headLengthMm = 0.0;
    double tailLengthMm = 0.0;
    std::vector<double> centersMm;
};

double quickHoleAxialSpanMm(const QuickHoleRow &row);
QuickSpacingResult computeQuickHoleSpacing(double referenceLengthMm, const QuickHoleRow &row);
void syncQuickTabLengthsFromBasic(const QuickCreateTubeSpec &tube, QuickPartTabSpec &tab);
std::vector<CamTwoDContour> buildVectorTextContours2D(
    const std::string &text,
    double startXMm,
    double centerSMm,
    double charHeightMm,
    double charWidthMm,
    double directionDeg,
    double perimeterMm,
    const std::string &layerId = "layer-8",
    int exteriorChirality = 1);
bool compileQuickCreatePartTab(
    const QuickCreateTubeSpec &tube,
    const QuickPartTabSpec &tab,
    CompiledAuthoringPart *outPart,
    std::string *error = nullptr);

// ============================================================================
// RS-01: Add railing part (943x624)
// ============================================================================

enum class RailingComponentKind {
    HorizontalRail = 0,
    Column = 1,
    VerticalPost = 2,
    FaceTube = 3
};

struct RailingPartSpec {
    RailingComponentKind component = RailingComponentKind::HorizontalRail;
    bool mainIsRectangle = false; // false = Circle, true = Rectangle
    double measureLengthMm = 500.0;
    double wallThicknessMm = 3.0;
    double diameterMm = 50.0;
    double widthMm = 50.0;
    double heightMm = 50.0;
    double cornerRadiusMm = 3.0;

    bool useRatio = false;
    double angleDeg = 80.0;
    double railingWMm = 200.0;
    double railingHMm = 100.0;

    bool endIsCircle = false; // Default Rectangle per RS-01
    double endDiameterMm = 60.0;
    double endWidthMm = 50.0;
    double endHeightMm = 50.0;

    bool surfaceHoleEnabled = true;
    bool splicingIsCircle = false; // Default Rectangle per RS-01
    double splicingCornerRMm = 3.0;
    double sideAMm = 30.0;
    double sideBMm = 30.0;
    double splicingDiameterMm = 25.0;

    bool useHoleCount = false; // false = Max interval, true = Hole count
    double maxIntervalMm = 80.0;
    int holeCount = 3;

    bool customEndGap = false; // false = Distributed, true = Custom
    double customEndGapMm = 80.0;

    bool twoSide = false;       // false = One side, true = Two-side
    bool insertAssembly = true; // false = Mark (L8), true = Insert (L1)
};

struct RailingHoleLayout {
    bool valid = true;
    std::string error;
    int holeCount = 0;
    double actualHorizontalGapMm = 0.0;
    double effectiveEndGapMm = 0.0;
    std::vector<double> centersAlongTubeMm;
};

double effectiveRailingAngleDeg(const RailingPartSpec &spec);
RailingHoleLayout computeRailingHoleLayout(const RailingPartSpec &spec);
bool compileRailingPart(
    const RailingPartSpec &spec,
    CompiledAuthoringPart *outPart,
    std::string *error = nullptr);

// ============================================================================
// RS-02: Dismantling of stair railings (4-page assembly wizard)
// ============================================================================

enum class StairStyleKind {
    Handrail = 0,
    Guardrail = 1
};

enum class StairMidPillarKind {
    SingleColumn = 0,
    DoubleSameStep = 1,
    DoubleDiffStep = 2
};

struct StairMemberSection {
    bool isRectangle = false;
    double wallMm = 2.0;
    double diameterMm = 30.0;
    double widthMm = 30.0;
    double heightMm = 30.0;
    double cornerRadiusMm = 2.0;
};

struct StairRailingSpec {
    // Page 1: Appearance style
    StairStyleKind style = StairStyleKind::Handrail;
    bool doubleHorizontalBar = false;
    int sectionCount = 1; // 1..3
    StairMidPillarKind midPillar = StairMidPillarKind::SingleColumn;

    // Page 2: Armrest param
    bool useStepWH = false;
    double angleDeg = 30.0;
    double stepWMm = 500.0;
    double stepHMm = 250.0;
    StairMemberSection faceTube{false, 2.0, 30.0, 30.0, 30.0, 2.0};
    StairMemberSection column{false, 2.0, 25.0, 25.0, 25.0, 2.0};
    StairMemberSection horizontalRail{false, 2.0, 18.0, 18.0, 18.0, 2.0};
    StairMemberSection verticalPost{false, 2.0, 15.0, 15.0, 15.0, 1.5};

    // Page 3: Relative position
    double faceLengthMm = 2000.0;
    bool manualSectionLengths = false;
    double leftVisibleLightMm = 110.0;
    double rightVisibleLightMm = 110.0;
    std::array<double, 3> sectionLengthsMm{1688.231, 829.682, 540.0};
    double midColumnGapMm = 50.0;
    double columnLengthMm = 500.0;
    bool usePostQuantity = false;
    double postMaxGapMm = 110.0;
    int postQuantity = 5;
    bool customPostEndGap = false;
    double postEndGapMm = 110.0;
    double upperCrossbarSpacingMm = 50.0;
    double lowerCrossbarSpacingMm = 50.0;

    // Page 4: Processing List
    bool locAInsert = false; // Column <-> Face tube
    double colTenonDepthMm = 2.0;
    bool locBInsert = false; // Horizontal rail <-> Column
    double railTenonDepthMm = 2.0;
    bool locCInsert = false; // Vertical post <-> Horizontal rail
    double postTenonDepthMm = 2.0;
    bool extendFaceEnds = false;
    double faceExtendMm = 10.0;
    bool extendColBottom = false;
    double colExtendMm = 10.0;
    int cuttingLineProcess = 0; // 0 = No process, 1 = Weldseam compensation
    int pipeFaceProcess = 0;    // 0 = No process, 1 = Intersect hole, 2 = Max cutting
    int armrestNumber = 1;      // Complete set quantity >= 1
    std::array<bool, 4> bomChecked{true, true, true, true};
    std::array<std::string, 4> bomNames{};
};

struct StairBomRowSummary {
    std::string defaultName;
    int totalCount = 0;
    double referenceLengthMm = 0.0;
    std::string lengthTotalDisplay;
};

struct StairAssemblyMetrics {
    bool valid = false;
    std::string error;
    double slopeDeg = 30.0;
    std::array<double, 3> effectiveSectionLengthsMm{0.0, 0.0, 0.0};
    std::array<int, 3> postsPerSection{0, 0, 0};
    std::array<double, 3> postHorizGapsMm{0.0, 0.0, 0.0};
    int columnCountPerSet = 2;
    int railCountPerSet = 1;
    int totalPostsPerSet = 0;
    double postCenterToCenterVerticalMm = 0.0;
    std::array<StairBomRowSummary, 4> bomRows;
};

StairAssemblyMetrics computeStairAssemblyMetrics(const StairRailingSpec &spec);
bool compileStairAssemblyParts(
    const StairRailingSpec &spec,
    std::vector<CompiledAuthoringPart> *outParts,
    std::string *error = nullptr);

} // namespace ltc
