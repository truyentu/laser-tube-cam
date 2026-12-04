#include "SourceGeometry.h"
#include <core/tolerances.h>
#include <core/cam_surface.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/IPartBuilder.h>
#include <geometry/api/ISurfaceMapper.h>
#include <recognition/RecognitionStage.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace ltc {
namespace {
void validateRecipe(const PartDrawSpec &spec,double seam) {
  const auto domain=camProfilePerimeter(spec.camProfile(seam));
  if(domain.isErr())throw LayerError(domain.error().message);
  const auto &p=spec.profile;
  if(!std::isfinite(seam)||!std::isfinite(p.length)||!std::isfinite(p.outerRadius)||
     !std::isfinite(p.width)||!std::isfinite(p.height)||!std::isfinite(p.wallThickness)||
     !std::isfinite(p.cornerRadius)||!spec.isValid()||stockSectionKey(p).empty())
    throw LayerError("Invalid parametric source profile");
  if(p.isRectangular()&&std::abs(seam)>tol::parallel)
    throw LayerError("Nonzero rectangular seam has no verified angular adapter");
  for(const auto &h:spec.holes)
    if(!h.through||!std::isfinite(h.x)||!std::isfinite(h.a)||!std::isfinite(h.diameter)||
       !std::isfinite(h.width)||!std::isfinite(h.height))
      throw LayerError("Parametric marking or invalid hole recipe is unsupported");
}

int cutoffSegmentCount(const PartDrawSpec &spec, const AlgorithmAccuracyConfig *accuracy = nullptr) {
  const auto &p=spec.profile;const auto cp=spec.camProfile();
  const auto slope=[](double a){return std::tan(a*M_PI/180);};
  const double stretch=std::sqrt(1+std::max(
      std::pow(slope(cp.beginMiterDeg),2)+std::pow(slope(cp.beginBevelDeg),2),
      std::pow(slope(cp.endMiterDeg),2)+std::pow(slope(cp.endBevelDeg),2)));
  const double curvature=camTransverseCurvatureMax(cp),perimeter=p.perimeter();
  const double step=std::min(tol::maxSegment/(2*stretch),curvature>0?
      std::sqrt(8*(tol::chordCut/4)/(curvature*stretch)):tol::maxSegment);
  double count=std::ceil(perimeter/step);
  if (accuracy && (*accuracy != AlgorithmAccuracyConfig{})) {
    const int minNonLine = std::clamp(accuracy->nonLineSegmentPoints, 4, 2000);
    const int minByAngle = (std::isfinite(accuracy->curvePointAngleDeg) && accuracy->curvePointAngleDeg > 0.05)
        ? static_cast<int>(std::ceil(360.0 / accuracy->curvePointAngleDeg))
        : 8;
    if (curvature > 0.0) {
      count = std::max({count, static_cast<double>(minNonLine), static_cast<double>(minByAngle)});
    }
  }
  if(!std::isfinite(count)||count>250000)throw LayerError("Parametric source exceeds geometry point budget");
  return std::max(8,static_cast<int>(count));
}

CutFeature cutoffFeature(const PartDrawSpec &spec,ISurfaceMapper &mapper,int end,int segments) {
    const auto &p=spec.profile;const auto cp=spec.camProfile();
    const bool tilted=std::abs(end?cp.endMiterDeg:cp.beginMiterDeg)>tol::angleDeg ||
        std::abs(end?cp.endBevelDeg:cp.beginBevelDeg)>tol::angleDeg;
    const double perimeter=p.perimeter();
    CutFeature feature;feature.id=end+1;feature.type=tilted?FeatureType::AngledEndCut:FeatureType::StraightEndCut;
    const auto centers=camEndBounds(cp,0,0);
    feature.origin=FeatureOrigin::Drawn;feature.axialPosition=end?centers.second:centers.first;
    feature.boundary3D.isClosed=true;feature.boundary2D.isClosed=true;
    std::vector<double> boundaries{0, perimeter};
    if (camHasSharpCorners(cp)) boundaries = {0,p.width,p.width+p.height,2*p.width+p.height,perimeter};
    if(!tilted)for (std::size_t i=1;i<boundaries.size();++i)
      feature.sourceCurves.curves.push_back({"parametric:end:"+std::to_string(end)+":side:"+std::to_string(i),
        "",SourceLine2D{{feature.axialPosition,boundaries[i-1]},{feature.axialPosition,boundaries[i]}}});
    // Include every rectangular corner exactly; evenly spaced samples alone
    // could cut across a corner on a short section.
    std::vector<double> arcs;
    for(int i=0;i<=segments;++i)arcs.push_back(perimeter*i/segments);
    if(camHasSharpCorners(cp))for(double arc:{p.width,p.width+p.height,2*p.width+p.height})arcs.push_back(arc);
    std::sort(arcs.begin(),arcs.end());
    arcs.erase(std::unique(arcs.begin(),arcs.end()),arcs.end());
    SourceEdge3D edge;edge.curveKind="parametric-end-plane-3d";edge.approximationBoundMm=tol::chordCut/4;
    for(double arc:arcs) {
      auto xyz=mapper.to3D({feature.axialPosition,arc});
      const auto ends=camEndBounds(cp,xyz.y,xyz.z);xyz.x=end?ends.second:ends.first;
      const Vec2 uv{xyz.x,arc};feature.boundary2D.points.push_back(uv);
      feature.boundary3D.points.push_back(xyz);edge.parameters.push_back(arc);edge.samples.push_back(xyz);
    }
    if(tilted)feature.sourceCurves.curves.push_back({"parametric:end:"+std::to_string(end)+":plane","",std::move(edge)});
    return feature;
}
} // namespace

