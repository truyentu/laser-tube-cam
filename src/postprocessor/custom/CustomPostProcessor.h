#pragma once

#include <core/cam_job.h>
#include <core/process_labels.h>
#include <postprocessor/api/IPostProcessor.h>
#include <cstddef>
#include <string>
#include <vector>

namespace ltc {

enum class PostControllerDialect {
    Standard4AxisXYZA = 0,
    Empower4AxisYXZU = 1
};

struct PostProcessorOptions {
    // Strictly 4-axis mapping (ADR-001: 5-axis B/C tilt prohibited fail-closed)
    PostControllerDialect dialect = PostControllerDialect::Standard4AxisXYZA;
    std::string axialAxis = "X";
    std::string verticalAxis = "Y";
    std::string transverseAxis = "Z";
    std::string rotaryAxis = "A";
    int rotarySign = 1; // +1 or -1

    std::string laserOnCode = "M62 P0";
    std::string laserOffCode = "M63 P0";
    std::string gasCutOnCode = "M62 P1";
    std::string gasMarkOnCode = "M62 P2";
    std::string gasOffCode = "M63 P1";
    std::string gasMarkOffCode = "M63 P2";
    std::string programEndCode = "M2";

    int decimals = 3;
    bool includeComments = true;
    bool includeLineNumbers = false;

    double cuttingHeightMm = 1.0;
    double pierceHeightMm = 5.0;
    double safeHeightMm = 20.0;

    // Pre-hardware machine safety gates (C1-01, C1-02)
    bool enableChuckAvoid = true;
    double headChuckDeadZoneMm = 0.0;
    double tailChuckDeadZoneMm = 0.0;

    bool enableRotaryAngleLimit = false;
    double minRotaryDeg = -360.0;
    double maxRotaryDeg = 360.0;
    bool autoUnwindAtSafeY = true;

    double maxAxialXMm = 12500.0;
    double maxVerticalYMm = 600.0;
    double maxRotaryDegPerSec = 720.0;

    // Quantization dedup & 4D collinear compression (C1-05, C1-06)
    double samePointTolMm = 0.001;
    bool enableCollinearFilter = true;
    double collinearTolMm = 1e-6;

    // Optional hardware PSO / probing / merged-result hooks (C1-08, C1-10b, C3-05)
    bool enableFlyCutFastSync = false;
    bool enableFlyMicrojoint = false;
    bool emitNoRetraceM311 = false;
    std::string perBarProbingMacro{};
    bool enableMergedResultExport = false;
    ProcessLabelsConfig hBeamProcessLabels{};
    std::optional<CamLayer> hBeamRootLayer2{};

    bool operator==(const PostProcessorOptions &) const = default;
};

struct PostProcessContourRecord {
    std::string resultId;
    int repeatIndex = 0;
    std::string placementId;
    std::string localId;
    std::string layerId;
    std::string roleTag; // "MARK", "INNER_HOLE", "HOLE", "OUTER_CUTOFF"
    LayerIntent intent = LayerIntent::Cut;
    double feedMmMin = 0.0;
    double powerW = 0.0;
    double pierceMs = 0.0;
    std::size_t sampleCount = 0;
};

struct PostProcessAuditReport {
    std::size_t totalLines = 0;
    std::size_t totalEvaluatedPoints = 0;
    std::size_t emittedContours = 0;
    std::size_t suppressedIdenticalCutoffs = 0;
    std::size_t decomposedIslandCutoffs = 0;
    std::size_t mergedInternalCutoffs = 0;
    std::size_t quantizedDuplicateFilteredMoves = 0;
    std::size_t collinearCollapsedMoves = 0;
    std::size_t rotaryFeedClampedMoves = 0;
    std::size_t rotaryUnwindCount = 0;
    double maxAbsLocalNormalX = 0.0;
    double maxAdjacentRotaryStepDeg = 0.0;
    bool allCoordinatesFinite = true;
    bool pureFourAxisXYZA = true;
    bool pureFourAxisNoTilt = true;
    std::vector<PostProcessContourRecord> contourRecords;
};

bool validatePostProcessorOptions(const PostProcessorOptions &opts, std::string *error = nullptr);

class CustomPostProcessor : public IPostProcessor {
public:
    CustomPostProcessor() = default;
    explicit CustomPostProcessor(PostProcessorOptions options);

    const PostProcessorOptions &options() const { return options_; }
    void setOptions(const PostProcessorOptions &options);

    PostProcessorConfig config() const override;

    Result<std::string, std::string> generate(
        const MachineToolpathSet& paths,
        const MachineConfig& machine,
        const TubeProfile& tube) override;

    // Authoritative 4-Axis G4 CamJob -> NC/G-code compiler (ADR-001)
    Result<std::string, std::string> generateFromCamJob(
        const CamJob &job,
        PostProcessAuditReport *outAudit = nullptr) const;

    static Result<std::string, std::string> generateFromCamJob(
        const CamJob &job,
        const PostProcessorOptions &opts,
        PostProcessAuditReport *outAudit = nullptr);

    std::string header(const TubeProfile& tube) override;
    std::string rapidMove(const MachinePoint& target) override;
    std::string linearMove(const MachinePoint& target) override;
    std::string pierceSequence(const MachinePoint& pos, double pierceTime) override;
    std::string laserOn(double power) override;
    std::string laserOff() override;
    std::string footer() override;

private:
    std::string formatCoord(const char* axis, double value) const;
    PostProcessorOptions options_{};
    int decimals_ = 3;
};

} // namespace ltc
