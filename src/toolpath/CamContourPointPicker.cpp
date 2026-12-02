#include "CamContourPointPicker.h"
#include <core/cam_surface.h>
#include <core/cam_path_validation.h>
#include <core/tolerances.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
namespace ltc {
namespace {
double curveLength(const ChartCurve &curve) {
    return std::visit([](const auto &c){
        if constexpr(requires {c.radiusMm;})return c.radiusMm*std::abs(c.sweepDeg)*std::numbers::pi/180;
        else return std::hypot(c.end.chart.xMm-c.start.chart.xMm,c.end.chart.sMm-c.start.chart.sMm);
    },curve);
}
ChartPoint chartAt(const ChartCurve &curve,double t) {
    return std::visit([&](const auto &c)->ChartPoint {
        if(t<=0)return c.start.chart;if(t>=1)return c.end.chart;
        if constexpr(requires {c.center;}) {
            const double a=c.sweepDeg*t*std::numbers::pi/180,x=c.start.chart.xMm-c.center.xMm,s=c.start.chart.sMm-c.center.sMm;
            return {c.center.xMm+x*std::cos(a)-s*std::sin(a),c.center.sMm+x*std::sin(a)+s*std::cos(a)};
        } else return {c.start.chart.xMm+(c.end.chart.xMm-c.start.chart.xMm)*t,c.start.chart.sMm+(c.end.chart.sMm-c.start.chart.sMm)*t};
    },curve);
}
bool finite(Vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
}
std::optional<CamContourPointHit> projectPointToCamContours(const CamPart &part,const CamSourcePaths &paths,Vec3 picked,double tolerance,std::optional<ContourRef> preferred) {
    if(!finite(picked)||!std::isfinite(tolerance)||tolerance<0||paths.partId!=part.id||paths.profile!=part.profile)return {};
    std::optional<CamContourPointHit> best;double bestSquared=std::numeric_limits<double>::infinity();std::size_t evaluations=0;
    for(const auto &path:paths.paths) {
        if(preferred&&path.contour!=*preferred)continue;
        const auto contour=std::find_if(part.contours.begin(),part.contours.end(),[&](const auto &c){return c.ref==path.contour;});
        if(contour==part.contours.end()||!contour->enabled||contour->kind==ContourKind::Mark||path.intent!=LayerIntent::Cut)continue;
        double total=0;for(const auto &s:path.segments)if(s.role==CamPathRole::Cut||s.role==CamPathRole::MicrojointGap)total+=curveLength(s.curve);
        if(!std::isfinite(total)||total<=tol::coincident)continue;
        double base=0;
        for(const auto &segment:path.segments) {
            if(segment.role!=CamPathRole::Cut&&segment.role!=CamPathRole::MicrojointGap)continue;
            if(validateChartCurve(part.profile,segment.curve).isErr())return {};
            const double size=curveLength(segment.curve);
            const auto face=std::visit([](const auto &c){return c.start.face;},segment.curve);
            auto objective=[&](double t) {
                ++evaluations;
                const auto surface=evaluateCamSurface(part.profile,chartAt(segment.curve,t),face);
                if(surface.isErr())return std::numeric_limits<double>::infinity();
                const auto d=surface.value().position-picked;const double squared=d.dot(d);
                if(squared<bestSquared) {
                    bestSquared=squared;double at=base+t*size;
                    if(path.closed&&total-at<=1e-10)at=0;
                    const double ratio=std::min(at/total,std::nextafter(1.,0.));
                    best=CamContourPointHit{path.contour,at,ratio,std::sqrt(squared),surface.value().position};
                }
                return squared;
            };
            double turns=size*camTransverseCurvatureMax(part.profile);
            if(const auto *a=std::get_if<ChartArc>(&segment.curve))turns+=std::abs(a->sweepDeg)*std::numbers::pi/180;
            if(!std::isfinite(turns)||turns>1000)return {};
            const int count=std::max(32,static_cast<int>(std::ceil(turns*16)));
            std::vector<double> values;values.reserve(count+1);
            for(int k=0;k<=count;++k)values.push_back(objective(static_cast<double>(k)/count));
            // Bracket every sampled minimum, then minimize on the exact surface
            // curve, never on a chord approximation of the rendered wire.
            for(int k=0;k<=count;++k)if((k==0||values[k]<=values[k-1])&&(k==count||values[k]<=values[k+1])) {
                double lo=static_cast<double>(std::max(0,k-1))/count,hi=static_cast<double>(std::min(count,k+1))/count;
                constexpr double golden=.6180339887498948482;
                double a=hi-golden*(hi-lo),b=lo+golden*(hi-lo),fa=objective(a),fb=objective(b);
                for(int step=0;step<72;++step) {
                    if(fa<fb){hi=b;b=a;fb=fa;a=hi-golden*(hi-lo);fa=objective(a);}
                    else {lo=a;a=b;fa=fb;b=lo+golden*(hi-lo);fb=objective(b);}
                }
                objective((lo+hi)/2);
            }
            base+=size;if(evaluations>1000000)return {};
        }
    }
    if(!best||best->distance3DMm>tolerance)return {};
    return best;
}
}
