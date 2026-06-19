#include "OcctTubeAnalyzer.h"
#include <core/tolerances.h>

#ifdef LTC_HAS_OCCT
#include <BRep_Tool.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepTools_WireExplorer.hxx>
#include <BRepTools.hxx>
#include <BRepGProp.hxx>
#include <BRepBndLib.hxx>
#include <Geom_Curve.hxx>
#include <Geom_Surface.hxx>
#include <GCPnts_UniformDeflection.hxx>
#include <GProp_GProps.hxx>
#include <GeomAbs_SurfaceType.hxx>
#include <ShapeAnalysis.hxx>
#include <ShapeAnalysis_Surface.hxx>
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

            // Determine outer vs inner by normal direction
            Standard_Real uMid = (surf.FirstUParameter() + surf.LastUParameter()) / 2.0;
            Standard_Real vMid = (surf.FirstVParameter() + surf.LastVParameter()) / 2.0;
            gp_Pnt pt;
            gp_Vec du, dv;
            surf.D1(uMid, vMid, pt, du, dv);
            gp_Vec normal = du.Crossed(dv);
            if (face.Orientation() == TopAbs_REVERSED) normal.Reverse();
            // Radial vector from X-axis (tube axis after normalize)
            gp_Vec radial(0, pt.Y(), pt.Z());
            fi.isOuterSurface = (radial.Magnitude() > 1e-10 && normal.Dot(radial) > 0);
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

    // Use BRepTools_WireExplorer — traverses edges in CONNECTED order
    // (TopExp_Explorer does NOT guarantee order → causes diagonal lines)
    BRepTools_WireExplorer wireExp(wire);

    for (; wireExp.More(); wireExp.Next()) {
        const TopoDS_Edge& edge = wireExp.Current();
        if (BRep_Tool::Degenerated(edge)) continue;

        BRepAdaptor_Curve curve(edge);

        GCPnts_UniformDeflection discretizer(curve, chordError);
        if (discretizer.IsDone()) {
            // Respect edge orientation: forward = 1..N, reversed = N..1
            bool forward = (edge.Orientation() == TopAbs_FORWARD);
            int start = forward ? 1 : discretizer.NbPoints();
            int end = forward ? discretizer.NbPoints() : 1;
            int step = forward ? 1 : -1;

            for (int i = start; i != end + step; i += step) {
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

void OcctTubeAnalyzer::classifyFaces() {
    if (classified_) return;
    buildIndex();

    // Find main tube: largest cylindrical face by area
    double bestArea = 0;
    double tubeRadius = 0;
    for (int i = 1; i <= faceMap_.Extent(); i++) {
        const TopoDS_Face& face = TopoDS::Face(faceMap_(i));
        BRepAdaptor_Surface surf(face);
        if (surf.GetType() == GeomAbs_Cylinder) {
            GProp_GProps props;
            BRepGProp::SurfaceProperties(face, props);
            double area = props.Mass();
            if (area > bestArea) {
                bestArea = area;
                tubeRadius = surf.Cylinder().Radius();
            }
        }
    }
    detectedRadius_ = tubeRadius;

    // Compute tube length from bounding box
    Bnd_Box shapeBbox;
    BRepBndLib::Add(shape_, shapeBbox);
    double xmin, ymin, zmin, xmax, ymax, zmax;
    shapeBbox.Get(xmin, ymin, zmin, xmax, ymax, zmax);
    detectedLength_ = xmax - xmin;

    // Classify each face
    const double radiusTol = tol::gapClose;
    const double axisTol = 1.0 - tol::parallel;
    const double endTol = std::min(5.0, detectedLength_ * 0.05);

    for (int i = 1; i <= faceMap_.Extent(); i++) {
        const TopoDS_Face& face = TopoDS::Face(faceMap_(i));
        BRepAdaptor_Surface surf(face);

        switch (surf.GetType()) {
        case GeomAbs_Cylinder: {
            gp_Cylinder cyl = surf.Cylinder();
            gp_Dir cylAxis = cyl.Axis().Direction();
            double cylRadius = cyl.Radius();

            // Check if same axis as tube (X after normalize)
            double axisDot = std::abs(cylAxis.X());

            if (axisDot > axisTol && std::abs(cylRadius - tubeRadius) < radiusTol) {
                // Same cylinder as tube — check normal direction
                Standard_Real uMid = (surf.FirstUParameter() + surf.LastUParameter()) / 2.0;
                Standard_Real vMid = (surf.FirstVParameter() + surf.LastVParameter()) / 2.0;
                gp_Pnt pt;
                gp_Vec du, dv;
                surf.D1(uMid, vMid, pt, du, dv);
                gp_Vec normal = du.Crossed(dv);
                if (face.Orientation() == TopAbs_REVERSED) normal.Reverse();

                // Radial vector from X-axis
                gp_Vec radial(0, pt.Y(), pt.Z());
                if (radial.Magnitude() > 1e-10) {
                    faceClasses_[i] = (normal.Dot(radial) > 0)
                        ? FaceClass::OuterTube : FaceClass::InnerTube;
                } else {
                    faceClasses_[i] = FaceClass::OuterTube;
                }
            } else if (axisDot < 0.1) {
                // Axis perpendicular to tube → radial hole wall
                faceClasses_[i] = FaceClass::HoleWall;
            } else {
                faceClasses_[i] = FaceClass::Other;
            }
            break;
        }
        case GeomAbs_Plane: {
            gp_Pln plane = surf.Plane();
            gp_Dir planeNormal = plane.Axis().Direction();

            if (std::abs(planeNormal.X()) > 0.9) {
                // Normal ≈ tube axis → potential end cap
                Bnd_Box fbox;
                BRepBndLib::Add(face, fbox);
                double fxmin, fymin, fzmin, fxmax, fymax, fzmax;
                fbox.Get(fxmin, fymin, fzmin, fxmax, fymax, fzmax);
                double faceCenterX = (fxmin + fxmax) / 2.0;

                if (faceCenterX < xmin + endTol || faceCenterX > xmax - endTol) {
                    faceClasses_[i] = FaceClass::EndCap;
                } else {
                    faceClasses_[i] = FaceClass::CutFace;
                }
            } else {
                faceClasses_[i] = FaceClass::CutFace;
            }
            break;
        }
        default:
            faceClasses_[i] = FaceClass::Other;
            break;
        }
    }
    classified_ = true;
}

std::vector<TopoDS_Edge> OcctTubeAnalyzer::findCutBoundaryEdges() {
    std::vector<TopoDS_Edge> result;

    TopTools_IndexedDataMapOfShapeListOfShape localEdgeFaceMap;
    TopExp::MapShapesAndAncestors(shape_, TopAbs_EDGE, TopAbs_FACE, localEdgeFaceMap);

    for (int i = 1; i <= localEdgeFaceMap.Extent(); i++) {
        TopoDS_Edge edge = TopoDS::Edge(localEdgeFaceMap.FindKey(i));
        const TopTools_ListOfShape& faces = localEdgeFaceMap.FindFromIndex(i);

        // Guard: exactly 2 adjacent faces
        if (faces.Extent() != 2) continue;

        auto it = faces.begin();
        TopoDS_Face f1 = TopoDS::Face(*it); ++it;
        TopoDS_Face f2 = TopoDS::Face(*it);

        // Guard: skip seam edges
        if (BRep_Tool::IsClosed(edge, f1)) continue;
        if (BRep_Tool::IsClosed(edge, f2)) continue;

        // Guard: skip degenerated edges
        if (BRep_Tool::Degenerated(edge)) continue;

        int id1 = faceMap_.FindIndex(f1);
        int id2 = faceMap_.FindIndex(f2);
        if (id1 < 1 || id2 < 1) continue;

        FaceClass c1 = faceClasses_[id1];
        FaceClass c2 = faceClasses_[id2];

        // Boundary condition: collect edges where tube surface meets cut surface
        bool isBoundary = false;

        // Case 1: OUTER_TUBE ↔ cut surfaces (slots, holes, notch body)
        if (c1 == FaceClass::OuterTube &&
            c2 != FaceClass::OuterTube && c2 != FaceClass::InnerTube && c2 != FaceClass::EndCap)
            isBoundary = true;
        if (c2 == FaceClass::OuterTube &&
            c1 != FaceClass::OuterTube && c1 != FaceClass::InnerTube && c1 != FaceClass::EndCap)
            isBoundary = true;

        // Case 2: END_CAP ↔ notch/cut surfaces (notch at tube ends)
        if (c1 == FaceClass::EndCap &&
            (c2 == FaceClass::Other || c2 == FaceClass::HoleWall || c2 == FaceClass::CutFace))
            isBoundary = true;
        if (c2 == FaceClass::EndCap &&
            (c1 == FaceClass::Other || c1 == FaceClass::HoleWall || c1 == FaceClass::CutFace))
            isBoundary = true;

        if (!isBoundary) continue;

        // Pass 1: skip dihedral check for now (2-pass strategy)
        // TODO: enable isConcaveEdge filter if too many false positives

        result.push_back(edge);
    }
    return result;
}

bool OcctTubeAnalyzer::isConcaveEdge(const TopoDS_Edge& edge,
                                      const TopoDS_Face& f1,
                                      const TopoDS_Face& f2) {
    // Get edge midpoint
    Standard_Real first, last;
    Handle(Geom_Curve) curve = BRep_Tool::Curve(edge, first, last);
    if (curve.IsNull()) return true;
    gp_Pnt midPt = curve->Value((first + last) / 2.0);

    // Get surface normals at midpoint
    Handle(Geom_Surface) surf1 = BRep_Tool::Surface(f1);
    Handle(Geom_Surface) surf2 = BRep_Tool::Surface(f2);
    if (surf1.IsNull() || surf2.IsNull()) return true;

    ShapeAnalysis_Surface sas1(surf1);
    ShapeAnalysis_Surface sas2(surf2);
    gp_Pnt2d uv1 = sas1.ValueOfUV(midPt, tol::coincident);
    gp_Pnt2d uv2 = sas2.ValueOfUV(midPt, tol::coincident);

    gp_Pnt p1; gp_Vec du1, dv1;
    surf1->D1(uv1.X(), uv1.Y(), p1, du1, dv1);
    gp_Vec n1 = du1.Crossed(dv1);
    if (f1.Orientation() == TopAbs_REVERSED) n1.Reverse();

    gp_Pnt p2; gp_Vec du2, dv2;
    surf2->D1(uv2.X(), uv2.Y(), p2, du2, dv2);
    gp_Vec n2 = du2.Crossed(dv2);
    if (f2.Orientation() == TopAbs_REVERSED) n2.Reverse();

    if (n1.Magnitude() < 1e-10 || n2.Magnitude() < 1e-10) return true;
    n1.Normalize();
    n2.Normalize();

    // concave = normals point away from each other (angle > 90°)
    return n1.Dot(n2) < 0.0;
}

std::vector<TopoDS_Wire> OcctTubeAnalyzer::chainEdgesIntoLoops(
    const std::vector<TopoDS_Edge>& boundaryEdges) {

    std::vector<TopoDS_Wire> loops;
    std::vector<bool> used(boundaryEdges.size(), false);

    for (size_t startIdx = 0; startIdx < boundaryEdges.size(); startIdx++) {
        if (used[startIdx]) continue;

        used[startIdx] = true;
        std::vector<TopoDS_Edge> chain = { boundaryEdges[startIdx] };

        TopoDS_Vertex vFirst, vLast;
        TopExp::Vertices(boundaryEdges[startIdx], vFirst, vLast, Standard_True);
        gp_Pnt startPt = BRep_Tool::Pnt(vFirst);
        gp_Pnt currentPt = BRep_Tool::Pnt(vLast);

        // Extend chain
        bool extended = true;
        while (extended) {
            extended = false;
            for (size_t idx = 0; idx < boundaryEdges.size(); idx++) {
                if (used[idx]) continue;

                TopoDS_Vertex v1, v2;
                TopExp::Vertices(boundaryEdges[idx], v1, v2, Standard_True);
                gp_Pnt p1 = BRep_Tool::Pnt(v1);
                gp_Pnt p2 = BRep_Tool::Pnt(v2);

                if (currentPt.Distance(p1) < tol::gapClose) {
                    chain.push_back(boundaryEdges[idx]);
                    currentPt = p2;
                    used[idx] = true;
                    extended = true;
                    break;
                }
                if (currentPt.Distance(p2) < tol::gapClose) {
                    chain.push_back(TopoDS::Edge(boundaryEdges[idx].Reversed()));
                    currentPt = p1;
                    used[idx] = true;
                    extended = true;
                    break;
                }
            }
        }

        // Check if closed
        if (currentPt.Distance(startPt) < tol::gapClose && chain.size() >= 3) {
            BRepBuilderAPI_MakeWire wireBuilder;
            for (const auto& e : chain) wireBuilder.Add(e);
            if (wireBuilder.IsDone()) {
                loops.push_back(wireBuilder.Wire());
            }
        }
    }
    return loops;
}

std::vector<CutLoopInfo> OcctTubeAnalyzer::getCutLoops() {
    buildIndex();
    classifyFaces();

    auto boundaryEdges = findCutBoundaryEdges();
    auto loops = chainEdgesIntoLoops(boundaryEdges);

    std::vector<CutLoopInfo> result;
    for (auto& wire : loops) {
        wireMap_.Add(wire);
        int wireIdx = wireMap_.Extent();

        CutLoopInfo info;
        info.loopId = wireIdx;

        // Compute bbox
        Bnd_Box bbox;
        BRepBndLib::Add(wire, bbox);
        double bxmin, bymin, bzmin, bxmax, bymax, bzmax;
        bbox.Get(bxmin, bymin, bzmin, bxmax, bymax, bzmax);
        info.bbox.min = {bxmin, bymin, bzmin};
        info.bbox.max = {bxmax, bymax, bzmax};

        // Count edges
        int edgeCount = 0;
        TopExp_Explorer edgeExp(wire, TopAbs_EDGE);
        for (; edgeExp.More(); edgeExp.Next()) edgeCount++;
        info.edgeCount = edgeCount;

        result.push_back(info);
    }
    return result;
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
std::vector<CutLoopInfo> OcctTubeAnalyzer::getCutLoops() { return {}; }

#endif

} // namespace ltc
