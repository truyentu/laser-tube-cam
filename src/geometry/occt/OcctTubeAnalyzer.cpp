#include "OcctTubeAnalyzer.h"
#include <core/tolerances.h>

#ifdef LTC_HAS_OCCT
#include <BRep_Tool.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepTools.hxx>
#include <BRepGProp.hxx>
#include <BRepBndLib.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <GCPnts_UniformDeflection.hxx>
#include <GProp_GProps.hxx>
#include <GeomAbs_SurfaceType.hxx>
#include <ShapeAnalysis.hxx>
#include <ShapeFix_Shape.hxx>
#include <STEPControl_Reader.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Wire.hxx>
#include <TopoDS_Edge.hxx>
#include <Bnd_Box.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Pln.hxx>
#include <cmath>
#include <algorithm>
#endif

namespace ltc {

#ifdef LTC_HAS_OCCT

void OcctTubeAnalyzer::setShape(const TopoDS_Shape& shape) {
    shape_ = shape;
    indexed_ = false;
    normalized_ = false;
    faceMap_.Clear();
    wireMap_.Clear();
}

void OcctTubeAnalyzer::buildIndex() {
    if (indexed_) return;

    faceMap_.Clear();
    wireMap_.Clear();

    // Index faces
    TopExp::MapShapes(shape_, TopAbs_FACE, faceMap_);

    // Index inner wires (holes) across all faces using ShapeAnalysis::OuterWire
    for (int i = 1; i <= faceMap_.Extent(); i++) {
        const TopoDS_Face& face = TopoDS::Face(faceMap_(i));
        TopoDS_Wire outerWire = ShapeAnalysis::OuterWire(face);

        TopTools_IndexedMapOfShape localWires;
        TopExp::MapShapes(face, TopAbs_WIRE, localWires);
        for (int j = 1; j <= localWires.Extent(); j++) {
            if (!localWires(j).IsSame(outerWire)) {
                wireMap_.Add(localWires(j));
            }
        }
    }

    // Build edge-face adjacency
    TopExp::MapShapesAndAncestors(shape_, TopAbs_EDGE, TopAbs_FACE, edgeFaceMap_);

    indexed_ = true;
}

void OcctTubeAnalyzer::normalizeOrientation() {
    if (normalized_ || shape_.IsNull()) return;

    // Find largest cylindrical face to determine tube axis
    TopTools_IndexedMapOfShape tempFaceMap;
    TopExp::MapShapes(shape_, TopAbs_FACE, tempFaceMap);

    double bestArea = 0;
    gp_Ax1 tubeAxis;
    gp_Pnt tubeOrigin;
    bool found = false;

    for (int i = 1; i <= tempFaceMap.Extent(); i++) {
        const TopoDS_Face& face = TopoDS::Face(tempFaceMap(i));
        BRepAdaptor_Surface surf(face);
        if (surf.GetType() == GeomAbs_Cylinder) {
            GProp_GProps props;
            BRepGProp::SurfaceProperties(face, props);
            double area = props.Mass();
            if (area > bestArea) {
                bestArea = area;
                gp_Cylinder cyl = surf.Cylinder();
                tubeAxis = cyl.Axis();
                tubeOrigin = cyl.Axis().Location();
                found = true;
            }
        }
    }

    if (!found) { normalized_ = true; return; }

    // Check if already aligned to X axis
    gp_Dir tubeDir = tubeAxis.Direction();
    if (std::abs(tubeDir.X()) > 0.999) {
        // Already X-aligned, just translate origin to X=0
        if (tubeOrigin.Distance(gp_Pnt(0, 0, 0)) > 0.01) {
            gp_Trsf trsf;
            trsf.SetTranslation(gp_Vec(tubeOrigin, gp_Pnt(0, 0, 0)));
            BRepBuilderAPI_Transform xform(shape_, trsf, true);
            shape_ = xform.Shape();
            indexed_ = false;
        }
        normalized_ = true;
        return;
    }

    // Build coordinate system from detected tube axis
    // Tube axis direction → becomes X
    gp_Dir xDir = tubeDir;
    // Find perpendicular direction for Y
    gp_Dir yDir;
    if (std::abs(xDir.Z()) < 0.9) {
        yDir = gp_Dir(0, 0, 1).Crossed(xDir);
    } else {
        yDir = gp_Dir(0, 1, 0).Crossed(xDir);
    }

    gp_Ax3 fromSystem(tubeOrigin, xDir, yDir);
    gp_Ax3 toSystem(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0), gp_Dir(0, 1, 0));

