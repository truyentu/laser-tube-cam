#pragma once

#include <geometry/api/ITubeAnalyzer.h>

namespace ltc {

class OcctTubeAnalyzer : public ITubeAnalyzer {
public:
    bool loadFromFile(const std::filesystem::path& path) override;
    std::optional<TubeInfo> analyzeTube() override;
    std::vector<FaceInfo> getFaces() override;
    std::vector<WireLoopInfo> getInnerLoops(int faceId) override;
    std::vector<Vec3> discretizeLoop(int loopId, double chordError) override;
    SurfaceType getSurfaceType(int faceId) override;
    std::pair<int, int> getAdjacentFaces(int edgeId) override;
    bool healTopology(double tolerance) override;
};

} // namespace ltc