LibraryPart buildParametricSource(const PartDrawSpec &spec,double seam,const AlgorithmAccuracyConfig *accuracy) {
  validateRecipe(spec,seam);const auto &p=spec.profile;
  const AlgorithmAccuracyConfig effectiveAccuracy = accuracy ? *accuracy : spec.authoringAccuracy;
  auto builder=GeometryFactory::createPartBuilder();auto analyzer=GeometryFactory::createTubeAnalyzer();
  if(!spec.smartFeatures.empty() || spec.authoredInSmartDraw) {
    auto extracted = builder->buildAndExtractSmartDraw(spec, seam, *analyzer);
    if(extracted.isErr()) throw LayerError(extracted.error());
    LibraryPart source;
    source.profile = extracted.value().effectiveProfile;
    source.seamAngle = seam;
    source.geometry.source = ImportSource::Drawn;
    PartDrawSpec stampedSpec = spec;
    stampedSpec.authoringAccuracy = effectiveAccuracy;
    source.geometry.drawSpec = std::move(stampedSpec);
    source.features = std::move(extracted.value().features);
    return source;
  }
  const bool needsSolidAnalyzer = !spec.holes.empty();
  if (needsSolidAnalyzer) {
    const auto built=builder->buildInto(spec,*analyzer);
    if(!built.isOk())throw LayerError(built.error());
  }
  LibraryPart source;source.profile=p;source.profile.length=axialEnvelopeMaxMm(spec.camProfile(seam));source.seamAngle=seam;
  source.geometry.source=ImportSource::Drawn;
  PartDrawSpec stampedSpec = spec;
  stampedSpec.authoringAccuracy = effectiveAccuracy;
  source.geometry.drawSpec = std::move(stampedSpec);
  auto mapper=GeometryFactory::createSurfaceMapper();mapper->setTubeProfile(p);mapper->setSeamAngle(seam);
  const int segments=cutoffSegmentCount(spec,&effectiveAccuracy);
  if(p.isOpenProfile()) {
    const auto cp=spec.camProfile(seam);
    for(int end=0;end<2;++end) {
      std::vector<CamFace> faces=camIsAngleLike(cp.kind)?std::vector<CamFace>{CamFace::Left,CamFace::Bottom}:
        camIsChannelLike(cp.kind)?std::vector<CamFace>{CamFace::Left,CamFace::Top,CamFace::Right}:
        cp.kind==CamProfileKind::FlatSteel?std::vector<CamFace>{CamFace::Top}:
        cp.kind==CamProfileKind::TSteel?std::vector<CamFace>{CamFace::Top,CamFace::Web}:
        std::vector<CamFace>{CamFace::Top,CamFace::Bottom,CamFace::Web};
      const bool splitDisjoint = camIsDisjointOpenProfile(cp.kind);
      CutFeature f;
      const auto initialize=[&]{f={};f.id=static_cast<int>(source.features.features.size())+1;
        const bool tilted=std::abs(end?cp.endMiterDeg:cp.beginMiterDeg)>tol::angleDeg||std::abs(end?cp.endBevelDeg:cp.beginBevelDeg)>tol::angleDeg;
        f.type=tilted?FeatureType::AngledEndCut:FeatureType::StraightEndCut;
        f.origin=FeatureOrigin::Drawn;f.axialPosition=end?source.profile.length:0;f.isClosed=false;f.boundary2D.isClosed=false;f.boundary3D.isClosed=false;};
      initialize();
      for(auto face:faces) {
        const auto baseIv = camOpenFaceInterval(cp, face).value();
        auto interval = (face == CamFace::Web) ? camOpenWebActiveInterval(cp) : baseIv;
        const auto at=[&](double s){auto v=evaluateCamSurface(cp,{0,s},face).value().position;const auto bounds=camEndBounds(cp,v.y,v.z);v.x=end?bounds.second:bounds.first;return v;};
        const double rFillet = (face == CamFace::Web) ? camOpenWebFilletRadiusMm(cp) : 0.0;
        if (rFillet > 0.0) {
          const double flatLo = (cp.kind == CamProfileKind::HBeam) ? (baseIv.first + rFillet) : baseIv.first;
          const double flatHi = baseIv.second - rFillet;
          std::vector<double> stations;
          auto appendFilletSpan = [&](double sA, double sB) {
            if (sB <= sA + tol::coincident) return;
            const double maxCurv = std::max(camOpenWebFilletCurvatureAtS(cp, sA), camOpenWebFilletCurvatureAtS(cp, sB));
            const double stepMax = maxCurv > 1e-6 ? std::sqrt(4.0 * (tol::chordCut * 0.25) / maxCurv) : (sB - sA);
            const int divs = std::clamp(static_cast<int>(std::ceil((sB - sA) / std::max(0.05, stepMax))), 6, 48);
            for (int k = 0; k <= divs; ++k) {
              const double sVal = sA + (sB - sA) * (static_cast<double>(k) / divs);
              if (stations.empty() || sVal - stations.back() > tol::coincident * 1.5) stations.push_back(sVal);
            }
            if (std::abs(stations.back() - sB) > 1e-9) stations.back() = sB;
          };
          if (interval.first < flatLo - tol::coincident) appendFilletSpan(interval.first, std::min(flatLo, interval.second));
          if (stations.empty()) stations.push_back(interval.first);
          const double midEnd = std::min(flatHi, interval.second);
          if (midEnd - stations.back() > tol::coincident * 1.5) stations.push_back(midEnd);
          if (interval.second > flatHi + tol::coincident) appendFilletSpan(std::max(flatHi, interval.first), interval.second);
          if (stations.size() < 2) { stations = {interval.first, interval.second}; }
          for (std::size_t si = 1; si < stations.size(); ++si) {
            const auto a = at(stations[si - 1]);
            const auto b = at(stations[si]);
            SourceCurve curve{"parametric:end:"+std::to_string(end)+":face:"+std::to_string(static_cast<int>(face))+":seg:"+std::to_string(si-1),"",SourceLine2D{{a.x,stations[si-1]},{b.x,stations[si]}},face};
            f.sourceCurves.curves.push_back(curve);
            if(f.boundary2D.points.empty()){f.boundary2D.points.push_back({a.x,stations[si-1]});f.boundary3D.points.push_back(a);}
            f.boundary2D.points.push_back({b.x,stations[si]});f.boundary3D.points.push_back(b);
          }
        } else {
          const auto a=at(interval.first),b=at(interval.second);
          SourceCurve curve{"parametric:end:"+std::to_string(end)+":face:"+std::to_string(static_cast<int>(face)),"",SourceLine2D{{a.x,interval.first},{b.x,interval.second}},face};
          f.sourceCurves.curves.push_back(curve);
          if(f.boundary2D.points.empty()){f.boundary2D.points.push_back({a.x,interval.first});f.boundary3D.points.push_back(a);}
          f.boundary2D.points.push_back({b.x,interval.second});f.boundary3D.points.push_back(b);
        }
        if(splitDisjoint){source.features.features.push_back(f);initialize();}
      }
      if(!splitDisjoint)source.features.features.push_back(std::move(f));
    }
  } else for(int end=0;end<2;++end)source.features.features.push_back(cutoffFeature(spec,*mapper,end,segments));
  if(!spec.holes.empty()) {
    if(p.isOpenProfile()) {
      auto open=analyzer->openProfileGeometry(source.profile);if(open.isErr())throw LayerError(open.error());
      std::size_t holes=0;
      for(auto f:open.value().features.features)if(!f.isEndCut()){f.id=static_cast<int>(source.features.features.size())+1;f.origin=FeatureOrigin::Drawn;source.features.features.push_back(std::move(f));++holes;}
      if(!holes)throw LayerError("No retained open mold-face hole was found");
      return source;
    }
    analyzer->healTopology(tol::healing);RecognitionStage recognition;
    auto holes=recognition.execute(*analyzer,p);
    if(!holes.success)throw LayerError(holes.errorMessage);
    for(auto &feature:holes.features.features) {
      const auto cp=spec.camProfile(seam);
      const auto onEnd=[&](bool right) {
        return std::all_of(feature.boundary3D.points.begin(),feature.boundary3D.points.end(),[&](const auto &v){
          const auto ends=camEndBounds(cp,v.y,v.z);return std::abs(v.x-(right?ends.second:ends.first))<=tol::roundTrip;
        });
      };
      // Boundary recognition also sees miter end caps. The two end-plane
      // contours above already own those cuts; only append actual hole loops.
      if(onEnd(false)||onEnd(true))continue;
      feature.id=static_cast<int>(source.features.features.size())+1;feature.origin=FeatureOrigin::Drawn;
      if(feature.isEndCut())feature.type=FeatureType::FreeformCutout;
      feature.boundary2D.points=mapper->batchTo2D(feature.boundary3D.points);
      feature.boundary2D.isClosed=feature.boundary3D.isClosed;
      source.features.features.push_back(std::move(feature));
    }
    if(source.features.features.size()==2)throw LayerError("No retained outer-wall radial hole contour was found");
  }
  return source;
}