    gp_Trsf trsf;
    trsf.SetDisplacement(fromSystem, toSystem);

    BRepBuilderAPI_Transform xform(shape_, trsf, true);
    shape_ = xform.Shape();

    indexed_ = false;
    normalized_ = true;
}

bool OcctTubeAnalyzer::loadFromFile(const std::filesystem::path& path) {
    STEPControl_Reader reader;
    auto status = reader.ReadFile(path.string().c_str());
    if (status != IFSelect_RetDone) return false;

    reader.TransferRoots();
    shape_ = reader.OneShape();
    indexed_ = false;
    return !shape_.IsNull();
}

std::optional<TubeInfo> OcctTubeAnalyzer::analyzeTube() {
    if (shape_.IsNull()) return std::nullopt;
    buildIndex();

    TubeInfo info;

    // Find largest cylindrical face → main tube
    double bestArea = 0;
    gp_Cylinder bestCyl;
    bool foundCyl = false;

    for (int i = 1; i <= faceMap_.Extent(); i++) {
        const TopoDS_Face& face = TopoDS::Face(faceMap_(i));
        BRepAdaptor_Surface surf(face);

        if (surf.GetType() == GeomAbs_Cylinder) {
            GProp_GProps props;
            BRepGProp::SurfaceProperties(face, props);
            double area = props.Mass();

            if (area > bestArea) {
                bestArea = area;
                bestCyl = surf.Cylinder();
                foundCyl = true;
            }
        }
    }

    if (foundCyl) {
        info.profileType = ProfileType::Round;
        info.mainCylinder.radius = bestCyl.Radius();
        info.mainCylinder.axis = {bestCyl.Axis().Direction().X(),
                                   bestCyl.Axis().Direction().Y(),
                                   bestCyl.Axis().Direction().Z()};
        info.mainCylinder.origin = {bestCyl.Axis().Location().X(),
                                     bestCyl.Axis().Location().Y(),
                                     bestCyl.Axis().Location().Z()};

        // Compute tube length from bounding box along axis
        Bnd_Box bbox;
        BRepBndLib::Add(shape_, bbox);
        double xmin, ymin, zmin, xmax, ymax, zmax;
        bbox.Get(xmin, ymin, zmin, xmax, ymax, zmax);

        // Length along tube axis (assume X axis aligned)
        gp_Dir axDir = bestCyl.Axis().Direction();
        if (std::abs(axDir.X()) > 0.9) {
            info.length = xmax - xmin;
        } else if (std::abs(axDir.Y()) > 0.9) {
            info.length = ymax - ymin;
        } else {
            info.length = zmax - zmin;
        }

        info.startPoint = {xmin, 0, 0};
        info.endPoint = {xmax, 0, 0};
    } else {
        // Check for rectangular tube (4 large planar faces)
        int planarCount = 0;
        double maxWidth = 0, maxHeight = 0;
        for (int i = 1; i <= faceMap_.Extent(); i++) {
            const TopoDS_Face& face = TopoDS::Face(faceMap_(i));
            BRepAdaptor_Surface surf(face);
            if (surf.GetType() == GeomAbs_Plane) {
                planarCount++;
                Bnd_Box fbox;
                BRepBndLib::Add(face, fbox);
                double fxmin, fymin, fzmin, fxmax, fymax, fzmax;
                fbox.Get(fxmin, fymin, fzmin, fxmax, fymax, fzmax);
                double w = fzmax - fzmin;
                double h = fymax - fymin;
                maxWidth = std::max(maxWidth, w);
                maxHeight = std::max(maxHeight, h);
            }
        }
        if (planarCount >= 4) {
            info.profileType = ProfileType::Rectangular;
            info.width = maxWidth;
            info.height = maxHeight;

            Bnd_Box bbox;
            BRepBndLib::Add(shape_, bbox);
            double xmin, ymin, zmin, xmax, ymax, zmax;
            bbox.Get(xmin, ymin, zmin, xmax, ymax, zmax);
            info.length = xmax - xmin;
        } else {
            return std::nullopt;
        }
    }

    return info;
}

