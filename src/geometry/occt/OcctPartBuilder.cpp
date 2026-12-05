#include "OcctPartBuilder.h"

#ifdef LTC_HAS_OCCT
#include "OcctSectionWires.h"
#include "OcctSurfaceMapper.h"
#include "OcctTubeAnalyzer.h"
#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepBndLib.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <numbers>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeHalfSpace.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <Bnd_Box.hxx>
#include <GCPnts_AbscissaPoint.hxx>
#include <GCPnts_UniformAbscissa.hxx>
#include <GCPnts_UniformDeflection.hxx>
#include <GC_MakeArcOfCircle.hxx>
#include <Geom2d_Curve.hxx>
#include <Standard_Failure.hxx>
#include <TColStd_Array1OfReal.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopTools_IndexedDataMapOfShapeListOfShape.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <TopTools_ListIteratorOfListOfShape.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Wire.hxx>
#include <core/cam_surface.h>
#include <core/tolerances.h>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Dir.hxx>
#include <gp_Elips.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>
#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <functional>
#include <limits>
#include <tuple>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#endif

namespace ltc {

#ifdef LTC_HAS_OCCT

namespace {

constexpr std::size_t kSmartEdgePointBudget = 250000;

struct SectionYZBounds {
    double yMin = -10.0;
    double yMax = 10.0;
    double zMin = -10.0;
    double zMax = 10.0;
};

SectionYZBounds sectionRotatedBounds(const TubeProfile& baseProfile, double rotXDeg) {
    TopoDS_Shape wire = occtSectionWire(baseProfile, 0.0);
    if (std::abs(rotXDeg) > 1e-12) {
        gp_Trsf rot;
        rot.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0)), -rotXDeg * M_PI / 180.0);
        wire = BRepBuilderAPI_Transform(wire, rot, true).Shape();
    }
    Bnd_Box box;
    box.SetGap(0.0);
    BRepBndLib::AddOptimal(wire, box, false, false);
    double x0 = 0.0, y0 = 0.0, z0 = 0.0, x1 = 0.0, y1 = 0.0, z1 = 0.0;
    box.Get(x0, y0, z0, x1, y1, z1);
    return {y0, y1, z0, z1};
}

TopoDS_Wire buildBranchWire(const SmartBranchHole& b, double yPlane) {
    const gp_Ax2 circleAx(gp_Pnt(0.0, yPlane, 0.0), gp_Dir(0.0, -1.0, 0.0), gp_Dir(1.0, 0.0, 0.0));
    if (b.shape == BranchShapeKind::Circle) {
        return BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Circ(circleAx, b.diameterMm * 0.5))).Wire();
    }
    if (b.shape == BranchShapeKind::RegularPolygon) {
        // C187: regular N-gon (3..12) inscribed in the circumscribed diameter, in the same cutter plane as Circle.
        const int sides = std::clamp(b.polygonSides, 3, 12);
        const double r = 0.5 * b.diameterMm;
        const double rot = b.polygonRotationDeg * (std::numbers::pi / 180.0);
        BRepBuilderAPI_MakePolygon poly;
        for (int i = 0; i < sides; ++i) {
            const double a = rot + (2.0 * std::numbers::pi * i) / static_cast<double>(sides);
            poly.Add(gp_Pnt(r * std::cos(a), yPlane, r * std::sin(a)));
        }
        poly.Close();
        return poly.Wire();
    }
    const double dimX = b.extrudeFromCenter ? b.heightMm : b.widthMm;
    const double dimZ = b.extrudeFromCenter ? b.widthMm : b.heightMm;
    if (b.shape == BranchShapeKind::Ellipse) {
        const double a = dimX * 0.5;
        const double c = dimZ * 0.5;
        if (std::abs(a - c) <= tol::coincident * 0.1) {
            return BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Circ(circleAx, 0.5 * (a + c)))).Wire();
        }
        if (a > c) {
            const gp_Ax2 elAx(gp_Pnt(0.0, yPlane, 0.0), gp_Dir(0.0, -1.0, 0.0), gp_Dir(1.0, 0.0, 0.0));
            return BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Elips(elAx, a, c))).Wire();
        }
        const gp_Ax2 elAx(gp_Pnt(0.0, yPlane, 0.0), gp_Dir(0.0, -1.0, 0.0), gp_Dir(0.0, 0.0, 1.0));
        return BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Elips(elAx, c, a))).Wire();
    }
    if (b.shape == BranchShapeKind::Waist) {
        if (std::abs(dimX - dimZ) <= tol::coincident) {
            const double r = 0.25 * (dimX + dimZ);
            return BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Circ(circleAx, r))).Wire();
        }
        BRepBuilderAPI_MakeWire wire;
        if (dimX > dimZ) {
            const double r = 0.5 * dimZ;
            const double dx = 0.5 * dimX - r;
            const gp_Pnt p1(-dx, yPlane, -r);
            const gp_Pnt p2(+dx, yPlane, -r);
            const gp_Pnt m2(+dx + r, yPlane, 0.0);
            const gp_Pnt p3(+dx, yPlane, +r);
            const gp_Pnt p4(-dx, yPlane, +r);
            const gp_Pnt m4(-dx - r, yPlane, 0.0);
            wire.Add(BRepBuilderAPI_MakeEdge(p1, p2));
            wire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(p2, m2, p3).Value()));
            wire.Add(BRepBuilderAPI_MakeEdge(p3, p4));
            wire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(p4, m4, p1).Value()));
        } else {
            const double r = 0.5 * dimX;
            const double dz = 0.5 * dimZ - r;
            const gp_Pnt p1(-r, yPlane, +dz);
            const gp_Pnt p2(-r, yPlane, -dz);
            const gp_Pnt m2(0.0, yPlane, -dz - r);
            const gp_Pnt p3(+r, yPlane, -dz);
            const gp_Pnt p4(+r, yPlane, +dz);
            const gp_Pnt m4(0.0, yPlane, +dz + r);
            wire.Add(BRepBuilderAPI_MakeEdge(p1, p2));
            wire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(p2, m2, p3).Value()));
            wire.Add(BRepBuilderAPI_MakeEdge(p3, p4));
            wire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(p4, m4, p1).Value()));
        }
        return wire.Wire();
    }

    // BranchShapeKind::Rectangle
    const double hw = dimX * 0.5;
    const double hh = dimZ * 0.5;
    const double cr = b.cornerRadiusMm;
    BRepBuilderAPI_MakeWire wire;
    if (cr <= tol::coincident * 0.01) {
        const gp_Pnt p1(-hw, yPlane, -hh);
        const gp_Pnt p2(+hw, yPlane, -hh);
        const gp_Pnt p3(+hw, yPlane, +hh);
        const gp_Pnt p4(-hw, yPlane, +hh);
        wire.Add(BRepBuilderAPI_MakeEdge(p1, p2));
        wire.Add(BRepBuilderAPI_MakeEdge(p2, p3));
        wire.Add(BRepBuilderAPI_MakeEdge(p3, p4));
        wire.Add(BRepBuilderAPI_MakeEdge(p4, p1));
        return wire.Wire();
    }
    const double d = cr / std::sqrt(2.0);
    const auto pt = [&](double x, double z) { return gp_Pnt(x, yPlane, z); };
    wire.Add(BRepBuilderAPI_MakeEdge(pt(-hw + cr, -hh), pt(hw - cr, -hh)));
    wire.Add(BRepBuilderAPI_MakeEdge(
        GC_MakeArcOfCircle(pt(hw - cr, -hh), pt(hw - cr + d, -hh + cr - d), pt(hw, -hh + cr)).Value()));
    wire.Add(BRepBuilderAPI_MakeEdge(pt(hw, -hh + cr), pt(hw, hh - cr)));
    wire.Add(BRepBuilderAPI_MakeEdge(
        GC_MakeArcOfCircle(pt(hw, hh - cr), pt(hw - cr + d, hh - cr + d), pt(hw - cr, hh)).Value()));
    wire.Add(BRepBuilderAPI_MakeEdge(pt(hw - cr, hh), pt(-hw + cr, hh)));
    wire.Add(BRepBuilderAPI_MakeEdge(
        GC_MakeArcOfCircle(pt(-hw + cr, hh), pt(-hw + cr - d, hh - cr + d), pt(-hw, hh - cr)).Value()));
    wire.Add(BRepBuilderAPI_MakeEdge(pt(-hw, hh - cr), pt(-hw, -hh + cr)));
    wire.Add(BRepBuilderAPI_MakeEdge(
        GC_MakeArcOfCircle(pt(-hw, -hh + cr), pt(-hw + cr - d, -hh + cr - d), pt(-hw + cr, -hh)).Value()));
    return wire.Wire();
}

TopoDS_Wire buildNestedHoleItemWire(const SmartNestedHoleItem& item, double yPlane) {
    SmartBranchHole proxy;
    proxy.extrudeFromCenter = true; // Canvas +X is transverse Z_cam, +Y is axial X_cam
    switch (item.kind) {
    case NestedHoleShapeKind::Circular:
        proxy.shape = BranchShapeKind::Circle;
        proxy.diameterMm = item.diameterMm;
        break;
    case NestedHoleShapeKind::Square:
        proxy.shape = BranchShapeKind::Rectangle;
        proxy.widthMm = item.widthMm;
        proxy.heightMm = item.heightMm;
        proxy.cornerRadiusMm = item.cornerRadiusMm;
        break;
    case NestedHoleShapeKind::Elliptical:
        proxy.shape = BranchShapeKind::Ellipse;
        proxy.widthMm = item.widthMm;
        proxy.heightMm = item.heightMm;
        break;
    case NestedHoleShapeKind::Stadium:
        proxy.shape = BranchShapeKind::Waist;
        proxy.widthMm = item.widthMm;
        proxy.heightMm = item.heightMm;
        break;
    }
    TopoDS_Shape w = buildBranchWire(proxy, yPlane);
    if (std::abs(item.rotationDeg) > 1e-9) {
        gp_Trsf rot;
        rot.SetRotation(gp_Ax1(gp_Pnt(0.0, yPlane, 0.0), gp_Dir(0.0, 1.0, 0.0)),
                        item.rotationDeg * M_PI / 180.0);
        w = BRepBuilderAPI_Transform(w, rot, true).Shape();
    }
    if (std::abs(item.centerYMm) > 1e-9 || std::abs(item.centerXMm) > 1e-9) {
        gp_Trsf shift;
        shift.SetTranslation(gp_Vec(item.centerYMm, 0.0, item.centerXMm));
        w = BRepBuilderAPI_Transform(w, shift, true).Shape();
    }
    return TopoDS::Wire(w);
}

int countSolids(const TopoDS_Shape& shape) {
    if (shape.IsNull()) return 0;
    int count = 0;
    for (TopExp_Explorer exp(shape, TopAbs_SOLID); exp.More(); exp.Next()) {
        ++count;
    }
    return count;
}

TopoDS_Shape applyCutterSubtraction(const TopoDS_Shape& baseShape,
                                    const TopoDS_Shape& cutter,
                                    std::string& err,
                                    bool intersectOnly = false) {
    if (intersectOnly) {
        BRepAlgoAPI_Common common(baseShape, cutter);
        if (!common.IsDone()) {
            err = "Invalid part geometry after reverse feature cut";
            return TopoDS_Shape();
        }
        common.SimplifyResult();
        TopoDS_Shape out = common.Shape();
        if (out.IsNull()) {
            err = "Invalid part geometry after reverse feature cut";
            return TopoDS_Shape();
        }
        return out;
    }
    TopoDS_Shape current = baseShape;
    for (TopExp_Explorer exp(cutter, TopAbs_SOLID); exp.More(); exp.Next()) {
        BRepAlgoAPI_Cut cut(current, exp.Current());
        if (!cut.IsDone()) {
            err = "Invalid part geometry after feature cut";
            return TopoDS_Shape();
        }
        cut.SimplifyResult();
        current = cut.Shape();
        if (current.IsNull()) {
            err = "Invalid part geometry after feature cut";
            return TopoDS_Shape();
        }
    }
    return current;
}

bool hasMixedNestedCutItems(const SmartDrawFeature& feat) {
    if (const auto* b = std::get_if<SmartBranchHole>(&feat.data)) {
        if (!b->isMark && b->shape == BranchShapeKind::NestedHole) {
            return std::any_of(b->nestedHoles.begin(), b->nestedHoles.end(),
                               [](const SmartNestedHoleItem& it) { return !it.isMark; });
        }
    }
    return !feat.isMarkFeature();
}

bool hasMixedNestedMarkItems(const SmartDrawFeature& feat) {
    if (feat.isMarkFeature()) return true;
    if (const auto* b = std::get_if<SmartBranchHole>(&feat.data)) {
        if (b->shape == BranchShapeKind::NestedHole) {
            return std::any_of(b->nestedHoles.begin(), b->nestedHoles.end(),
                               [](const SmartNestedHoleItem& it) { return it.isMark; });
        }
    }
    return false;
}

bool validateResultSolidCount(const TopoDS_Shape& tube, const std::vector<Bnd_Box>& nestedIslandZones) {
    const int nSolids = countSolids(tube);
    if (nestedIslandZones.empty()) return nSolids == 1;
    if (nSolids < 1) return false;
    Bnd_Box fullBox;
    fullBox.SetGap(0.0);
    BRepBndLib::AddOptimal(tube, fullBox, false, false);
    if (fullBox.IsVoid()) return false;
    double x0 = 0, y0 = 0, z0 = 0, x1 = 0, y1 = 0, z1 = 0;
    fullBox.Get(x0, y0, z0, x1, y1, z1);
    const double totalSpanX = x1 - x0;
    const double zonePad = tol::gapClose * 4.0;

    int mainSolidCount = 0;
    for (TopExp_Explorer exp(tube, TopAbs_SOLID); exp.More(); exp.Next()) {
        Bnd_Box sb;
        sb.SetGap(0.0);
        BRepBndLib::AddOptimal(exp.Current(), sb, false, false);
        if (sb.IsVoid()) return false;
        double sx0 = 0, sy0 = 0, sz0 = 0, sx1 = 0, sy1 = 0, sz1 = 0;
        sb.Get(sx0, sy0, sz0, sx1, sy1, sz1);
        if ((sx1 - sx0) >= totalSpanX - tol::gapClose * 2.0) {
            ++mainSolidCount;
            continue;
        }
        bool inIslandZone = false;
        for (const auto& zb : nestedIslandZones) {
            if (zb.IsVoid()) continue;
            double zx0 = 0, zy0 = 0, zz0 = 0, zx1 = 0, zy1 = 0, zz1 = 0;
            zb.Get(zx0, zy0, zz0, zx1, zy1, zz1);
            if (sx0 >= zx0 - zonePad && sx1 <= zx1 + zonePad &&
                sy0 >= zy0 - zonePad && sy1 <= zy1 + zonePad &&
                sz0 >= zz0 - zonePad && sz1 <= zz1 + zonePad) {
                inIslandZone = true;
                break;
            }
        }
        if (!inIslandZone) return false;
    }
    return mainSolidCount == 1;
}

TopoDS_Shape buildSolidShapeImpl(const PartDrawSpec& spec,
                                 double* outShiftX,
                                 double* outEffectiveLen,
                                 std::string& err) {
    const auto valid = camProfilePerimeter(spec.camProfile());
    if (valid.isErr()) {
        err = valid.error().message;
        return TopoDS_Shape();
    }
    if (!spec.isValid()) {
        err = "invalid PartDrawSpec";
        return TopoDS_Shape();
    }

    TopoDS_Shape tube = OcctPartBuilder::buildHollowTube(spec, err);
    if (tube.IsNull()) {
        return TopoDS_Shape();
    }

    // Apply legacy holes if present
    for (const auto& hole : spec.holes) {
        (void)hole;
    }

    std::vector<Bnd_Box> nestedIslandZones;
    for (const auto& feat : spec.smartFeatures) {
        if (feat.hidden || !hasMixedNestedCutItems(feat)) {
            continue;
        }
        TopoDS_Shape cutter = OcctPartBuilder::buildSmartFeatureCutter(feat, spec.profile, err, 1);
        if (cutter.IsNull()) {
            if (err.empty()) err = "Invalid smart feature cutter";
            return TopoDS_Shape();
        }
        const auto* br = std::get_if<SmartBranchHole>(&feat.data);
        const bool revCut = (br != nullptr && br->reverseCut);
        if (br != nullptr && !revCut && br->shape == BranchShapeKind::NestedHole && br->nestedHoles.size() >= 2) {
            Bnd_Box cb;
            cb.SetGap(0.0);
            BRepBndLib::AddOptimal(cutter, cb, false, false);
            if (!cb.IsVoid()) {
                nestedIslandZones.push_back(cb);
            }
        }
        tube = applyCutterSubtraction(tube, cutter, err, revCut);
        if (tube.IsNull()) {
            return TopoDS_Shape();
        }
    }

    if (!validateResultSolidCount(tube, nestedIslandZones)) {
        err = "Invalid part geometry after feature cut";
        return TopoDS_Shape();
    }

    Bnd_Box box;
    box.SetGap(0.0);
    BRepBndLib::AddOptimal(tube, box, false, false);
    if (box.IsVoid()) {
        err = "Invalid part geometry after feature cut";
        return TopoDS_Shape();
    }
    double xmin = 0.0, ymin = 0.0, zmin = 0.0, xmax = 0.0, ymax = 0.0, zmax = 0.0;
    box.Get(xmin, ymin, zmin, xmax, ymax, zmax);
    const double spanX = xmax - xmin;
    if (!std::isfinite(spanX) || spanX <= tol::gapClose) {
        err = "Invalid part geometry after feature cut";
        return TopoDS_Shape();
    }

    const double shiftX = -xmin;
    if (std::abs(shiftX) > 1e-12) {
        gp_Trsf shift;
        shift.SetTranslation(gp_Vec(shiftX, 0.0, 0.0));
        tube = BRepBuilderAPI_Transform(tube, shift, true).Shape();
    }

    if (tube.IsNull() || !BRepCheck_Analyzer(tube).IsValid()) {
        err = "Invalid part geometry after feature cut";
        return TopoDS_Shape();
    }

    if (outShiftX) *outShiftX = shiftX;
    if (outEffectiveLen) *outEffectiveLen = spanX;
    return tube;
}

