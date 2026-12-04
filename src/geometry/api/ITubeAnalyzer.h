#pragma once

#include <core/math_types.h>
#include <core/tube_profile.h>
#include <core/cam_path.h>
#include <core/result.h>
#include <core/source_curve.h>
#include <core/cut_feature.h>
#include <vector>
#include <optional>
#include <string>
#include <filesystem>

namespace ltc {

struct TubeInfo {
    ProfileType profileType = ProfileType::Round;
    Cylinder    mainCylinder;
    double      width = 0.0;
    double      height = 0.0;
    double      cornerRadius = 0.0;
    double      length = 0.0;
    double      wallThickness = 0.0; // 0 means not established by geometry
    double      webThickness = 0.0;
    Vec3        startPoint;
    Vec3        endPoint;
};

struct FaceInfo {
    int         faceId = -1;
    SurfaceType surfaceType = SurfaceType::Other;
    BBox3D      bbox;
    bool        isMainTubeFace = false;
    bool        isOuterSurface = false;  // normal points outward from tube axis
};

struct WireLoopInfo {
    int         loopId = -1;
    int         parentFaceId = -1;
    bool        isOuter = false;
    double      area = 0.0;
    BBox3D      bbox;
};

struct CutLoopInfo {
    int         loopId = -1;
    BBox3D      bbox;
    int         edgeCount = 0;
};
struct OpenSourceGeometry {CamProfile profile;FeatureList features;};

class ITubeAnalyzer {
public:
    virtual ~ITubeAnalyzer() = default;

    virtual bool loadFromFile(const std::filesystem::path& path) = 0;
    virtual std::optional<TubeInfo> analyzeTube() = 0;
    virtual std::vector<FaceInfo> getFaces() = 0;
    virtual std::vector<WireLoopInfo> getInnerLoops(int faceId) = 0;
    virtual std::vector<Vec3> discretizeLoop(int loopId, double chordError) = 0;
    /// Detached oriented normalized edges, controlled XYZ deflection and length.
    virtual Result<std::vector<SourceCurve>, CamPathError> sourceLoopEdges(
        int loopId, double chordError, double maxSegment) = 0;
    virtual SurfaceType getSurfaceType(int faceId) = 0;
    virtual std::pair<int, int> getAdjacentFaces(int edgeId) = 0;
    virtual bool healTopology(double tolerance) = 0;

    // Boundary-edge based cut detection (preferred over getInnerLoops)
    virtual std::vector<CutLoopInfo> getCutLoops() = 0;
    // Paired by shared bore-wall topology, never by nearest bbox center.
    virtual std::vector<Vec3> innerWallLoop(int, double) { return {}; }

    // Set hint for tube axis direction ('X', 'Y', 'Z', or 0 for Auto)
    virtual void setAxisHint(char axis) = 0;
    virtual std::vector<Vec3> candidateAxes() const { return {{1,0,0},{0,1,0},{0,0,1}}; }
    virtual void setManualAxisIndex(int) {}
    virtual void setProfileSteelMode(bool) {}
    virtual void setOnlyOuterWall(bool) {}
    virtual void setPreserveRoll(bool) {}
    virtual double lastAxialShiftX0Mm() const { return 0.0; }
    virtual std::string recognitionError() const { return {}; }
    virtual Result<OpenSourceGeometry,std::string> openProfileGeometry(const TubeProfile &) {return Result<OpenSourceGeometry,std::string>::err("Open CAD extraction unavailable");}

    // Get internal shape handle (for preview rendering in correct coordinate frame)
    virtual int getShapeHandle() const = 0;
};

} // namespace ltc
