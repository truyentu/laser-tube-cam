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
    Result<std::vector<SourceCurve>, CamPathError> sourceLoopEdges(
        int loopId, double chordError, double maxSegment) override;
    SurfaceType getSurfaceType(int faceId) override;
    std::pair<int, int> getAdjacentFaces(int edgeId) override;
    bool healTopology(double tolerance) override;

    // New: boundary-edge based cut detection
    std::vector<CutLoopInfo> getCutLoops() override;
    std::vector<Vec3> innerWallLoop(int, double) override;

    // Get shape handle for preview rendering (in normalized coordinate frame)
    int getShapeHandle() const override;

    // Set hint for tube axis direction ('X', 'Y', 'Z', or 0 for Auto).
    void setAxisHint(char axis) override;
    std::vector<Vec3> candidateAxes() const override;
    void setManualAxisIndex(int) override;
    void setProfileSteelMode(bool) override;
    void setOnlyOuterWall(bool) override;
    void setPreserveRoll(bool) override;
    double lastAxialShiftX0Mm() const override { return lastAxialShiftX0Mm_; }
    std::string recognitionError() const override { return recognitionError_; }
    Result<OpenSourceGeometry,std::string> openProfileGeometry(const TubeProfile &) override;

private:
    bool profileSteelMode_=false;
    bool onlyOuterWall_=false;
    bool preserveRoll_=false;
    double lastAxialShiftX0Mm_=0.0;
    std::string recognitionError_;

public:

#ifdef LTC_HAS_OCCT
    void setShape(const TopoDS_Shape& shape);
    const TopoDS_Shape& getNormalizedShape() const { return shape_; }

private:
    TopoDS_Shape shape_;
    TopoDS_Shape originalShape_;
    int manualAxisIndex_=-1;
    TopTools_IndexedMapOfShape faceMap_;
    TopTools_IndexedMapOfShape wireMap_;
    TopTools_IndexedDataMapOfShapeListOfShape edgeFaceMap_;
    bool indexed_ = false;
    bool normalized_ = false;
    char axisHint_ = 0;  // 0=Auto, 'X', 'Y', 'Z'

    // Face classification
    std::map<int, FaceClass> faceClasses_;
    double detectedRadius_ = 0.0;
    double detectedLength_ = 0.0;
    bool classified_ = false;

    void buildIndex();
    void normalizeOrientation();

    // Dịch shape sao cho min X = 0, tức X=0 luôn là mặt đầu ống.
    //
    // normalizeOrientation() đặt gốc tại cyl.Axis().Location() — điểm tham chiếu
    // của mặt trụ do CAD ghi trong file STEP, có thể nằm bất kỳ đâu dọc trục.
    // Không có bước này thì X=0 là một điểm tuỳ ý: feature có thể mang X âm và
    // datum X trong G-code không tương ứng chuẩn gá nào.
    void shiftMinXToOrigin();

    void classifyFaces();
    std::vector<TopoDS_Edge> findCutBoundaryEdges();
    std::vector<TopoDS_Wire> chainEdgesIntoLoops(const std::vector<TopoDS_Edge>& edges);
    bool isConcaveEdge(const TopoDS_Edge& edge, const TopoDS_Face& f1, const TopoDS_Face& f2);
#endif
};

} // namespace ltc