std::string occtCurveKind(GeomAbs_CurveType type) {
    switch (type) {
    case GeomAbs_Line: return "line-3d";
    case GeomAbs_Circle: return "circle-3d";
    case GeomAbs_Ellipse: return "ellipse-3d";
    case GeomAbs_BSplineCurve: return "bspline-3d";
    default: return "curve-3d";
    }
}

bool appendEdgeDeflection(const BRepAdaptor_Curve& curve,
                          double first,
                          double last,
                          double bound,
                          SourceEdge3D& out) {
    GCPnts_UniformDeflection samples(curve, bound, first, last, true);
    if (!samples.IsDone() || samples.NbPoints() < 2) return false;
    if (static_cast<std::size_t>(samples.NbPoints()) > kSmartEdgePointBudget - out.samples.size()) {
        return false;
    }
    for (int i = 1; i <= samples.NbPoints(); ++i) {
        const double parameter = samples.Parameter(i);
        if (!out.parameters.empty() && parameter <= out.parameters.back()) continue;
        const gp_Pnt p = curve.Value(parameter);
        if (!std::isfinite(p.X()) || !std::isfinite(p.Y()) || !std::isfinite(p.Z())) return false;
        const Vec3 xyz{p.X(), p.Y(), p.Z()};
        const double roundoff = 64.0 * std::numeric_limits<double>::epsilon() * std::max(1.0, xyz.length());
        if (!out.samples.empty() && (out.samples.back() - xyz).length() <= roundoff) {
            out.parameters.back() = parameter;
            out.samples.back() = xyz;
            continue;
        }
        out.parameters.push_back(parameter);
        out.samples.push_back(xyz);
    }
    return true;
}

bool sampleEdgeInterval(const BRepAdaptor_Curve& curve,
                        double first,
                        double last,
                        double maxSegment,
                        SourceEdge3D& out) {
    const double length = GCPnts_AbscissaPoint::Length(curve, first, last, tol::coincident);
    if (!std::isfinite(length) || length <= 0.0) return false;
    if (length <= maxSegment * 0.5) {
        return appendEdgeDeflection(curve, first, last, out.approximationBoundMm, out);
    }
    GCPnts_UniformAbscissa dist(curve, maxSegment * 0.5, first, last, tol::coincident);
    if (!dist.IsDone() || dist.NbPoints() < 2 ||
        static_cast<std::size_t>(dist.NbPoints()) > kSmartEdgePointBudget) {
        return false;
    }
    for (int i = 2; i <= dist.NbPoints(); ++i) {
        if (!appendEdgeDeflection(curve, dist.Parameter(i - 1), dist.Parameter(i),
                                  out.approximationBoundMm, out)) {
            return false;
        }
    }
    return true;
}

std::optional<SourceEdge3D> sampleEdgeControlled(const TopoDS_Edge& edge,
                                                 double chordError,
                                                 double maxSegment) {
    BRepAdaptor_Curve curve(edge);
    SourceEdge3D out;
    out.approximationBoundMm = chordError;
    out.curveKind = occtCurveKind(curve.GetType());
    const int count = curve.NbIntervals(GeomAbs_C2);
    if (count <= 0 || count > static_cast<int>(kSmartEdgePointBudget)) return std::nullopt;
    TColStd_Array1OfReal intervals(1, count + 1);
    curve.Intervals(intervals, GeomAbs_C2);
    for (int i = 1; i <= count; ++i) {
        if (!sampleEdgeInterval(curve, intervals(i), intervals(i + 1), maxSegment, out)) {
            return std::nullopt;
        }
    }
    if (out.samples.size() < 2) return std::nullopt;
    if (edge.Orientation() == TopAbs_REVERSED) {
        std::reverse(out.samples.begin(), out.samples.end());
        std::reverse(out.parameters.begin(), out.parameters.end());
    }

    // Filter interior micro-steps <= 1.5 * tol::coincident so projected chart spans always exceed tol::coincident.
    if (out.samples.size() > 2) {
        std::vector<Vec3> cleanSamples;
        std::vector<double> cleanParams;
        cleanSamples.reserve(out.samples.size());
        cleanParams.reserve(out.parameters.size());
        cleanSamples.push_back(out.samples.front());
        cleanParams.push_back(out.parameters.front());
        const double minStep = tol::coincident * 1.5;
        for (std::size_t i = 1; i + 1 < out.samples.size(); ++i) {
            if ((out.samples[i] - cleanSamples.back()).length() > minStep &&
                (out.samples.back() - out.samples[i]).length() > minStep) {
                cleanSamples.push_back(out.samples[i]);
                cleanParams.push_back(out.parameters[i]);
            }
        }
        cleanSamples.push_back(out.samples.back());
        cleanParams.push_back(out.parameters.back());
        out.samples = std::move(cleanSamples);
        out.parameters = std::move(cleanParams);
    }
    return out;
}

Vec3 edgeMidpoint3D(const TopoDS_Edge& edge) {
    BRepAdaptor_Curve c(edge);
    const gp_Pnt p = c.Value(0.5 * (c.FirstParameter() + c.LastParameter()));
    return {p.X(), p.Y(), p.Z()};
}

double edgeArcLength3D(const TopoDS_Edge& edge) {
    BRepAdaptor_Curve c(edge);
    return GCPnts_AbscissaPoint::Length(c, c.FirstParameter(), c.LastParameter(), tol::coincident);
}

bool faceSampleAndNormal(const TopoDS_Face& face, Vec3& outPt, Vec3& outNormal) {
    BRepAdaptor_Surface surf(face);
    for (TopExp_Explorer exp(face, TopAbs_EDGE); exp.More(); exp.Next()) {
        const TopoDS_Edge edge = TopoDS::Edge(exp.Current());
        if (BRep_Tool::Degenerated(edge)) continue;
        Standard_Real f = 0.0, l = 0.0;
        Handle(Geom2d_Curve) c2d = BRep_Tool::CurveOnSurface(edge, face, f, l);
        if (c2d.IsNull()) continue;
        const gp_Pnt2d uv = c2d->Value(0.5 * (f + l));
        gp_Pnt pt;
        gp_Vec du, dv;
        surf.D1(uv.X(), uv.Y(), pt, du, dv);
        gp_Vec n = du.Crossed(dv);
        if (face.Orientation() == TopAbs_REVERSED) n.Reverse();
        const double mag = n.Magnitude();
        if (mag <= tol::parallel) continue;
        n /= mag;
        outPt = {pt.X(), pt.Y(), pt.Z()};
        outNormal = {n.X(), n.Y(), n.Z()};
        return true;
    }
    return false;
}

struct ClosedFaceStatus {
    bool isOuter = false;
    bool isInner = false;
    std::optional<CamFace> sharpFace;
};

ClosedFaceStatus classifyClosedFace(const TopoDS_Face& face,
                                    const TubeProfile& prof,
                                    const CamProfile& cp,
                                    OcctSurfaceMapper& mapper) {
    ClosedFaceStatus status;
    Vec3 samplePt, n;
    if (!faceSampleAndNormal(face, samplePt, n)) return status;
    if (std::abs(n.x) > tol::parallel) return status;

    if (camHasSharpCorners(cp)) {
        const std::array<CamFace, 4> faces{CamFace::Bottom, CamFace::Right, CamFace::Top, CamFace::Left};
        const std::array<Vec3, 4> normals{{{0, -1, 0}, {0, 0, 1}, {0, 1, 0}, {0, 0, -1}}};
        const double hw = cp.widthMm * 0.5;
        const double hh = cp.heightMm * 0.5;
        for (std::size_t k = 0; k < 4; ++k) {
            if (n.dot(normals[k]) > 1.0 - 1e-4) {
                auto wallDist = [&](const Vec3& v) {
                    switch (faces[k]) {
                    case CamFace::Bottom: return std::abs(v.y + hh);
                    case CamFace::Right: return std::abs(v.z - hw);
                    case CamFace::Top: return std::abs(v.y - hh);
                    case CamFace::Left: return std::abs(v.z + hw);
                    default: return 1e9;
                    }
                };
                bool allOuter = wallDist(samplePt) <= tol::roundTrip;
                for (TopExp_Explorer exp(face, TopAbs_EDGE); allOuter && exp.More(); exp.Next()) {
                    const TopoDS_Edge e = TopoDS::Edge(exp.Current());
                    if (BRep_Tool::Degenerated(e)) continue;
                    const Vec3 em = edgeMidpoint3D(e);
                    if (wallDist(em) > tol::gapClose ||
                        std::abs(em.y) > hh + tol::gapClose ||
                        std::abs(em.z) > hw + tol::gapClose) {
                        allOuter = false;
                    }
                }
                if (allOuter) {
                    status.isOuter = true;
                    status.sharpFace = faces[k];
                    return status;
                }
            }
            if (n.dot(normals[k]) < -1.0 + 1e-4) {
                const Vec3 probe = samplePt - n * prof.wallThickness;
                const double s = mapper.to2D(probe).y;
                const auto sv = evaluateCamStockSurface(cp, {probe.x, s}, faces[k]);
                if (sv.isOk() && (sv.value().position - probe).length() <= tol::gapClose * 2.0) {
                    bool allInner = true;
                    for (TopExp_Explorer exp(face, TopAbs_EDGE); allInner && exp.More(); exp.Next()) {
                        const TopoDS_Edge e = TopoDS::Edge(exp.Current());
                        if (BRep_Tool::Degenerated(e)) continue;
                        const Vec3 em = edgeMidpoint3D(e) - n * prof.wallThickness;
                        const double se = mapper.to2D(em).y;
                        const auto sve = evaluateCamStockSurface(cp, {em.x, se}, faces[k]);
                        if (sve.isErr() || (sve.value().position - em).length() > tol::gapClose * 2.0) {
                            allInner = false;
                        }
                    }
                    if (allInner) {
                        status.isInner = true;
                        return status;
                    }
                }
            }
        }
        return status;
    }

    // Smooth / rounded closed profile
    const double s0 = mapper.to2D(samplePt).y;
    const auto sv0 = evaluateCamStockSurface(cp, {samplePt.x, s0}, std::nullopt);
    if (sv0.isOk() &&
        (sv0.value().position - samplePt).length() <= tol::roundTrip &&
        n.dot(sv0.value().normal) > 1.0 - 1e-3) {
        bool allOuter = true;
        for (TopExp_Explorer exp(face, TopAbs_EDGE); allOuter && exp.More(); exp.Next()) {
            const TopoDS_Edge e = TopoDS::Edge(exp.Current());
            if (BRep_Tool::Degenerated(e)) continue;
            const Vec3 em = edgeMidpoint3D(e);
            const double se = mapper.to2D(em).y;
            const auto sve = evaluateCamStockSurface(cp, {em.x, se}, std::nullopt);
            if (sve.isErr() || (sve.value().position - em).length() > tol::gapClose) {
                allOuter = false;
            }
        }
        if (allOuter) {
            status.isOuter = true;
            return status;
        }
    }

    // Check inner tube wall (offset outward by wallThickness along -n)
    const Vec3 probeOut = samplePt - n * prof.wallThickness;
    const double sIn = mapper.to2D(probeOut).y;
    const auto svIn = evaluateCamStockSurface(cp, {probeOut.x, sIn}, std::nullopt);
    if (svIn.isOk() &&
        (svIn.value().position - probeOut).length() <= tol::gapClose * 2.0 &&
        (-n.dot(svIn.value().normal)) > 1.0 - 1e-2) {
        bool allInner = true;
        for (TopExp_Explorer exp(face, TopAbs_EDGE); allInner && exp.More(); exp.Next()) {
            const TopoDS_Edge e = TopoDS::Edge(exp.Current());
            if (BRep_Tool::Degenerated(e)) continue;
            const Vec3 emOut = edgeMidpoint3D(e) - n * prof.wallThickness;
            const double se = mapper.to2D(emOut).y;
            const auto sve = evaluateCamStockSurface(cp, {emOut.x, se}, std::nullopt);
            if (sve.isErr() || (sve.value().position - emOut).length() > tol::gapClose * 2.0) {
                allInner = false;
            }
        }
        status.isInner = allInner;
    }
    return status;
}

double openFaceChartS(const TubeProfile& tube, const Vec3& v, CamFace face) {
    const double w = tube.width;
    const double h = tube.height;
    const auto cp = camProfileFor(tube);
    if (camIsAngleLike(cp.kind)) {
        return face == CamFace::Left ? (h * 0.5 - v.y) : (h + v.z + w * 0.5);
    }
    if (camIsChannelLike(cp.kind)) {
        return face == CamFace::Left ? (v.y + h * 0.5)
             : face == CamFace::Top  ? (h + v.z + w * 0.5)
                                     : (1.5 * h + w - v.y);
    }
    if (cp.kind == CamProfileKind::FlatSteel) {
        return v.z + w * 0.5;
    }
    if (cp.kind == CamProfileKind::TSteel) {
        return face == CamFace::Top ? (v.z + w * 0.5) : (w + v.y + h * 0.5);
    }
    return face == CamFace::Top    ? (v.z + w * 0.5)
         : face == CamFace::Bottom ? (1.5 * w - v.z)
                                   : (2.0 * w + v.y + (h - 2.0 * tube.wallThickness) * 0.5);
}

bool isPositiveZWebFilletCylinder(const CamProfile& cp, const BRepAdaptor_Surface& surf) {
    if (surf.GetType() != GeomAbs_Cylinder) return false;
    const double rFillet = camOpenWebFilletRadiusMm(cp);
    if (rFillet <= 0.0) return false;
    const gp_Cylinder cyl = surf.Cylinder();
    if (std::abs(cyl.Axis().Direction().X()) < 1.0 - tol::parallel) return false;
    if (std::abs(cyl.Radius() - rFillet) > tol::roundTrip) return false;
    const gp_Pnt loc = cyl.Axis().Location();
    const double v = effectiveWebThicknessMm(cp) * 0.5;
    const double hInner = cp.heightMm * 0.5 - cp.wallMm;
    const double czTarget = v + rFillet;
    if (std::abs(loc.Z() - czTarget) > tol::roundTrip) return false;
    const double cyTop = hInner - rFillet;
    if (std::abs(loc.Y() - cyTop) <= tol::roundTrip) return true;
    if (cp.kind == CamProfileKind::HBeam) {
        const double cyBot = -hInner + rFillet;
        if (std::abs(loc.Y() - cyBot) <= tol::roundTrip) return true;
    }
    return false;
}

