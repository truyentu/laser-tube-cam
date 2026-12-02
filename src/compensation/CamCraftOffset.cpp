#include "CamCraftGeometry.h"
#include <core/cam_surface.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace ltc::craftdetail {
namespace {
using Curve=Result<ChartCurve,CamPathError>;
Curve parallel(const ChartCurve &source,double distance) {
    auto out=source;bool collapsed=false;
    std::visit([&](auto &c) {
        if constexpr(requires {c.radiusMm;}) {
            const double radius=c.radiusMm-distance*(c.sweepDeg>0?1:-1);
            if(!std::isfinite(radius)||radius<=tol::coincident){collapsed=true;return;}
            const auto center=xy(c.center);
            c.start.chart=chart(center+(xy(c.start.chart)-center)*(radius/c.radiusMm));
            c.end.chart=chart(center+(xy(c.end.chart)-center)*(radius/c.radiusMm));c.radiusMm=radius;
        } else {
            const auto shift=left(tangent(source,0))*distance;
            c.start.chart=chart(xy(c.start.chart)+shift);c.end.chart=chart(xy(c.end.chart)+shift);
        }
    },out);
    if(collapsed)return Curve::err(error(CamPathIssue::InvalidGeometry,"Offset collapses arc"));
    return Curve::ok(std::move(out));
}
Result<Vec2,CamPathError> join(const ChartCurve &a,const ChartCurve &b,Vec2 sourceVertex) {
    using Out=Result<Vec2,CamPathError>;
    if((point(a,1)-point(b,0)).length()<=tol::coincident)return Out::ok(point(a,1));
    const auto candidates=intersections(a,b);double best=std::numeric_limits<double>::infinity();Vec2 selected;
    for(auto p:candidates) {const double d=(p-sourceVertex).length();if(std::isfinite(d)&&d<best){best=d;selected=p;}}
    if(!std::isfinite(best))return Out::err(error(CamPathIssue::InvalidGeometry,"Offset join has no finite intersection"));
    return Out::ok(selected);
}
SourceCurve trim(const CamPathSegment &s,const ChartCurve &parallel,Vec2 a,Vec2 b) {
    SourceCurve source;source.sourceKey=s.sourceKey;source.geometry=SourceLine2D{a,b};
    if(const auto *arc=std::get_if<ChartArc>(&parallel)) {
        double sweep=arc->sweepDeg;
        if(std::abs(sweep)<360-tol::angleDeg) {
            const auto u=a-xy(arc->center),v=b-xy(arc->center);sweep=std::atan2(cross(u,v),u.dot(v))*180/std::numbers::pi;
            if(arc->sweepDeg>0&&sweep<=tol::angleDeg)sweep+=360;
            if(arc->sweepDeg<0&&sweep>=-tol::angleDeg)sweep-=360;
        }
        source.geometry=SourceArc2D{a,b,xy(arc->center),arc->radiusMm,sweep};
    }
    return source;
}
Check periodicOffset(const CamPart &part,CamContourPath &path,double distance,bool inward,bool trimConsumed) {
    const auto delta=closureDelta(path);const double scrap=cutoffScrapSign(part,path);
    const double nx=left(tangent(path.segments.front().curve,0)).x;
    if(std::abs(delta.x)>tol::roundTrip || std::abs(nx)<=tol::parallel)
        return Check::err(error(CamPathIssue::UnsupportedProducer,"Ambiguous periodic cutoff offset"));
    const double signedDistance=distance*(scrap*nx>0?1:-1)*(inward?-1:1);
    auto basis=path;
    std::vector<ChartCurve> curves;std::vector<Vec2> vertices;
    for(const auto &s:path.segments) {
        auto p=parallel(s.curve,signedDistance);if(p.isErr())return Check::err(p.error());curves.push_back(p.takeValue());
    }
    std::size_t work=0;
    for(;;) {
      if(curves.size()>budget-work)return Check::err(error(CamPathIssue::LimitExceeded,"Periodic offset trim work budget exceeded"));
      work+=curves.size();vertices.clear();
      for(std::size_t i=0;i<curves.size();++i) {
        auto next=curves[(i+1)%curves.size()];
        if(i+1==curves.size())std::visit([&](auto &c){
            c.start.chart=chart(xy(c.start.chart)+delta);c.end.chart=chart(xy(c.end.chart)+delta);
            if constexpr(requires {c.center;})c.center=chart(xy(c.center)+delta);
        },next);
        const auto p=join(curves[i],next,point(basis.segments[i].curve,1));
        if(p.isErr())return Check::err(p.error());vertices.push_back(p.value());
      }
      std::size_t consumed=curves.size();
      for(std::size_t i=0;i<curves.size();++i) {
          const auto a=i?vertices[i-1]:vertices.back()-delta,b=vertices[i];
          if(std::holds_alternative<ChartLine>(curves[i])&&(b-a).dot(tangent(basis.segments[i].curve,0))<=tol::coincident){consumed=i;break;}
      }
      if(consumed==curves.size())break;
      if(!trimConsumed||curves.size()<=3)return Check::err(error(CamPathIssue::InvalidGeometry,"Periodic offset reverses/collapses an edge"));
      // At an extended miter corner the offset intersection can consume one
      // or more sampled spans. Remove only their parallel supports, then
      // recompute the neighboring intersection; never emit reversed motion.
      curves.erase(curves.begin()+consumed);basis.segments.erase(basis.segments.begin()+consumed);
    }
    auto out=path;out.segments.clear();
    for(std::size_t i=0;i<curves.size();++i) {
        const auto a=i?vertices[i-1]:vertices.back()-delta,b=vertices[i];
        const auto pieces=rebuild(part.profile,basis.segments[i],trim(basis.segments[i],curves[i],a,b));
        if(pieces.isErr())return Check::err(pieces.error());
        if(pieces.value().size()>budget-out.segments.size())return Check::err(error(CamPathIssue::LimitExceeded,"Periodic offset exceeds segment budget"));
        for(const auto &s:pieces.value())out.segments.push_back(s);
    }
    const auto valid=validateSimple(out);if(valid.isErr())return valid;path=std::move(out);return Check::ok(true);
}
Check contractible(const CamProfile &profile,CamContourPath &path,double distance,CompensationCorner corner,bool trimConsumed=false) {
    const auto simple=validateSimple(path);if(simple.isErr())return simple;
    const double originalArea=area(path);if(std::abs(originalArea)<=tol::coincident*tol::coincident)
        return Check::err(error(CamPathIssue::InvalidGeometry,"Offset needs nondegenerate bounded area"));
    auto basis=path;
    std::vector<ChartCurve> curves;std::vector<Vec2> vertices;std::vector<bool> rounded;
    std::size_t work=0;
    for(;;) {
        if(basis.segments.size()>budget-work)return Check::err(error(CamPathIssue::LimitExceeded,"Offset trim work budget exceeded"));
        work+=basis.segments.size();
        curves.clear();vertices.clear();rounded.clear();
        for(const auto &s:basis.segments){auto p=parallel(s.curve,distance);if(p.isErr())return Check::err(p.error());curves.push_back(p.takeValue());}
        for(std::size_t i=0;i<curves.size();++i) {
            const auto j=(i+1)%curves.size();
            const bool round=corner==CompensationCorner::Round &&
                cross(tangent(basis.segments[i].curve,1),tangent(basis.segments[j].curve,0))*distance < -tol::parallel;
            rounded.push_back(round);
            if(round){vertices.push_back(point(curves[i],1));continue;}
            const auto p=join(curves[i],curves[j],point(basis.segments[i].curve,1));
            if(p.isErr())return Check::err(p.error());vertices.push_back(p.value());
        }
        std::size_t consumed=curves.size();
        for(std::size_t i=0;i<curves.size();++i) {
            const auto previous=(i+curves.size()-1)%curves.size();
            const auto a=rounded[previous]?point(curves[i],0):vertices[previous],b=vertices[i];
            if(std::holds_alternative<ChartLine>(curves[i])&&(b-a).dot(tangent(basis.segments[i].curve,0))<=tol::coincident){consumed=i;break;}
        }
        if(consumed==curves.size())break;
        if(!trimConsumed||curves.size()<=3)
            return Check::err(error(CamPathIssue::InvalidGeometry,"Offset reverses/collapses edge"));
        basis.segments.erase(basis.segments.begin()+static_cast<std::ptrdiff_t>(consumed));
    }
    CamContourPath out=path;out.segments.clear();
    for(std::size_t i=0;i<curves.size();++i) {
        const auto previous=(i+curves.size()-1)%curves.size();
        const auto a=rounded[previous]?point(curves[i],0):vertices[previous],b=vertices[i];
        const auto source=trim(basis.segments[i],curves[i],a,b);auto pieces=rebuild(profile,basis.segments[i],source);
        if(pieces.isErr())return Check::err(pieces.error());
        if(pieces.value().size()>budget-out.segments.size())return Check::err(error(CamPathIssue::LimitExceeded,"Offset exceeds segment budget"));
        for(auto &s:pieces.takeValue())out.segments.push_back(std::move(s));
        if(rounded[i]) {
            const auto j=(i+1)%curves.size();const auto center=point(basis.segments[i].curve,1);
            const auto end=point(curves[j],0),u=b-center,v=end-center;
            const double sweep=std::atan2(cross(u,v),u.dot(v))*180/std::numbers::pi;
            SourceCurve arc{basis.segments[i].sourceKey,"",SourceArc2D{b,end,center,std::abs(distance),sweep}};
            auto joinPieces=rebuild(profile,basis.segments[i],arc);
            if(joinPieces.isErr())return Check::err(joinPieces.error());
            if(joinPieces.value().size()>budget-out.segments.size())return Check::err(error(CamPathIssue::LimitExceeded,"Round join exceeds segment budget"));
            for(auto &s:joinPieces.takeValue())out.segments.push_back(std::move(s));
        }
    }
    if(area(out)*originalArea<=0)return Check::err(error(CamPathIssue::InvalidGeometry,"Offset changes winding/collapses"));
    const auto valid=validateSimple(out);if(valid.isErr())return valid;path=std::move(out);return Check::ok(true);
}
}
Check offset(const CamPart &part,CamContourPath &path,ContourKind kind,const CompensationIntent &intent) {
    // GP-04 is active even at zero kerf, and must precede the neutral return.
    if(intent.allowExtended){
        const bool combined=kind==ContourKind::Hole&&!path.innerWallProjection.empty();
        const auto r=extended(part,path,kind,intent);if(r.isErr()||combined)return r;
    }
    if(intent.distance<=0)return Check::ok(true); // exact explicit zero; do not erase small positive offsets
    const auto cIt=part.craft.contours.find(path.contour.localId);
    const bool hasPolygonizedSpecial=cIt!=part.craft.contours.end()&&
        (cIt->second.innerContour.has_value()||cIt->second.intersectHole.has_value()||
         cIt->second.weldseam.has_value()||cIt->second.splicing.has_value());
    const bool inward=intent.side==CompensationSide::Inward||(intent.side==CompensationSide::Automatic&&kind==ContourKind::Hole);
    if(!path.closed&&camIsOpenProfile(part.profile)) {
        // Translate toward axial scrap, joining only incident mold faces.
        const double dx=intent.distance*cutoffScrapSign(part,path)*(inward?-1:1);
        for(auto &s:path.segments)std::visit([&](auto &c){c.start.chart.xMm+=dx;c.end.chart.xMm+=dx;if constexpr(requires {c.center;})c.center.xMm+=dx;},s.curve);
        return Check::ok(true);
    }
    if(!path.closed) {
        // Open Part-Corrected cut chain on closed tube: single-sided normal offset along chain
        CamContourPath out = path;
        out.segments.clear();
        const double sign = inward ? 1.0 : -1.0;
        Vec2 prevEnd{0.0, 0.0};
        bool hasPrev = false;
        for (const auto &seg : path.segments) {
            const Vec2 a = point(seg.curve, 0.0);
            const Vec2 b = point(seg.curve, 1.0);
            const Vec2 tan = tangent(seg.curve, 0.5);
            const Vec2 nrm = left(tan).normalized() * (intent.distance * sign);
            Vec2 sa = a + nrm;
            const Vec2 sb = b + nrm;
            if (hasPrev && (sa - prevEnd).length() > tol::coincident) {
                SourceCurve join;
                join.sourceKey = seg.sourceKey + ":comp_join";
                join.geometry = SourceLine2D{prevEnd, sa};
                auto jp = camdetail::splitPrimitive(part.profile, join, seg.role);
                if (jp.isErr()) return Check::err(jp.error());
                for (auto &p : jp.takeValue()) out.segments.push_back(std::move(p));
            } else if (hasPrev) {
                sa = prevEnd;
            }
            SourceCurve shifted;
            shifted.sourceKey = seg.sourceKey + ":comp";
            if (const auto *arc = std::get_if<ChartArc>(&seg.curve)) {
                const double rNew = arc->radiusMm + intent.distance * sign * (arc->sweepDeg > 0 ? -1.0 : 1.0);
                if (rNew <= tol::coincident)
                    return Check::err(error(CamPathIssue::InvalidGeometry, "Open arc collapses under compensation"));
                const Vec2 cxy = xy(arc->center);
                const Vec2 u0 = (a - cxy).normalized();
                const Vec2 u1 = (b - cxy).normalized();
                sa = cxy + u0 * rNew;
                const Vec2 sbArc = cxy + u1 * rNew;
                shifted.geometry = SourceArc2D{sa, sbArc, cxy, rNew, arc->sweepDeg};
                auto pcs = camdetail::splitPrimitive(part.profile, shifted, seg.role);
                if (pcs.isErr()) return Check::err(pcs.error());
                for (auto &p : pcs.takeValue()) out.segments.push_back(std::move(p));
                prevEnd = sbArc;
            } else {
                shifted.geometry = SourceLine2D{sa, sb};
                auto pcs = camdetail::splitPrimitive(part.profile, shifted, seg.role);
                if (pcs.isErr()) return Check::err(pcs.error());
                for (auto &p : pcs.takeValue()) out.segments.push_back(std::move(p));
                prevEnd = sb;
            }
            hasPrev = true;
        }
        if (out.segments.empty())
            return Check::err(error(CamPathIssue::InvalidGeometry, "Open compensation produced empty path"));
        path = std::move(out);
        path.closed = false;
        return Check::ok(true);
    }
    if(closureDelta(path).length()>tol::roundTrip)return periodicOffset(part,path,intent.distance,inward,intent.allowExtended||hasPolygonizedSpecial);
    const double signedDistance=intent.distance*(inward?1:-1)*(area(path)>0?1:-1);
    return contractible(part.profile,path,signedDistance,intent.corner,hasPolygonizedSpecial);
}
} // namespace ltc::craftdetail
