#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>
#include <core/cam_path.h>
#include <core/cam_profile.h>
#include <core/part_correction.h>
#include <core/project_layers.h>
#include <core/result.h>
#include <core/system_config.h>

namespace ltc {
struct CamPart;
bool canFlipPlacementZ(CamProfileKind);
bool validPlacementRotation(CamProfileKind, double rotationDeg);
struct CamEndPlane { double constantMm = 0, ky = 0, kz = 0; };
std::pair<CamEndPlane,CamEndPlane> camPlacementEndPlanes(const CamProfile &, double rotationDeg, bool flipZ);
double deltaTouch(const CamProfile &,const ResultPlacement &,const CamProfile &,const ResultPlacement &);
bool camPartHas3DEndOrSplicing(const CamPart &);
std::pair<double,double> camPartEndBounds3D(const CamPart &, double y, double z);
double deltaTouchPart(const CamPart &,const ResultPlacement &,const CamPart &,const ResultPlacement &);
bool canCoEdgeJoin(const CamPart &,const ResultPlacement &,const CamPart &,const ResultPlacement &,
                   double identicalAccuracyMm = 0.1);
bool canIslandCoEdgeJoin(const CamPart &,const ResultPlacement &,const CamPart &,const ResultPlacement &,
                         bool samePartsOnly = false,
                         double islandAccuracyMm = 0.1,
                         double minCoEdgeMm = 1.0,
                         double identicalAccuracyMm = 0.1);
struct IslandSubChain3D {
    std::vector<Vec3> points;
    bool closed = false;
    std::string subSuffix; // e.g. "_1", "_2", "_3"
};
std::vector<IslandSubChain3D> decomposeIslandCutoff3D(
    const std::vector<Vec3> &prevEndPtsStock,
    const std::vector<Vec3> &currStartPtsStock,
    bool currClosed,
    IslandToolpathMode mode,
    double coincidenceTolMm = 0.08);
std::vector<IslandSubChain3D> decomposeIslandCutoff3D(
    const std::vector<std::vector<Vec3>> &prevEndPolysStock,
    const std::vector<Vec3> &currStartPtsStock,
    bool currClosed,
    IslandToolpathMode mode,
    double coincidenceTolMm = 0.08);
struct SurfaceValue {
    Vec3 position, normal;
    double aDeg = 0;
};
bool camHasSharpCorners(const CamProfile &);
inline constexpr double kOpenTipExtensionLimitMm=25.0;
// Canonical non-periodic domain; no seam representatives on open profiles.
std::optional<std::pair<double,double>> camOpenFaceInterval(const CamProfile &,CamFace);
std::pair<double,double> camOpenFaceStockInterval(const CamProfile &,CamFace);
// Effective +Z root fillet radius realized by OCCT open-section extrusion (0 when R=0 or clipped).
double camOpenWebFilletRadiusMm(const CamProfile &);
// Safe 4-axis anti-collision clearance from inner flange wall along HBeam/TSteel Web R-fillet.
double camOpenWebFilletClearanceMm(const CamProfile &);
// Active cuttable Web chart interval [sLo, sHi] climbing across root fillet R up to safe clearance.
std::pair<double,double> camOpenWebActiveInterval(const CamProfile &);
// Exact +Z surface coordinate z(y) on HBeam/TSteel Web (flat web + curved R-fillet cylinder).
double camOpenWebFilletZ(const CamProfile &, double y);
// Local transverse curvature |d²z/ds²| at chart coordinate s on HBeam/TSteel Web R-fillet (0 on flats).
double camOpenWebFilletCurvatureAtS(const CamProfile &, double sMm);
Result<double, CamPathError> camProfilePerimeter(const CamProfile &);
double camTransverseCurvatureMax(const CamProfile &);
double camSegmentTransverseCurvatureMax(const CamProfile &, const ChartCurve &);
double camEllipseArcLength(double majorRadius, double minorRadius, double theta);
// Support of the centered section in transverse direction (ky,kz).
double camSectionSupport(const CamProfile &, double ky, double kz);
std::pair<double,double> camEndBounds(const CamProfile &, double y, double z);
bool camPointInsideEndBounds(const CamProfile &, const Vec3 &);
double axialEnvelopeMaxMm(const CamProfile &);
// Stock continuation for leads; normals never include an end-plane tilt.
Result<SurfaceValue, CamPathError> evaluateCamStockSurface(
    const CamProfile &, ChartPoint, std::optional<CamFace>);
// Pure stock-surface law; x may extend past part ends for lead construction.
// Sharp corners require an explicit incident face. aDeg retains chart winding.
Result<SurfaceValue, CamPathError> evaluateCamSurface(
    const CamProfile &, ChartPoint, std::optional<CamFace>);
// Evaluates 4-axis transverse contour vector normal on any open profile (L/U/H/C/T/Flat),
// preserving |normal.x| == 0 and isolating interpolation per CamFace interval.
Vec3 evaluateOpenProfileVectorNormal(const CamProfile &profile,
                                     const ContourVectorProfile &prof,
                                     const Vec3 &localPos,
                                     const Vec3 &fallbackNormal);
// Exterior viewing chirality det = ((dP/dx x dP/ds) . N_out) in {+1, -1}.
// +1: Square, Rectangle, Stadium, Angle, HotRolledAngle, TSteel(Web), HBeam(Web).
// -1: Circle, Ellipse, Channel, HotRolledChannel, CSteel, FlatSteel, TSteel(Top), HBeam(Top, Bottom).
int camSurfaceExteriorChirality(const CamProfile &profile, std::optional<CamFace> face = std::nullopt);
int camSurfaceExteriorChiralityAtS(const CamProfile &profile, double sMm);
// Exact 2D transverse multi-tier cutting-head vs section-wall obstacle check
// shared between PC-12 Auto anti-collision and NS-05 4-axis simulation.
bool checkCuttingHeadObstacleCollision(const CamProfile &profile,
                                       const CuttingHeadPreset &headPreset,
                                       const Vec3 &surfacePos,
                                       const Vec3 &localNormal,
                                       double followHeightMm,
                                       double liftMm,
                                       double allowanceMm,
                                       std::string *detail = nullptr);
} // namespace ltc