std::vector<SourceEdge3D> sampleWebFilletTrimmedEdge(const TopoDS_Edge& edge,
                                                     const CamProfile& cp,
                                                     const TubeProfile& prof,
                                                     double chordError,
                                                     double maxSegment) {
    auto base = sampleEdgeControlled(edge, chordError, maxSegment);
    if (!base) return {};
    const double rFillet = camOpenWebFilletRadiusMm(cp);
    if (rFillet <= 0.0) return {*base};

    const auto [activeLo, activeHi] = camOpenWebActiveInterval(cp);
    bool touchesFillet = false;
    bool needsClip = false;
    for (const auto& pt : base->samples) {
        const double s = openFaceChartS(prof, pt, CamFace::Web);
        if (camOpenWebFilletCurvatureAtS(cp, s) > 0.0) touchesFillet = true;
        if (s < activeLo - tol::coincident * 0.25 || s > activeHi + tol::coincident * 0.25) needsClip = true;
    }
    if (!touchesFillet && !needsClip) return {*base};

    BRepAdaptor_Curve curve(edge);
    const auto evalPt = [&](double u) -> Vec3 {
        const gp_Pnt p = curve.Value(u);
        return {p.X(), p.Y(), p.Z()};
    };
    const auto evalS = [&](double u) -> double {
        return openFaceChartS(prof, evalPt(u), CamFace::Web);
    };
    const auto bisectS = [&](double uA, double uB, double target) -> double {
        double lo = uA, hi = uB;
        double fLo = evalS(lo) - target;
        for (int iter = 0; iter < 52; ++iter) {
            const double mid = 0.5 * (lo + hi);
            const double fMid = evalS(mid) - target;
            if (std::abs(fMid) <= 1e-12) return mid;
            if ((fLo <= 0.0 && fMid <= 0.0) || (fLo >= 0.0 && fMid >= 0.0)) {
                lo = mid;
                fLo = fMid;
            } else {
                hi = mid;
            }
        }
        return 0.5 * (lo + hi);
    };

    // Clip ordered parameter spans against [activeLo, activeHi]
    std::vector<std::pair<double, double>> activeSpans;
    for (std::size_t i = 1; i < base->parameters.size(); ++i) {
        double u0 = base->parameters[i - 1];
        double u1 = base->parameters[i];
        double s0 = openFaceChartS(prof, base->samples[i - 1], CamFace::Web);
        double s1 = openFaceChartS(prof, base->samples[i], CamFace::Web);
        if ((s0 < activeLo && s1 < activeLo) || (s0 > activeHi && s1 > activeHi)) continue;
        if (s0 < activeLo && s1 >= activeLo) { u0 = bisectS(u0, u1, activeLo); s0 = evalS(u0); }
        else if (s0 > activeHi && s1 <= activeHi) { u0 = bisectS(u0, u1, activeHi); s0 = evalS(u0); }
        if (s1 < activeLo && s0 >= activeLo) { u1 = bisectS(u0, u1, activeLo); s1 = evalS(u1); }
        else if (s1 > activeHi && s0 <= activeHi) { u1 = bisectS(u0, u1, activeHi); s1 = evalS(u1); }
        if (std::abs(u1 - u0) <= 1e-12) continue;
        if (!activeSpans.empty() && std::abs(activeSpans.back().second - u0) <= 1e-11) {
            activeSpans.back().second = u1;
        } else {
            activeSpans.emplace_back(u0, u1);
        }
    }
    if (activeSpans.empty()) return {};

    std::vector<SourceEdge3D> piecesOut;
    const double dirSign = (base->parameters.back() >= base->parameters.front()) ? 1.0 : -1.0;

    for (const auto& [uStart, uEnd] : activeSpans) {
        SourceEdge3D out;
        out.approximationBoundMm = chordError;
        out.curveKind = base->curveKind;
        std::function<void(double, const Vec3&, double, double, const Vec3&, double, int)> emitSub =
            [&](double uA, const Vec3& pA, double sA, double uB, const Vec3& pB, double sB, int depth) {
                const double chartSpan = std::hypot(pB.x - pA.x, sB - sA);
                const double dist3D = (pB - pA).length();
                const double uMid = 0.5 * (uA + uB);
                const Vec3 pMid = evalPt(uMid);
                const double sMid = openFaceChartS(prof, pMid, CamFace::Web);
                const double chord3D = (pMid - (pA + pB) * 0.5).length();
                const double maxCurv = std::max({
                    camOpenWebFilletCurvatureAtS(cp, sA),
                    camOpenWebFilletCurvatureAtS(cp, sMid),
                    camOpenWebFilletCurvatureAtS(cp, sB)
                });
                const double ds = sB - sA;
                const double projErr = ds * ds * maxCurv * 0.125;
                const bool overMaxSeg = dist3D > maxSegment && dist3D > tol::coincident * 4.0;
                const bool overCurv = chartSpan > tol::coincident * 4.0 &&
                    (chord3D > chordError * 0.5 || projErr > chordError * 0.5);
                if (depth < 14 && (overMaxSeg || overCurv)) {
                    emitSub(uA, pA, sA, uMid, pMid, sMid, depth + 1);
                    emitSub(uMid, pMid, sMid, uB, pB, sB, depth + 1);
                    return;
                }
                if (out.samples.empty()) {
                    out.samples.push_back(pA);
                    out.parameters.push_back(uA);
                }
                if (dirSign * (uB - out.parameters.back()) > 1e-12) {
                    out.samples.push_back(pB);
                    out.parameters.push_back(uB);
                }
            };

        const Vec3 pA = evalPt(uStart);
        const Vec3 pB = evalPt(uEnd);
        emitSub(uStart, pA, openFaceChartS(prof, pA, CamFace::Web),
                uEnd, pB, openFaceChartS(prof, pB, CamFace::Web), 0);
        if (out.samples.size() < 2) continue;

        // Filter interior micro-steps <= 2 * tol::coincident in chart space
        if (out.samples.size() > 2) {
            std::vector<Vec3> cleanSamples;
            std::vector<double> cleanParams;
            cleanSamples.push_back(out.samples.front());
            cleanParams.push_back(out.parameters.front());
            const double minChart = tol::coincident * 2.0;
            const auto chartDist = [&](const Vec3& a, const Vec3& b) {
                return std::hypot(b.x - a.x, openFaceChartS(prof, b, CamFace::Web) - openFaceChartS(prof, a, CamFace::Web));
            };
            for (std::size_t i = 1; i + 1 < out.samples.size(); ++i) {
                if (chartDist(cleanSamples.back(), out.samples[i]) > minChart &&
                    chartDist(out.samples[i], out.samples.back()) > minChart) {
                    cleanSamples.push_back(out.samples[i]);
                    cleanParams.push_back(out.parameters[i]);
                }
            }
            cleanSamples.push_back(out.samples.back());
            cleanParams.push_back(out.parameters.back());
            out.samples = std::move(cleanSamples);
            out.parameters = std::move(cleanParams);
        }
        const double totalChart = std::hypot(
            out.samples.back().x - out.samples.front().x,
            openFaceChartS(prof, out.samples.back(), CamFace::Web) - openFaceChartS(prof, out.samples.front(), CamFace::Web));
        if (out.samples.size() >= 2 && totalChart > tol::coincident * 1.5) {
            piecesOut.push_back(std::move(out));
        }
    }
    return piecesOut;
}

struct RawBoundaryEdge {
    TopoDS_Edge edge;
    std::string key;
    std::optional<CamFace> face;
    int cutFaceIdx = 0;
    gp_Pnt pStart;
    gp_Pnt pEnd;
};

struct ExtractedLoop {
    std::vector<SourceCurve> curves;
    std::vector<Vec3> points3D;
    std::vector<Vec2> points2D;
    std::vector<Vec3> innerPoints3D;
    bool isClosed = true;
    bool isPerimeterCutoff = false;
    double minX = 0.0;
    double maxX = 0.0;
    double minY = 0.0;
    double minZ = 0.0;
    BBox3D bbox;
};

std::vector<std::deque<RawBoundaryEdge>> chainRawEdges(const std::vector<RawBoundaryEdge>& rawEdges,
                                                       bool allowOpen,
                                                       bool separateFaces) {
    std::vector<std::deque<RawBoundaryEdge>> chains;
    std::vector<bool> used(rawEdges.size(), false);

    for (std::size_t seed = 0; seed < rawEdges.size(); ++seed) {
        if (used[seed]) continue;
        used[seed] = true;

        std::deque<RawBoundaryEdge> chain;
        chain.push_back(rawEdges[seed]);
        gp_Pnt headPt = rawEdges[seed].pStart;
        gp_Pnt tailPt = rawEdges[seed].pEnd;

        bool progress = true;
        while (progress) {
            progress = false;
            if (headPt.Distance(tailPt) <= tol::coincident) {
                break;
            }
            // Try extending tail
            double bestDist = tol::gapClose;
            std::size_t bestIdx = rawEdges.size();
            bool bestReverse = false;
            for (std::size_t i = 0; i < rawEdges.size(); ++i) {
                if (used[i]) continue;
                if (separateFaces && rawEdges[i].face != chain.back().face) continue;
                const double d1 = tailPt.Distance(rawEdges[i].pStart);
                const double d2 = tailPt.Distance(rawEdges[i].pEnd);
                if (d1 < bestDist) {
                    bestDist = d1;
                    bestIdx = i;
                    bestReverse = false;
                }
                if (d2 < bestDist) {
                    bestDist = d2;
                    bestIdx = i;
                    bestReverse = true;
                }
            }
            if (bestIdx < rawEdges.size()) {
                used[bestIdx] = true;
                RawBoundaryEdge item = rawEdges[bestIdx];
                if (bestReverse) {
                    item.edge = TopoDS::Edge(item.edge.Reversed());
                    std::swap(item.pStart, item.pEnd);
                }
                tailPt = item.pEnd;
                chain.push_back(std::move(item));
                progress = true;
                continue;
            }

            // Try extending head (crucial for open multi-face chains on Angle/Channel)
            if (allowOpen) {
                bestDist = tol::gapClose;
                bestIdx = rawEdges.size();
                bestReverse = false;
                for (std::size_t i = 0; i < rawEdges.size(); ++i) {
                    if (used[i]) continue;
                    if (separateFaces && rawEdges[i].face != chain.front().face) continue;
                    const double dEnd = headPt.Distance(rawEdges[i].pEnd);
                    const double dStart = headPt.Distance(rawEdges[i].pStart);
                    if (dEnd < bestDist) {
                        bestDist = dEnd;
                        bestIdx = i;
                        bestReverse = false;
                    }
                    if (dStart < bestDist) {
                        bestDist = dStart;
                        bestIdx = i;
                        bestReverse = true;
                    }
                }
                if (bestIdx < rawEdges.size()) {
                    used[bestIdx] = true;
                    RawBoundaryEdge item = rawEdges[bestIdx];
                    if (bestReverse) {
                        item.edge = TopoDS::Edge(item.edge.Reversed());
                        std::swap(item.pStart, item.pEnd);
                    }
                    headPt = item.pStart;
                    chain.push_front(std::move(item));
                    progress = true;
                }
            }
        }

        const bool closed = headPt.Distance(tailPt) < tol::gapClose;
        if (closed || allowOpen) {
            chains.push_back(std::move(chain));
        }
    }
    return chains;
}

bool loopsMatchGeometrically(const ExtractedLoop& a, const ExtractedLoop& b) {
    if (a.isClosed != b.isClosed) return false;
    const double boxTol = tol::gapClose * 2.5;
    if ((a.bbox.min - b.bbox.min).length() > boxTol ||
        (a.bbox.max - b.bbox.max).length() > boxTol) {
        return false;
    }
    const auto withinHausdorff = [&](const std::vector<Vec3>& src, const std::vector<Vec3>& dst) {
        if (src.empty() || dst.empty()) return false;
        const std::size_t stride = std::max<std::size_t>(1, src.size() / 24);
        for (std::size_t i = 0; i < src.size(); i += stride) {
            double best = 1e100;
            for (const auto& q : dst) {
                best = std::min(best, (src[i] - q).length());
            }
            if (best > boxTol) return false;
        }
        return true;
    };
    return withinHausdorff(a.points3D, b.points3D) && withinHausdorff(b.points3D, a.points3D);
}

bool extractClosedOuterLoops(const TopoDS_Shape& shape,
                             const TubeProfile& prof,
                             double seamAngleDeg,
                             const std::string& keyPrefix,
                             bool computeInnerWall,
                             std::vector<ExtractedLoop>& outLoops,
                             std::string& err) {
    outLoops.clear();
    const CamProfile cp = camProfileFor(prof, seamAngleDeg);
    const auto perimRes = camProfilePerimeter(cp);
    if (perimRes.isErr()) {
        err = perimRes.error().message;
        return false;
    }
    const double perim = perimRes.value();
    const double curvature = camTransverseCurvatureMax(cp);
    const double maxSeg = curvature > 0.0
        ? std::min(tol::maxSegment, std::sqrt(0.5 * tol::chordCut / curvature))
        : tol::maxSegment;
    const double chordTol = tol::chordCut * 0.25;

    OcctSurfaceMapper mapper;
    mapper.setTubeProfile(prof);
    mapper.setSeamAngle(seamAngleDeg);

    TopTools_IndexedMapOfShape faceMap, allEdges;
    TopTools_IndexedDataMapOfShapeListOfShape edgeFaceMap;
    TopExp::MapShapes(shape, TopAbs_FACE, faceMap);
    TopExp::MapShapes(shape, TopAbs_EDGE, allEdges);
    TopExp::MapShapesAndAncestors(shape, TopAbs_EDGE, TopAbs_FACE, edgeFaceMap);

    std::vector<ClosedFaceStatus> faceStatus(static_cast<std::size_t>(faceMap.Extent()) + 1);
    for (int fi = 1; fi <= faceMap.Extent(); ++fi) {
        faceStatus[static_cast<std::size_t>(fi)] =
            classifyClosedFace(TopoDS::Face(faceMap(fi)), prof, cp, mapper);
    }

    std::vector<RawBoundaryEdge> rawEdges;
    for (int ei = 1; ei <= edgeFaceMap.Extent(); ++ei) {
        const TopoDS_Edge edge = TopoDS::Edge(edgeFaceMap.FindKey(ei));
        if (BRep_Tool::Degenerated(edge)) continue;
        const TopTools_ListOfShape& adj = edgeFaceMap.FindFromIndex(ei);
        if (adj.Extent() != 2) continue;

        TopTools_ListIteratorOfListOfShape it(adj);
        const TopoDS_Face f1 = TopoDS::Face(it.Value());
        it.Next();
        const TopoDS_Face f2 = TopoDS::Face(it.Value());
        if (BRep_Tool::IsClosed(edge, f1) || BRep_Tool::IsClosed(edge, f2)) continue;

        const int id1 = faceMap.FindIndex(f1);
        const int id2 = faceMap.FindIndex(f2);
        if (id1 < 1 || id2 < 1) continue;
        const auto& s1 = faceStatus[static_cast<std::size_t>(id1)];
        const auto& s2 = faceStatus[static_cast<std::size_t>(id2)];
        if (s1.isOuter == s2.isOuter) continue;

        const ClosedFaceStatus& outerSt = s1.isOuter ? s1 : s2;
        const int cutFaceId = s1.isOuter ? id2 : id1;
        TopoDS_Vertex vFirst, vLast;
        TopExp::Vertices(edge, vFirst, vLast, Standard_True);
        const int edgeKeyId = allEdges.FindIndex(edge);
        rawEdges.push_back({
            edge,
            keyPrefix + std::to_string(edgeKeyId > 0 ? edgeKeyId : ei),
            outerSt.sharpFace,
            cutFaceId,
            BRep_Tool::Pnt(vFirst),
            BRep_Tool::Pnt(vLast)
        });
    }

    const auto chains = chainRawEdges(rawEdges, false, false);
    for (const auto& chain : chains) {
        ExtractedLoop loop;
        loop.isClosed = true;
        TopTools_IndexedMapOfShape boreWallFaces;

        for (const auto& item : chain) {
            if (item.cutFaceIdx > 0 && !faceStatus[static_cast<std::size_t>(item.cutFaceIdx)].isInner) {
                boreWallFaces.Add(faceMap(item.cutFaceIdx));
            }
            if (chain.size() > 1 && edgeArcLength3D(item.edge) <= tol::coincident * 1.5) {
                if (!loop.curves.empty()) {
                    auto& prevEdge = std::get<SourceEdge3D>(loop.curves.back().geometry);
                    const Vec3 endPt{item.pEnd.X(), item.pEnd.Y(), item.pEnd.Z()};
                    if (loop.curves.back().face == item.face) {
                        prevEdge.samples.back() = endPt;
                    } else if ((endPt - prevEdge.samples.back()).length() <= tol::roundTrip * 1.6) {
                        prevEdge.samples.back() = (prevEdge.samples.back() + endPt) * 0.5;
                    }
                }
                continue;
            }
            auto sampled = sampleEdgeControlled(item.edge, chordTol, maxSeg);
            if (!sampled) {
                err = "Failed to sample outer surface cut edge";
                return false;
            }
            if (!loop.curves.empty()) {
                auto& prevEdge = std::get<SourceEdge3D>(loop.curves.back().geometry);
                if ((sampled->samples.front() - prevEdge.samples.back()).length() <= tol::gapClose) {
                    sampled->samples.front() = prevEdge.samples.back();
                }
            }
            loop.curves.push_back({item.key, "", std::move(*sampled), item.face});
        }
        if (loop.curves.empty()) continue;

        // Close loop exact endpoint
        {
            auto& firstEdge = std::get<SourceEdge3D>(loop.curves.front().geometry);
            auto& lastEdge = std::get<SourceEdge3D>(loop.curves.back().geometry);
            const double closeDist = (lastEdge.samples.back() - firstEdge.samples.front()).length();
            if (closeDist <= tol::gapClose) {
                if (loop.curves.front().face != loop.curves.back().face &&
                    closeDist > 0.0 && closeDist <= tol::roundTrip * 1.6) {
                    const Vec3 mid = (lastEdge.samples.back() + firstEdge.samples.front()) * 0.5;
                    lastEdge.samples.back() = mid;
                    firstEdge.samples.front() = mid;
                } else {
                    lastEdge.samples.back() = firstEdge.samples.front();
                }
            }
        }

        // Populate 3D & unwrapped 2D boundary points + bbox + circumferential winding
        bool firstPt = true;
        double unwrappedS = 0.0;
        double startS = 0.0;
        for (const auto& c : loop.curves) {
            const auto& e = std::get<SourceEdge3D>(c.geometry);
            for (const auto& v : e.samples) {
                if (!loop.points3D.empty() && (v - loop.points3D.back()).length() <= tol::coincident * 0.5) {
                    continue;
                }
                const double rawS = mapper.to2D(v).y;
                if (firstPt) {
                    unwrappedS = rawS;
                    startS = rawS;
                    loop.bbox.min = v;
                    loop.bbox.max = v;
                    firstPt = false;
                } else {
                    unwrappedS += std::remainder(rawS - unwrappedS, perim);
                    loop.bbox.min.x = std::min(loop.bbox.min.x, v.x);
                    loop.bbox.min.y = std::min(loop.bbox.min.y, v.y);
                    loop.bbox.min.z = std::min(loop.bbox.min.z, v.z);
                    loop.bbox.max.x = std::max(loop.bbox.max.x, v.x);
                    loop.bbox.max.y = std::max(loop.bbox.max.y, v.y);
                    loop.bbox.max.z = std::max(loop.bbox.max.z, v.z);
                }
                loop.points3D.push_back(v);
                loop.points2D.push_back({v.x, unwrappedS});
            }
        }
        // Compute final closing step to start point for exact winding number
        if (!loop.points3D.empty()) {
            const double rawFirst = mapper.to2D(loop.points3D.front()).y;
            const double endUnwrapped = unwrappedS + std::remainder(rawFirst - unwrappedS, perim);
            const double turns = std::abs(endUnwrapped - startS) / perim;
            loop.isPerimeterCutoff = (turns > 0.5);
        }
        loop.minX = loop.bbox.min.x;
        loop.maxX = loop.bbox.max.x;
        loop.minY = loop.bbox.min.y;
        loop.minZ = loop.bbox.min.z;

        // Extract paired inner-wall bore loop for interior through-holes when unique
        if (computeInnerWall && !loop.isPerimeterCutoff && boreWallFaces.Extent() > 0) {
            TopTools_IndexedMapOfShape innerEdgesMap;
            for (int wi = 1; wi <= boreWallFaces.Extent(); ++wi) {
                for (TopExp_Explorer exp(boreWallFaces(wi), TopAbs_EDGE); exp.More(); exp.Next()) {
                    const TopoDS_Edge e = TopoDS::Edge(exp.Current());
                    if (BRep_Tool::Degenerated(e) || !edgeFaceMap.Contains(e)) continue;
                    for (TopTools_ListIteratorOfListOfShape fit(edgeFaceMap.FindFromKey(e)); fit.More(); fit.Next()) {
                        const int fid = faceMap.FindIndex(fit.Value());
                        if (fid > 0 && faceStatus[static_cast<std::size_t>(fid)].isInner) {
                            innerEdgesMap.Add(e);
                        }
                    }
                }
            }
            std::vector<RawBoundaryEdge> innerRaw;
            for (int ie = 1; ie <= innerEdgesMap.Extent(); ++ie) {
                const TopoDS_Edge e = TopoDS::Edge(innerEdgesMap(ie));
                TopoDS_Vertex vf, vl;
                TopExp::Vertices(e, vf, vl, Standard_True);
                innerRaw.push_back({e, "", std::nullopt, 0, BRep_Tool::Pnt(vf), BRep_Tool::Pnt(vl)});
            }
            const auto innerChains = chainRawEdges(innerRaw, false, false);
            if (innerChains.size() == 1) {
                for (const auto& ie : innerChains.front()) {
                    auto sampled = sampleEdgeControlled(ie.edge, chordTol, maxSeg);
                    if (!sampled) continue;
                    for (const auto& pt : sampled->samples) {
                        if (loop.innerPoints3D.empty() ||
                            (pt - loop.innerPoints3D.back()).length() > tol::coincident * 0.5) {
                            loop.innerPoints3D.push_back(pt);
                        }
                    }
                }
            }
        }

        if (loop.points3D.size() >= 3) {
            outLoops.push_back(std::move(loop));
        }
    }
    return true;
}