std::vector<FaceInfo> OcctTubeAnalyzer::getFaces() {
    buildIndex();
    std::vector<FaceInfo> result;

    for (int i = 1; i <= faceMap_.Extent(); i++) {
        const TopoDS_Face& face = TopoDS::Face(faceMap_(i));
        BRepAdaptor_Surface surf(face);

        FaceInfo fi;
        fi.faceId = i;

        switch (surf.GetType()) {
            case GeomAbs_Cylinder: fi.surfaceType = SurfaceType::Cylindrical; break;
            case GeomAbs_Plane:    fi.surfaceType = SurfaceType::Planar; break;
            case GeomAbs_Cone:     fi.surfaceType = SurfaceType::Conical; break;
            case GeomAbs_BSplineSurface: fi.surfaceType = SurfaceType::BSpline; break;
            default:               fi.surfaceType = SurfaceType::Other; break;
        }

        Bnd_Box bbox;
        BRepBndLib::Add(face, bbox);
        double xmin, ymin, zmin, xmax, ymax, zmax;
        bbox.Get(xmin, ymin, zmin, xmax, ymax, zmax);
        fi.bbox.min = {xmin, ymin, zmin};
        fi.bbox.max = {xmax, ymax, zmax};

        // Check if main tube face (largest cylindrical)
        if (fi.surfaceType == SurfaceType::Cylindrical) {
            GProp_GProps props;
            BRepGProp::SurfaceProperties(face, props);
            fi.isMainTubeFace = (props.Mass() > 100.0);  // heuristic
        }

        result.push_back(fi);
    }
    return result;
}

std::vector<WireLoopInfo> OcctTubeAnalyzer::getInnerLoops(int faceId) {
    buildIndex();
    std::vector<WireLoopInfo> result;

    if (faceId < 1 || faceId > faceMap_.Extent()) return result;

    const TopoDS_Face& face = TopoDS::Face(faceMap_(faceId));

    // Use ShapeAnalysis to correctly identify outer wire
    TopoDS_Wire outerWire = ShapeAnalysis::OuterWire(face);

    // Get all wires on this face
    TopTools_IndexedMapOfShape wireMapLocal;
    TopExp::MapShapes(face, TopAbs_WIRE, wireMapLocal);

    for (int i = 1; i <= wireMapLocal.Extent(); i++) {
        const TopoDS_Wire& wire = TopoDS::Wire(wireMapLocal(i));

        // Skip outer wire — only collect inner wires (holes)
        if (wire.IsSame(outerWire)) continue;

        int wireIdx = wireMap_.FindIndex(wire);
        if (wireIdx < 1) {
            wireMap_.Add(wire);
            wireIdx = wireMap_.Extent();
        }

        WireLoopInfo loop;
        loop.loopId = wireIdx;
        loop.parentFaceId = faceId;
        loop.isOuter = false;

        // Compute bbox
        Bnd_Box bbox;
        BRepBndLib::Add(wire, bbox);
        double xmin, ymin, zmin, xmax, ymax, zmax;
        bbox.Get(xmin, ymin, zmin, xmax, ymax, zmax);
        loop.bbox.min = {xmin, ymin, zmin};
        loop.bbox.max = {xmax, ymax, zmax};

        result.push_back(loop);
    }
    return result;
}

