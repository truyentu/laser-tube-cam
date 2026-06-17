#pragma once

#include <geometry/api/ITubeAnalyzer.h>

#ifdef LTC_HAS_OCCT
#include <TopoDS_Shape.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Wire.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <TopTools_IndexedDataMapOfShapeListOfShape.hxx>
#include <gp_Trsf.hxx>
#include <map>
#endif

namespace ltc {

// Face classification for cut path detection
enum class FaceClass {
    OuterTube,   // cylindrical, same axis+radius, normal outward
    InnerTube,   // cylindrical, same axis+radius, normal inward
    HoleWall,    // cylindrical, different axis or smaller radius
    EndCap,      // planar, perpendicular to tube axis at ends
    CutFace,     // planar or other cut surface
    Other
};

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

    // New: boundary-edge based cut detection
    std::vector<CutLoopInfo> getCutLoops();

#ifdef LTC_HAS_OCCT
    void setShape(const TopoDS_Shape& shape);
    const TopoDS_Shape& getNormalizedShape() const { return shape_; }

private:
    TopoDS_Shape shape_;
    TopTools_IndexedMapOfShape faceMap_;
    TopTools_IndexedMapOfShape wireMap_;
    TopTools_IndexedDataMapOfShapeListOfShape edgeFaceMap_;
    bool indexed_ = false;
    bool normalized_ = false;

    // Face classification
    std::map<int, FaceClass> faceClasses_;
    double detectedRadius_ = 0.0;
    double detectedLength_ = 0.0;
    bool classified_ = false;

    void buildIndex();
    void normalizeOrientation();
    void classifyFaces();
    std::vector<TopoDS_Edge> findCutBoundaryEdges();
    std::vector<TopoDS_Wire> chainEdgesIntoLoops(const std::vector<TopoDS_Edge>& edges);
    bool isConcaveEdge(const TopoDS_Edge& edge, const TopoDS_Face& f1, const TopoDS_Face& f2);
#endif
};

} // namespace ltc