bool extractOpenOuterChains(const TopoDS_Shape& shape,
                            const TubeProfile& prof,
                            const std::string& keyPrefix,
                            std::vector<ExtractedLoop>& outChains,
                            std::string& err) {
    outChains.clear();
    const CamProfile cp = camProfileFor(prof, 0.0);
    if (camProfilePerimeter(cp).isErr()) {
        err = "Invalid open profile parameters";
        return false;
    }
    const double chordTol = tol::chordCut * 0.25;
    const double maxSeg = tol::maxSegment;

    TopTools_IndexedMapOfShape faceMap, allEdges;
    TopTools_IndexedDataMapOfShapeListOfShape edgeFaceMap;
    TopExp::MapShapes(shape, TopAbs_FACE, faceMap);
    TopExp::MapShapes(shape, TopAbs_EDGE, allEdges);
    TopExp::MapShapesAndAncestors(shape, TopAbs_EDGE, TopAbs_FACE, edgeFaceMap);

    std::vector<std::optional<CamFace>> moldFaces(static_cast<std::size_t>(faceMap.Extent()) + 1);
    std::vector<bool> isFilletCylinderFace(static_cast<std::size_t>(faceMap.Extent()) + 1, false);
    for (int fi = 1; fi <= faceMap.Extent(); ++fi) {
        const TopoDS_Face face = TopoDS::Face(faceMap(fi));
        BRepAdaptor_Surface surf(face);
        if (surf.GetType() == GeomAbs_Cylinder) {
            if (isPositiveZWebFilletCylinder(cp, surf)) {
                moldFaces[static_cast<std::size_t>(fi)] = CamFace::Web;
                isFilletCylinderFace[static_cast<std::size_t>(fi)] = true;
            }
            continue;
        }
        if (surf.GetType() != GeomAbs_Plane) continue;
        const gp_Pln plane = surf.Plane();
        gp_Vec n(plane.Axis().Direction().XYZ());
        if (face.Orientation() == TopAbs_REVERSED) n.Reverse();
        if (std::abs(n.X()) > tol::parallel) continue;

        for (auto f : {CamFace::Left, CamFace::Top, CamFace::Right, CamFace::Bottom, CamFace::Web}) {
            const auto interval = camOpenFaceInterval(cp, f);
            if (!interval) continue;
            const auto sample = evaluateCamSurface(cp, {0.0, 0.5 * (interval->first + interval->second)}, f);
            if (sample.isErr()) continue;
            const auto& sv = sample.value();
            if (plane.Distance(gp_Pnt(sv.position.x, sv.position.y, sv.position.z)) < tol::roundTrip &&
                (n.Y() * sv.normal.y + n.Z() * sv.normal.z) > 1.0 - tol::parallel) {
                moldFaces[static_cast<std::size_t>(fi)] = f;
                break;
            }
        }
    }

    std::vector<RawBoundaryEdge> rawEdges;
    for (int ei = 1; ei <= edgeFaceMap.Extent(); ++ei) {
        const TopoDS_Edge edge = TopoDS::Edge(edgeFaceMap.FindKey(ei));
        if (BRep_Tool::Degenerated(edge)) continue;
        const TopTools_ListOfShape& adj = edgeFaceMap.FindFromIndex(ei);

        std::vector<CamFace> adjMoldFaces;
        bool onFilletCyl = false;
        for (TopTools_ListIteratorOfListOfShape it(adj); it.More(); it.Next()) {
            const int fid = faceMap.FindIndex(it.Value());
            if (fid > 0 && moldFaces[static_cast<std::size_t>(fid)].has_value()) {
                adjMoldFaces.push_back(*moldFaces[static_cast<std::size_t>(fid)]);
                if (isFilletCylinderFace[static_cast<std::size_t>(fid)]) onFilletCyl = true;
            }
        }
        // Must belong to exactly 1 mold face (edges shared between 2 mold faces are uncut outer corners)
        if (adjMoldFaces.size() != 1) continue;
        const CamFace mold = adjMoldFaces.front();

        auto sampledCheck = sampleEdgeControlled(edge, chordTol, maxSeg);
        if (!sampledCheck) continue;

        auto interval = camOpenFaceInterval(cp, mold).value();
        bool allOnFirst = true;
        bool allOnSecond = true;
        for (const auto& v : sampledCheck->samples) {
            const double s = openFaceChartS(prof, v, mold);
            if (std::abs(s - interval.first) > tol::gapClose) allOnFirst = false;
            if (std::abs(s - interval.second) > tol::gapClose) allOnSecond = false;
        }
        // Longitudinal stock flange tips / web-to-flange inner tangent lines are not cut edges
        if (allOnFirst || allOnSecond) continue;

        TopoDS_Vertex vFirst, vLast;
        TopExp::Vertices(edge, vFirst, vLast, Standard_True);
        const int edgeKeyId = allEdges.FindIndex(edge);
        rawEdges.push_back({
            edge,
            keyPrefix + std::to_string(edgeKeyId > 0 ? edgeKeyId : ei),
            mold,
            onFilletCyl ? 1 : 0,
            BRep_Tool::Pnt(vFirst),
            BRep_Tool::Pnt(vLast)
        });
    }

    const bool separateFaces = camIsDisjointOpenProfile(cp.kind);
    auto chains = chainRawEdges(rawEdges, true, separateFaces);

    for (auto& chain : chains) {
        const gp_Pnt headPt = chain.front().pStart;
        const gp_Pnt tailPt = chain.back().pEnd;
        const bool isClosed = headPt.Distance(tailPt) < tol::gapClose;

        // Skip flange-hole breakthroughs (both closed loops and open arcs crossing the inner
        // flange tangent) that lie purely on a root fillet cylinder face without touching the
        // flat web; they are already cut from the flange face and must not spawn fake Web cuts.
        if (std::all_of(chain.begin(), chain.end(), [](const RawBoundaryEdge& e) { return e.cutFaceIdx == 1; })) {
            continue;
        }

        // Orient open chains in increasing chart coordinate s
        if (!isClosed) {
            const double sHead = openFaceChartS(prof, {headPt.X(), headPt.Y(), headPt.Z()}, *chain.front().face);
            const double sTail = openFaceChartS(prof, {tailPt.X(), tailPt.Y(), tailPt.Z()}, *chain.back().face);
            if (sHead > sTail) {
                std::reverse(chain.begin(), chain.end());
                for (auto& item : chain) {
                    item.edge = TopoDS::Edge(item.edge.Reversed());
                    std::swap(item.pStart, item.pEnd);
                }
            }
        }

        ExtractedLoop out;
        out.isClosed = isClosed;
        for (const auto& item : chain) {
            if (chain.size() > 1 && edgeArcLength3D(item.edge) <= tol::coincident * 1.5) {
                if (!out.curves.empty()) {
                    auto& prevEdge = std::get<SourceEdge3D>(out.curves.back().geometry);
                    const Vec3 endPt{item.pEnd.X(), item.pEnd.Y(), item.pEnd.Z()};
                    if (out.curves.back().face == item.face) {
                        prevEdge.samples.back() = endPt;
                    } else if ((endPt - prevEdge.samples.back()).length() <= tol::roundTrip * 1.6) {
                        prevEdge.samples.back() = (prevEdge.samples.back() + endPt) * 0.5;
                    }
                }
                continue;
            }
            std::vector<SourceEdge3D> sampledPieces;
            if (item.face == CamFace::Web && camOpenWebFilletRadiusMm(cp) > 0.0) {
                sampledPieces = sampleWebFilletTrimmedEdge(item.edge, cp, prof, chordTol, maxSeg);
                if (sampledPieces.empty()) {
                    continue; // Clipped cleanly outside active fillet clearance zone
                }
            } else {
                auto sampled = sampleEdgeControlled(item.edge, chordTol, maxSeg);
                if (!sampled) {
                    err = "Failed to sample open profile cut edge";
                    return false;
                }
                sampledPieces.push_back(std::move(*sampled));
            }
            for (std::size_t subIdx = 0; subIdx < sampledPieces.size(); ++subIdx) {
                auto& piece = sampledPieces[subIdx];
                if (!out.curves.empty()) {
                    auto& prevEdge = std::get<SourceEdge3D>(out.curves.back().geometry);
                    if ((piece.samples.front() - prevEdge.samples.back()).length() <= tol::gapClose) {
                        piece.samples.front() = prevEdge.samples.back();
                    }
                }
                const std::string key = sampledPieces.size() == 1 ? item.key : (item.key + ":s" + std::to_string(subIdx));
                out.curves.push_back({key, "", std::move(piece), item.face});
            }
        }
        if (out.curves.empty()) continue;

        if (isClosed) {
            if (out.curves.front().face == CamFace::Web && camOpenWebFilletRadiusMm(cp) > 0.0) {
                for (std::size_t ci = 1; ci < out.curves.size(); ++ci) {
                    const auto& prevE = std::get<SourceEdge3D>(out.curves[ci - 1].geometry);
                    const auto& currE = std::get<SourceEdge3D>(out.curves[ci].geometry);
                    if ((currE.samples.front() - prevE.samples.back()).length() > tol::gapClose) {
                        err = "Web cutout encroaches on flange root clearance zone";
                        return false;
                    }
                }
            }
            auto& firstEdge = std::get<SourceEdge3D>(out.curves.front().geometry);
            auto& lastEdge = std::get<SourceEdge3D>(out.curves.back().geometry);
            const double closeDist = (lastEdge.samples.back() - firstEdge.samples.front()).length();
            if (closeDist <= tol::gapClose) {
                if (out.curves.front().face != out.curves.back().face &&
                    closeDist > 0.0 && closeDist <= tol::roundTrip * 1.6) {
                    const Vec3 mid = (lastEdge.samples.back() + firstEdge.samples.front()) * 0.5;
                    lastEdge.samples.back() = mid;
                    firstEdge.samples.front() = mid;
                } else {
                    lastEdge.samples.back() = firstEdge.samples.front();
                }
            } else if (out.curves.front().face == CamFace::Web && camOpenWebFilletRadiusMm(cp) > 0.0) {
                err = "Web cutout encroaches on flange root clearance zone";
                return false;
            }
        }

        bool firstPt = true;
        for (const auto& c : out.curves) {
            const auto& e = std::get<SourceEdge3D>(c.geometry);
            for (const auto& v : e.samples) {
                if (!out.points3D.empty() && (v - out.points3D.back()).length() <= tol::coincident * 0.5) {
                    continue;
                }
                const double s = openFaceChartS(prof, v, *c.face);
                if (firstPt) {
                    out.bbox.min = v;
                    out.bbox.max = v;
                    firstPt = false;
                } else {
                    out.bbox.min.x = std::min(out.bbox.min.x, v.x);
                    out.bbox.min.y = std::min(out.bbox.min.y, v.y);
                    out.bbox.min.z = std::min(out.bbox.min.z, v.z);
                    out.bbox.max.x = std::max(out.bbox.max.x, v.x);
                    out.bbox.max.y = std::max(out.bbox.max.y, v.y);
                    out.bbox.max.z = std::max(out.bbox.max.z, v.z);
                }
                out.points3D.push_back(v);
                out.points2D.push_back({v.x, s});
            }
        }
        out.minX = out.bbox.min.x;
        out.maxX = out.bbox.max.x;
        out.minY = out.bbox.min.y;
        out.minZ = out.bbox.min.z;
        out.isPerimeterCutoff = !isClosed;
        if (out.points3D.size() >= (isClosed ? 3u : 2u)) {
            outChains.push_back(std::move(out));
        }
    }
    return true;
}

CutFeature loopToFeature(ExtractedLoop&& loop,
                         int id,
                         FeatureType type,
                         bool isThrough,
                         double axialPosition) {
    CutFeature f;
    f.id = id;
    f.type = type;
    f.origin = FeatureOrigin::Drawn;
    f.isThrough = isThrough;
    f.isClosed = loop.isClosed;
    f.axialPosition = axialPosition;
    f.boundary3D.points = std::move(loop.points3D);
    f.boundary3D.isClosed = loop.isClosed;
    f.boundary2D.points = std::move(loop.points2D);
    f.boundary2D.isClosed = loop.isClosed;
    f.innerWallBoundary3D = std::move(loop.innerPoints3D);
    f.sourceCurves.curves = std::move(loop.curves);
    return f;
}

void assignSmartDrawNestedHoleParents(std::vector<CutFeature>& features, const TubeProfile& profile) {
    const double perim = std::max(1.0, profile.perimeter());
    const bool periodic = !profile.isOpenProfile();
    const auto polyAreaAbs = [](const std::vector<Vec2>& pts) {
        if (pts.size() < 3) return 0.0;
        double a = 0.0;
        for (std::size_t i = 0; i < pts.size(); ++i) {
            const auto& p = pts[i];
            const auto& q = pts[(i + 1) % pts.size()];
            a += p.x * q.y - p.y * q.x;
        }
        return 0.5 * std::abs(a);
    };
    const auto pointInPoly = [](Vec2 pt, const std::vector<Vec2>& poly) {
        bool inside = false;
        for (std::size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) {
            const auto& pi = poly[i];
            const auto& pj = poly[j];
            if (((pi.y > pt.y) != (pj.y > pt.y)) &&
                (pt.x < (pj.x - pi.x) * (pt.y - pi.y) / (pj.y - pi.y) + pi.x)) {
                inside = !inside;
            }
        }
        return inside;
    };
    std::vector<std::size_t> holeIdx;
    for (std::size_t i = 0; i < features.size(); ++i) {
        const auto& f = features[i];
        if (!f.isEndCut() && f.type != FeatureType::Mark && f.type != FeatureType::Engrave &&
            f.isClosed && f.boundary2D.points.size() >= 3) {
            holeIdx.push_back(i);
        }
    }
    if (holeIdx.size() < 2) return;
    const std::size_t nh = holeIdx.size();
    std::vector<double> areas(nh, 0.0);
    for (std::size_t k = 0; k < nh; ++k) {
        areas[k] = polyAreaAbs(features[holeIdx[k]].boundary2D.points);
    }
    const auto polyMidY = [](const std::vector<Vec2>& poly) {
        if (poly.empty()) return 0.0;
        double minY = poly.front().y, maxY = poly.front().y;
        for (const auto& pt : poly) {
            minY = std::min(minY, pt.y);
            maxY = std::max(maxY, pt.y);
        }
        return 0.5 * (minY + maxY);
    };
    for (std::size_t k = 0; k < nh; ++k) {
        double bestArea = 1e30;
        int bestParentId = -1;
        const auto& childPts = features[holeIdx[k]].boundary2D.points;
        const double childMidY = polyMidY(childPts);
        for (std::size_t m = 0; m < nh; ++m) {
            if (m == k || areas[m] <= areas[k] + tol::coincident) continue;
            const auto& outerPts = features[holeIdx[m]].boundary2D.points;
            const double baseShift = (periodic && perim > 1e-6 && !childPts.empty() && !outerPts.empty())
                ? std::round((polyMidY(outerPts) - childMidY) / perim) * perim
                : 0.0;
            const std::array<double, 3> candShifts = (periodic && perim > 1e-6)
                ? std::array<double, 3>{baseShift, baseShift - perim, baseShift + perim}
                : std::array<double, 3>{0.0, 0.0, 0.0};
            const std::size_t nShifts = (periodic && perim > 1e-6) ? 3u : 1u;
            bool allIn = false;
            for (std::size_t si = 0; si < nShifts && !allIn; ++si) {
                const double ds = candShifts[si];
                allIn = std::all_of(childPts.begin(), childPts.end(), [&](Vec2 pt) {
                    return pointInPoly({pt.x, pt.y + ds}, outerPts);
                });
            }
            if (allIn && areas[m] < bestArea) {
                bestArea = areas[m];
                bestParentId = features[holeIdx[m]].id;
            }
        }
        features[holeIdx[k]].parentId = bestParentId;
    }
}

} // namespace

