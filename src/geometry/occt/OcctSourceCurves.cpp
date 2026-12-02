#include "OcctTubeAnalyzer.h"
#include <core/tolerances.h>
#include <core/cam_surface.h>
#include <algorithm>
#include <array>
#include <limits>
#include <cmath>
#include <utility>
#ifdef LTC_HAS_OCCT
#include <BRepAdaptor_Curve.hxx>
#include <BRepTools_WireExplorer.hxx>
#include <BRep_Tool.hxx>
#include <GCPnts_UniformAbscissa.hxx>
#include <GCPnts_UniformDeflection.hxx>
#include <GCPnts_AbscissaPoint.hxx>
#include <TColStd_Array1OfReal.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <Standard_Failure.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepTools.hxx>
#include <TopTools_ListIteratorOfListOfShape.hxx>
#endif

namespace ltc {
namespace {
constexpr std::size_t pointBudget = 250000;
using Edges = Result<std::vector<SourceCurve>, CamPathError>;
using Edge = Result<SourceEdge3D, CamPathError>;
CamPathError error(CamPathIssue issue, const char *message) {
    return {issue, "/source/edges", message};
}
#ifdef LTC_HAS_OCCT
std::string curveKind(GeomAbs_CurveType type) {
    switch (type) {
    case GeomAbs_Line: return "line-3d";
    case GeomAbs_Circle: return "circle-3d";
    case GeomAbs_Ellipse: return "ellipse-3d";
    case GeomAbs_BSplineCurve: return "bspline-3d";
    default: return "curve-3d";
    }
}

Result<bool, CamPathError> appendDeflection(const BRepAdaptor_Curve &curve,
    double first, double last, double bound, SourceEdge3D &out) {
    using Check = Result<bool, CamPathError>;
    GCPnts_UniformDeflection samples(curve, bound, first, last, true);
    if (!samples.IsDone() || samples.NbPoints() < 2)
        return Check::err(error(CamPathIssue::InvalidGeometry, "Controlled edge sampling failed"));
    if (static_cast<std::size_t>(samples.NbPoints()) > pointBudget - out.samples.size())
        return Check::err(error(CamPathIssue::LimitExceeded, "Source edge sampling exceeds point budget"));
    for (int i = 1; i <= samples.NbPoints(); ++i) {
        const double parameter = samples.Parameter(i);
        if (!out.parameters.empty() && parameter <= out.parameters.back()) continue;
        const auto p = curve.Value(parameter);
        if (!std::isfinite(p.X()) || !std::isfinite(p.Y()) || !std::isfinite(p.Z()))
            return Check::err(error(CamPathIssue::InvalidGeometry, "Nonfinite source edge sample"));
        const Vec3 xyz{p.X(),p.Y(),p.Z()};
        const double roundoff=64*std::numeric_limits<double>::epsilon()*std::max(1.,xyz.length());
        if(!out.samples.empty()&&(out.samples.back()-xyz).length()<=roundoff) {
            // Adjacent OCCT sampling intervals may repeat their shared endpoint
            // with a parameter differing by a few ULPs. Retain the exact latest
            // endpoint; never discard a geometrically resolvable positive span.
            out.parameters.back()=parameter;out.samples.back()=xyz;continue;
        }
        out.parameters.push_back(parameter); out.samples.push_back(xyz);
    }
    return Check::ok(true);
}

Result<bool, CamPathError> sampleInterval(const BRepAdaptor_Curve &curve,
    double first, double last, double maxSegment, SourceEdge3D &out) {
    using Check = Result<bool, CamPathError>;
    const double length = GCPnts_AbscissaPoint::Length(curve,first,last,tol::coincident);
    if (!std::isfinite(length) || length <= 0)
        return Check::err(error(CamPathIssue::InvalidGeometry, "Invalid source edge length"));
    if (length / maxSegment > static_cast<double>(pointBudget - out.samples.size()) / 2)
        return Check::err(error(CamPathIssue::LimitExceeded, "Source edge exceeds length budget"));
    if (length <= maxSegment / 2)
        return appendDeflection(curve,first,last,out.approximationBoundMm,out);
    GCPnts_UniformAbscissa distribution(curve,maxSegment/2,first,last,tol::coincident);
    if (!distribution.IsDone() || distribution.NbPoints() < 2 ||
        static_cast<std::size_t>(distribution.NbPoints()) > pointBudget)
        return Check::err(error(CamPathIssue::InvalidGeometry, "Edge arc-length sampling failed"));
    for (int i=2; i<=distribution.NbPoints(); ++i) {
        const auto result = appendDeflection(curve,distribution.Parameter(i-1),
            distribution.Parameter(i),out.approximationBoundMm,out);
        if (result.isErr()) return result;
    }
    return Check::ok(true);
}

Edge sampleEdge(const TopoDS_Edge &edge, double chordError, double maxSegment) {
    BRepAdaptor_Curve curve(edge);
    SourceEdge3D out; out.approximationBoundMm=chordError; out.curveKind=curveKind(curve.GetType());
    const int count=curve.NbIntervals(GeomAbs_C2);
    if (count<=0 || count>static_cast<int>(pointBudget))
        return Edge::err(error(CamPathIssue::LimitExceeded, "Invalid edge continuity interval count"));
    TColStd_Array1OfReal intervals(1,count+1); curve.Intervals(intervals,GeomAbs_C2);
    for (int i=1; i<=count; ++i) {
        const auto sampled=sampleInterval(curve,intervals(i),intervals(i+1),maxSegment,out);
        if (sampled.isErr()) return Edge::err(sampled.error());
    }
    for (std::size_t i=1;i<out.samples.size();++i)
        if ((out.samples[i]-out.samples[i-1]).length()>maxSegment+tol::roundTrip)
            return Edge::err(error(CamPathIssue::InvalidGeometry, "Source edge segment exceeds length bound"));
    if (edge.Orientation()==TopAbs_REVERSED) {
        std::reverse(out.samples.begin(),out.samples.end());
        std::reverse(out.parameters.begin(),out.parameters.end());
    }
    return Edge::ok(std::move(out));
}
#endif
} // namespace

Result<OpenSourceGeometry,std::string> OcctTubeAnalyzer::openProfileGeometry(const TubeProfile &tube) {
    using Out=Result<OpenSourceGeometry,std::string>;
#ifdef LTC_HAS_OCCT
    if(!tube.isOpenProfile())return Out::err("Expected open profile steel");
    buildIndex();OpenSourceGeometry out;out.profile=camProfileFor(tube);
    struct Piece {SourceCurve curve;double s0=0,s1=0;int end=0;};std::vector<Piece> pieces;
    std::vector<CutFeature> holes;
    const auto coordinate=[&](Vec3 v,CamFace face){const double w=tube.width,h=tube.height;
        if(camIsAngleLike(out.profile.kind))return face==CamFace::Left?h/2-v.y:h+v.z+w/2;
        if(camIsChannelLike(out.profile.kind))return face==CamFace::Left?v.y+h/2:face==CamFace::Top?h+v.z+w/2:1.5*h+w-v.y;
        if(out.profile.kind==CamProfileKind::FlatSteel)return v.z+w/2;
        if(out.profile.kind==CamProfileKind::TSteel)return face==CamFace::Top?v.z+w/2:w+v.y+h/2;
        return face==CamFace::Top?v.z+w/2:face==CamFace::Bottom?1.5*w-v.z:2*w+v.y+(h-2*tube.wallThickness)/2;};
    for(int fi=1;fi<=faceMap_.Extent();++fi) {
        const auto face=TopoDS::Face(faceMap_(fi));BRepAdaptor_Surface surface(face);
        if(surface.GetType()!=GeomAbs_Plane)continue;
        const auto plane=surface.Plane();const auto normal=plane.Axis().Direction();if(std::abs(normal.X())>tol::parallel)continue;
        std::optional<CamFace> mold;
        for(auto f:{CamFace::Left,CamFace::Top,CamFace::Right,CamFace::Bottom,CamFace::Web}) {
            const auto interval=camOpenFaceInterval(out.profile,f);if(!interval)continue;
            const auto sample=evaluateCamSurface(out.profile,{0,(interval.value().first+interval.value().second)/2},f).value();
            if(plane.Distance(gp_Pnt(sample.position.x,sample.position.y,sample.position.z))<tol::roundTrip &&
               std::abs(normal.Y()*sample.normal.y+normal.Z()*sample.normal.z)>1-tol::parallel){mold=f;break;}
        }
        if(!mold)continue;
        const auto outer=BRepTools::OuterWire(face);
        for(TopExp_Explorer wi(face,TopAbs_WIRE);wi.More();wi.Next()) {
            const auto wire=TopoDS::Wire(wi.Current());const bool isOuter=wire.IsSame(outer);
            CutFeature hole;hole.type=FeatureType::FreeformCutout;hole.isClosed=true;hole.boundary2D.isClosed=hole.boundary3D.isClosed=true;
            for(BRepTools_WireExplorer walker(wire);walker.More();walker.Next()) {
                const auto edge=walker.Current();if(BRep_Tool::Degenerated(edge))continue;
                const auto sampled=sampleEdge(edge,tol::chordCut/4,tol::maxSegment);if(sampled.isErr())return Out::err(sampled.error().message);
                SourceCurve c{"occt:edge:"+std::to_string(edgeFaceMap_.FindIndex(edge)),"",sampled.value(),mold};
                auto &e=std::get<SourceEdge3D>(c.geometry);
                const double a=coordinate(e.samples.front(),*mold),b=coordinate(e.samples.back(),*mold);
                if(isOuter) {
                    // Longitudinal material boundaries are not end cuts.
                    if(std::abs(a-b)<=tol::coincident)continue;
                    std::optional<int> capEnd;
                    for(TopTools_ListIteratorOfListOfShape adjacent(edgeFaceMap_.FindFromKey(edge));adjacent.More();adjacent.Next()) {
                        const auto cap=TopoDS::Face(adjacent.Value());BRepAdaptor_Surface capSurface(cap);
                        if(capSurface.GetType()!=GeomAbs_Plane)continue;
                        double nx=capSurface.Plane().Axis().Direction().X();if(cap.Orientation()==TopAbs_REVERSED)nx=-nx;
                        if(std::abs(nx)>tol::parallel)capEnd=nx<0?0:1;
                    }
                    if(!capEnd)return Out::err("Open transverse edge has no adjacent end cap");
                    const int end=*capEnd;
                    if(a>b){std::reverse(e.samples.begin(),e.samples.end());std::reverse(e.parameters.begin(),e.parameters.end());}
                    pieces.push_back({std::move(c),std::min(a,b),std::max(a,b),end});
                } else {
                    for(const auto &v:e.samples)if(hole.boundary3D.points.empty()||(v-hole.boundary3D.points.back()).length()>tol::parallel){hole.boundary3D.points.push_back(v);hole.boundary2D.points.push_back({v.x,coordinate(v,*mold)});}
                    hole.sourceCurves.curves.push_back(std::move(c));
                }
            }
            if(!isOuter&&!hole.sourceCurves.curves.empty()) {
                hole.axialPosition=hole.boundary3D.points.front().x;holes.push_back(std::move(hole));
            }
        }
    }
    // Fit each actual end plane x = intercept + ky*y + kz*z.
    std::array<std::array<double,3>,2> planes{};
    for(int end=0;end<2;++end) {
        double a[3][4]{};int count=0;
        for(const auto &piece:pieces)if(piece.end==end)for(auto v:std::get<SourceEdge3D>(piece.curve.geometry).samples) {
            const double row[3]{1,v.y,v.z};for(int i=0;i<3;++i){for(int j=0;j<3;++j)a[i][j]+=row[i]*row[j];a[i][3]+=row[i]*v.x;}++count;
        }
        if(count<3)return Out::err("Missing actual open end edges");
        for(int i=0;i<3;++i) {
            int pivot=i;for(int j=i+1;j<3;++j)if(std::abs(a[j][i])>std::abs(a[pivot][i]))pivot=j;
            if(std::abs(a[pivot][i])<tol::parallel)return Out::err("Degenerate open end plane");
            for(int k=i;k<4;++k)std::swap(a[pivot][k],a[i][k]);const double divisor=a[i][i];for(int k=i;k<4;++k)a[i][k]/=divisor;
            for(int j=0;j<3;++j)if(i!=j){const double factor=a[j][i];for(int k=i;k<4;++k)a[j][k]-=factor*a[i][k];}
        }
        for(int i=0;i<3;++i)planes[end][i]=a[i][3];
    }
    out.profile.lengthMm=planes[1][0]-planes[0][0];
    out.profile.beginMiterDeg=std::atan(planes[0][1])*180/M_PI;out.profile.beginBevelDeg=std::atan(planes[0][2])*180/M_PI;
    out.profile.endMiterDeg=std::atan(planes[1][1])*180/M_PI;out.profile.endBevelDeg=std::atan(planes[1][2])*180/M_PI;
    if(camProfilePerimeter(out.profile).isErr())return Out::err("Invalid recovered open end-plane recipe");
    std::sort(pieces.begin(),pieces.end(),[](const auto &a,const auto &b){return a.end!=b.end?a.end<b.end:a.s0<b.s0;});
    for(const auto &piece:pieces) {
        if(out.features.features.empty() || out.features.features.back().axialPosition!=(piece.end?tube.length:0) ||
           (camIsDisjointOpenProfile(out.profile.kind)&&out.features.features.back().sourceCurves.curves.back().face!=piece.curve.face)) {
            CutFeature f;const auto &cp=out.profile;const bool tilted=std::abs(piece.end?cp.endMiterDeg:cp.beginMiterDeg)>tol::angleDeg||std::abs(piece.end?cp.endBevelDeg:cp.beginBevelDeg)>tol::angleDeg;
            f.type=tilted?FeatureType::AngledEndCut:FeatureType::StraightEndCut;f.axialPosition=piece.end?tube.length:0;f.isClosed=false;f.boundary2D.isClosed=f.boundary3D.isClosed=false;out.features.features.push_back(std::move(f));
        }
        auto &f=out.features.features.back();f.sourceCurves.curves.push_back(piece.curve);
        for(auto v:std::get<SourceEdge3D>(piece.curve.geometry).samples)if(f.boundary3D.points.empty()||(v-f.boundary3D.points.back()).length()>tol::parallel){f.boundary3D.points.push_back(v);f.boundary2D.points.push_back({v.x,coordinate(v,*piece.curve.face)});}
    }
    for(auto &h:holes)out.features.features.push_back(std::move(h));
    for(std::size_t i=0;i<out.features.features.size();++i)out.features.features[i].id=static_cast<int>(i)+1;
    return Out::ok(std::move(out));
#else
    return Out::err("OCCT open source extraction unavailable");
#endif
}

Result<std::vector<SourceCurve>, CamPathError> OcctTubeAnalyzer::sourceLoopEdges(
    int loopId, double chordError, double maxSegment) {
    if (loopId<1 || !std::isfinite(chordError) || chordError<=0 ||
        !std::isfinite(maxSegment) || maxSegment<=0)
        return Edges::err(error(CamPathIssue::InvalidGeometry, "Invalid loop or source sampling limits"));
#ifdef LTC_HAS_OCCT
    buildIndex();
    if (loopId>wireMap_.Extent()) return Edges::err(error(CamPathIssue::InvalidGeometry, "Unknown source wire"));
    try {
        const auto wire=TopoDS::Wire(wireMap_(loopId));
        TopTools_IndexedMapOfShape allEdges, wireEdges;
        TopExp::MapShapes(shape_,TopAbs_EDGE,allEdges); TopExp::MapShapes(wire,TopAbs_EDGE,wireEdges);
        std::vector<SourceCurve> curves; std::size_t points=0, visited=0;
        for (BRepTools_WireExplorer walker(wire);walker.More();walker.Next()) {
            const auto &edge=walker.Current(); ++visited;
            if (BRep_Tool::Degenerated(edge)) continue;
            const auto samples=sampleEdge(edge,chordError,maxSegment);
            if (samples.isErr()) return Edges::err(samples.error());
            if (samples.value().samples.size()>pointBudget-points)
                return Edges::err(error(CamPathIssue::LimitExceeded, "Source loop exceeds point budget"));
            points+=samples.value().samples.size();
            const auto key=allEdges.FindIndex(edge);
            if (key<1) return Edges::err(error(CamPathIssue::InvalidIdentity, "Source edge is not in normalized solid"));
            curves.push_back({"occt:edge:"+std::to_string(key),"",samples.value()});
        }
        if (curves.empty() || visited!=static_cast<std::size_t>(wireEdges.Extent()))
            return Edges::err({CamPathIssue::InvalidGeometry, "/source/edges",
                "Incomplete ordered source wire traversal: visited " + std::to_string(visited) +
                ", unique " + std::to_string(wireEdges.Extent())});
        return Edges::ok(std::move(curves));
    } catch (const Standard_Failure &) {
        return Edges::err(error(CamPathIssue::InvalidGeometry, "OCCT source edge evaluation failed"));
    }
#else
    return Edges::err(error(CamPathIssue::UnsupportedProducer, "OCCT source edges are unavailable"));
#endif
}
} // namespace ltc