void appendTwoDEditsToFeatures(LibraryPart &source,
                               const std::vector<CamTwoDContour> &edits,
                               std::vector<std::string> *outAppendedLayers) {
  if (edits.empty()) return;
  const CamProfile cp = (source.geometry.isDrawn() && source.geometry.drawSpec &&
                         !source.geometry.drawSpec->authoredInSmartDraw &&
                         source.geometry.drawSpec->smartFeatures.empty())
      ? source.geometry.drawSpec->camProfile(source.seamAngle)
      : source.geometry.camProfile.value_or(camProfileFor(source.profile, source.seamAngle));
  const auto perimRes = camProfilePerimeter(cp);
  if (perimRes.isErr()) throw LayerError(perimRes.error().message);
  const double perim = perimRes.value();
  const bool openProf = camIsOpenProfile(cp);
  const bool sharp = !openProf && camHasSharpCorners(cp);
  const bool emitStepEdges = source.geometry.isSTEP();

  auto mapper = GeometryFactory::createSurfaceMapper();
  mapper->setTubeProfile(source.profile);
  mapper->setSeamAngle(source.seamAngle);

  int nextId = 1;
  for (const auto &f : source.features.features) {
    nextId = std::max(nextId, f.id + 1);
  }

  const auto evalPointOnPrimitive = [](const CamTwoDPrimitive &pr, double t) -> Vec2 {
    if (t <= 0.0) return pr.start;
    if (t >= 1.0) return pr.end;
    if (!pr.isArc) {
      return {pr.start.x + (pr.end.x - pr.start.x) * t,
              pr.start.y + (pr.end.y - pr.start.y) * t};
    }
    const double ang = (pr.sweepDeg * t) * M_PI / 180.0;
    const Vec2 v = pr.start - pr.center;
    return {pr.center.x + v.x * std::cos(ang) - v.y * std::sin(ang),
            pr.center.y + v.x * std::sin(ang) + v.y * std::cos(ang)};
  };

  const auto sharpFaceAt = [&](double s) -> CamFace {
    double u = std::fmod(s, perim);
    if (u < 0.0) u += perim;
    if (u < cp.widthMm) return CamFace::Bottom;
    if (u < cp.widthMm + cp.heightMm) return CamFace::Right;
    if (u < 2.0 * cp.widthMm + cp.heightMm) return CamFace::Top;
    return CamFace::Left;
  };

  const auto openFaceAt = [&](double s) -> CamFace {
    if (camIsAngleLike(cp.kind)) return s < cp.heightMm ? CamFace::Left : CamFace::Bottom;
    if (camIsChannelLike(cp.kind))
      return s < cp.heightMm ? CamFace::Left : (s < cp.heightMm + cp.widthMm ? CamFace::Top : CamFace::Right);
    if (cp.kind == CamProfileKind::FlatSteel) return CamFace::Top;
    if (cp.kind == CamProfileKind::TSteel) return s < cp.widthMm ? CamFace::Top : CamFace::Web;
    return s < cp.widthMm ? CamFace::Top : (s < 2.0 * cp.widthMm ? CamFace::Bottom : CamFace::Web);
  };

  for (std::size_t ci = 0; ci < edits.size(); ++ci) {
    const auto &edit = edits[ci];
    if (edit.primitives.empty()) throw LayerError("2D editing contour has no primitives");
    if (!edit.isMark && !edit.closed && !openProf)
      throw LayerError("2D editing Cut contour must be closed");

    // Unwrap sequential primitives onto one continuous chart branch
    std::vector<CamTwoDPrimitive> unwrapped;
    unwrapped.reserve(edit.primitives.size());
    for (std::size_t pi = 0; pi < edit.primitives.size(); ++pi) {
      CamTwoDPrimitive pr = edit.primitives[pi];
      if (!openProf && pi > 0) {
        const double prevY = unwrapped.back().end.y;
        const double shift = std::round((prevY - pr.start.y) / perim) * perim;
        pr.start.y += shift;
        pr.end.y += shift;
        pr.center.y += shift;
        if (std::hypot(pr.start.x - unwrapped.back().end.x, pr.start.y - unwrapped.back().end.y) <= tol::roundTrip) {
          pr.start = unwrapped.back().end;
        }
      }
      if (pr.isArc && std::abs(pr.sweepDeg) >= 359.99) {
        // Split full 360-deg circle into two 180-deg halves so start != end
        const double halfSweep = 0.5 * pr.sweepDeg;
        const Vec2 mid = evalPointOnPrimitive(pr, 0.5);
        CamTwoDPrimitive h1 = pr;
        h1.end = mid;
        h1.sweepDeg = halfSweep;
        CamTwoDPrimitive h2 = pr;
        h2.start = mid;
        h2.end = pr.start;
        h2.sweepDeg = halfSweep;
        unwrapped.push_back(h1);
        unwrapped.push_back(h2);
      } else {
        unwrapped.push_back(pr);
      }
    }

    if (edit.closed && unwrapped.size() >= 2 && !openProf) {
      const Vec2 a = unwrapped.front().start;
      Vec2 &b = unwrapped.back().end;
      const double remS = std::remainder(b.y - a.y, perim);
      if (std::hypot(b.x - a.x, remS) <= tol::roundTrip && std::abs(b.y - a.y) <= tol::roundTrip) {
        b = a;
      }
    }

    CutFeature feature;
    feature.id = nextId++;
    feature.type = edit.isMark ? FeatureType::Mark : FeatureType::FreeformCutout;
    feature.origin = source.geometry.isSTEP() ? FeatureOrigin::FromSTEP :
                     source.geometry.isDXF() ? FeatureOrigin::FromDXF : FeatureOrigin::Drawn;
    feature.isThrough = !edit.isMark;
    feature.isClosed = edit.closed;
    feature.enabled = true;
    feature.parentId = -1;
    feature.boundary2D.isClosed = edit.closed;
    feature.boundary3D.isClosed = edit.closed;

    // Dense 2D sample polygon first (used both for viewer and sharp-corner side disambiguation)
    for (const auto &pr : unwrapped) {
      const double approxLen = pr.isArc
          ? (pr.radiusMm * std::abs(pr.sweepDeg) * M_PI / 180.0)
          : std::hypot(pr.end.x - pr.start.x, pr.end.y - pr.start.y);
      const int nSteps = std::clamp(static_cast<int>(std::ceil(approxLen / 1.0)), 2, 256);
      for (int s = 0; s <= nSteps; ++s) {
        const Vec2 pt = evalPointOnPrimitive(pr, static_cast<double>(s) / static_cast<double>(nSteps));
        if (!feature.boundary2D.points.empty() &&
            std::hypot(pt.x - feature.boundary2D.points.back().x,
                       pt.y - feature.boundary2D.points.back().y) <= tol::coincident) {
          continue;
        }
        feature.boundary2D.points.push_back(pt);
      }
    }
    if (feature.boundary2D.points.size() < 2) {
      throw LayerError("2D editing contour is degenerate");
    }

    const double probeStep = sharp ? std::min(0.01, std::min(cp.widthMm, cp.heightMm) * 0.1) : 0.01;
    const auto resolvePreferredFace = [&](const CamTwoDPrimitive &pr) -> std::optional<CamFace> {
      const Vec2 mid = evalPointOnPrimitive(pr, 0.5);
      if (openProf) {
        return openFaceAt(mid.y);
      }
      if (!sharp) return std::nullopt;
      if (!pr.isArc && std::abs(pr.start.y - pr.end.y) <= tol::parallel &&
          evaluateCamSurface(cp, {mid.x, mid.y}, std::nullopt).isErr()) {
        bool hasPos = false, hasNeg = false;
        for (const auto &pt : feature.boundary2D.points) {
          const double dy = pt.y - mid.y;
          if (dy > tol::roundTrip && dy < perim * 0.5) hasPos = true;
          if (dy < -tol::roundTrip && dy > -perim * 0.5) hasNeg = true;
        }
        if (hasNeg && !hasPos) return sharpFaceAt(mid.y - probeStep);
        return sharpFaceAt(mid.y + probeStep);
      }
      return std::nullopt;
    };

    if (!emitStepEdges) {
      feature.boundary3D.points = mapper->batchTo3D(feature.boundary2D.points);
      for (std::size_t pi = 0; pi < unwrapped.size(); ++pi) {
        const auto &pr = unwrapped[pi];
        const auto prefFace = resolvePreferredFace(pr);
        const std::string key = "twod:" + std::to_string(ci + 1) + ":seg:" + std::to_string(pi + 1);
        if (pr.isArc) {
          feature.sourceCurves.curves.push_back(
              {key, edit.layerId, SourceArc2D{pr.start, pr.end, pr.center, pr.radiusMm, pr.sweepDeg}, prefFace});
        } else {
          feature.sourceCurves.curves.push_back(
              {key, edit.layerId, SourceLine2D{pr.start, pr.end}, prefFace});
        }
      }
      feature.boundary2D.sourceCurves = feature.sourceCurves.curves;
    } else {
      // STEP source requires SourceEdge3D samples lying on the outer CamProfile surface
      const double curvature = camTransverseCurvatureMax(cp);
      const double quality = edit.isMark ? tol::chordEngrave : tol::chordCut;
      const double stepBudget = std::min(
          tol::maxSegment * 0.4,
          curvature > 0.0 ? std::sqrt(2.0 * (quality * 0.2) / curvature) : (tol::maxSegment * 0.4));

      feature.boundary3D.points.clear();
      int segSerial = 1;
      for (std::size_t pi = 0; pi < unwrapped.size(); ++pi) {
        const auto &pr = unwrapped[pi];
        std::vector<double> cuts{0.0, 1.0};
        const double lowY = std::min(pr.start.y, pr.end.y) - (pr.isArc ? pr.radiusMm : 0.0);
        const double highY = std::max(pr.start.y, pr.end.y) + (pr.isArc ? pr.radiusMm : 0.0);
        if (sharp) {
          const double firstTurn = std::floor(lowY / perim);
          const double lastTurn = std::floor(highY / perim);
          for (double turn = firstTurn; turn <= lastTurn; ++turn) {
            for (double bnd : {0.0, cp.widthMm, cp.widthMm + cp.heightMm, 2.0 * cp.widthMm + cp.heightMm}) {
              const double sTarget = turn * perim + bnd;
              if (!pr.isArc) {
                const double dy = pr.end.y - pr.start.y;
                if (std::abs(dy) > tol::parallel) {
                  const double t = (sTarget - pr.start.y) / dy;
                  if (t > 1e-6 && t < 1.0 - 1e-6) cuts.push_back(t);
                }
              } else if (pr.radiusMm > 0.0) {
                const double v = (sTarget - pr.center.y) / pr.radiusMm;
                if (std::abs(v) <= 1.0) {
                  const double a0 = std::atan2(pr.start.y - pr.center.y, pr.start.x - pr.center.x);
                  const double sw = pr.sweepDeg * M_PI / 180.0;
                  for (double cand : {std::asin(v), M_PI - std::asin(v)}) {
                    for (int trn = -2; trn <= 2; ++trn) {
                      const double t = (cand + trn * 2.0 * M_PI - a0) / sw;
                      if (t > 1e-6 && t < 1.0 - 1e-6) cuts.push_back(t);
                    }
                  }
                }
              }
            }
          }
        }
        std::sort(cuts.begin(), cuts.end());
        cuts.erase(std::unique(cuts.begin(), cuts.end(),
                               [](double a, double b) { return std::abs(a - b) <= 1e-5; }),
                   cuts.end());

        for (std::size_t ki = 1; ki < cuts.size(); ++ki) {
          const double t0 = cuts[ki - 1];
          const double t1 = cuts[ki];
          const Vec2 p0 = evalPointOnPrimitive(pr, t0);
          const Vec2 p1 = evalPointOnPrimitive(pr, t1);
          const double subLen = pr.isArc
              ? (pr.radiusMm * std::abs(pr.sweepDeg) * (t1 - t0) * M_PI / 180.0)
              : std::hypot(p1.x - p0.x, p1.y - p0.y);
          if (subLen <= tol::coincident * 2.0) continue;

          CamTwoDPrimitive subPr = pr;
          subPr.start = p0;
          subPr.end = p1;
          if (subPr.isArc) subPr.sweepDeg = pr.sweepDeg * (t1 - t0);
          std::optional<CamFace> subFace = resolvePreferredFace(subPr);
          if (!subFace && sharp) {
            const Vec2 mid = evalPointOnPrimitive(subPr, 0.5);
            subFace = sharpFaceAt(mid.y);
          }

          const int nSub = std::clamp(static_cast<int>(std::ceil(subLen / std::max(0.05, stepBudget))), 2, 1024);
          SourceEdge3D edge;
          edge.curveKind = pr.isArc ? "circle-3d" : "line-3d";
          edge.approximationBoundMm = quality * 0.25;
          for (int si = 0; si <= nSub; ++si) {
            const double tf = t0 + (t1 - t0) * (static_cast<double>(si) / static_cast<double>(nSub));
            const Vec2 uv = evalPointOnPrimitive(pr, tf);
            auto sv = evaluateCamSurface(cp, {uv.x, uv.y}, subFace);
            if (sv.isErr()) sv = evaluateCamSurface(cp, {uv.x, uv.y}, sharp ? std::optional<CamFace>{sharpFaceAt(uv.y)} : std::nullopt);
            if (sv.isErr()) throw LayerError(sv.error().message);
            const Vec3 xyz = sv.value().position;
            if (!edge.samples.empty() && (xyz - edge.samples.back()).length() <= tol::coincident * 1.5) {
              if (si == nSub && edge.samples.size() >= 2) {
                edge.samples.back() = xyz;
              }
              continue;
            }
            edge.parameters.push_back(static_cast<double>(edge.samples.size()));
            edge.samples.push_back(xyz);
            if (feature.boundary3D.points.empty() ||
                (xyz - feature.boundary3D.points.back()).length() > tol::coincident) {
              feature.boundary3D.points.push_back(xyz);
            }
          }
          if (edge.samples.size() >= 2) {
            const std::string key = "twod:" + std::to_string(ci + 1) + ":edge:" + std::to_string(segSerial++);
            feature.sourceCurves.curves.push_back({key, edit.layerId, std::move(edge), subFace});
          }
        }
      }
      if (feature.sourceCurves.curves.empty()) {
        throw LayerError("2D editing contour produced no valid 3D surface edges");
      }
    }

    source.features.features.push_back(std::move(feature));
    if (outAppendedLayers) {
      outAppendedLayers->push_back(
          edit.layerId.empty() ? (edit.isMark ? layerId(8) : layerId(1)) : edit.layerId);
    }
  }

  // Recompute 2D unwrapped hole containment (parentId) so concentric 2D-edited inner holes cut before outer holes
  {
    const auto polyAreaAbs = [](const std::vector<Vec2> &pts) {
      if (pts.size() < 3) return 0.0;
      double a = 0.0;
      for (std::size_t i = 0; i < pts.size(); ++i) {
        const auto &p = pts[i];
        const auto &q = pts[(i + 1) % pts.size()];
        a += p.x * q.y - p.y * q.x;
      }
      return 0.5 * std::abs(a);
    };
    const auto pointInPoly = [](Vec2 pt, const std::vector<Vec2> &poly) {
      bool inside = false;
      for (std::size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) {
        const auto &pi = poly[i];
        const auto &pj = poly[j];
        if (((pi.y > pt.y) != (pj.y > pt.y)) &&
            (pt.x < (pj.x - pi.x) * (pt.y - pi.y) / (pj.y - pi.y) + pi.x)) {
          inside = !inside;
        }
      }
      return inside;
    };
    std::vector<std::size_t> holeIndices;
    for (std::size_t i = 0; i < source.features.features.size(); ++i) {
      const auto &f = source.features.features[i];
      if (!f.isEndCut() && f.type != FeatureType::Mark && f.type != FeatureType::Engrave &&
          f.isClosed && f.boundary2D.points.size() >= 3) {
        holeIndices.push_back(i);
      }
    }
    if (holeIndices.size() >= 2) {
      const std::size_t nh = holeIndices.size();
      std::vector<double> areas(nh, 0.0);
      for (std::size_t k = 0; k < nh; ++k) {
        areas[k] = polyAreaAbs(source.features.features[holeIndices[k]].boundary2D.points);
      }
      const auto polyMidY = [](const std::vector<Vec2> &poly) {
        if (poly.empty()) return 0.0;
        double minY = poly.front().y, maxY = poly.front().y;
        for (const auto &pt : poly) {
          minY = std::min(minY, pt.y);
          maxY = std::max(maxY, pt.y);
        }
        return 0.5 * (minY + maxY);
      };
      for (std::size_t k = 0; k < nh; ++k) {
        double bestArea = 1e30;
        int bestParentId = -1;
        const auto &cPts = source.features.features[holeIndices[k]].boundary2D.points;
        const double cMidY = polyMidY(cPts);
        for (std::size_t m = 0; m < nh; ++m) {
          if (m == k || areas[m] <= areas[k] + tol::coincident) continue;
          const auto &oPts = source.features.features[holeIndices[m]].boundary2D.points;
          const double baseShift = (!openProf && perim > 1e-6 && !cPts.empty() && !oPts.empty())
              ? std::round((polyMidY(oPts) - cMidY) / perim) * perim
              : 0.0;
          const std::array<double, 3> candShifts = (!openProf && perim > 1e-6)
              ? std::array<double, 3>{baseShift, baseShift - perim, baseShift + perim}
              : std::array<double, 3>{0.0, 0.0, 0.0};
          const std::size_t nShifts = (!openProf && perim > 1e-6) ? 3u : 1u;
          bool allIn = false;
          for (std::size_t si = 0; si < nShifts && !allIn; ++si) {
            const double ds = candShifts[si];
            allIn = std::all_of(cPts.begin(), cPts.end(), [&](Vec2 pt) {
              return pointInPoly({pt.x, pt.y + ds}, oPts);
            });
          }
          if (allIn && areas[m] < bestArea) {
            bestArea = areas[m];
            bestParentId = source.features.features[holeIndices[m]].id;
          }
        }
        source.features.features[holeIndices[k]].parentId = bestParentId;
      }
    }
  }
}
}