TopoDS_Shape OcctPartBuilder::buildHollowTube(const PartDrawSpec& spec,
                                              std::string& err) {
    TopoDS_Shape result;
    try {
        const auto& profile = spec.profile;
        const auto p = spec.camProfile();
        const double span = axialEnvelopeMaxMm(p);
        const double margin = std::max({1.0, profile.width, profile.height, 2.0 * profile.outerRadius});
        const auto section = occtSectionFace(profile, -margin);
        result = BRepPrimAPI_MakePrism(section, gp_Vec(span + 2.0 * margin, 0.0, 0.0)).Shape();
        const auto centerEnds = camEndBounds(p, 0.0, 0.0);
        for (int end = 0; end < 2; ++end) {
            const double y = std::tan((end ? p.endMiterDeg : p.beginMiterDeg) * M_PI / 180.0);
            const double z = std::tan((end ? p.endBevelDeg : p.beginBevelDeg) * M_PI / 180.0);
            const double x = end ? centerEnds.second : centerEnds.first;
            const auto face = BRepBuilderAPI_MakeFace(gp_Pln(gp_Pnt(x, 0.0, 0.0), gp_Dir(1.0, -y, -z))).Face();
            const auto scrap = BRepPrimAPI_MakeHalfSpace(face, gp_Pnt(x + (end ? margin : -margin), 0.0, 0.0)).Solid();
            BRepAlgoAPI_Cut cut(result, scrap);
            if (!cut.IsDone()) {
                err = "End-plane half-space trim failed";
                return {};
            }
            cut.SimplifyResult();
            result = cut.Shape();
        }
        Bnd_Box box;
        box.SetGap(0.0);
        BRepBndLib::AddOptimal(result, box, false, false);
        double xmin = 0.0, ymin = 0.0, zmin = 0.0, xmax = 0.0, ymax = 0.0, zmax = 0.0;
        box.Get(xmin, ymin, zmin, xmax, ymax, zmax);
        gp_Trsf shift;
        shift.SetTranslation(gp_Vec(-xmin, 0.0, 0.0));
        result = BRepBuilderAPI_Transform(result, shift, true).Shape();
    } catch (const std::exception& e) {
        err = std::string("buildHollowTube exception: ") + e.what();
        return TopoDS_Shape();
    } catch (...) {
        err = "buildHollowTube unknown exception";
        return TopoDS_Shape();
    }

    if (result.IsNull() || !BRepCheck_Analyzer(result).IsValid()) {
        err = "hollow tube shape invalid";
        return TopoDS_Shape();
    }
    return result;
}

TopoDS_Shape OcctPartBuilder::cutHole(const TopoDS_Shape& tube, const HoleSpec& hole,
                                      const TubeProfile& profile, std::string& err) {
    try {
        if (profile.isOpenProfile()) {
            const auto p = camProfileFor(profile);
            const double angle = hole.a * M_PI / 180.0;
            const Vec3 ray{0.0, std::cos(angle), std::sin(angle)};
            std::optional<SurfaceValue> host;
            double wall = profile.wallThickness;
            double farthest = 0.0;
            for (auto face : {CamFace::Left, CamFace::Right, CamFace::Top, CamFace::Bottom, CamFace::Web}) {
                const auto domain = camOpenFaceInterval(p, face);
                if (!domain) continue;
                const auto sample = evaluateCamStockSurface(p, {hole.x, (domain->first + domain->second) / 2.0}, face);
                if (sample.isErr()) continue;
                const auto normal = sample.value().normal;
                const double denominator = ray.dot(normal);
                if (denominator <= tol::parallel) continue;
                const double distance = sample.value().position.dot(normal) / denominator;
                if (distance <= farthest) continue;
                const Vec3 point{hole.x, distance * ray.y, distance * ray.z};
                const double s = openFaceChartS(profile, point, face);
                if (s < domain->first || s > domain->second) continue;
                const auto projected = evaluateCamStockSurface(p, {hole.x, s}, face);
                if (projected.isErr()) continue;
                host = projected.value();
                farthest = distance;
                wall = face == CamFace::Web ? effectiveWebThicknessMm(p) : profile.wallThickness;
            }
            if (!host) {
                err = "Open steel holes require a cuttable flat face normal";
                return {};
            }
            const double margin = std::max(1.0, wall * 0.1);
            const double length = wall + 2.0 * margin;
            TopoDS_Shape cutter;
            const gp_Ax2 axis(gp_Pnt(0.0, margin, 0.0), gp_Dir(0.0, -1.0, 0.0));
            if (hole.kind == HoleSpec::Round)
                cutter = BRepPrimAPI_MakeCylinder(axis, hole.diameter / 2.0, length).Shape();
            else
                cutter = BRepPrimAPI_MakeBox(
                             gp_Pnt(-hole.width / 2.0, margin - length, -hole.height / 2.0),
                             gp_Pnt(hole.width / 2.0, margin, hole.height / 2.0))
                             .Shape();
            const double faceAngle = std::atan2(host->normal.z, host->normal.y);
            gp_Trsf rotate, move;
            rotate.SetRotation(gp_Ax1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0)), faceAngle);
            move.SetTranslation(gp_Vec(hole.x, host->position.y, host->position.z));
            cutter = BRepBuilderAPI_Transform(cutter, move.Multiplied(rotate), true).Shape();
            BRepAlgoAPI_Cut cut(tube, cutter);
            if (!cut.IsDone()) {
                err = "Open steel face hole cut failed";
                return {};
            }
            auto result = cut.Shape();
            if (result.IsNull() || !BRepCheck_Analyzer(result).IsValid()) {
                err = "Invalid open steel face hole";
                return {};
            }
            return result;
        }

        double reach = 0.0;
        if (profile.isRound()) {
            reach = profile.outerRadius;
        } else {
            const double hw = profile.width * 0.5;
            const double hh = profile.height * 0.5;
            reach = std::sqrt(hw * hw + hh * hh);
        }
        const double cutLen = reach + profile.wallThickness + reach;

        TopoDS_Shape cutter;
        gp_Ax2 cutAxis(gp_Pnt(0.0, reach + profile.wallThickness, 0.0), gp_Dir(0.0, -1.0, 0.0));
        if (hole.kind == HoleSpec::Round) {
            cutter = BRepPrimAPI_MakeCylinder(cutAxis, hole.diameter * 0.5, cutLen).Shape();
        } else {
            const double hwid = hole.width * 0.5;
            const double hhei = hole.height * 0.5;
            cutter = BRepPrimAPI_MakeBox(
                         gp_Pnt(-hwid, reach + profile.wallThickness - cutLen, -hhei),
                         gp_Pnt(hwid, reach + profile.wallThickness, hhei))
                         .Shape();
        }

        gp_Trsf rot;
        rot.SetRotation(gp_Ax1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0)), hole.a * M_PI / 180.0);
        gp_Trsf mov;
        mov.SetTranslation(gp_Vec(hole.x, 0.0, 0.0));
        gp_Trsf place = mov.Multiplied(rot);
        cutter = BRepBuilderAPI_Transform(cutter, place, true).Shape();

        BRepAlgoAPI_Cut cut(tube, cutter);
        if (!cut.IsDone()) {
            err = "hole cut failed";
            return TopoDS_Shape();
        }
        TopoDS_Shape result = cut.Shape();
        if (result.IsNull() || !BRepCheck_Analyzer(result).IsValid()) {
            err = "shape invalid after hole cut";
            return TopoDS_Shape();
        }
        return result;
    } catch (const std::exception& e) {
        err = std::string("cutHole exception: ") + e.what();
        return TopoDS_Shape();
    } catch (...) {
        err = "cutHole unknown exception";
        return TopoDS_Shape();
    }
}

