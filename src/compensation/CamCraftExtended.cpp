#include "CamCraftGeometry.h"
#include <core/cam_surface.h>
#include <algorithm>
#include <cmath>
#include <numbers>

namespace ltc::craftdetail {
namespace {
using Polygon=std::vector<Vec2>;
double polygonArea(const Polygon &p) {double a=0;for(std::size_t i=0;i<p.size();++i)a+=cross(p[i],p[(i+1)%p.size()]);return a/2;}
bool inside(const Polygon &p,Vec2 v) {
    bool in=false;
    for(std::size_t i=0,j=p.size()-1;i<p.size();j=i++)
        if((p[i].y>v.y)!=(p[j].y>v.y) && v.x<(p[j].x-p[i].x)*(v.y-p[i].y)/(p[j].y-p[i].y)+p[i].x)in=!in;
    return in;
}
Polygon clean(Polygon p) {
    Polygon out;for(auto v:p)if(out.empty()||(v-out.back()).length()>tol::coincident)out.push_back(v);
    if(out.size()>1&&(out.front()-out.back()).length()<=tol::coincident)out.pop_back();
    return out;
}
Result<Polygon,CamPathError> polygon(const CamContourPath &path) {
    Polygon out;
    for(const auto &s:path.segments) {
        int n=1;if(const auto *arc=std::get_if<ChartArc>(&s.curve)) {
            const double angle=2*std::acos(std::clamp(1-tol::chordCut/(4*arc->radiusMm),-1.,1.));
            n=std::max(1,static_cast<int>(std::ceil(std::abs(arc->sweepDeg)*std::numbers::pi/180/angle)));
        }
        if(n>4096||out.size()+n>4096)return Result<Polygon,CamPathError>::err(error(CamPathIssue::LimitExceeded,"Wall envelope sampling budget exceeded"));
        for(int i=0;i<n;++i)out.push_back(point(s.curve,static_cast<double>(i)/n));
    }
    return Result<Polygon,CamPathError>::ok(clean(std::move(out)));
}
Result<Polygon,CamPathError> envelope(const Polygon &a,const Polygon &b,bool unite) {
    using Out=Result<Polygon,CamPathError>;
    if(a.size()<3||b.size()<3)return Out::err(error(CamPathIssue::InvalidGeometry,"Missing inner-wall polygon"));
    if(a.size()>4096||b.size()>4096||a.size()*b.size()>4000000)
        return Out::err(error(CamPathIssue::LimitExceeded,"Wall envelope intersection work budget exceeded"));
    const auto occupied=[&](Vec2 p){return unite?(inside(a,p)||inside(b,p)):(inside(a,p)&&inside(b,p));};
    struct Edge{Vec2 a,b;};std::vector<Edge> edges;
    const auto collect=[&](const Polygon &p,const Polygon &q) {
        for(std::size_t i=0;i<p.size();++i) {
            const auto start=p[i],d=p[(i+1)%p.size()]-start;const double n=d.lengthSq();
            if(n<=tol::coincident*tol::coincident)continue;
            std::vector<double> cuts{0,1};
            for(std::size_t j=0;j<q.size();++j) {
                const auto v=q[j],e=q[(j+1)%q.size()]-v;const double det=cross(d,e);
                if(std::abs(det)>tol::parallel*d.length()*e.length()) {
                    const double t=cross(v-start,e)/det,u=cross(v-start,d)/det;
                    if(t>0&&t<1&&u>=-tol::parallel&&u<=1+tol::parallel)cuts.push_back(t);
                } else if(std::abs(cross(v-start,d))/d.length()<=tol::coincident) {
                    for(auto w:{v,v+e}){const double t=(w-start).dot(d)/n;if(t>0&&t<1)cuts.push_back(t);}
                }
            }
            std::sort(cuts.begin(),cuts.end());
            for(std::size_t k=1;k<cuts.size();++k) {
                auto v=start+d*cuts[k-1],w=start+d*cuts[k];if((w-v).length()<=tol::coincident)continue;
                const auto mid=(v+w)*.5,normal=left(d).normalized()*std::min(1e-5,(w-v).length()*1e-3);
                const bool l=occupied(mid+normal),r=occupied(mid-normal);if(l==r)continue;
                if(!l)std::swap(v,w);
                if(std::none_of(edges.begin(),edges.end(),[&](auto edge){return (edge.a-v).length()<=tol::coincident&&(edge.b-w).length()<=tol::coincident;}))edges.push_back({v,w});
            }
        }
    };
    collect(a,b);collect(b,a);
    if(edges.empty())return Out::err(error(CamPathIssue::InvalidGeometry,"Empty wall envelope intersection"));
    Polygon out{edges.front().a};auto end=edges.front().b;edges.erase(edges.begin());
    while((end-out.front()).length()>tol::coincident) {
        out.push_back(end);
        const auto next=std::find_if(edges.begin(),edges.end(),[&](auto e){return (e.a-end).length()<=tol::coincident;});
        if(next==edges.end())return Out::err(error(CamPathIssue::InvalidGeometry,"Disconnected wall envelope"));
        end=next->b;edges.erase(next);
    }
    if(!edges.empty()||out.size()<3||std::abs(polygonArea(out))<=tol::coincident*tol::coincident)
        return Out::err(error(CamPathIssue::InvalidGeometry,"Wall envelope is not one simple closed contour"));
    return Out::ok(std::move(out));
}
Check append(const CamProfile &profile,CamContourPath &out,const CamPathSegment &basis,Vec2 a,Vec2 b) {
    if((b-a).length()<=tol::coincident)return Check::ok(true);
    SourceCurve curve{basis.sourceKey,"",SourceLine2D{a,b}};
    auto pieces=rebuild(profile,basis,curve);if(pieces.isErr())return Check::err(pieces.error());
    if(pieces.value().size()>budget-out.segments.size())return Check::err(error(CamPathIssue::LimitExceeded,"Wall envelope exceeds path budget"));
    for(auto &s:pieces.takeValue()){s.approximationBoundMm=tol::chordCut/2;out.segments.push_back(std::move(s));}
    return Check::ok(true);
}
}
Check extended(const CamPart &part,CamContourPath &path,ContourKind kind,const CompensationIntent &intent) {
    const bool maximum=intent.extendedMode==ExtendedCompensationMode::MaxCutting;
    if(kind==ContourKind::Hole) {
        if(path.innerWallProjection.empty())return Check::ok(true); // perpendicular/parametric bore has no distinct inner envelope
        auto outerPath=path;auto inner=clean(path.innerWallProjection);
        if(intent.distance>0) {
            // Offset both complete bore loops inside the envelope operation.
            // Trimming a tiny chord created by their Boolean intersection
            // would otherwise invert it at the acute lens corner (ADV-W2A-03).
            auto innerPath=path;innerPath.segments.clear();
            for(std::size_t i=0;i<inner.size();++i){auto ok=append(part.profile,innerPath,path.segments.front(),inner[i],inner[(i+1)%inner.size()]);if(ok.isErr())return ok;}
            auto kerf=intent;kerf.allowExtended=false;
            auto ok=offset(part,outerPath,kind,kerf);if(ok.isErr())return ok;
            ok=offset(part,innerPath,kind,kerf);if(ok.isErr())return ok;
            auto projected=polygon(innerPath);if(projected.isErr())return Check::err(projected.error());inner=projected.takeValue();
        }
        auto outer=polygon(outerPath);if(outer.isErr())return Check::err(outer.error());
        auto result=envelope(outer.value(),inner,maximum);if(result.isErr())return Check::err(result.error());
        auto p=result.takeValue();if(polygonArea(p)*area(path)<0)std::reverse(p.begin(),p.end());
        auto out=path;out.segments.clear();
        for(std::size_t i=0;i<p.size();++i){auto ok=append(part.profile,out,path.segments.front(),p[i],p[(i+1)%p.size()]);if(ok.isErr())return ok;}
        path=std::move(out);return Check::ok(true);
    }
    if(kind!=ContourKind::Cutoff)return Check::err(error(CamPathIssue::InvalidGeometry,"Extended compensation requires a cut contour"));
    const double scrap=cutoffScrapSign(part,path);auto out=path;out.segments.clear();
    // C187: saddle/branch cutoffs carry the true inner-wall trace (OCCT innerWallBoundary3D -> chart). Use it as
    // the envelope instead of the flat end bounds so a 2-axis (Y-C) radial cut clears the inner wall too
    // (OD30x1.5 into OD30 at 90 deg: inner trace 6.538 mm deeper than the outer generator at beta = 90 deg).
    // Flat miters / PlaneCut (empty innerWallProjection) keep the exact camEndBounds law below.
    Polygon innerTrace=path.innerWallProjection.empty()?Polygon{}:clean(path.innerWallProjection);
    double perimeter=0.0;
    if(innerTrace.size()>=2){auto per=camProfilePerimeter(part.profile);if(per.isOk())perimeter=per.value();}
    if(perimeter>tol::coincident) {
        for(auto &v:innerTrace)v.y=std::fmod(std::fmod(v.y,perimeter)+perimeter,perimeter);
        std::sort(innerTrace.begin(),innerTrace.end(),[](Vec2 a,Vec2 b){return a.y<b.y;});
        Polygon dedup;
        dedup.reserve(innerTrace.size());
        for(const auto &v:innerTrace) {
            if(!dedup.empty()&&std::abs(v.y-dedup.back().y)<=tol::coincident) {
                const double best=maximum?std::max(-scrap*dedup.back().x,-scrap*v.x):std::min(-scrap*dedup.back().x,-scrap*v.x);
                dedup.back().x=-scrap*best;
            } else dedup.push_back(v);
        }
        while(dedup.size()>1&&(dedup.front().y+perimeter-dedup.back().y)<=tol::coincident) {
            const double best=maximum?std::max(-scrap*dedup.front().x,-scrap*dedup.back().x):std::min(-scrap*dedup.front().x,-scrap*dedup.back().x);
            dedup.front().x=-scrap*best;
            dedup.pop_back();
        }
        innerTrace=std::move(dedup);
    }
    const auto innerXAt=[&](double y)->double {
        double w=std::fmod(std::fmod(y,perimeter)+perimeter,perimeter);
        const auto hi=std::lower_bound(innerTrace.begin(),innerTrace.end(),w,[](Vec2 a,double v){return a.y<v;});
        const Vec2 b=hi==innerTrace.end()?Vec2{innerTrace.front().x,innerTrace.front().y+perimeter}:*hi;
        const Vec2 a=hi==innerTrace.begin()?Vec2{innerTrace.back().x,innerTrace.back().y-perimeter}:*(hi-1);
        const double span=b.y-a.y;
        return span>tol::coincident?a.x+(b.x-a.x)*(w-a.y)/span:a.x;
    };
    const bool useTrace=perimeter>tol::coincident&&innerTrace.size()>=2;
    const auto ext=[&](const CamPathSegment &seg,double t)->Vec2 {
        const auto p=point(seg.curve,t);
        double xi=0.0;
        if(useTrace) xi=innerXAt(p.y);
        else {
            const auto face=camdetail::first(seg.curve).face;
            const auto surface=evaluateCamSurface(part.profile,chart(p),face).value();
            const auto inner=surface.position-surface.normal*part.profile.wallMm;
            const auto bounds=camEndBounds(part.profile,inner.y,inner.z);
            xi=scrap<0?bounds.first:bounds.second;
        }
        const double value=maximum?std::max(-scrap*p.x,-scrap*xi):std::min(-scrap*p.x,-scrap*xi);
        return {-scrap*value,p.y};
    };
    for(const auto &seg:path.segments) {
        const int n=std::max(1,static_cast<int>(std::ceil(length(seg.curve)/1.)));
        if(n>static_cast<int>(budget))return Check::err(error(CamPathIssue::LimitExceeded,"Miter sampling budget exceeded"));
        auto a=ext(seg,0);
        if(!out.segments.empty()){auto ok=append(part.profile,out,seg,point(out.segments.back().curve,1),a);if(ok.isErr())return ok;}
        for(int j=1;j<=n;++j){const auto b=ext(seg,static_cast<double>(j)/n);auto ok=append(part.profile,out,seg,a,b);if(ok.isErr())return ok;a=b;}
    }
    if(path.closed){const auto end=point(out.segments.front().curve,0)+closureDelta(path);auto ok=append(part.profile,out,path.segments.back(),point(out.segments.back().curve,1),end);if(ok.isErr())return ok;}
    path=std::move(out);return Check::ok(true);
}
} // namespace ltc::craftdetail
