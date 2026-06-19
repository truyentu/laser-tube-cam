#pragma once

#include <core/math_types.h>
#include <core/tube_profile.h>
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

class ITubeAnalyzer {
public:
    virtual ~ITubeAnalyzer() = default;

    virtual bool loadFromFile(const std::filesystem::path& path) = 0;
    virtual std::optional<TubeInfo> analyzeTube() = 0;
    virtual std::vector<FaceInfo> getFaces() = 0;
    virtual std::vector<WireLoopInfo> getInnerLoops(int faceId) = 0;
    virtual std::vector<Vec3> discretizeLoop(int loopId, double chordError) = 0;
    virtual SurfaceType getSurfaceType(int faceId) = 0;
    virtual std::pair<int, int> getAdjacentFaces(int edgeId) = 0;
    virtual bool healTopology(double tolerance) = 0;

    // Boundary-edge based cut detection (preferred over getInnerLoops)
    virtual std::vector<CutLoopInfo> getCutLoops() = 0;
};

} // namespace ltc