TopoDS_Shape OcctPartBuilder::buildSmartFeatureCutter(const SmartDrawFeature& feature,
                                                      const TubeProfile& baseProfile,
                                                      std::string& err,
                                                      int nestedFilterMode) {
    err.clear();
    if (!validateSmartDrawFeature(feature, baseProfile, &err)) {
        return TopoDS_Shape();
    }
    try {
        if (const auto* b = std::get_if<SmartBranchHole>(&feature.data)) {
            const auto bounds = sectionRotatedBounds(baseProfile, b->rxDeg);
            double maxHoleDim = std::max({b->diameterMm, b->widthMm, b->heightMm, 2.0});
            if (b->shape == BranchShapeKind::NestedHole) {
                for (const auto& item : b->nestedHoles) {
                    maxHoleDim = std::max({maxHoleDim, item.diameterMm, item.widthMm, item.heightMm,
                                           2.0 * std::hypot(item.centerXMm, item.centerYMm)});
                }
            }
            const double cosTilt = std::max(
                0.25,
                b->extrudeFromCenter
                    ? std::abs(std::cos(b->rzDeg * M_PI / 180.0))
                    : (std::cos(b->ryDeg * M_PI / 180.0) * std::cos(b->rzDeg * M_PI / 180.0)));
            double yStart = 0.0;
            double dy = 0.0;
            if (b->throughAll) {
                const double baseReach = baseProfile.isRound()
                    ? baseProfile.outerRadius
                    : (std::max(baseProfile.width, baseProfile.height) * 0.55);
                const double reach = (baseReach * 1.25 + 6.0) / cosTilt +
                                     std::hypot(b->yMm, b->zMm) +
                                     std::abs( std::sin(b->rzDeg * M_PI / 180.0) ) * maxHoleDim * 0.6;
                yStart = reach;
                dy = -2.0 * reach;
            } else if (b->extrudeFromCenter) {
                yStart = 0.0;
                dy = !b->reverseDirection ? b->extrusionLengthMm : -b->extrusionLengthMm;
            } else {
                const double dOuter = std::max(1.0, std::abs(bounds.yMax)) / cosTilt;
                const double margin = std::max(5.0, std::min(16.0, maxHoleDim));
                if (!b->reverseDirection) {
                    yStart = dOuter + margin;
                    dy = -(margin + b->extrusionLengthMm);
                } else {
                    yStart = 0.0;
                    dy = dOuter + b->extrusionLengthMm;
                }
            }

            TopoDS_Shape unitPrism;
            if (b->shape == BranchShapeKind::NestedHole) {
                const auto makeItemPrism = [&](const SmartNestedHoleItem& item) -> TopoDS_Shape {
                    const TopoDS_Wire w = buildNestedHoleItemWire(item, yStart);
                    BRepBuilderAPI_MakeFace fm(
                        gp_Pln(gp_Pnt(0.0, yStart, 0.0), gp_Dir(0.0, dy < 0.0 ? -1.0 : 1.0, 0.0)),
                        dy < 0.0 ? w : TopoDS::Wire(w.Reversed()));
                    if (!fm.IsDone()) return TopoDS_Shape();
                    return BRepPrimAPI_MakePrism(fm.Face(), gp_Vec(0.0, dy, 0.0)).Shape();
                };

                TopoDS_Compound nestedCompound;
                BRep_Builder nBuilder;
                nBuilder.MakeCompound(nestedCompound);
                int added = 0;

                if (nestedFilterMode == 2) {
                    for (const auto& item : b->nestedHoles) {
                        const bool effectiveMark = b->isMark || item.isMark;
                        if (!effectiveMark) continue;
                        TopoDS_Shape pr = makeItemPrism(item);
                        if (pr.IsNull()) {
                            err = "Failed to construct nested hole mark prism";
                            return TopoDS_Shape();
                        }
                        nBuilder.Add(nestedCompound, pr);
                        ++added;
                    }
                } else {
                    const int nItems = static_cast<int>(b->nestedHoles.size());
                    std::vector<bool> included(static_cast<std::size_t>(nItems), false);
                    for (int i = 0; i < nItems; ++i) {
                        const bool effectiveMark = b->isMark || b->nestedHoles[static_cast<std::size_t>(i)].isMark;
                        if (nestedFilterMode == 1 && effectiveMark) continue;
                        if (nestedFilterMode == 0 && !b->isMark && b->nestedHoles[static_cast<std::size_t>(i)].isMark) continue;
                        included[static_cast<std::size_t>(i)] = true;
                    }
                    std::vector<int> resolvedParent(static_cast<std::size_t>(nItems), -1);
                    std::vector<std::vector<int>> childrenOf(static_cast<std::size_t>(nItems));
                    std::vector<int> roots;
                    for (int i = 0; i < nItems; ++i) {
                        if (!included[static_cast<std::size_t>(i)]) continue;
                        int bestParent = -1;
                        double bestArea = 1e30;
                        for (int j = 0; j < nItems; ++j) {
                            if (j == i || !included[static_cast<std::size_t>(j)]) continue;
                            if (nestedHoleContainsOther2D(b->nestedHoles[static_cast<std::size_t>(j)],
                                                          b->nestedHoles[static_cast<std::size_t>(i)])) {
                                const double areaJ = nestedHoleArea2D(b->nestedHoles[static_cast<std::size_t>(j)]);
                                if (areaJ < bestArea) {
                                    bestArea = areaJ;
                                    bestParent = j;
                                }
                            }
                        }
                        if (bestParent >= 0) {
                            resolvedParent[static_cast<std::size_t>(i)] = bestParent;
                            childrenOf[static_cast<std::size_t>(bestParent)].push_back(i);
                        } else {
                            roots.push_back(i);
                        }
                    }

                    std::function<TopoDS_Shape(int)> buildNodeCutter = [&](int idx) -> TopoDS_Shape {
                        TopoDS_Shape cur = makeItemPrism(b->nestedHoles[static_cast<std::size_t>(idx)]);
                        if (cur.IsNull()) return TopoDS_Shape();
                        for (int ch : childrenOf[static_cast<std::size_t>(idx)]) {
                            TopoDS_Shape childShape = buildNodeCutter(ch);
                            if (childShape.IsNull()) continue;
                            BRepAlgoAPI_Cut sub(cur, childShape);
                            if (sub.IsDone()) {
                                sub.SimplifyResult();
                                if (!sub.Shape().IsNull()) cur = sub.Shape();
                            }
                        }
                        return cur;
                    };

                    for (int rIdx : roots) {
                        TopoDS_Shape rootShape = buildNodeCutter(rIdx);
                        if (rootShape.IsNull()) {
                            err = "Failed to construct nested hole cutter face";
                            return TopoDS_Shape();
                        }
                        nBuilder.Add(nestedCompound, rootShape);
                        ++added;
                    }
                }
                if (added == 0) return TopoDS_Shape();
                unitPrism = nestedCompound;
            } else {
                const TopoDS_Wire wire = buildBranchWire(*b, yStart);
                BRepBuilderAPI_MakeFace faceMaker(
                    gp_Pln(gp_Pnt(0.0, yStart, 0.0), gp_Dir(0.0, dy < 0.0 ? -1.0 : 1.0, 0.0)),
                    dy < 0.0 ? wire : TopoDS::Wire(wire.Reversed()));
                if (!faceMaker.IsDone()) {
                    err = "Failed to construct branch cutter profile face";
                    return TopoDS_Shape();
                }
                unitPrism = BRepPrimAPI_MakePrism(faceMaker.Face(), gp_Vec(0.0, dy, 0.0)).Shape();
            }

            gp_Trsf rx, ry, rz, baseTrans;
            rx.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0)), b->rxDeg * M_PI / 180.0);
            ry.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(0, 1, 0)), b->ryDeg * M_PI / 180.0);
            rz.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), b->rzDeg * M_PI / 180.0);
            baseTrans.SetTranslation(gp_Vec(b->xMm, b->yMm, b->zMm));
            const gp_Trsf basePlace = baseTrans * rx * ry * rz;

            if (b->arrayEnabled && (b->arrangeByXY || b->globalXYArray)) {
                const int nx = b->arrayCountX;
                const int ny = b->arrayCountY;
                if (nx == 1 && ny == 1) {
                    return BRepBuilderAPI_Transform(unitPrism, basePlace, true).Shape();
                }
                TopoDS_Compound compound;
                BRep_Builder builder;
                builder.MakeCompound(compound);
                for (int iy = 0; iy < ny; ++iy) {
                    for (int ix = 0; ix < nx; ++ix) {
                        gp_Trsf xyStep;
                        xyStep.SetTranslation(gp_Vec(iy * b->arrayOffsetYMm, 0.0, ix * b->arrayOffsetXMm));
                        const gp_Trsf inst = b->arrangeByXY ? (basePlace * xyStep) : (xyStep * basePlace);
                        builder.Add(compound, BRepBuilderAPI_Transform(unitPrism, inst, true).Shape());
                    }
                }
                return compound;
            }

            const int axCount = b->arrayEnabled ? b->axialCount : 1;
            const int rotCount = b->arrayEnabled ? b->rotaryCount : 1;
            if (axCount == 1 && rotCount == 1) {
                return BRepBuilderAPI_Transform(unitPrism, basePlace, true).Shape();
            }

            TopoDS_Compound compound;
            BRep_Builder builder;
            builder.MakeCompound(compound);
            for (int ia = 0; ia < axCount; ++ia) {
                gp_Trsf axShift;
                axShift.SetTranslation(gp_Vec(ia * b->axialPitchMm, 0.0, 0.0));
                for (int ir = 0; ir < rotCount; ++ir) {
                    gp_Trsf rotStep;
                    rotStep.SetRotation(
                        gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0)),
                        (ir * b->rotaryStepDeg) * M_PI / 180.0);
                    const gp_Trsf inst = axShift * rotStep * basePlace;
                    builder.Add(compound, BRepBuilderAPI_Transform(unitPrism, inst, true).Shape());
                }
            }
            return compound;
        }

        if (const auto* v = std::get_if<SmartSharpVGroove>(&feature.data)) {
            const auto bounds = sectionRotatedBounds(baseProfile, v->faceRotationDeg);
            const double margin = 6.0;
            const double yBot = bounds.yMin;
            const double ySurf = bounds.yMax;
            const double yTip = yBot + v->bottomClearanceMm;
            const double yTop = std::max(ySurf + margin, yTip + margin);
            const double H = yTop - yTip;
            const double depth = std::max(0.2, ySurf - yTip);
            const double kFactor = v->useDefaultKFactor ? 0.62 : v->bendKFactor;
            const double spanZ = std::max({std::abs(bounds.zMin), std::abs(bounds.zMax), 5.0}) + margin;
            const auto pt = [&](double xCoord, double yCoord) { return gp_Pnt(xCoord, yCoord, -spanZ); };

            TopoDS_Shape extraFuse;
            BRepBuilderAPI_MakeWire wire;
            if (v->grooveKind == VGrooveKind::Round) {
                const double alpha = (v->vAngleDeg * 0.5) * M_PI / 180.0;
                const double R = std::clamp(v->bendRadiusMm, 0.05, 0.85 * depth);
                const double halfBA = alpha * (R + kFactor * v->bottomClearanceMm);
                const double xCusp = halfBA - R * std::sin(alpha);
                const double yCusp = yTip + R * (1.0 - std::cos(alpha));
                if (halfBA > tol::coincident * 2.0 && xCusp > tol::coincident * 2.0 && yCusp < ySurf - tol::coincident) {
                    const double xSurf = xCusp + std::max(0.05, ySurf - yCusp) * std::tan(alpha);
                    const double xArcMid = halfBA - R * std::sin(0.5 * alpha);
                    const double yArcMid = yTip + R * (1.0 - std::cos(0.5 * alpha));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(-halfBA, yTip), pt(+halfBA, yTip)));
                    wire.Add(BRepBuilderAPI_MakeEdge(
                        GC_MakeArcOfCircle(pt(+halfBA, yTip), pt(+xArcMid, yArcMid), pt(+xCusp, yCusp)).Value()));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(+xCusp, yCusp), pt(+xSurf, ySurf)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(+xSurf, ySurf), pt(+xSurf, yTop)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(+xSurf, yTop), pt(-xSurf, yTop)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(-xSurf, yTop), pt(-xSurf, ySurf)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(-xSurf, ySurf), pt(-xCusp, yCusp)));
                    wire.Add(BRepBuilderAPI_MakeEdge(
                        GC_MakeArcOfCircle(pt(-xCusp, yCusp), pt(-xArcMid, yArcMid), pt(-halfBA, yTip)).Value()));
                } else {
                    const double xTan = R * std::cos(alpha);
                    const double yTan = yTip + R * (1.0 - std::sin(alpha));
                    const double xTop = xTan + std::max(0.1, yTop - yTan) * std::tan(alpha);
                    wire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(pt(-xTan, yTan), pt(0.0, yTip), pt(+xTan, yTan)).Value()));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(+xTan, yTan), pt(+xTop, yTop)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(+xTop, yTop), pt(-xTop, yTop)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(-xTop, yTop), pt(-xTan, yTan)));
                }
            } else if (v->grooveKind == VGrooveKind::Left90) {
                const double BA = 0.5 * M_PI * (depth + kFactor * v->bottomClearanceMm);
                const double xTop = std::max(0.2, BA - depth);
                const double dDiag = depth / std::sqrt(2.0);
                if (ySurf > yTip + tol::coincident * 4.0) {
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(0.0, yTop), pt(0.0, yTip)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(0.0, yTip), pt(+BA, yTip)));
                    wire.Add(BRepBuilderAPI_MakeEdge(
                        GC_MakeArcOfCircle(pt(+BA, yTip), pt(+BA - dDiag, ySurf - dDiag), pt(+xTop, ySurf)).Value()));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(+xTop, ySurf), pt(+xTop, yTop)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(+xTop, yTop), pt(0.0, yTop)));
                } else {
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(0.0, yTip), pt(+H, yTop)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(+H, yTop), pt(0.0, yTop)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(0.0, yTop), pt(0.0, yTip)));
                }
            } else if (v->grooveKind == VGrooveKind::Right90) {
                const double BA = 0.5 * M_PI * (depth + kFactor * v->bottomClearanceMm);
                const double xTop = std::max(0.2, BA - depth);
                const double dDiag = depth / std::sqrt(2.0);
                if (ySurf > yTip + tol::coincident * 4.0) {
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(0.0, yTip), pt(0.0, yTop)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(0.0, yTop), pt(-xTop, yTop)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(-xTop, yTop), pt(-xTop, ySurf)));
                    wire.Add(BRepBuilderAPI_MakeEdge(
                        GC_MakeArcOfCircle(pt(-xTop, ySurf), pt(-BA + dDiag, ySurf - dDiag), pt(-BA, yTip)).Value()));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(-BA, yTip), pt(0.0, yTip)));
                } else {
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(0.0, yTip), pt(0.0, yTop)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(0.0, yTop), pt(-H, yTop)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(-H, yTop), pt(0.0, yTip)));
                }
            } else if (v->grooveKind == VGrooveKind::CutBottom) {
                const double dxL = H * std::tan(v->leftAngleDeg * M_PI / 180.0);
                const double dxR = H * std::tan(v->rightAngleDeg * M_PI / 180.0);
                wire.Add(BRepBuilderAPI_MakeEdge(pt(0.0, yTip), pt(+dxR, yTop)));
                wire.Add(BRepBuilderAPI_MakeEdge(pt(+dxR, yTop), pt(-dxL, yTop)));
                wire.Add(BRepBuilderAPI_MakeEdge(pt(-dxL, yTop), pt(0.0, yTip)));
            } else if (v->grooveKind == VGrooveKind::BottomReleaseHole) {
                const double relH = std::clamp(v->releaseHeightHMm, 0.1, 0.75 * depth);
                if (v->arcReleaseHole) {
                    const double rKey = std::max(0.05, 0.5 * relH);
                    const double yCenter = yTip + rKey;
                    const double hUpper = std::max(0.5, yTop - yCenter);
                    const double dxL = hUpper * std::tan(v->leftAngleDeg * M_PI / 180.0);
                    const double dxR = hUpper * std::tan(v->rightAngleDeg * M_PI / 180.0);
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(0.0, yCenter), pt(+dxR, yTop)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(+dxR, yTop), pt(-dxL, yTop)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(-dxL, yTop), pt(0.0, yCenter)));
                    extraFuse = BRepPrimAPI_MakeCylinder(
                                    gp_Ax2(gp_Pnt(0.0, yCenter, -spanZ), gp_Dir(0.0, 0.0, 1.0)),
                                    rKey,
                                    2.0 * spanZ)
                                    .Shape();
                } else {
                    const double rw = std::max(0.05, 0.5 * v->releaseWidthWMm);
                    const double yRel = yTip + relH;
                    const double hUpper = std::max(0.5, yTop - yRel);
                    const double xTR = rw + hUpper * std::tan(v->rightAngleDeg * M_PI / 180.0);
                    const double xTL = rw + hUpper * std::tan(v->leftAngleDeg * M_PI / 180.0);
                    const double c = std::min({v->chamferRMm, 0.45 * rw, 0.45 * relH});
                    if (c > tol::coincident) {
                        const double dc = c / std::sqrt(2.0);
                        wire.Add(BRepBuilderAPI_MakeEdge(pt(-rw, yRel), pt(-rw, yTip + c)));
                        wire.Add(BRepBuilderAPI_MakeEdge(
                            GC_MakeArcOfCircle(pt(-rw, yTip + c), pt(-rw + c - dc, yTip + c - dc), pt(-rw + c, yTip)).Value()));
                        wire.Add(BRepBuilderAPI_MakeEdge(pt(-rw + c, yTip), pt(+rw - c, yTip)));
                        wire.Add(BRepBuilderAPI_MakeEdge(
                            GC_MakeArcOfCircle(pt(+rw - c, yTip), pt(+rw - c + dc, yTip + c - dc), pt(+rw, yTip + c)).Value()));
                        wire.Add(BRepBuilderAPI_MakeEdge(pt(+rw, yTip + c), pt(+rw, yRel)));
                    } else {
                        wire.Add(BRepBuilderAPI_MakeEdge(pt(-rw, yRel), pt(-rw, yTip)));
                        wire.Add(BRepBuilderAPI_MakeEdge(pt(-rw, yTip), pt(+rw, yTip)));
                        wire.Add(BRepBuilderAPI_MakeEdge(pt(+rw, yTip), pt(+rw, yRel)));
                    }
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(+rw, yRel), pt(+xTR, yTop)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(+xTR, yTop), pt(-xTL, yTop)));
                    wire.Add(BRepBuilderAPI_MakeEdge(pt(-xTL, yTop), pt(-rw, yRel)));
                }
            } else {
                const double halfDx = H * std::tan((v->vAngleDeg * 0.5) * M_PI / 180.0);
                const gp_Pnt pTip = pt(0.0, yTip);
                const gp_Pnt pRight = pt(halfDx, yTop);
                const gp_Pnt pLeft = pt(-halfDx, yTop);
                wire.Add(BRepBuilderAPI_MakeEdge(pTip, pRight));
                wire.Add(BRepBuilderAPI_MakeEdge(pRight, pLeft));
                wire.Add(BRepBuilderAPI_MakeEdge(pLeft, pTip));
            }

            TopoDS_Wire w = wire.Wire();
            const gp_Pln vPlane(gp_Pnt(0.0, 0.0, -spanZ), gp_Dir(0.0, 0.0, 1.0));
            BRepBuilderAPI_MakeFace face(vPlane, w);
            if (!face.IsDone() || !BRepCheck_Analyzer(face.Face()).IsValid()) {
                w.Reverse();
                face = BRepBuilderAPI_MakeFace(vPlane, w);
            }
            if (!face.IsDone()) {
                err = "Failed to construct V-groove prism face";
                return TopoDS_Shape();
            }
            TopoDS_Shape unitV = BRepPrimAPI_MakePrism(face.Face(), gp_Vec(0.0, 0.0, 2.0 * spanZ)).Shape();
            if (!extraFuse.IsNull()) {
                BRepAlgoAPI_Fuse fuseKey(unitV, extraFuse);
                if (fuseKey.IsDone()) {
                    fuseKey.SimplifyResult();
                    if (!fuseKey.Shape().IsNull()) unitV = fuseKey.Shape();
                }
            }

            if (v->bottomCut &&
                (v->grooveKind == VGrooveKind::CutBottom || v->grooveKind == VGrooveKind::BottomReleaseHole)) {
                const double yRelBot = yBot - margin;
                const double yRelTop = yTip + std::min(1.5, 0.5 * depth);
                const auto fuseReliefBox = [&](double x0, double x1, double z0, double z1) {
                    if (x1 - x0 <= tol::coincident * 2.0 || z1 - z0 <= tol::coincident * 2.0 ||
                        yRelTop - yRelBot <= tol::coincident * 2.0) {
                        return;
                    }
                    TopoDS_Shape rBox = BRepPrimAPI_MakeBox(gp_Pnt(x0, yRelBot, z0), gp_Pnt(x1, yRelTop, z1)).Shape();
                    BRepAlgoAPI_Fuse f(unitV, rBox);
                    if (f.IsDone()) {
                        f.SimplifyResult();
                        if (!f.Shape().IsNull()) unitV = f.Shape();
                    }
                };
                if (v->bottomInnerWidthXMm > tol::coincident * 2.0 &&
                    v->bottomInnerLengthYMm > tol::coincident * 2.0) {
                    fuseReliefBox(-0.5 * v->bottomInnerWidthXMm, +0.5 * v->bottomInnerWidthXMm,
                                  -0.5 * v->bottomInnerLengthYMm, +0.5 * v->bottomInnerLengthYMm);
                }
                if (v->bottomSideWidthWMm > tol::coincident * 2.0 &&
                    v->bottomSideDepthDMm > tol::coincident * 2.0) {
                    fuseReliefBox(-0.5 * v->bottomSideWidthWMm, +0.5 * v->bottomSideWidthWMm,
                                  bounds.zMin - margin, bounds.zMin + v->bottomSideDepthDMm);
                    fuseReliefBox(-0.5 * v->bottomSideWidthWMm, +0.5 * v->bottomSideWidthWMm,
                                  bounds.zMax - v->bottomSideDepthDMm, bounds.zMax + margin);
                }
            }

            gp_Trsf faceRot;
            faceRot.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0)), v->faceRotationDeg * M_PI / 180.0);

            const int axCount = v->arrayEnabled ? v->axialCount : 1;
            if (axCount == 1) {
                gp_Trsf shift;
                shift.SetTranslation(gp_Vec(v->xMm, 0.0, 0.0));
                return BRepBuilderAPI_Transform(unitV, shift * faceRot, true).Shape();
            }
            TopoDS_Compound compound;
            BRep_Builder builder;
            builder.MakeCompound(compound);
            for (int ia = 0; ia < axCount; ++ia) {
                gp_Trsf shift;
                shift.SetTranslation(gp_Vec(v->xMm + ia * v->axialPitchMm, 0.0, 0.0));
                builder.Add(compound, BRepBuilderAPI_Transform(unitV, shift * faceRot, true).Shape());
            }
            return compound;
        }

        if (const auto* p = std::get_if<SmartPlaneCut>(&feature.data)) {
            Vec3 n = smartPlaneCutNormal(*p);
            if (n.x < 0.0) n = {-n.x, -n.y, -n.z};
            n = n.normalized();
            const Vec3 cutDir = p->cutLeftSide ? Vec3{-n.x, -n.y, -n.z} : n;
            const double maxTrans = std::max({baseProfile.width, baseProfile.height,
                                              2.0 * baseProfile.outerRadius, 20.0});
            const double extent = 3.0 * (baseProfile.length + maxTrans +
                                         std::abs(p->xMm) + std::abs(p->yMm) + std::abs(p->zMm) + 200.0);

            const gp_Ax2 frame(gp_Pnt(p->xMm, p->yMm, p->zMm), gp_Dir(cutDir.x, cutDir.y, cutDir.z));
            const gp_Dir uDir = frame.XDirection();
            const gp_Dir vDir = frame.YDirection();
            const gp_Pnt origin(p->xMm, p->yMm, p->zMm);
            const auto corner = [&](double u, double vCoord) {
                return gp_Pnt(origin.XYZ() + u * uDir.XYZ() + vCoord * vDir.XYZ());
            };
            BRepBuilderAPI_MakeWire wire;
            const gp_Pnt c1 = corner(-extent, -extent);
            const gp_Pnt c2 = corner(+extent, -extent);
            const gp_Pnt c3 = corner(+extent, +extent);
            const gp_Pnt c4 = corner(-extent, +extent);
            wire.Add(BRepBuilderAPI_MakeEdge(c1, c2));
            wire.Add(BRepBuilderAPI_MakeEdge(c2, c3));
            wire.Add(BRepBuilderAPI_MakeEdge(c3, c4));
            wire.Add(BRepBuilderAPI_MakeEdge(c4, c1));
            BRepBuilderAPI_MakeFace face(gp_Pln(frame), wire.Wire());
            if (!face.IsDone()) {
                err = "Failed to construct plane-cut half-space slab";
                return TopoDS_Shape();
            }
            return BRepPrimAPI_MakePrism(
                       face.Face(),
                       gp_Vec(cutDir.x * extent, cutDir.y * extent, cutDir.z * extent))
                .Shape();
        }

        const auto& a = std::get<SmartArcEnd>(feature.data);
        const double r = a.radiusMm;
        const double u0 = a.centerOffsetMm;
        const double halfSpan = std::max({baseProfile.width, baseProfile.height,
                                          2.0 * baseProfile.outerRadius, 20.0}) * 0.65 + 6.0;

        if (a.endProfileKind == EndCutProfileKind::ConcaveRhombus ||
            a.endProfileKind == EndCutProfileKind::ConvexRhombus) {
            const double d = std::max(0.5, a.penetrationMm);
            const double hHalf = std::max(1.0, baseProfile.isRound()
                ? baseProfile.outerRadius
                : (0.5 * (!a.reverseAxis ? baseProfile.height : baseProfile.width)));
            const double uExt = std::max(halfSpan, 2.5 * hHalf + 6.0);
            const double vStart = -halfSpan;
            const double vSpan = 2.0 * halfSpan;
            const auto makePt = [&](double x, double u, double vCoord) {
                return !a.reverseAxis ? gp_Pnt(x, u, vCoord) : gp_Pnt(x, vCoord, u);
            };
            const double eps = 0.02;
            BRepBuilderAPI_MakeWire wire;
            if (a.endProfileKind == EndCutProfileKind::ConcaveRhombus) {
                const double slope = d / hHalf;
                if (a.rightEnd) {
                    const double xTip = baseProfile.length - d - eps;
                    const double xWing = xTip + slope * uExt;
                    const double xFar = std::max(xWing, baseProfile.length) + 20.0;
                    const gp_Pnt p1 = makePt(xWing, u0 + uExt, vStart);
                    const gp_Pnt p2 = makePt(xTip, u0, vStart);
                    const gp_Pnt p3 = makePt(xWing, u0 - uExt, vStart);
                    const gp_Pnt p4 = makePt(xFar, u0 - uExt, vStart);
                    const gp_Pnt p5 = makePt(xFar, u0 + uExt, vStart);
                    wire.Add(BRepBuilderAPI_MakeEdge(p1, p2));
                    wire.Add(BRepBuilderAPI_MakeEdge(p2, p3));
                    wire.Add(BRepBuilderAPI_MakeEdge(p3, p4));
                    wire.Add(BRepBuilderAPI_MakeEdge(p4, p5));
                    wire.Add(BRepBuilderAPI_MakeEdge(p5, p1));
                } else {
                    const double xTip = d + eps;
                    const double xWing = xTip - slope * uExt;
                    const double xFar = std::min(xWing, 0.0) - 20.0;
                    const gp_Pnt p1 = makePt(xWing, u0 - uExt, vStart);
                    const gp_Pnt p2 = makePt(xTip, u0, vStart);
                    const gp_Pnt p3 = makePt(xWing, u0 + uExt, vStart);
                    const gp_Pnt p4 = makePt(xFar, u0 + uExt, vStart);
                    const gp_Pnt p5 = makePt(xFar, u0 - uExt, vStart);
                    wire.Add(BRepBuilderAPI_MakeEdge(p1, p2));
                    wire.Add(BRepBuilderAPI_MakeEdge(p2, p3));
                    wire.Add(BRepBuilderAPI_MakeEdge(p3, p4));
                    wire.Add(BRepBuilderAPI_MakeEdge(p4, p5));
                    wire.Add(BRepBuilderAPI_MakeEdge(p5, p1));
                }
            } else {
                const double slope = d / hHalf;
                if (a.rightEnd) {
                    const double xApex = baseProfile.length - eps;
                    const double xWing = xApex - slope * uExt;
                    const double xFar = baseProfile.length + 20.0;
                    const gp_Pnt p1 = makePt(xWing, u0 + uExt, vStart);
                    const gp_Pnt p2 = makePt(xApex, u0, vStart);
                    const gp_Pnt p3 = makePt(xWing, u0 - uExt, vStart);
                    const gp_Pnt p4 = makePt(xFar, u0 - uExt, vStart);
                    const gp_Pnt p5 = makePt(xFar, u0 + uExt, vStart);
                    wire.Add(BRepBuilderAPI_MakeEdge(p1, p2));
                    wire.Add(BRepBuilderAPI_MakeEdge(p2, p3));
                    wire.Add(BRepBuilderAPI_MakeEdge(p3, p4));
                    wire.Add(BRepBuilderAPI_MakeEdge(p4, p5));
                    wire.Add(BRepBuilderAPI_MakeEdge(p5, p1));
                } else {
                    const double xApex = eps;
                    const double xWing = xApex + slope * uExt;
                    const double xFar = -20.0;
                    const gp_Pnt p1 = makePt(xWing, u0 - uExt, vStart);
                    const gp_Pnt p2 = makePt(xApex, u0, vStart);
                    const gp_Pnt p3 = makePt(xWing, u0 + uExt, vStart);
                    const gp_Pnt p4 = makePt(xFar, u0 + uExt, vStart);
                    const gp_Pnt p5 = makePt(xFar, u0 - uExt, vStart);
                    wire.Add(BRepBuilderAPI_MakeEdge(p1, p2));
                    wire.Add(BRepBuilderAPI_MakeEdge(p2, p3));
                    wire.Add(BRepBuilderAPI_MakeEdge(p3, p4));
                    wire.Add(BRepBuilderAPI_MakeEdge(p4, p5));
                    wire.Add(BRepBuilderAPI_MakeEdge(p5, p1));
                }
            }
            const gp_Pln sectionPlane = !a.reverseAxis
                ? gp_Pln(gp_Pnt(0.0, 0.0, vStart), gp_Dir(0.0, 0.0, 1.0))
                : gp_Pln(gp_Pnt(0.0, vStart, 0.0), gp_Dir(0.0, 1.0, 0.0));
            TopoDS_Wire w = wire.Wire();
            BRepBuilderAPI_MakeFace face(sectionPlane, w);
            if (!face.IsDone() || !BRepCheck_Analyzer(face.Face()).IsValid()) {
                w.Reverse();
                face = BRepBuilderAPI_MakeFace(sectionPlane, w);
            }
            if (!face.IsDone()) {
                err = "Failed to construct rhombus end cutter face";
                return TopoDS_Shape();
            }
            const gp_Vec extrudeVec = !a.reverseAxis ? gp_Vec(0.0, 0.0, vSpan) : gp_Vec(0.0, vSpan, 0.0);
            TopoDS_Shape prism = BRepPrimAPI_MakePrism(face.Face(), extrudeVec).Shape();
            if (std::abs(a.rotateXDeg) > 1e-12) {
                gp_Trsf rot;
                rot.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0)), a.rotateXDeg * M_PI / 180.0);
                prism = BRepBuilderAPI_Transform(prism, rot, true).Shape();
            }
            return prism;
        }

        if (a.endProfileKind == EndCutProfileKind::ConvexArc) {
            const double d = std::max(0.5, a.penetrationMm);
            const double eps = 0.02;
            const double minR = 0.5005 * std::max({baseProfile.width, baseProfile.height,
                                                 2.0 * baseProfile.outerRadius, 2.0});
            const double rCrown = std::max(r, minR);
            const double wBox = std::max(halfSpan, std::abs(u0) + rCrown + 10.0);
            const double xMin = a.rightEnd ? (baseProfile.length - d - eps - 2.0) : -20.0;
            const double xMax = a.rightEnd ? (baseProfile.length + 20.0) : (d + eps + 2.0);
            const double xCyl = a.rightEnd ? (baseProfile.length - eps - rCrown) : (eps + rCrown);
            TopoDS_Shape endBox = BRepPrimAPI_MakeBox(
                                      gp_Pnt(xMin, -halfSpan, -wBox),
                                      gp_Pnt(xMax, +halfSpan, +wBox))
                                      .Shape();
            TopoDS_Shape crownCyl = BRepPrimAPI_MakeCylinder(
                                        gp_Ax2(gp_Pnt(xCyl, -halfSpan - 2.0, u0), gp_Dir(0.0, 1.0, 0.0)),
                                        rCrown,
                                        2.0 * halfSpan + 4.0)
                                        .Shape();
            BRepAlgoAPI_Cut crownCut(endBox, crownCyl);
            if (!crownCut.IsDone()) {
                err = "Failed to construct convex arc end cutter";
                return TopoDS_Shape();
            }
            crownCut.SimplifyResult();
            TopoDS_Shape prism = crownCut.Shape();
            if (prism.IsNull()) {
                err = "Empty convex arc end cutter";
                return TopoDS_Shape();
            }
            if (std::abs(a.rotateXDeg) > 1e-12) {
                gp_Trsf rot;
                rot.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0)), a.rotateXDeg * M_PI / 180.0);
                prism = BRepBuilderAPI_Transform(prism, rot, true).Shape();
            }
            return prism;
        }

        if (!a.crownCutMode && std::abs(a.tiltDeg) > 1e-12) {
            // Tilted cylindrical saddle cutter: cylinder axis along Y (at tiltDeg=0), tilted around Z
            // so its axis (-sin(tiltDeg), cos(tiltDeg), 0) matches SmartPlaneCut/SmartBranchHole in (X,Y).
            const double xc = a.rightEnd ? (baseProfile.length - a.penetrationMm) : a.penetrationMm;
            const double cylHalfLen = 3.0 * (halfSpan + r + 20.0);
            const double zSpan = std::max(halfSpan, std::abs(u0) + r + 10.0);
            const double xFar = a.rightEnd
                ? (xc + cylHalfLen + baseProfile.length + 40.0)
                : (xc - cylHalfLen - baseProfile.length - 40.0);
            TopoDS_Shape cyl = BRepPrimAPI_MakeCylinder(
                                   gp_Ax2(gp_Pnt(xc, -cylHalfLen, u0), gp_Dir(0.0, 1.0, 0.0)),
                                   r,
                                   2.0 * cylHalfLen)
                                   .Shape();
            const double bx0 = std::min(xc, xFar);
            const double bx1 = std::max(xc, xFar);
            TopoDS_Shape halfBox = BRepPrimAPI_MakeBox(
                                       gp_Pnt(bx0, -cylHalfLen, -zSpan),
                                       gp_Pnt(bx1, +cylHalfLen, +zSpan))
                                       .Shape();
            BRepAlgoAPI_Fuse saddleFuse(cyl, halfBox);
            if (!saddleFuse.IsDone()) {
                err = "Failed to fuse tilted saddle end cutter";
                return TopoDS_Shape();
            }
            saddleFuse.SimplifyResult();
            TopoDS_Shape prism = saddleFuse.Shape();
            if (prism.IsNull()) {
                err = "Empty tilted saddle end cutter";
                return TopoDS_Shape();
            }
            gp_Trsf tiltTrsf;
            tiltTrsf.SetRotation(gp_Ax1(gp_Pnt(xc, 0.0, u0), gp_Dir(0.0, 0.0, 1.0)),
                                 a.tiltDeg * M_PI / 180.0);
            prism = BRepBuilderAPI_Transform(prism, tiltTrsf, true).Shape();
            if (std::abs(a.rotateXDeg) > 1e-12) {
                gp_Trsf rot;
                rot.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0)), a.rotateXDeg * M_PI / 180.0);
                prism = BRepBuilderAPI_Transform(prism, rot, true).Shape();
            }
            return prism;
        }

        if (a.crownCutMode) {
            const double L = std::max(0.5, a.penetrationMm);
            const double wBox = std::max(halfSpan, std::abs(u0) + r + 10.0);
            const bool rearEnd = (a.reverseAxis || a.rightEnd);
            const double xMin = rearEnd ? (baseProfile.length - L) : -12.0;
            const double xMax = rearEnd ? std::max(xMin + 1.0, baseProfile.length + 12.0) : L;
            const double xCyl = rearEnd ? xMin : L;
            TopoDS_Shape endBox = BRepPrimAPI_MakeBox(
                                      gp_Pnt(xMin, -halfSpan, -wBox),
                                      gp_Pnt(xMax, +halfSpan, +wBox))
                                      .Shape();
            TopoDS_Shape crownCyl = BRepPrimAPI_MakeCylinder(
                                        gp_Ax2(gp_Pnt(xCyl, -halfSpan - 2.0, u0), gp_Dir(0.0, 1.0, 0.0)),
                                        r,
                                        2.0 * halfSpan + 4.0)
                                        .Shape();
            BRepAlgoAPI_Cut crownCut(endBox, crownCyl);
            if (!crownCut.IsDone()) {
                err = "Failed to construct Arc tube top crown cutter";
                return TopoDS_Shape();
            }
            crownCut.SimplifyResult();
            TopoDS_Shape prism = crownCut.Shape();
            if (prism.IsNull()) {
                err = "Empty Arc tube top crown cutter";
                return TopoDS_Shape();
            }
            if (std::abs(a.rotateXDeg) > 1e-12) {
                gp_Trsf rot;
                rot.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0)), a.rotateXDeg * M_PI / 180.0);
                prism = BRepBuilderAPI_Transform(prism, rot, true).Shape();
            }
            return prism;
        }

        const double xc = a.rightEnd ? (baseProfile.length - a.penetrationMm) : a.penetrationMm;
        const double vStart = -halfSpan;
        const double vSpan = 2.0 * halfSpan;

        const auto makePt = [&](double x, double u, double vCoord) {
            return !a.reverseAxis ? gp_Pnt(x, u, vCoord) : gp_Pnt(x, vCoord, u);
        };

        BRepBuilderAPI_MakeWire wire;
        if (a.rightEnd) {
            const double xFar = std::max(xc, baseProfile.length) + 12.0;
            const gp_Pnt pTop = makePt(xc, u0 + r, vStart);
            const gp_Pnt pTip = makePt(xc - r, u0, vStart);
            const gp_Pnt pBot = makePt(xc, u0 - r, vStart);
            const gp_Pnt pFarBot = makePt(xFar, u0 - r, vStart);
            const gp_Pnt pFarTop = makePt(xFar, u0 + r, vStart);
            wire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(pTop, pTip, pBot).Value()));
            wire.Add(BRepBuilderAPI_MakeEdge(pBot, pFarBot));
            wire.Add(BRepBuilderAPI_MakeEdge(pFarBot, pFarTop));
            wire.Add(BRepBuilderAPI_MakeEdge(pFarTop, pTop));
        } else {
            const double xFar = std::min(xc, 0.0) - 12.0;
            const gp_Pnt pBot = makePt(xc, u0 - r, vStart);
            const gp_Pnt pTip = makePt(xc + r, u0, vStart);
            const gp_Pnt pTop = makePt(xc, u0 + r, vStart);
            const gp_Pnt pFarTop = makePt(xFar, u0 + r, vStart);
            const gp_Pnt pFarBot = makePt(xFar, u0 - r, vStart);
            wire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(pBot, pTip, pTop).Value()));
            wire.Add(BRepBuilderAPI_MakeEdge(pTop, pFarTop));
            wire.Add(BRepBuilderAPI_MakeEdge(pFarTop, pFarBot));
            wire.Add(BRepBuilderAPI_MakeEdge(pFarBot, pBot));
        }

        const gp_Pln sectionPlane = !a.reverseAxis
            ? gp_Pln(gp_Pnt(0.0, 0.0, vStart), gp_Dir(0.0, 0.0, 1.0))
            : gp_Pln(gp_Pnt(0.0, vStart, 0.0), gp_Dir(0.0, 1.0, 0.0));
        TopoDS_Wire w = wire.Wire();
        BRepBuilderAPI_MakeFace face(sectionPlane, w);
        if (!face.IsDone() || !BRepCheck_Analyzer(face.Face()).IsValid()) {
            w.Reverse();
            face = BRepBuilderAPI_MakeFace(sectionPlane, w);
        }
        if (!face.IsDone()) {
            err = "Failed to construct Arc tube top cutter face";
            return TopoDS_Shape();
        }
        const gp_Vec extrudeVec = !a.reverseAxis ? gp_Vec(0.0, 0.0, vSpan) : gp_Vec(0.0, vSpan, 0.0);
        TopoDS_Shape prism = BRepPrimAPI_MakePrism(face.Face(), extrudeVec).Shape();
        if (std::abs(a.rotateXDeg) > 1e-12) {
            gp_Trsf rot;
            rot.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0)), a.rotateXDeg * M_PI / 180.0);
            prism = BRepBuilderAPI_Transform(prism, rot, true).Shape();
        }
        return prism;
    } catch (const Standard_Failure& e) {
        err = std::string("OCCT cutter failure: ") + (e.GetMessageString() ? e.GetMessageString() : "");
        return TopoDS_Shape();
    } catch (const std::exception& e) {
        err = std::string("Smart cutter exception: ") + e.what();
        return TopoDS_Shape();
    }
}

