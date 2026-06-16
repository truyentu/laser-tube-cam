#pragma once

#include <geometry/api/ITubeAnalyzer.h>

#ifdef LTC_HAS_OCCT
#include <TopoDS_Shape.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <TopTools_IndexedDataMapOfShapeListOfShape.hxx>
#endif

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

#ifdef LTC_HAS_OCCT
    // Called by OcctStepReader to inject shape
    void setShape(const TopoDS_Shape& shape);

private:
    TopoDS_Shape shape_;
    TopTools_IndexedMapOfShape faceMap_;
    TopTools_IndexedMapOfShape wireMap_;
    TopTools_IndexedDataMapOfShapeListOfShape edgeFaceMap_;
    bool indexed_ = false;
    bool normalized_ = false;

    void buildIndex();
    void normalizeOrientation();  // align tube axis to X
#endif
};

} // namespace ltc
