#include "process_differentiation.h"
#include "cam_surface.h"
#include "tolerances.h"
#include <algorithm>
#include <cmath>
#include <limits>
namespace ltc {
namespace {
struct Zone {double low,high;bool thick;};
double coordinate(const CamProfile &p,Vec3 v,CamFace f) {
  if(camIsAngleLike(p.kind))return f==CamFace::Left?p.heightMm/2-v.y:p.heightMm+v.z+p.widthMm/2;
  if(camIsChannelLike(p.kind))return f==CamFace::Left?v.y+p.heightMm/2:f==CamFace::Top?p.heightMm+v.z+p.widthMm/2:1.5*p.heightMm+p.widthMm-v.y;
  if(p.kind==CamProfileKind::FlatSteel)return v.z+p.widthMm/2;
  if(p.kind==CamProfileKind::TSteel)return f==CamFace::Top?v.z+p.widthMm/2:p.widthMm+v.y+p.heightMm/2;
  if(f==CamFace::Top)return v.z+p.widthMm/2;
  if(f==CamFace::Bottom)return p.widthMm+p.widthMm/2-v.z;
  return 2*p.widthMm+v.y+(p.heightMm-2*p.wallMm)/2;
}
std::vector<Zone> zones(const CamProfile &p,const ProcessLabelsConfig &c) {
  const double w=p.widthMm,h=p.heightMm;
  if(camIsAngleLike(p.kind)){const double e=std::min(c.angleBoundaryMm,.45*std::min(w,h));return {{0,h-e,false},{h-e,h+e,true},{h+e,h+w,false}};}
  if(camIsChannelLike(p.kind)){const bool hot=(p.kind==CamProfileKind::HotRolledChannel||p.cornerRadiusMm>0);const double b=std::min(hot?c.hotRolledUBoundaryMm:c.uBoundaryMm,.45*w),a=std::min(hot?c.hotRolledUWingMm:c.uWingMm,.45*h);
    return {{0,h-a,false},{h-a,h+b,true},{h+b,h+w-b,false},{h+w-b,h+w+a,true},{h+w+a,2*h+w,false}};}
  if(p.kind==CamProfileKind::FlatSteel)return {{0,w,false}};
  const double root=hBeamRootZoneWidthMm(p,c,false),half=root/2;
  if(p.kind==CamProfileKind::TSteel) {
    return {{0,w/2-half,false},{w/2-half,w/2+half,true},{w/2+half,w,false},{w,w+h-p.wallMm,false}};
  }
  std::vector<Zone> out;
  for(double base:{0.,w}){out.push_back({base,base+w/2-half,false});out.push_back({base+w/2-half,base+w/2+half,true});out.push_back({base+w/2+half,base+w,false});}
  out.push_back({2*w,2*w+h-2*p.wallMm,false});return out;
}
std::optional<SourceCurve> clip(const CamProfile &p,const SourceCurve &c,const Zone &z) {
  auto out=c;
  if(auto line=std::get_if<SourceLine2D>(&out.geometry)) {
    const auto original=*line;const double ds=original.end.y-original.start.y;
    if(c.face == CamFace::Web) {
      const double sMin = std::min(original.start.y, original.end.y);
      const double sMax = std::max(original.start.y, original.end.y);
      if (sMin >= z.low - tol::roundTrip && sMax <= z.high + tol::roundTrip) return out;
    }
    if(std::abs(ds)<=tol::parallel)return std::nullopt;
    double a=(z.low-original.start.y)/ds,b=(z.high-original.start.y)/ds;if(a>b)std::swap(a,b);
    a=std::max(0.,a);b=std::min(1.,b);if(b-a<=tol::parallel)return std::nullopt;
    line->start=original.start+(original.end-original.start)*a;line->end=original.start+(original.end-original.start)*b;
    if((line->end - line->start).length() <= tol::coincident * 1.5) return std::nullopt;
  } else if(auto edge=std::get_if<SourceEdge3D>(&out.geometry)) {
    if(!c.face)throw LayerError("Open CAD cutoff is missing its mold face");
    const auto original=*edge;
    if(*c.face == CamFace::Web && original.samples.size() >= 2) {
      double sMin = std::numeric_limits<double>::infinity();
      double sMax = -std::numeric_limits<double>::infinity();
      for (const auto &pt : original.samples) {
        const double sv = coordinate(p, pt, *c.face);
        sMin = std::min(sMin, sv);
        sMax = std::max(sMax, sv);
      }
      if (sMin >= z.low - tol::roundTrip && sMax <= z.high + tol::roundTrip) {
        return out;
      }
    }
    edge->samples.clear();edge->parameters.clear();
    for(std::size_t i=1;i<original.samples.size();++i) {
      const auto v=original.samples[i-1],d=original.samples[i]-v;
      const double s=coordinate(p,v,*c.face),ds=coordinate(p,original.samples[i],*c.face)-s;
      if(std::abs(ds)<=tol::parallel)continue;
      double a=(z.low-s)/ds,b=(z.high-s)/ds;if(a>b)std::swap(a,b);a=std::max(0.,a);b=std::min(1.,b);if(b-a<=tol::parallel)continue;
      const auto add=[&](double t){const auto xyz=v+d*t;const double param=original.parameters[i-1]+(original.parameters[i]-original.parameters[i-1])*t;
        if(edge->samples.empty()||(edge->samples.back()-xyz).length()>tol::coincident*1.5){edge->samples.push_back(xyz);edge->parameters.push_back(param);}};
      add(a);add(b);
    }
    if(edge->samples.size()<2)return std::nullopt;
    const double sSpan = std::abs(coordinate(p, edge->samples.back(), *c.face) - coordinate(p, edge->samples.front(), *c.face));
    const double xSpan = std::abs(edge->samples.back().x - edge->samples.front().x);
    if(std::hypot(xSpan, sSpan) <= tol::coincident * 1.5) return std::nullopt;
  } else throw LayerError("Unsupported canonical cutoff primitive for process differentiation");
  return out;
}
}
double hBeamRootZoneWidthMm(const CamProfile &p, const ProcessLabelsConfig &config, bool forceCustomFormula) {
  const double w = std::max(0.0, p.widthMm);
  const double d = effectiveWebThicknessMm(p);
  const double r = std::max(0.0, p.cornerRadiusMm);
  const bool useCustom = forceCustomFormula || config.hBeamCustom;
  const double raw = useCustom
      ? (d + config.hBeamCoeffN * r + 2.0 * config.hBeamExtraXMm)
      : (r >= 0.5 * d ? 2.0 * d : d + r);
  return std::clamp(raw, 0.0, 0.85 * w);
}
bool applyProcessDifferentiation(LibraryPart &source,LayerPart &binding,const ProcessLabelsConfig &config) {
  if(!source.profile.isOpenProfile())return false;
  for(double v:{config.hBeamCoeffN,config.hBeamExtraXMm,config.hotRolledUBoundaryMm,config.hotRolledUWingMm,config.uBoundaryMm,config.uWingMm,config.angleBoundaryMm})
    if(!std::isfinite(v)||v<0)throw LayerError("Process label distances and coefficients must be finite and nonnegative");
  if(source.appliedProcessLabels==config)return false;
  if(binding.epoch==std::numeric_limits<std::uint64_t>::max()||binding.craftRevision==std::numeric_limits<std::uint64_t>::max()||source.geometryRevision==std::numeric_limits<std::uint64_t>::max())throw LayerError("Process differentiation revision capacity reached");
  if(source.id!=binding.id||source.features.features.size()!=binding.contours.size())throw LayerError("Process differentiation source registry mismatch");
  auto next=source;auto registry=binding;
  if(!next.appliedProcessLabels){next.unsplitFeatures=source.features;next.unsplitBindings=binding.contours;}
  auto cp=next.geometry.drawSpec?next.geometry.drawSpec->camProfile(next.seamAngle):next.geometry.camProfile.value_or(camProfileFor(next.profile,next.seamAngle));
  next.features.features.clear();registry.contours.clear();
  const auto ranges=zones(cp,config);
  int id=1;
  for(const auto &original:next.unsplitFeatures.features) {
    const auto bi=std::find_if(next.unsplitBindings.begin(),next.unsplitBindings.end(),[&](const auto &b){return b.localId==std::to_string(original.id);});
    if(bi==next.unsplitBindings.end())throw LayerError("Canonical contour binding missing");
    const auto append=[&](CutFeature f,LayerBinding b){f.id=id++;b.localId=std::to_string(f.id);next.features.features.push_back(std::move(f));registry.contours.push_back(std::move(b));};
    if(!original.isEndCut()){append(original,*bi);continue;}
    for(const auto &zone:ranges) {
      CutFeature f=original;f.sourceCurves.curves.clear();f.boundary2D.points.clear();f.boundary3D.points.clear();
      for(const auto &c:original.sourceCurves.curves)if(auto piece=clip(cp,c,zone)) {
        if(const auto l=std::get_if<SourceLine2D>(&piece->geometry)) {
          if(!piece->face)throw LayerError("Canonical open cutoff face missing");
          for(auto uv:{l->start,l->end})if(f.boundary2D.points.empty()||(uv-f.boundary2D.points.back()).length()>tol::parallel){f.boundary2D.points.push_back(uv);f.boundary3D.points.push_back(evaluateCamSurface(cp,{uv.x,uv.y},piece->face).value().position);}
        } else {const auto &e=std::get<SourceEdge3D>(piece->geometry);for(auto xyz:e.samples)if(f.boundary3D.points.empty()||(xyz-f.boundary3D.points.back()).length()>tol::parallel){f.boundary3D.points.push_back(xyz);f.boundary2D.points.push_back({xyz.x,coordinate(cp,xyz,*piece->face)});}}
        f.sourceCurves.curves.push_back(std::move(*piece));
      }
      if(f.sourceCurves.curves.empty())continue;
      auto b=*bi;b.layerId=zone.thick?layerId(2):bi->layerId;append(std::move(f),b);
    }
  }
  ++registry.epoch;++next.geometryRevision;++registry.craftRevision;next.craft={};next.craft.epoch=registry.epoch;
  for(auto &f:next.features.features)f.sourceCurves.contour={next.id,registry.epoch,std::to_string(f.id)};
  next.appliedProcessLabels=config;source=std::move(next);binding=std::move(registry);return true;
}
}