TopoDS_Shape OcctPartBuilder::buildSolidShape(const PartDrawSpec& spec,
                                              std::string& err,
                                              double* outShiftX) {
    err.clear();
    if (outShiftX) *outShiftX = 0.0;
    if (spec.holes.empty()) {
        return buildSolidShapeImpl(spec, outShiftX, nullptr, err);
    }
    // Support combined legacy holes + smartFeatures if ever passed together
    PartDrawSpec noSmart = spec;
    noSmart.smartFeatures.clear();
    const auto valid = camProfilePerimeter(spec.camProfile());
    if (valid.isErr()) {
        err = valid.error().message;
        return TopoDS_Shape();
    }
    if (!spec.isValid()) {
        err = "invalid PartDrawSpec";
        return TopoDS_Shape();
    }
    TopoDS_Shape tube = buildHollowTube(noSmart, err);
    if (tube.IsNull()) return TopoDS_Shape();
    for (const auto& hole : spec.holes) {
        tube = cutHole(tube, hole, spec.profile, err);
        if (tube.IsNull()) return TopoDS_Shape();
    }
    std::vector<Bnd_Box> nestedIslandZones;
    for (const auto& feat : spec.smartFeatures) {
        if (feat.hidden || !hasMixedNestedCutItems(feat)) continue;
        TopoDS_Shape cutter = buildSmartFeatureCutter(feat, spec.profile, err, 1);
        if (cutter.IsNull()) return TopoDS_Shape();
        const auto* br = std::get_if<SmartBranchHole>(&feat.data);
        const bool revCut = (br != nullptr && br->reverseCut);
        if (br != nullptr && !revCut && br->shape == BranchShapeKind::NestedHole && br->nestedHoles.size() >= 2) {
            Bnd_Box cb;
            cb.SetGap(0.0);
            BRepBndLib::AddOptimal(cutter, cb, false, false);
            if (!cb.IsVoid()) {
                nestedIslandZones.push_back(cb);
            }
        }
        tube = applyCutterSubtraction(tube, cutter, err, revCut);
        if (tube.IsNull()) return TopoDS_Shape();
    }
    if (!validateResultSolidCount(tube, nestedIslandZones)) {
        err = "Invalid part geometry after feature cut";
        return TopoDS_Shape();
    }
    Bnd_Box box;
    box.SetGap(0.0);
    BRepBndLib::AddOptimal(tube, box, false, false);
    if (box.IsVoid()) {
        err = "Invalid part geometry after feature cut";
        return TopoDS_Shape();
    }
    double xmin = 0.0, ymin = 0.0, zmin = 0.0, xmax = 0.0, ymax = 0.0, zmax = 0.0;
    box.Get(xmin, ymin, zmin, xmax, ymax, zmax);
    if (xmax - xmin <= tol::gapClose) {
        err = "Invalid part geometry after feature cut";
        return TopoDS_Shape();
    }
    if (std::abs(xmin) > 1e-12) {
        gp_Trsf shift;
        shift.SetTranslation(gp_Vec(-xmin, 0.0, 0.0));
        tube = BRepBuilderAPI_Transform(tube, shift, true).Shape();
    }
    if (tube.IsNull() || !BRepCheck_Analyzer(tube).IsValid()) {
        err = "Invalid part geometry after feature cut";
        return TopoDS_Shape();
    }
    if (outShiftX) *outShiftX = -xmin;
    return tube;
}

