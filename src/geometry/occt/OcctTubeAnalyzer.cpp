#include "OcctTubeAnalyzer.h"
#include "OcctClosedRecognition.h"
#include "OcctOpenProfileRecognition.h"
#include <core/tolerances.h>

#ifdef LTC_HAS_OCCT
#include <BRep_Tool.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <Adaptor3d_Curve.hxx>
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
#include <core/tolerances.h>
#include <gp_Cylinder.hxx>
#include <gp_Pln.hxx>
#include <gp_Quaternion.hxx>
#include <gp_Elips.hxx>
#include <numbers>
#include <cmath>
#include <algorithm>
#endif

namespace ltc {

void OcctTubeAnalyzer::setProfileSteelMode(bool enabled) {
    if(profileSteelMode_==enabled)return;
    profileSteelMode_=enabled;recognitionError_.clear();lastAxialShiftX0Mm_=0.0;
#ifdef LTC_HAS_OCCT
    if(!originalShape_.IsNull())shape_=originalShape_;
    normalized_=false;indexed_=false;classified_=false;faceClasses_.clear();
#endif
}

void OcctTubeAnalyzer::setOnlyOuterWall(bool enabled) {
    if(onlyOuterWall_==enabled)return;
    onlyOuterWall_=enabled;recognitionError_.clear();lastAxialShiftX0Mm_=0.0;
#ifdef LTC_HAS_OCCT
    if(!originalShape_.IsNull())shape_=originalShape_;
    normalized_=false;indexed_=false;classified_=false;faceClasses_.clear();
#endif
}

void OcctTubeAnalyzer::setPreserveRoll(bool enabled) {
    if(preserveRoll_==enabled)return;
    preserveRoll_=enabled;recognitionError_.clear();lastAxialShiftX0Mm_=0.0;
#ifdef LTC_HAS_OCCT
    if(!originalShape_.IsNull())shape_=originalShape_;
    normalized_=false;indexed_=false;classified_=false;faceClasses_.clear();
#endif
}

#ifdef LTC_HAS_OCCT

void OcctTubeAnalyzer::setShape(const TopoDS_Shape& shape) {
    shape_ = shape;
    originalShape_=shape;manualAxisIndex_=-1;classified_=false;faceClasses_.clear();
    indexed_ = false;
    normalized_ = false;
    preserveRoll_ = false;
    lastAxialShiftX0Mm_ = 0.0;
    axisHint_ = 0;  // Reset hint
    faceMap_.Clear();
    wireMap_.Clear();
}

void OcctTubeAnalyzer::setAxisHint(char axis) {
    axisHint_ = axis;  // 'X', 'Y', 'Z', or 0 for Auto
    if(!originalShape_.IsNull())shape_=originalShape_;
    indexed_=false;classified_=false;faceClasses_.clear();manualAxisIndex_=-1;
    lastAxialShiftX0Mm_ = 0.0;
    normalized_ = false;  // Force re-normalize with new hint
}

void OcctTubeAnalyzer::buildIndex() {
    if (indexed_) return;

    faceMap_.Clear();
    wireMap_.Clear();

    // TopExp::MapShapes ném Standard_NullObject nếu shape null. Analyzer chưa
    // setShape() là trạng thái hợp lệ (vừa khởi tạo), nên thoát êm với index rỗng
    // để tầng trên thấy "không có face" thay vì nhận exception.
    if (shape_.IsNull()) return;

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
    if(normalized_ || shape_.IsNull())return;
    const auto axes=candidateAxes();if(axes.empty())return;
    Vec3 chosen=axes.front();
    if(manualAxisIndex_>=0)chosen=axes[static_cast<std::size_t>(manualAxisIndex_)%axes.size()];
    else if(axisHint_!=0)chosen=axisHint_=='X'?Vec3{1,0,0}:axisHint_=='Y'?Vec3{0,1,0}:Vec3{0,0,1};
    gp_Dir from(chosen.x,chosen.y,chosen.z),to(1,0,0);
    if(from.Dot(to)<1-tol::parallel) {
        gp_Trsf turn;turn.SetRotation(gp_Quaternion(from,to));
        shape_=BRepBuilderAPI_Transform(shape_,turn,true).Shape();
    }
    // Axis alignment leaves an arbitrary roll. Recover the transverse frame
    // from the section itself unless preserveRoll_ is set by caller (e.g., TubeWorks datum sync).
    if (!preserveRoll_) {
        double planeArea=0,ellipseRadius=0,rollAngle=0;
        for(TopExp_Explorer e(shape_,TopAbs_FACE);e.More();e.Next()) {
            const auto face=TopoDS::Face(e.Current());BRepAdaptor_Surface surface(face);
            if(surface.GetType()==GeomAbs_SurfaceOfExtrusion && std::abs(surface.Direction().X())>1-tol::parallel) {
                const auto basis=surface.BasisCurve();
                if(basis->GetType()==GeomAbs_Ellipse && basis->Ellipse().MajorRadius()>ellipseRadius) {
                    const auto ellipse=basis->Ellipse();ellipseRadius=ellipse.MajorRadius();
                    const auto major=ellipse.XAxis().Direction();rollAngle=std::atan2(major.Y(),major.Z());
                }
            }
            if(surface.GetType()==GeomAbs_Plane && ellipseRadius==0) {
                const auto n=surface.Plane().Axis().Direction();
                if(std::abs(n.X())>tol::parallel)continue;
                GProp_GProps area;BRepGProp::SurfaceProperties(face,area);
                if(area.Mass()>planeArea){planeArea=area.Mass();rollAngle=-std::atan2(n.Z(),n.Y());}
            }
        }
        rollAngle=std::remainder(rollAngle,std::numbers::pi);
        if(std::abs(rollAngle)>tol::angleDeg*std::numbers::pi/180) {
            gp_Trsf roll;roll.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(1,0,0)),rollAngle);
            shape_=BRepBuilderAPI_Transform(shape_,roll,true).Shape();
        }
    }
    // Cylinder fillet axes are offset from the centerline. Center the whole
    // transverse envelope, never translate a corner's axis to the tube origin.
    Bnd_Box box;box.SetGap(0);BRepBndLib::AddOptimal(shape_,box,false,false);
    double x0,y0,z0,x1,y1,z1;box.Get(x0,y0,z0,x1,y1,z1);
    lastAxialShiftX0Mm_ = x0;
    gp_Trsf shift;shift.SetTranslation(gp_Vec(-x0,-(y0+y1)/2,-(z0+z1)/2));
    shape_=BRepBuilderAPI_Transform(shape_,shift,true).Shape();
    indexed_=false;classified_=false;faceClasses_.clear();normalized_=true;
}
void OcctTubeAnalyzer::shiftMinXToOrigin() {
    if (shape_.IsNull()) return;

    Bnd_Box box;
    box.SetGap(0.0);
    // AddOptimal() chứ không phải Add(): Add() lấy bbox từ tessellation nếu shape
    // đã được triangulate, cho kết quả phồng tới vài mm — đo thực tế trên ống D51
    // thấy lệch 2mm so với geometry thật. Sai số đó dịch cả datum X nên vượt xa
    // tol::chordCut. AddOptimal() tính từ curve/surface gốc.
    BRepBndLib::AddOptimal(shape_, box);
    if (box.IsVoid()) return;

    double xmin, ymin, zmin, xmax, ymax, zmax;
    box.Get(xmin, ymin, zmin, xmax, ymax, zmax);
    if (std::abs(xmin) < tol::gapClose) return;

    gp_Trsf shift;
    shift.SetTranslation(gp_Vec(-xmin, 0.0, 0.0));
    BRepBuilderAPI_Transform xform(shape_, shift, true);
    shape_ = xform.Shape();
    indexed_ = false;
}