std::vector<Vec3> OcctTubeAnalyzer::discretizeLoop(int loopId, double chordError) {
    buildIndex();
    std::vector<Vec3> points;

    if (loopId < 1 || loopId > wireMap_.Extent()) return points;

    const TopoDS_Wire& wire = TopoDS::Wire(wireMap_(loopId));
    TopExp_Explorer edgeExp(wire, TopAbs_EDGE);

    for (; edgeExp.More(); edgeExp.Next()) {
        const TopoDS_Edge& edge = TopoDS::Edge(edgeExp.Current());
        BRepAdaptor_Curve curve(edge);

        GCPnts_UniformDeflection discretizer(curve, chordError);
        if (discretizer.IsDone()) {
            for (int i = 1; i <= discretizer.NbPoints(); i++) {
                gp_Pnt p = discretizer.Value(i);
                // Avoid duplicate at junction
                if (!points.empty()) {
                    Vec3 last = points.back();
                    double dist = std::sqrt(
                        std::pow(p.X() - last.x, 2) +
                        std::pow(p.Y() - last.y, 2) +
                        std::pow(p.Z() - last.z, 2));
                    if (dist < tol::coincident) continue;
                }
                points.push_back({p.X(), p.Y(), p.Z()});
            }
        }
    }
    return points;
}

SurfaceType OcctTubeAnalyzer::getSurfaceType(int faceId) {
    buildIndex();
    if (faceId < 1 || faceId > faceMap_.Extent()) return SurfaceType::Other;

    const TopoDS_Face& face = TopoDS::Face(faceMap_(faceId));
    BRepAdaptor_Surface surf(face);

    switch (surf.GetType()) {
        case GeomAbs_Cylinder: return SurfaceType::Cylindrical;
        case GeomAbs_Plane:    return SurfaceType::Planar;
        case GeomAbs_Cone:     return SurfaceType::Conical;
        case GeomAbs_BSplineSurface: return SurfaceType::BSpline;
        default:               return SurfaceType::Other;
    }
}

std::pair<int, int> OcctTubeAnalyzer::getAdjacentFaces(int edgeId) {
    buildIndex();
    TopTools_IndexedMapOfShape edgeMap;
    TopExp::MapShapes(shape_, TopAbs_EDGE, edgeMap);

    if (edgeId < 1 || edgeId > edgeMap.Extent()) return {-1, -1};

    const TopoDS_Edge& edge = TopoDS::Edge(edgeMap(edgeId));
    const TopTools_ListOfShape& faces = edgeFaceMap_.FindFromKey(edge);

    int f1 = -1, f2 = -1;
    auto it = faces.begin();
    if (it != faces.end()) {
        f1 = faceMap_.FindIndex(*it);
        ++it;
    }
    if (it != faces.end()) {
        f2 = faceMap_.FindIndex(*it);
    }
    return {f1, f2};
}

bool OcctTubeAnalyzer::healTopology(double tolerance) {
    if (shape_.IsNull()) return false;

    Handle(ShapeFix_Shape) fixer = new ShapeFix_Shape(shape_);
    fixer->SetPrecision(tolerance);
    fixer->Perform();
    shape_ = fixer->Shape();
    indexed_ = false;

    // Normalize tube orientation to X-axis after healing
    normalizeOrientation();

    return true;
}

#else
// Stub implementations when OCCT not available

bool OcctTubeAnalyzer::loadFromFile(const std::filesystem::path&) { return false; }
std::optional<TubeInfo> OcctTubeAnalyzer::analyzeTube() { return std::nullopt; }
std::vector<FaceInfo> OcctTubeAnalyzer::getFaces() { return {}; }
std::vector<WireLoopInfo> OcctTubeAnalyzer::getInnerLoops(int) { return {}; }
std::vector<Vec3> OcctTubeAnalyzer::discretizeLoop(int, double) { return {}; }
SurfaceType OcctTubeAnalyzer::getSurfaceType(int) { return SurfaceType::Other; }
std::pair<int, int> OcctTubeAnalyzer::getAdjacentFaces(int) { return {-1, -1}; }
bool OcctTubeAnalyzer::healTopology(double) { return true; }

#endif

} // namespace ltc