Result<bool, std::string> OcctPartBuilder::buildInto(const PartDrawSpec& spec,
                                                     ITubeAnalyzer& analyzer) {
    if (spec.smartFeatures.empty()) {
        const auto valid = camProfilePerimeter(spec.camProfile());
        if (valid.isErr()) return Result<bool, std::string>::err(valid.error().message);
        if (!spec.isValid()) {
            return Result<bool, std::string>::err("invalid PartDrawSpec");
        }

        std::string err;
        TopoDS_Shape tube = buildHollowTube(spec, err);
        if (tube.IsNull()) {
            return Result<bool, std::string>::err(err);
        }

        for (const auto& hole : spec.holes) {
            tube = cutHole(tube, hole, spec.profile, err);
            if (tube.IsNull()) {
                return Result<bool, std::string>::err(err);
            }
        }

        auto* occt = dynamic_cast<OcctTubeAnalyzer*>(&analyzer);
        if (!occt) {
            return Result<bool, std::string>::err("analyzer is not OcctTubeAnalyzer");
        }
        occt->setShape(tube);
        return Result<bool, std::string>::ok(true);
    }

    auto* occt = dynamic_cast<OcctTubeAnalyzer*>(&analyzer);
    if (!occt) {
        return Result<bool, std::string>::err("analyzer is not OcctTubeAnalyzer");
    }
    std::string err;
    TopoDS_Shape tube = buildSolidShape(spec, err);
    if (tube.IsNull()) {
        return Result<bool, std::string>::err(err.empty() ? "Invalid part geometry after feature cut" : err);
    }
    occt->setShape(tube);
    return Result<bool, std::string>::ok(true);
}

Result<SmartDrawExtraction, std::string> OcctPartBuilder::buildAndExtractSmartDraw(
    const PartDrawSpec& spec, double seamAngleDeg, ITubeAnalyzer& analyzer) {
    using Out = Result<SmartDrawExtraction, std::string>;
    auto* occt = dynamic_cast<OcctTubeAnalyzer*>(&analyzer);
    if (!occt) {
        return Out::err("analyzer is not OcctTubeAnalyzer");
    }

    std::string err;
    double shiftX = 0.0;
    double effectiveLen = 0.0;

    TopoDS_Shape shiftedSolid;
    if (spec.holes.empty()) {
        shiftedSolid = buildSolidShapeImpl(spec, &shiftX, &effectiveLen, err);
    } else {
        shiftedSolid = buildSolidShape(spec, err);
        if (!shiftedSolid.IsNull()) {
            Bnd_Box box;
            box.SetGap(0.0);
            BRepBndLib::AddOptimal(shiftedSolid, box, false, false);
            double x0 = 0.0, y0 = 0.0, z0 = 0.0, x1 = 0.0, y1 = 0.0, z1 = 0.0;
            box.Get(x0, y0, z0, x1, y1, z1);
            effectiveLen = x1 - x0;
            shiftX = 0.0;
        }
    }
    if (shiftedSolid.IsNull()) {
        return Out::err(err.empty() ? "Invalid part geometry after feature cut" : err);
    }
    occt->setShape(shiftedSolid);

    if (std::abs(effectiveLen - spec.profile.length) <= tol::coincident) {
        effectiveLen = spec.profile.length;
    }
    SmartDrawExtraction out;
    out.effectiveProfile = spec.profile;
    out.effectiveProfile.length = effectiveLen;

    int nextId = 1;
    if (!out.effectiveProfile.isOpenProfile()) {
        std::vector<ExtractedLoop> baseLoops;
        if (!extractClosedOuterLoops(shiftedSolid, out.effectiveProfile, seamAngleDeg,
                                     "occt:edge:", true, baseLoops, err)) {
            return Out::err(err);
        }

        std::vector<ExtractedLoop> endLoops;
        std::vector<ExtractedLoop> holeLoops;
        for (auto& l : baseLoops) {
            if (l.isPerimeterCutoff) {
                endLoops.push_back(std::move(l));
            } else {
                holeLoops.push_back(std::move(l));
            }
        }
        if (endLoops.size() != 2) {
            return Out::err("Invalid part geometry after feature cut: expected two closed end cutoffs");
        }
        std::sort(endLoops.begin(), endLoops.end(), [](const ExtractedLoop& a, const ExtractedLoop& b) {
            return (a.minX + a.maxX) < (b.minX + b.maxX);
        });
        std::sort(holeLoops.begin(), holeLoops.end(), [](const ExtractedLoop& a, const ExtractedLoop& b) {
            return std::tuple{0.5 * (a.minX + a.maxX), a.minY, a.minZ} <
                   std::tuple{0.5 * (b.minX + b.maxX), b.minY, b.minZ};
        });

        // Keep snapshots of un-moved base loops for Mark deduplication
        std::vector<ExtractedLoop> baseSnapshots;
        baseSnapshots.reserve(endLoops.size() + holeLoops.size());
        for (const auto& l : endLoops) baseSnapshots.push_back(l);
        for (const auto& l : holeLoops) baseSnapshots.push_back(l);

        for (int endIdx = 0; endIdx < 2; ++endIdx) {
            auto& el = endLoops[static_cast<std::size_t>(endIdx)];
            const bool straight = (el.maxX - el.minX) <= tol::coincident;
            out.features.features.push_back(loopToFeature(
                std::move(el),
                nextId++,
                straight ? FeatureType::StraightEndCut : FeatureType::AngledEndCut,
                true,
                endIdx == 0 ? 0.0 : effectiveLen));
        }
        for (auto& hl : holeLoops) {
            const double ax = 0.5 * (hl.minX + hl.maxX);
            out.features.features.push_back(
                loopToFeature(std::move(hl), nextId++, FeatureType::FreeformCutout, true, ax));
        }

        // Extract non-penetrating Mark intersection contours
        for (std::size_t fi = 0; fi < spec.smartFeatures.size(); ++fi) {
            const auto& feat = spec.smartFeatures[fi];
            if (feat.hidden || !hasMixedNestedMarkItems(feat)) continue;
            std::string markErr;
            TopoDS_Shape cutter = buildSmartFeatureCutter(feat, spec.profile, markErr, 2);
            if (cutter.IsNull()) {
                return Out::err(markErr.empty() ? "Invalid mark cutter" : markErr);
            }
            if (std::abs(shiftX) > 1e-12) {
                gp_Trsf shift;
                shift.SetTranslation(gp_Vec(shiftX, 0.0, 0.0));
                cutter = BRepBuilderAPI_Transform(cutter, shift, true).Shape();
            }
            TopoDS_Shape markedSolid = applyCutterSubtraction(shiftedSolid, cutter, markErr);
            if (markedSolid.IsNull()) continue;

            std::vector<ExtractedLoop> markCandidates;
            if (!extractClosedOuterLoops(
                    markedSolid, out.effectiveProfile, seamAngleDeg,
                    "smart:mark:" + std::to_string(fi) + ":edge:",
                    false, markCandidates, markErr)) {
                continue;
            }
            std::sort(markCandidates.begin(), markCandidates.end(),
                      [](const ExtractedLoop& a, const ExtractedLoop& b) {
                          return std::tuple{0.5 * (a.minX + a.maxX), a.minY, a.minZ} <
                                 std::tuple{0.5 * (b.minX + b.maxX), b.minY, b.minZ};
                      });
            for (auto& cand : markCandidates) {
                const bool isExisting = std::any_of(
                    baseSnapshots.begin(), baseSnapshots.end(),
                    [&](const ExtractedLoop& existing) { return loopsMatchGeometrically(cand, existing); });
                if (isExisting) continue;
                const double ax = 0.5 * (cand.minX + cand.maxX);
                out.features.features.push_back(
                    loopToFeature(std::move(cand), nextId++, FeatureType::Mark, false, ax));
            }
        }
        assignSmartDrawNestedHoleParents(out.features.features, out.effectiveProfile);
        return Out::ok(std::move(out));
    }

    // Open profile steel (Angle, HotRolledAngle, Channel, HotRolledChannel, FlatSteel, CSteel, TSteel, HBeam)
    std::vector<ExtractedLoop> baseChains;
    if (!extractOpenOuterChains(shiftedSolid, out.effectiveProfile, "occt:edge:", baseChains, err)) {
        return Out::err(err);
    }

    std::vector<ExtractedLoop> openEnds;
    std::vector<ExtractedLoop> closedHoles;
    for (auto& ch : baseChains) {
        if (!ch.isClosed) {
            openEnds.push_back(std::move(ch));
        } else {
            closedHoles.push_back(std::move(ch));
        }
    }

    const std::size_t expectedOpenEnds =
        (out.effectiveProfile.type == ProfileType::HBeam) ? 6u :
        (out.effectiveProfile.type == ProfileType::TSteel) ? 4u : 2u;
    if (openEnds.size() != expectedOpenEnds) {
        return Out::err("Open steel interior cut cannot break a free flange tip");
    }

    std::sort(openEnds.begin(), openEnds.end(), [](const ExtractedLoop& a, const ExtractedLoop& b) {
        return (a.minX + a.maxX) < (b.minX + b.maxX);
    });
    if (expectedOpenEnds > 2u) {
        const std::vector<CamFace> expectedFaces =
            (out.effectiveProfile.type == ProfileType::HBeam)
                ? std::vector<CamFace>{CamFace::Top, CamFace::Bottom, CamFace::Web}
                : std::vector<CamFace>{CamFace::Top, CamFace::Web};
        for (CamFace f : expectedFaces) {
            const auto cnt = std::count_if(openEnds.begin(), openEnds.end(), [&](const ExtractedLoop& ec) {
                return !ec.curves.empty() && ec.curves.front().face == f;
            });
            if (cnt != 2) {
                return Out::err("Open steel interior cut cannot break a free flange tip");
            }
        }
        // Only swap across halfEnds when steep miters on a short section cause both ends
        // of one face to sort into [0, halfEnds) while both ends of another face land in [halfEnds, N).
        const std::size_t half = expectedOpenEnds / 2;
        for (std::size_t guard = 0; guard < half; ++guard) {
            std::optional<std::size_t> dupStart;
            for (CamFace f : expectedFaces) {
                std::vector<std::size_t> idxs;
                for (std::size_t i = 0; i < half; ++i) {
                    if (openEnds[i].curves.front().face == f) idxs.push_back(i);
                }
                if (idxs.size() == 2u) {
                    dupStart = (openEnds[idxs[0]].minX + openEnds[idxs[0]].maxX) >
                               (openEnds[idxs[1]].minX + openEnds[idxs[1]].maxX) ? idxs[0] : idxs[1];
                    break;
                }
            }
            if (!dupStart) break;
            std::optional<std::size_t> dupEnd;
            for (CamFace f : expectedFaces) {
                std::vector<std::size_t> idxs;
                for (std::size_t i = half; i < expectedOpenEnds; ++i) {
                    if (openEnds[i].curves.front().face == f) idxs.push_back(i);
                }
                if (idxs.size() == 2u) {
                    dupEnd = (openEnds[idxs[0]].minX + openEnds[idxs[0]].maxX) <=
                             (openEnds[idxs[1]].minX + openEnds[idxs[1]].maxX) ? idxs[0] : idxs[1];
                    break;
                }
            }
            if (!dupEnd) break;
            std::swap(openEnds[*dupStart], openEnds[*dupEnd]);
        }
    }
    std::sort(closedHoles.begin(), closedHoles.end(), [](const ExtractedLoop& a, const ExtractedLoop& b) {
        return std::tuple{0.5 * (a.minX + a.maxX), a.minY, a.minZ} <
               std::tuple{0.5 * (b.minX + b.maxX), b.minY, b.minZ};
    });

    std::vector<ExtractedLoop> baseSnapshots;
    baseSnapshots.reserve(openEnds.size() + closedHoles.size());
    for (const auto& l : openEnds) baseSnapshots.push_back(l);
    for (const auto& l : closedHoles) baseSnapshots.push_back(l);

    const std::size_t halfEnds = expectedOpenEnds / 2;
    for (std::size_t i = 0; i < openEnds.size(); ++i) {
        auto& ec = openEnds[i];
        const bool isRightEnd = (i >= halfEnds);
        const bool straight = (ec.maxX - ec.minX) <= tol::coincident;
        out.features.features.push_back(loopToFeature(
            std::move(ec),
            nextId++,
            straight ? FeatureType::StraightEndCut : FeatureType::AngledEndCut,
            true,
            isRightEnd ? effectiveLen : 0.0));
    }
    for (auto& hl : closedHoles) {
        const double ax = 0.5 * (hl.minX + hl.maxX);
        out.features.features.push_back(
            loopToFeature(std::move(hl), nextId++, FeatureType::FreeformCutout, true, ax));
    }

    for (std::size_t fi = 0; fi < spec.smartFeatures.size(); ++fi) {
        const auto& feat = spec.smartFeatures[fi];
        if (feat.hidden || !hasMixedNestedMarkItems(feat)) continue;
        std::string markErr;
        TopoDS_Shape cutter = buildSmartFeatureCutter(feat, spec.profile, markErr, 2);
        if (cutter.IsNull()) {
            return Out::err(markErr.empty() ? "Invalid mark cutter" : markErr);
        }
        if (std::abs(shiftX) > 1e-12) {
            gp_Trsf shift;
            shift.SetTranslation(gp_Vec(shiftX, 0.0, 0.0));
            cutter = BRepBuilderAPI_Transform(cutter, shift, true).Shape();
        }
        TopoDS_Shape markedSolid = applyCutterSubtraction(shiftedSolid, cutter, markErr);
        if (markedSolid.IsNull()) continue;

        std::vector<ExtractedLoop> markCandidates;
        if (!extractOpenOuterChains(markedSolid, out.effectiveProfile,
                                    "smart:mark:" + std::to_string(fi) + ":edge:",
                                    markCandidates, markErr)) {
            continue;
        }
        for (auto& cand : markCandidates) {
            const bool isExisting = std::any_of(
                baseSnapshots.begin(), baseSnapshots.end(),
                [&](const ExtractedLoop& existing) { return loopsMatchGeometrically(cand, existing); });
            if (isExisting) continue;
            const double ax = 0.5 * (cand.minX + cand.maxX);
            out.features.features.push_back(
                loopToFeature(std::move(cand), nextId++, FeatureType::Mark, false, ax));
        }
    }

    assignSmartDrawNestedHoleParents(out.features.features, out.effectiveProfile);
    return Out::ok(std::move(out));
}

#else  // !LTC_HAS_OCCT — stub cho build không OCCT

Result<bool, std::string> OcctPartBuilder::buildInto(const PartDrawSpec&, ITubeAnalyzer&) {
    return Result<bool, std::string>::err("OCCT not available");
}

Result<SmartDrawExtraction, std::string> OcctPartBuilder::buildAndExtractSmartDraw(
    const PartDrawSpec&, double, ITubeAnalyzer&) {
    return Result<SmartDrawExtraction, std::string>::err("OCCT not available");
}

#endif

} // namespace ltc