bool OcctTubeAnalyzer::loadFromFile(const std::filesystem::path& path) {
    STEPControl_Reader reader;
    const auto u8 = path.u8string();
    const std::string utf8Path(reinterpret_cast<const char*>(u8.data()), u8.size());
    auto status = reader.ReadFile(utf8Path.c_str());
    if (status != IFSelect_RetDone) return false;

    reader.TransferRoots();
    setShape(reader.OneShape());
    return !shape_.IsNull();
}

std::optional<TubeInfo> OcctTubeAnalyzer::analyzeTube() {
    if(shape_.IsNull())return {};
    normalizeOrientation();recognitionError_.clear();
    if(profileSteelMode_) {
        if(auto info=recognizeOcctOpenProfile(shape_)){indexed_=false;classified_=false;faceClasses_.clear();buildIndex();return info;}
        recognitionError_=recognizeOcctClosedSection(shape_,onlyOuterWall_)?"Closed tube requires turning off Profile / section steel":
            "Cannot identify a verified Angle / Channel / HBeam section on the selected axis";
    } else {
        if(auto info=recognizeOcctClosedSection(shape_,onlyOuterWall_)){buildIndex();return info;}
        auto probe=shape_;
        recognitionError_=recognizeOcctOpenProfile(probe)?"Open section requires Profile / section steel option":
            "Cannot identify a verified hollow closed tube on the selected axis";
    }
    return {};
}
std::vector<FaceInfo> OcctTubeAnalyzer::getFaces() {
    buildIndex();
    classifyFaces();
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

        fi.isMainTubeFace=faceClasses_[i]==FaceClass::OuterTube || faceClasses_[i]==FaceClass::InnerTube;
        fi.isOuterSurface=faceClasses_[i]==FaceClass::OuterTube;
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

        // A periodic face's trim wire can be classified as inner after a hole
        // crosses its seam. Repeated seam edges are parameter-domain closure,
        // not a physical cut loop; boundary-edge recognition handles that hole.
        bool containsSeam = false;
        for (TopExp_Explorer edges(wire, TopAbs_EDGE); edges.More(); edges.Next()) {
            if (BRep_Tool::IsClosed(TopoDS::Edge(edges.Current()), face)) {
                containsSeam = true;
                break;
            }
        }
        if (containsSeam) continue;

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

std::vector<Vec3> OcctTubeAnalyzer::innerWallLoop(int loopId,double chordError) {
    if(onlyOuterWall_)return {};
    buildIndex();classifyFaces();
    if(loopId<1||loopId>wireMap_.Extent())return {};
    TopTools_IndexedMapOfShape walls,edges;
    for(TopExp_Explorer e(wireMap_(loopId),TopAbs_EDGE);e.More();e.Next()) {
        if(!edgeFaceMap_.Contains(e.Current()))continue;
        for(const auto &face:edgeFaceMap_.FindFromKey(e.Current())) {
            const auto c=faceClasses_[faceMap_.FindIndex(face)];
            if(c==FaceClass::HoleWall||c==FaceClass::CutFace)walls.Add(face);
        }
    }
    for(int w=1;w<=walls.Extent();++w)for(TopExp_Explorer e(walls(w),TopAbs_EDGE);e.More();e.Next()) {
        if(!edgeFaceMap_.Contains(e.Current()))continue;
        for(const auto &f:edgeFaceMap_.FindFromKey(e.Current()))
            if(faceClasses_[faceMap_.FindIndex(f)]==FaceClass::InnerTube)edges.Add(e.Current());
    }
    std::vector<TopoDS_Edge> list;
    for(int i=1;i<=edges.Extent();++i)list.push_back(TopoDS::Edge(edges(i)));
    const auto loops=chainEdgesIntoLoops(list);
    if(loops.size()!=1)return {}; // ambiguous/missing bore must not fabricate an envelope
    const int id=wireMap_.Add(loops.front());return discretizeLoop(id,chordError);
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
    if(classified_ || shape_.IsNull())return;
    buildIndex();faceClasses_.clear();
    Bnd_Box box;box.SetGap(0);BRepBndLib::AddOptimal(shape_,box,false,false);
    double x0,y0,z0,x1,y1,z1;box.Get(x0,y0,z0,x1,y1,z1);detectedLength_=x1-x0;
    const double endZone=std::min(5.,detectedLength_*.05);
    const bool hasSolids=TopExp_Explorer(shape_,TopAbs_SOLID).More();
    const double spanY = y1 - y0;
    const double spanZ = z1 - z0;
    const double outerHalfMax = 0.5 * std::max(spanY, spanZ);
    bool hasOuterBoundingPlane = false;
    for(int i=1;i<=faceMap_.Extent();++i) {
        const auto f=TopoDS::Face(faceMap_(i));BRepAdaptor_Surface s(f);
        if(s.GetType()!=GeomAbs_Plane)continue;
        gp_Pnt p;gp_Vec du,dv;
        s.D1((s.FirstUParameter()+s.LastUParameter())/2,(s.FirstVParameter()+s.LastVParameter())/2,p,du,dv);
        auto n=du.Crossed(dv);if(f.Orientation()==TopAbs_REVERSED)n.Reverse();
        if(n.Magnitude()<=tol::parallel)continue;
        n/=n.Magnitude();
        if(std::abs(n.X())>tol::parallel)continue;
        const double dOut=n.Y()*p.Y()+n.Z()*p.Z();
        if(dOut>0 && ( (std::abs(n.Y())>1-tol::parallel && std::abs(std::abs(p.Y())-0.5*spanY)<=tol::gapClose*4.0) ||
                       (std::abs(n.Z())>1-tol::parallel && std::abs(std::abs(p.Z())-0.5*spanZ)<=tol::gapClose*4.0) )) {
            hasOuterBoundingPlane=true;break;
        }
    }
    bool hasClosedPeriodicTubeWall=false;
    for(int i=1;i<=faceMap_.Extent();++i) {
        BRepAdaptor_Surface s(TopoDS::Face(faceMap_(i)));
        if(s.GetType()==GeomAbs_SurfaceOfExtrusion && std::abs(s.Direction().X())>1-tol::parallel &&
           s.BasisCurve()->GetType()==GeomAbs_Ellipse) {
            hasClosedPeriodicTubeWall=true;break;
        }
        if(!hasOuterBoundingPlane && s.GetType()==GeomAbs_Cylinder &&
           std::abs(s.Cylinder().Axis().Direction().X())>1-tol::parallel) {
            const gp_Pnt loc=s.Cylinder().Location();
            if(std::hypot(loc.Y(),loc.Z())<=tol::gapClose*4.0 &&
               std::abs(s.Cylinder().Radius()-outerHalfMax)<=tol::gapClose*4.0) {
                hasClosedPeriodicTubeWall=true;break;
            }
        }
    }
    for(int i=1;i<=faceMap_.Extent();++i) {
        const auto face=TopoDS::Face(faceMap_(i));BRepAdaptor_Surface surface(face);
        gp_Pnt point;gp_Vec du,dv;
        surface.D1((surface.FirstUParameter()+surface.LastUParameter())/2,
            (surface.FirstVParameter()+surface.LastVParameter())/2,point,du,dv);
        auto normal=du.Crossed(dv);if(face.Orientation()==TopAbs_REVERSED)normal.Reverse();
        const double magnitude=normal.Magnitude();
        if(magnitude<=tol::parallel){faceClasses_[i]=FaceClass::Other;continue;}
        normal/=magnitude;
        bool axial=false;
        if(surface.GetType()==GeomAbs_Cylinder) {
            axial=std::abs(surface.Cylinder().Axis().Direction().X())>1-tol::parallel;
            if(!axial){faceClasses_[i]=FaceClass::HoleWall;continue;}
        } else if(surface.GetType()==GeomAbs_Plane) {
            if(std::abs(normal.X())<=tol::parallel) {
                if(hasClosedPeriodicTubeWall) {
                    faceClasses_[i]=FaceClass::HoleWall;continue;
                }
                Bnd_Box fbox;fbox.SetGap(0);BRepBndLib::AddOptimal(face,fbox,false,false);
                double fx0,fy0,fz0,fx1,fy1,fz1;fbox.Get(fx0,fy0,fz0,fx1,fy1,fz1);
                double tMin=1e30,tMax=-1e30;
                for(double cy:{fy0,fy1})for(double cz:{fz0,fz1}) {
                    const double t=-normal.Z()*cy+normal.Y()*cz;
                    tMin=std::min(tMin,t);tMax=std::max(tMax,t);
                }
                if(fx0>x0+endZone && fx1<x1-endZone && (tMin>tol::coincident || tMax<-tol::coincident)) {
                    faceClasses_[i]=FaceClass::HoleWall;continue;
                }
                axial=true;
            }
        } else axial=std::abs(normal.X())<=tol::parallel && (surface.GetType()==GeomAbs_SurfaceOfExtrusion || surface.GetType()==GeomAbs_BSplineSurface);
        if(axial)faceClasses_[i]=(onlyOuterWall_&&!hasSolids)||normal.Y()*point.Y()+normal.Z()*point.Z()>0?FaceClass::OuterTube:FaceClass::InnerTube;
        else if(surface.GetType()==GeomAbs_Plane) {
            Bnd_Box bounds;BRepBndLib::AddOptimal(face,bounds,false,false);
            double a,b,c,d,e,f;bounds.Get(a,b,c,d,e,f);
            const double center=(a+d)/2;
            faceClasses_[i]=center<x0+endZone || center>x1-endZone?FaceClass::EndCap:FaceClass::CutFace;
        } else faceClasses_[i]=FaceClass::Other;
    }
    classified_=true;
}
std::vector<TopoDS_Edge> OcctTubeAnalyzer::findCutBoundaryEdges() {
    std::vector<TopoDS_Edge> result;

    TopTools_IndexedDataMapOfShapeListOfShape localEdgeFaceMap;
    TopExp::MapShapesAndAncestors(shape_, TopAbs_EDGE, TopAbs_FACE, localEdgeFaceMap);

    for (int i = 1; i <= localEdgeFaceMap.Extent(); i++) {
        TopoDS_Edge edge = TopoDS::Edge(localEdgeFaceMap.FindKey(i));
        const TopTools_ListOfShape& faces = localEdgeFaceMap.FindFromIndex(i);

        // Free boundary edges on single-skin shell outer wall when onlyOuterWall_ is active
        if (onlyOuterWall_ && faces.Extent() == 1) {
            TopoDS_Face f1 = TopoDS::Face(faces.First());
            if (BRep_Tool::IsClosed(edge, f1) || BRep_Tool::Degenerated(edge)) continue;
            const int id1 = faceMap_.FindIndex(f1);
            if (id1 >= 1 && faceClasses_[id1] == FaceClass::OuterTube) {
                result.push_back(edge);
            }
            continue;
        }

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
        // A complete CAD ellipse/circle can be a single closed edge. Edge
        // count is not a polygon vertex count; closure is geometric here.
        if (currentPt.Distance(startPt) < tol::gapClose) {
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
    // An uninitialized analyzer has no geometry to classify or bound.
    if (shape_.IsNull()) return {};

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

int OcctTubeAnalyzer::getShapeHandle() const {
    // Return handle to normalized shape (1 = primary shape)
    return shape_.IsNull() ? -1 : 1;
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
std::vector<Vec3> OcctTubeAnalyzer::innerWallLoop(int,double) { return {}; }
int OcctTubeAnalyzer::getShapeHandle() const { return -1; }
void OcctTubeAnalyzer::setAxisHint(char) {}

#endif

} // namespace ltc
