#include "PartCorrectionProducer.h"
#include "SourceGeometry.h"
#include <core/cam_surface.h>
#include <core/tolerances.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <io/LtcpFormat.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <numbers>
#include <set>
#include <utility>

namespace ltc {
namespace {

CamProfile effectiveCamProfile(const LibraryPart &source) {
  if (source.geometry.isDrawn() && source.geometry.drawSpec) {
    if (source.geometry.drawSpec->authoredInSmartDraw ||
        !source.geometry.drawSpec->smartFeatures.empty()) {
      return camProfileFor(source.profile, source.seamAngle);
    }
    return source.geometry.drawSpec->camProfile(source.seamAngle);
  }
  if (source.geometry.camProfile) return *source.geometry.camProfile;
  return camProfileFor(source.profile, source.seamAngle);
}

void writeBackCamProfile(LibraryPart &source, const CamProfile &cp) {
  source.seamAngle = cp.seamAngleDeg;
  source.profile.cornerRadius = cp.cornerRadiusMm;
  source.profile.width = cp.widthMm;
  source.profile.height = cp.heightMm;
  source.profile.outerRadius = cp.diameterMm * 0.5;
  source.profile.wallThickness = cp.wallMm;
  source.profile.webThickness = cp.webThicknessMm;
  source.profile.tipRadius = cp.tipRadiusMm;
  source.profile.flangeSlope = cp.flangeSlope;
  source.profile.flangeLength = cp.flangeLengthMm;
  if (source.geometry.isDrawn() && source.geometry.drawSpec) {
    auto &ds = *source.geometry.drawSpec;
    ds.profile.cornerRadius = cp.cornerRadiusMm;
    ds.profile.width = cp.widthMm;
    ds.profile.height = cp.heightMm;
    ds.profile.outerRadius = cp.diameterMm * 0.5;
    ds.profile.wallThickness = cp.wallMm;
    ds.beginMiterDeg = cp.beginMiterDeg;
    ds.beginBevelDeg = cp.beginBevelDeg;
    ds.endMiterDeg = cp.endMiterDeg;
    ds.endBevelDeg = cp.endBevelDeg;
    if (!ds.authoredInSmartDraw && ds.smartFeatures.empty()) {
      ds.profile.length = cp.lengthMm;
      source.profile.length = axialEnvelopeMaxMm(cp);
    }
  }
  if (source.geometry.camProfile || source.geometry.isSTEP() || source.geometry.isDXF()) {
    source.geometry.camProfile = cp;
    if (!camIsOpenProfile(cp) && (std::abs(cp.beginMiterDeg) > tol::angleDeg ||
                                  std::abs(cp.beginBevelDeg) > tol::angleDeg ||
                                  std::abs(cp.endMiterDeg) > tol::angleDeg ||
                                  std::abs(cp.endBevelDeg) > tol::angleDeg)) {
      source.profile.length = axialEnvelopeMaxMm(cp);
    }
  }
}

void ensurePreCorrectionCaptured(LibraryPart &source) {
  if (!source.geometry.preCorrectionProfile) {
    source.geometry.preCorrectionProfile = effectiveCamProfile(source);
  }
}

double wrapPositive(double s, double perim) {
  if (perim <= 0.0) return s;
  double u = std::fmod(s, perim);
  return u < 0.0 ? u + perim : u;
}

Vec2 evalPrimitive2D(const CamTwoDPrimitive &pr, double t) {
  if (t <= 0.0) return pr.start;
  if (t >= 1.0) return pr.end;
  if (!pr.isArc) {
    return {pr.start.x + (pr.end.x - pr.start.x) * t,
            pr.start.y + (pr.end.y - pr.start.y) * t};
  }
  const double ang = (pr.sweepDeg * t) * std::numbers::pi / 180.0;
  const Vec2 v = pr.start - pr.center;
  return {pr.center.x + v.x * std::cos(ang) - v.y * std::sin(ang),
          pr.center.y + v.x * std::sin(ang) + v.y * std::cos(ang)};
}

double primitiveLength2D(const CamTwoDPrimitive &pr) {
  if (!pr.isArc) return std::hypot(pr.end.x - pr.start.x, pr.end.y - pr.start.y);
  return pr.radiusMm * std::abs(pr.sweepDeg) * std::numbers::pi / 180.0;
}

CamFace sharpFaceForS(const CamProfile &cp, double s, double perim) {
  const double u = wrapPositive(s, perim);
  if (u < cp.widthMm) return CamFace::Bottom;
  if (u < cp.widthMm + cp.heightMm) return CamFace::Right;
  if (u < 2.0 * cp.widthMm + cp.heightMm) return CamFace::Top;
  return CamFace::Left;
}

CamFace openFaceForS(const CamProfile &cp, double s) {
  if (camIsAngleLike(cp.kind)) return s < cp.heightMm ? CamFace::Left : CamFace::Bottom;
  if (camIsChannelLike(cp.kind))
    return s < cp.heightMm ? CamFace::Left
                           : (s < cp.heightMm + cp.widthMm ? CamFace::Top : CamFace::Right);
  if (cp.kind == CamProfileKind::FlatSteel) return CamFace::Top;
  if (cp.kind == CamProfileKind::TSteel) return s < cp.widthMm ? CamFace::Top : CamFace::Web;
  return s < cp.widthMm ? CamFace::Top : (s < 2.0 * cp.widthMm ? CamFace::Bottom : CamFace::Web);
}

CutFeature buildFeatureFromChartContour(
    const LibraryPart &source,
    int featureId,
    FeatureType ftype,
    const CamTwoDContour &edit,
    const std::string &keyPrefix,
    const std::vector<std::string> *perPrimitiveKeys = nullptr) {
  const CamProfile cp = effectiveCamProfile(source);
  const auto perimRes = camProfilePerimeter(cp);
  if (perimRes.isErr()) throw LayerError(perimRes.error().message);
  const double perim = perimRes.value();
  const bool openProf = camIsOpenProfile(cp);
  const bool sharp = !openProf && camHasSharpCorners(cp);
  const bool emitStepEdges = source.geometry.isSTEP();

  auto mapper = GeometryFactory::createSurfaceMapper();
  mapper->setTubeProfile(source.profile);
  mapper->setSeamAngle(source.seamAngle);

  std::vector<CamTwoDPrimitive> unwrapped;
  std::vector<std::string> unwrappedKeys;
  for (std::size_t pi = 0; pi < edit.primitives.size(); ++pi) {
    CamTwoDPrimitive pr = edit.primitives[pi];
    const std::string baseKey = (perPrimitiveKeys && pi < perPrimitiveKeys->size() && !(*perPrimitiveKeys)[pi].empty())
        ? (*perPrimitiveKeys)[pi]
        : (keyPrefix + ":seg:" + std::to_string(pi + 1));
    if (!openProf && !unwrapped.empty()) {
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
      const double halfSweep = 0.5 * pr.sweepDeg;
      const Vec2 mid = evalPrimitive2D(pr, 0.5);
      CamTwoDPrimitive h1 = pr; h1.end = mid; h1.sweepDeg = halfSweep;
      CamTwoDPrimitive h2 = pr; h2.start = mid; h2.end = pr.start; h2.sweepDeg = halfSweep;
      unwrapped.push_back(h1); unwrappedKeys.push_back(baseKey + ":a");
      unwrapped.push_back(h2); unwrappedKeys.push_back(baseKey + ":b");
    } else {
      unwrapped.push_back(pr);
      unwrappedKeys.push_back(baseKey);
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
  feature.id = featureId;
  feature.type = ftype;
  feature.origin = source.geometry.isSTEP() ? FeatureOrigin::FromSTEP
                 : source.geometry.isDXF()  ? FeatureOrigin::FromDXF
                                            : FeatureOrigin::Drawn;
  feature.isThrough = !edit.isMark;
  feature.isClosed = edit.closed;
  feature.enabled = true;
  feature.parentId = -1;
  feature.boundary2D.isClosed = edit.closed;
  feature.boundary3D.isClosed = edit.closed;

  for (const auto &pr : unwrapped) {
    const double approxLen = primitiveLength2D(pr);
    const int nSteps = std::clamp(static_cast<int>(std::ceil(approxLen / 1.0)), 2, 256);
    for (int s = 0; s <= nSteps; ++s) {
      const Vec2 pt = evalPrimitive2D(pr, static_cast<double>(s) / static_cast<double>(nSteps));
      if (!feature.boundary2D.points.empty() &&
          std::hypot(pt.x - feature.boundary2D.points.back().x,
                     pt.y - feature.boundary2D.points.back().y) <= tol::coincident) {
        continue;
      }
      feature.boundary2D.points.push_back(pt);
    }
  }
  if (feature.boundary2D.points.size() < 2) {
    throw LayerError("Part correction contour is degenerate");
  }

  double sumX = 0.0;
  for (const auto &pt : feature.boundary2D.points) sumX += pt.x;
  feature.axialPosition = sumX / static_cast<double>(feature.boundary2D.points.size());

  const double probeStep = sharp ? std::min(0.01, std::min(cp.widthMm, cp.heightMm) * 0.1) : 0.01;
  const auto resolvePreferredFace = [&](const CamTwoDPrimitive &pr) -> std::optional<CamFace> {
    const Vec2 mid = evalPrimitive2D(pr, 0.5);
    if (openProf) return openFaceForS(cp, mid.y);
    if (!sharp) return std::nullopt;
    if (!pr.isArc && std::abs(pr.start.y - pr.end.y) <= tol::parallel &&
        evaluateCamSurface(cp, {mid.x, mid.y}, std::nullopt).isErr()) {
      bool hasPos = false, hasNeg = false;
      for (const auto &pt : feature.boundary2D.points) {
        const double dy = pt.y - mid.y;
        if (dy > tol::roundTrip && dy < perim * 0.5) hasPos = true;
        if (dy < -tol::roundTrip && dy > -perim * 0.5) hasNeg = true;
      }
      if (hasNeg && !hasPos) return sharpFaceForS(cp, mid.y - probeStep, perim);
      return sharpFaceForS(cp, mid.y + probeStep, perim);
    }
    return std::nullopt;
  };

  if (!emitStepEdges) {
    feature.boundary3D.points = mapper->batchTo3D(feature.boundary2D.points);
    for (std::size_t pi = 0; pi < unwrapped.size(); ++pi) {
      const auto &pr = unwrapped[pi];
      const auto prefFace = resolvePreferredFace(pr);
      const std::string &key = unwrappedKeys[pi];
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
                const double sw = pr.sweepDeg * std::numbers::pi / 180.0;
                for (double cand : {std::asin(v), std::numbers::pi - std::asin(v)}) {
                  for (int trn = -2; trn <= 2; ++trn) {
                    const double t = (cand + trn * 2.0 * std::numbers::pi - a0) / sw;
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
        const Vec2 p0 = evalPrimitive2D(pr, t0);
        const Vec2 p1 = evalPrimitive2D(pr, t1);
        const double subLen = pr.isArc
            ? (pr.radiusMm * std::abs(pr.sweepDeg) * (t1 - t0) * std::numbers::pi / 180.0)
            : std::hypot(p1.x - p0.x, p1.y - p0.y);
        if (subLen <= tol::coincident * 2.0) continue;

        CamTwoDPrimitive subPr = pr;
        subPr.start = p0;
        subPr.end = p1;
        if (subPr.isArc) subPr.sweepDeg = pr.sweepDeg * (t1 - t0);
        std::optional<CamFace> subFace = resolvePreferredFace(subPr);
        if (!subFace && sharp) {
          const Vec2 mid = evalPrimitive2D(subPr, 0.5);
          subFace = sharpFaceForS(cp, mid.y, perim);
        }

        const int nSub = std::clamp(static_cast<int>(std::ceil(subLen / std::max(0.05, stepBudget))), 2, 1024);
        SourceEdge3D edge;
        edge.curveKind = pr.isArc ? "circle-3d" : "line-3d";
        edge.approximationBoundMm = quality * 0.25;
        for (int si = 0; si <= nSub; ++si) {
          const double tf = t0 + (t1 - t0) * (static_cast<double>(si) / static_cast<double>(nSub));
          const Vec2 uv = evalPrimitive2D(pr, tf);
          auto sv = evaluateCamSurface(cp, {uv.x, uv.y}, subFace);
          if (sv.isErr()) sv = evaluateCamSurface(cp, {uv.x, uv.y},
              sharp ? std::optional<CamFace>{sharpFaceForS(cp, uv.y, perim)} : std::nullopt);
          if (sv.isErr()) throw LayerError(sv.error().message);
          const Vec3 xyz = sv.value().position;
          if (!edge.samples.empty() && (xyz - edge.samples.back()).length() <= tol::coincident * 1.5) {
            if (si == nSub && edge.samples.size() >= 2) edge.samples.back() = xyz;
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
          const std::string key = unwrappedKeys[pi] + ":edge:" + std::to_string(segSerial++);
          feature.sourceCurves.curves.push_back({key, edit.layerId, std::move(edge), subFace});
        }
      }
    }
    if (feature.sourceCurves.curves.empty()) {
      throw LayerError("Part correction contour produced no valid 3D surface edges");
    }
  }

  return feature;
}

CutFeature rebuildClosedTubeEndCutoff(const LibraryPart &source, int featureId, int endIndex, const std::string &keyPrefix) {
  const CamProfile cp = effectiveCamProfile(source);
  const double perim = source.profile.perimeter();
  const bool tilted = std::abs(endIndex ? cp.endMiterDeg : cp.beginMiterDeg) > tol::angleDeg ||
                      std::abs(endIndex ? cp.endBevelDeg : cp.beginBevelDeg) > tol::angleDeg;
  auto mapper = GeometryFactory::createSurfaceMapper();
  mapper->setTubeProfile(source.profile);
  mapper->setSeamAngle(source.seamAngle);

  CutFeature f;
  f.id = featureId;
  f.type = tilted ? FeatureType::AngledEndCut : FeatureType::StraightEndCut;
  f.origin = source.geometry.isSTEP() ? FeatureOrigin::FromSTEP
           : source.geometry.isDXF()  ? FeatureOrigin::FromDXF
                                      : FeatureOrigin::Drawn;
  const auto centers = camEndBounds(cp, 0.0, 0.0);
  f.axialPosition = endIndex ? centers.second : centers.first;
  f.isClosed = true;
  f.boundary2D.isClosed = true;
  f.boundary3D.isClosed = true;

  const double curvature = camTransverseCurvatureMax(cp);
  const auto slope = [](double a) { return std::tan(a * std::numbers::pi / 180.0); };
  const double stretch = std::sqrt(1.0 + std::max(
      std::pow(slope(cp.beginMiterDeg), 2) + std::pow(slope(cp.beginBevelDeg), 2),
      std::pow(slope(cp.endMiterDeg), 2) + std::pow(slope(cp.endBevelDeg), 2)));
  const double step = std::min(tol::maxSegment / (2.0 * stretch),
      curvature > 0.0 ? std::sqrt(8.0 * (tol::chordCut / 4.0) / (curvature * stretch)) : tol::maxSegment);
  const int segments = std::clamp(static_cast<int>(std::ceil(perim / std::max(0.05, step))), 16, 4096);

  std::vector<double> arcs;
  for (int i = 0; i <= segments; ++i) arcs.push_back(perim * i / segments);
  if (camHasSharpCorners(cp)) {
    for (double a : {cp.widthMm, cp.widthMm + cp.heightMm, 2.0 * cp.widthMm + cp.heightMm})
      arcs.push_back(a);
  }
  std::sort(arcs.begin(), arcs.end());
  arcs.erase(std::unique(arcs.begin(), arcs.end(), [](double a, double b) { return std::abs(a - b) <= 1e-7; }), arcs.end());

  SourceEdge3D edge;
  edge.curveKind = "pc-end-plane-3d";
  edge.approximationBoundMm = tol::chordCut * 0.25;
  for (double arc : arcs) {
    auto xyz = mapper->to3D({f.axialPosition, arc});
    const auto ends = camEndBounds(cp, xyz.y, xyz.z);
    xyz.x = endIndex ? ends.second : ends.first;
    f.boundary2D.points.push_back({xyz.x, arc});
    f.boundary3D.points.push_back(xyz);
    edge.parameters.push_back(arc);
    edge.samples.push_back(xyz);
  }

  if (source.geometry.isSTEP()) {
    if (camHasSharpCorners(cp)) {
      const std::array<double, 5> bnds{0.0, cp.widthMm, cp.widthMm + cp.heightMm, 2.0 * cp.widthMm + cp.heightMm, perim};
      const std::array<CamFace, 4> faces{CamFace::Bottom, CamFace::Right, CamFace::Top, CamFace::Left};
      for (std::size_t side = 0; side < 4; ++side) {
        SourceEdge3D sideEdge;
        sideEdge.curveKind = "line-3d";
        sideEdge.approximationBoundMm = tol::chordCut * 0.25;
        for (int k = 0; k <= 8; ++k) {
          const double s = bnds[side] + (bnds[side + 1] - bnds[side]) * (static_cast<double>(k) / 8.0);
          auto sv = evaluateCamSurface(cp, {0.0, s}, faces[side]);
          if (sv.isErr()) continue;
          Vec3 xyz = sv.value().position;
          const auto ends = camEndBounds(cp, xyz.y, xyz.z);
          xyz.x = endIndex ? ends.second : ends.first;
          sideEdge.parameters.push_back(static_cast<double>(k));
          sideEdge.samples.push_back(xyz);
        }
        f.sourceCurves.curves.push_back({keyPrefix + ":end:" + std::to_string(endIndex) + ":side:" + std::to_string(side + 1),
                                         "", std::move(sideEdge), faces[side]});
      }
    } else {
      f.sourceCurves.curves.push_back({keyPrefix + ":end:" + std::to_string(endIndex) + ":plane", "", std::move(edge)});
    }
  } else if (tilted && !source.geometry.isDXF()) {
    f.sourceCurves.curves.push_back({keyPrefix + ":end:" + std::to_string(endIndex) + ":plane", "", std::move(edge)});
  } else {
    std::vector<double> bnds{0.0, perim};
    if (camHasSharpCorners(cp)) bnds = {0.0, cp.widthMm, cp.widthMm + cp.heightMm, 2.0 * cp.widthMm + cp.heightMm, perim};
    for (std::size_t i = 1; i < bnds.size(); ++i) {
      std::optional<CamFace> fc;
      if (camHasSharpCorners(cp)) fc = static_cast<CamFace>(i - 1);
      f.sourceCurves.curves.push_back({keyPrefix + ":end:" + std::to_string(endIndex) + ":side:" + std::to_string(i),
                                       "", SourceLine2D{{f.axialPosition, bnds[i - 1]}, {f.axialPosition, bnds[i]}}, fc});
    }
  }
  return f;
}

int allocateNextFeatureId(const LibraryPart &source) {
  int nextId = 1;
  for (const auto &f : source.features.features) nextId = std::max(nextId, f.id + 1);
  return nextId;
}

std::vector<CamTwoDPrimitive> extractChartPrimitives(const LibraryPart &source, const CutFeature &f,
                                                     std::vector<std::string> *outKeys = nullptr) {
  const CamProfile cp = effectiveCamProfile(source);
  const auto perimRes = camProfilePerimeter(cp);
  const double perim = perimRes.isOk() ? perimRes.value() : source.profile.perimeter();
  const bool openProf = camIsOpenProfile(cp);
  auto mapper = GeometryFactory::createSurfaceMapper();
  mapper->setTubeProfile(source.profile);
  mapper->setSeamAngle(source.seamAngle);

  std::vector<CamTwoDPrimitive> out;
  for (std::size_t ci = 0; ci < f.sourceCurves.curves.size(); ++ci) {
    const auto &sc = f.sourceCurves.curves[ci];
    if (const auto *ln = std::get_if<SourceLine2D>(&sc.geometry)) {
      CamTwoDPrimitive pr;
      pr.isArc = false;
      pr.start = ln->start;
      pr.end = ln->end;
      if (!openProf && !out.empty()) {
        const double sh = std::round((out.back().end.y - pr.start.y) / perim) * perim;
        pr.start.y += sh;
        pr.end.y += sh;
      }
      if (primitiveLength2D(pr) > tol::coincident) {
        out.push_back(pr);
        if (outKeys) outKeys->push_back(sc.sourceKey);
      }
    } else if (const auto *arc = std::get_if<SourceArc2D>(&sc.geometry)) {
      CamTwoDPrimitive pr;
      pr.isArc = true;
      pr.start = arc->start;
      pr.end = arc->end;
      pr.center = arc->center;
      pr.radiusMm = arc->radiusMm;
      pr.sweepDeg = arc->sweepDeg;
      if (!openProf && !out.empty()) {
        const double sh = std::round((out.back().end.y - pr.start.y) / perim) * perim;
        pr.start.y += sh;
        pr.end.y += sh;
        pr.center.y += sh;
      }
      if (primitiveLength2D(pr) > tol::coincident) {
        out.push_back(pr);
        if (outKeys) outKeys->push_back(sc.sourceKey);
      }
    } else if (const auto *ed = std::get_if<SourceEdge3D>(&sc.geometry)) {
      if (ed->samples.size() < 2) continue;
      Vec2 prev = mapper->to2D(ed->samples.front());
      if (!openProf && !out.empty()) {
        prev.y += std::round((out.back().end.y - prev.y) / perim) * perim;
      }
      for (std::size_t k = 1; k < ed->samples.size(); ++k) {
        Vec2 cur = mapper->to2D(ed->samples[k]);
        if (!openProf) {
          cur.y += std::round((prev.y - cur.y) / perim) * perim;
        }
        if (std::hypot(cur.x - prev.x, cur.y - prev.y) <= tol::coincident) continue;
        CamTwoDPrimitive pr;
        pr.isArc = false;
        pr.start = prev;
        pr.end = cur;
        out.push_back(pr);
        if (outKeys) outKeys->push_back(sc.sourceKey + ":s" + std::to_string(k));
        prev = cur;
      }
    }
  }
  if (out.empty() && f.boundary2D.points.size() >= 2) {
    Vec2 prev = f.boundary2D.points.front();
    for (std::size_t k = 1; k < f.boundary2D.points.size(); ++k) {
      Vec2 cur = f.boundary2D.points[k];
      if (!openProf) cur.y += std::round((prev.y - cur.y) / perim) * perim;
      if (std::hypot(cur.x - prev.x, cur.y - prev.y) <= tol::coincident) continue;
      CamTwoDPrimitive pr;
      pr.isArc = false;
      pr.start = prev;
      pr.end = cur;
      out.push_back(pr);
      if (outKeys) outKeys->push_back("pc:b2d:" + std::to_string(k));
      prev = cur;
    }
  }
  return out;
}

CamTwoDPrimitive slicePrimitive2D(const CamTwoDPrimitive &pr, double t0, double t1) {
  CamTwoDPrimitive sub = pr;
  sub.start = evalPrimitive2D(pr, t0);
  sub.end = evalPrimitive2D(pr, t1);
  if (pr.isArc) sub.sweepDeg = pr.sweepDeg * (t1 - t0);
  return sub;
}

void reversePrimitives2D(std::vector<CamTwoDPrimitive> &prims, std::vector<std::string> *keys = nullptr) {
  std::reverse(prims.begin(), prims.end());
  if (keys && keys->size() == prims.size()) std::reverse(keys->begin(), keys->end());
  for (auto &pr : prims) {
    std::swap(pr.start, pr.end);
    if (pr.isArc) pr.sweepDeg = -pr.sweepDeg;
  }
}

double mirrorS(const CamProfile &cp, double s, double perim) {
  if (camIsOpenProfile(cp)) {
    if (cp.kind == CamProfileKind::FlatSteel) return cp.widthMm - s;
    if (camIsChannelLike(cp.kind)) return (2.0 * cp.heightMm + cp.widthMm) - s;
    if (cp.kind == CamProfileKind::HBeam) {
      if (s <= cp.widthMm) return cp.widthMm - s;
      if (s <= 2.0 * cp.widthMm) return 3.0 * cp.widthMm - s;
      return s;
    }
    if (cp.kind == CamProfileKind::TSteel) {
      if (s <= cp.widthMm) return cp.widthMm - s;
      return s;
    }
    if (camIsAngleLike(cp.kind) && std::abs(cp.widthMm - cp.heightMm) <= tol::coincident) {
      return (cp.heightMm + cp.widthMm) - s;
    }
    return s;
  }
  if (cp.kind == CamProfileKind::Circle || cp.kind == CamProfileKind::Ellipse) {
    return wrapPositive(perim - s, perim);
  }
  const double r = cp.kind == CamProfileKind::Stadium ? cp.heightMm * 0.5 : cp.cornerRadiusMm;
  const double fw = cp.widthMm - 2.0 * r;
  return wrapPositive(fw - s, perim);
}

std::optional<CamFace> mirrorFace(const CamProfile &cp, std::optional<CamFace> face) {
  if (!face) return std::nullopt;
  if (camIsAngleLike(cp.kind) && std::abs(cp.widthMm - cp.heightMm) <= tol::coincident) {
    if (*face == CamFace::Left) return CamFace::Bottom;
    if (*face == CamFace::Bottom) return CamFace::Left;
  }
  if (*face == CamFace::Left) return CamFace::Right;
  if (*face == CamFace::Right) return CamFace::Left;
  return face;
}

} // namespace

ContourVectorProfile buildDefaultContourVectorProfile(
    const TubeProfile &profile,
    const std::string &headName,
    double followHeightMm,
    double allowanceMm,
    double deviationDistanceMm) {
  ContourVectorProfile out;
  out.headName = headName.empty() ? "BC.BM03E.1002" : headName;
  out.followHeightMm = std::max(0.01, followHeightMm);
  out.allowanceMm = std::max(0.01, allowanceMm);
  out.deviationDistanceMm = std::max(0.0, deviationDistanceMm);
  out.nodes.clear();

  if (profile.isRectangular() && profile.width > 0.0 && profile.height > 0.0) {
    const double r = std::clamp(profile.cornerRadius, 0.0, 0.49 * std::min(profile.width, profile.height));
    const double fw = std::max(1e-3, profile.width - 2.0 * r);
    const double fh = std::max(1e-3, profile.height - 2.0 * r);
    const double q = 0.5 * std::numbers::pi * r;
    const double perim = std::max(1.0, 2.0 * fw + 2.0 * fh + 4.0 * q);
    const double padW = (r > 0.1) ? (0.02 * fw) : std::min(0.15 * fw, std::max(1.0, 0.25 * out.deviationDistanceMm));
    const double padH = (r > 0.1) ? (0.02 * fh) : std::min(0.15 * fh, std::max(1.0, 0.25 * out.deviationDistanceMm));
    // 8 tangent-transition control nodes matching EmpowerTubekit 34-manual-dialog.png
    const std::array<std::pair<double, double>, 8> specs{{
        {padW / perim, 180.0},
        {(fw - padW) / perim, 180.0},
        {(fw + q + padH) / perim, 90.0},
        {(fw + q + fh - padH) / perim, 90.0},
        {(fw + 2.0 * q + fh + padW) / perim, 0.0},
        {(2.0 * fw + 2.0 * q + fh - padW) / perim, 0.0},
        {(2.0 * fw + 3.0 * q + fh + padH) / perim, -90.0},
        {(2.0 * fw + 3.0 * q + 2.0 * fh - padH) / perim, -90.0},
    }};
    for (const auto &[ratio, ang] : specs) {
      out.nodes.push_back({std::clamp(ratio, 0.0, 0.9999), ang, 0.0});
    }
  } else if (profile.isOpenProfile()) {
    const CamProfile cp = camProfileFor(profile);
    const double perim = std::max(1.0, profile.perimeter());
    auto mapper = GeometryFactory::createSurfaceMapper();
    mapper->setTubeProfile(profile);
    for (CamFace f : {CamFace::Bottom, CamFace::Right, CamFace::Top, CamFace::Left, CamFace::Web}) {
      const auto iv = camOpenFaceInterval(cp, f);
      if (!iv || iv->second - iv->first <= 1e-3) continue;
      const double span = iv->second - iv->first;
      const double pad = std::min(0.15 * span, 2.0);
      const double sMid = 0.5 * (iv->first + iv->second);
      double ang = 0.0;
      try {
        const Vec3 p3 = mapper->to3D({0.0, sMid});
        const Vec3 n = mapper->surfaceNormal(p3);
        if (std::hypot(n.y, n.z) > 1e-6) {
          ang = std::atan2(n.z, n.y) * 180.0 / std::numbers::pi;
        }
      } catch (...) {
      }
      out.nodes.push_back({std::clamp((iv->first + pad) / perim, 0.0, 0.9999), ang, 0.0});
      out.nodes.push_back({std::clamp((iv->second - pad) / perim, 0.0, 0.9999), ang, 0.0});
    }
    std::sort(out.nodes.begin(), out.nodes.end(),
              [](const auto &a, const auto &b) { return a.sRatio < b.sRatio; });
  } else {
    // Sample actual surface outward normals at 4 cardinal ratios (matches Circle 0/90/180/-90 & Ellipse/Stadium)
    auto mapper = GeometryFactory::createSurfaceMapper();
    mapper->setTubeProfile(profile);
    const double perim = std::max(1.0, profile.perimeter());
    for (double ratio : {0.00, 0.25, 0.50, 0.75}) {
      double ang = 90.0 - ratio * 360.0;
      try {
        const Vec3 p3 = mapper->to3D({0.0, ratio * perim});
        const Vec3 n = mapper->surfaceNormal(p3);
        if (std::hypot(n.y, n.z) > 1e-6) {
          ang = std::atan2(n.z, n.y) * 180.0 / std::numbers::pi;
        }
      } catch (...) {
      }
      out.nodes.push_back({ratio, ang, 0.0});
    }
  }
  out.hasInterference = false;
  return out;
}

bool evaluateContourVectorInterference(
    const TubeProfile &profile,
    ContourVectorProfile &vectorProfile,
    std::string *outAxialFailClosedError,
    const CuttingHeadPreset *headPreset) {
  for (const auto &nd : vectorProfile.nodes) {
    if (!std::isfinite(nd.axialTiltDeg) || std::abs(nd.axialTiltDeg) >= 1e-9) {
      if (outAxialFailClosedError) {
        *outAxialFailClosedError =
            "5-axis axial X-tilt contour vector is locked fail-closed on 4-axis XYZA hardware (ADR-001: |normal.x| < 1e-9).";
      }
      vectorProfile.hasInterference = true;
      return true;
    }
  }
  if (vectorProfile.nodes.empty()) {
    vectorProfile = buildDefaultContourVectorProfile(
        profile, vectorProfile.headName, vectorProfile.followHeightMm,
        vectorProfile.allowanceMm, vectorProfile.deviationDistanceMm);
  }

  CuttingHeadPreset resolvedPreset = headPreset
      ? *headPreset
      : findCuttingHeadPresetByName(SystemConfig{}, vectorProfile.headName)
            .value_or(builtinCuttingHeadPresets().front());
  const double collarRadiusMm = cuttingHeadRadiusAtHeightMm(resolvedPreset, 25.0);
  const auto scanBandMaxRadius = [&](double uMin, double uMax) {
    double bestR = cuttingHeadRadiusAtHeightMm(resolvedPreset, std::clamp(25.0, uMin, uMax));
    double cumH = 0.0;
    for (std::size_t rev = 0; rev < resolvedPreset.tiers.size(); ++rev) {
      const auto &tier = resolvedPreset.tiers[resolvedPreset.tiers.size() - 1 - rev];
      const double h = std::max(1e-6, tier.heightMm);
      const double u0 = cumH;
      const double u1 = cumH + h;
      if (u1 >= uMin && u0 <= uMax) {
        const double probeLo = std::clamp(u0, uMin, uMax);
        const double probeHi = std::clamp(u1, uMin, uMax);
        bestR = std::max(bestR, cuttingHeadRadiusAtHeightMm(resolvedPreset, probeLo));
        bestR = std::max(bestR, cuttingHeadRadiusAtHeightMm(resolvedPreset, 0.5 * (probeLo + probeHi)));
        bestR = std::max(bestR, cuttingHeadRadiusAtHeightMm(resolvedPreset, probeHi));
      }
      cumH = u1;
    }
    return bestR;
  };
  double throatMaxRadiusMm = collarRadiusMm;
  if (profile.type == ProfileType::HBeam && profile.width > 0.0) {
    throatMaxRadiusMm = std::max(throatMaxRadiusMm, scanBandMaxRadius(12.0, std::max(28.0, 0.5 * profile.width)));
  } else if (profile.isOpenProfile() && (profile.width > 0.0 || profile.height > 0.0)) {
    throatMaxRadiusMm = std::max(throatMaxRadiusMm,
                                 scanBandMaxRadius(8.0, std::max(28.0, std::max(profile.width, profile.height))));
  }

  // Analytical 4-axis cutting head envelope check (active cutting head nozzle/collar + allowance)
  const double minSection = profile.isRound()
      ? (2.0 * profile.outerRadius)
      : std::max(10.0, std::min(profile.width, profile.height));
  // Extreme allowance or oversized custom head collar penetrating opposing section walls
  if (vectorProfile.allowanceMm >= 0.35 * minSection || vectorProfile.allowanceMm >= 25.0) {
    vectorProfile.hasInterference = true;
    return true;
  }
  if (profile.type == ProfileType::HBeam && profile.height > 2.0 * profile.wallThickness) {
    const double innerThroat = profile.height - 2.0 * profile.wallThickness;
    if (2.0 * (throatMaxRadiusMm + vectorProfile.allowanceMm) >= innerThroat) {
      vectorProfile.hasInterference = true;
      return true;
    }
  }

  auto mapper = GeometryFactory::createSurfaceMapper();
  mapper->setTubeProfile(profile);
  const double perim = std::max(1.0, profile.perimeter());

  std::vector<ContourVectorNode> sorted = vectorProfile.nodes;
  std::sort(sorted.begin(), sorted.end(), [](const auto &a, const auto &b) { return a.sRatio < b.sRatio; });

  const auto interpDegAt = [&](double ratio) {
    if (sorted.size() == 1) return sorted.front().angleDeg;
    for (std::size_t k = 1; k < sorted.size(); ++k) {
      if (ratio >= sorted[k - 1].sRatio && ratio <= sorted[k].sRatio) {
        const double span = sorted[k].sRatio - sorted[k - 1].sRatio;
        const double t = span > 1e-9 ? (ratio - sorted[k - 1].sRatio) / span : 0.0;
        const double dAng = std::remainder(sorted[k].angleDeg - sorted[k - 1].angleDeg, 360.0);
        return sorted[k - 1].angleDeg + dAng * t;
      }
    }
    const auto &lastN = sorted.back();
    const auto &firstN = sorted.front();
    const double span = (1.0 - lastN.sRatio) + firstN.sRatio;
    const double dist = ratio >= lastN.sRatio ? (ratio - lastN.sRatio) : (1.0 - lastN.sRatio + ratio);
    const double t = span > 1e-9 ? dist / span : 0.0;
    const double dAng = std::remainder(firstN.angleDeg - lastN.angleDeg, 360.0);
    return lastN.angleDeg + dAng * t;
  };

  // Max safe angular tilt from outward normal cone before active head nozzle/collar gouges tube wall
  const double clearanceRatio = (vectorProfile.followHeightMm) /
      std::max(1.0, vectorProfile.followHeightMm + vectorProfile.allowanceMm + 6.0);
  const double collarDeltaDeg = std::clamp((14.9 - collarRadiusMm) * 0.6, -10.0, 6.0);
  const double maxSafeTiltDeg = std::clamp(
      38.0 * (0.70 + 0.5 * clearanceRatio) - 1.1 * vectorProfile.allowanceMm + collarDeltaDeg,
      10.0, 44.0);
  const double blendS = profile.isOpenProfile()
      ? 0.0
      : std::min(0.22 * minSection, std::max(1.0, 0.5 * vectorProfile.deviationDistanceMm));

  const auto sampleSmoothOutwardNormal = [&](double sCenter) -> Vec3 {
    auto rawNormalAt = [&](double sVal) -> Vec3 {
      double sUse = sVal;
      if (!profile.isOpenProfile()) {
        sUse = std::fmod(sUse, perim);
        if (sUse < 0.0) sUse += perim;
      } else {
        sUse = std::clamp(sUse, 0.0, perim);
      }
      try {
        const Vec3 p3 = mapper->to3D({0.0, sUse});
        Vec3 n = mapper->surfaceNormal(p3);
        n.x = 0.0;
        const double l = std::hypot(n.y, n.z);
        if (l > 1e-6) return {0.0, n.y / l, n.z / l};
      } catch (...) {
      }
      const double theta = (sUse / perim) * 2.0 * std::numbers::pi;
      return {0.0, std::cos(theta), std::sin(theta)};
    };
    if (blendS <= 1e-6) return rawNormalAt(sCenter);
    const Vec3 n0 = rawNormalAt(sCenter);
    const Vec3 nMinus = rawNormalAt(sCenter - blendS);
    const Vec3 nPlus = rawNormalAt(sCenter + blendS);
    Vec3 sum = n0 + nMinus * 0.5 + nPlus * 0.5;
    const double l = std::hypot(sum.y, sum.z);
    return l > 1e-6 ? Vec3{0.0, sum.y / l, sum.z / l} : n0;
  };

  bool interferes = false;
  if (profile.isOpenProfile()) {
    const CamProfile cp = camProfileFor(profile);
    for (CamFace f : {CamFace::Bottom, CamFace::Right, CamFace::Top, CamFace::Left, CamFace::Web}) {
      const auto iv = camOpenFaceInterval(cp, f);
      if (!iv || iv->second - iv->first <= 4.5) continue;
      const double faceSafeLimitDeg =
          ((profile.type == ProfileType::HBeam || profile.type == ProfileType::TSteel) && f == CamFace::Web)
              ? std::max(maxSafeTiltDeg, 44.0)
              : maxSafeTiltDeg;
      constexpr int kFaceSamples = 20;
      for (int i = 1; i < kFaceSamples; ++i) {
        const double s = (iv->first + 2.1) + ((iv->second - iv->first) - 4.2) * (static_cast<double>(i) / kFaceSamples);
        const double ratio = std::clamp(s / perim, 0.0, 0.9999);
        const Vec3 surfN = sampleSmoothOutwardNormal(s);
        const double deg = interpDegAt(ratio);
        const double rad = deg * std::numbers::pi / 180.0;
        const Vec3 headDir{0.0, std::cos(rad), std::sin(rad)};
        const double dot = std::clamp(surfN.y * headDir.y + surfN.z * headDir.z, -1.0, 1.0);
        const double tiltDeg = std::acos(dot) * 180.0 / std::numbers::pi;
        if (tiltDeg > faceSafeLimitDeg) {
          interferes = true;
          break;
        }
        // Multi-tier frustum check across open-profile outer faces (Channel, HotRolledChannel, CSteel, Angle, TSteel, HBeam)
        if (f != CamFace::Web) {
          try {
            const Vec3 surfPos = mapper->to3D({0.0, s});
            if (checkCuttingHeadObstacleCollision(cp, resolvedPreset, surfPos, headDir,
                                                  vectorProfile.followHeightMm, 0.0, vectorProfile.allowanceMm)) {
              interferes = true;
              break;
            }
          } catch (...) {
          }
        }
      }
      if (interferes) break;
    }
  } else {
    constexpr int kSamples = 120;
    for (int i = 0; i < kSamples; ++i) {
      const double ratio = static_cast<double>(i) / static_cast<double>(kSamples);
      const Vec3 surfN = sampleSmoothOutwardNormal(ratio * perim);
      const double deg = interpDegAt(ratio);
      const double rad = deg * std::numbers::pi / 180.0;
      const Vec3 headDir{0.0, std::cos(rad), std::sin(rad)};
      const double dot = std::clamp(surfN.y * headDir.y + surfN.z * headDir.z, -1.0, 1.0);
      const double tiltDeg = std::acos(dot) * 180.0 / std::numbers::pi;
      if (tiltDeg > maxSafeTiltDeg) {
        interferes = true;
        break;
      }
    }
  }
  // Also check explicit control nodes directly (catches sharp inward node drags immediately)
  if (!interferes) {
    const double nodeSafeLimitDeg =
        (profile.type == ProfileType::HBeam || profile.type == ProfileType::TSteel)
            ? std::max(maxSafeTiltDeg, 44.0)
            : maxSafeTiltDeg;
    for (const auto &nd : sorted) {
      const Vec3 surfN = sampleSmoothOutwardNormal(std::clamp(nd.sRatio, 0.0, 0.999999) * perim);
      const double rad = nd.angleDeg * std::numbers::pi / 180.0;
      const Vec3 headDir{0.0, std::cos(rad), std::sin(rad)};
      const double dot = std::clamp(surfN.y * headDir.y + surfN.z * headDir.z, -1.0, 1.0);
      const double tiltDeg = std::acos(dot) * 180.0 / std::numbers::pi;
      if (tiltDeg > nodeSafeLimitDeg) {
        interferes = true;
        break;
      }
    }
  }

  vectorProfile.hasInterference = interferes;
  return interferes;
}

bool solveAutoAntiCollision4Axis(
    const TubeProfile &profile,
    ContourVectorProfile &vectorProfile,
    std::string *outFailureReason,
    const CuttingHeadPreset *headPreset) {
  std::string axialErr;
  for (const auto &nd : vectorProfile.nodes) {
    if (!std::isfinite(nd.axialTiltDeg) || std::abs(nd.axialTiltDeg) >= 1e-9) {
      if (outFailureReason) *outFailureReason = "5-axis axial X-tilt cannot be auto-corrected on 4-axis hardware";
      return false;
    }
  }
  CuttingHeadPreset resolvedPreset = headPreset
      ? *headPreset
      : findCuttingHeadPresetByName(SystemConfig{}, vectorProfile.headName)
            .value_or(builtinCuttingHeadPresets().front());
  const double collarRadiusMm = cuttingHeadRadiusAtHeightMm(resolvedPreset, 25.0);
  const auto scanBandMaxRadius = [&](double uMin, double uMax) {
    double bestR = cuttingHeadRadiusAtHeightMm(resolvedPreset, std::clamp(25.0, uMin, uMax));
    double cumH = 0.0;
    for (std::size_t rev = 0; rev < resolvedPreset.tiers.size(); ++rev) {
      const auto &tier = resolvedPreset.tiers[resolvedPreset.tiers.size() - 1 - rev];
      const double h = std::max(1e-6, tier.heightMm);
      const double u0 = cumH;
      const double u1 = cumH + h;
      if (u1 >= uMin && u0 <= uMax) {
        const double probeLo = std::clamp(u0, uMin, uMax);
        const double probeHi = std::clamp(u1, uMin, uMax);
        bestR = std::max(bestR, cuttingHeadRadiusAtHeightMm(resolvedPreset, probeLo));
        bestR = std::max(bestR, cuttingHeadRadiusAtHeightMm(resolvedPreset, 0.5 * (probeLo + probeHi)));
        bestR = std::max(bestR, cuttingHeadRadiusAtHeightMm(resolvedPreset, probeHi));
      }
      cumH = u1;
    }
    return bestR;
  };
  double throatMaxRadiusMm = collarRadiusMm;
  if (profile.type == ProfileType::HBeam && profile.width > 0.0) {
    throatMaxRadiusMm = std::max(throatMaxRadiusMm, scanBandMaxRadius(12.0, std::max(28.0, 0.5 * profile.width)));
  } else if (profile.isOpenProfile() && (profile.width > 0.0 || profile.height > 0.0)) {
    throatMaxRadiusMm = std::max(throatMaxRadiusMm,
                                 scanBandMaxRadius(8.0, std::max(28.0, std::max(profile.width, profile.height))));
  }

  const double minSection = profile.isRound()
      ? (2.0 * profile.outerRadius)
      : std::max(10.0, std::min(profile.width, profile.height));
  if (!std::isfinite(vectorProfile.allowanceMm) || vectorProfile.allowanceMm >= 0.35 * minSection ||
      vectorProfile.allowanceMm >= 25.0) {
    if (outFailureReason) {
      *outFailureReason = "Cutting head allowance exceeds collision-free section envelope";
    }
    return false;
  }
  if (profile.type == ProfileType::HBeam && profile.height > 2.0 * profile.wallThickness) {
    const double innerThroat = profile.height - 2.0 * profile.wallThickness;
    if (2.0 * (throatMaxRadiusMm + vectorProfile.allowanceMm) >= innerThroat) {
      if (outFailureReason) {
        *outFailureReason = "Active cutting head (" + resolvedPreset.name + ") exceeds H-beam web throat clearance";
      }
      return false;
    }
  }

  auto repaired = buildDefaultContourVectorProfile(
      profile, resolvedPreset.name,
      std::max(0.01, vectorProfile.followHeightMm),
      std::max(0.01, vectorProfile.allowanceMm),
      std::max(0.0, vectorProfile.deviationDistanceMm));
  repaired.smoothMaxAngleDeg = (std::isfinite(vectorProfile.smoothMaxAngleDeg) && vectorProfile.smoothMaxAngleDeg > 0.0)
      ? std::clamp(vectorProfile.smoothMaxAngleDeg, 5.0, 44.0)
      : 30.0;

  // Early-swing R-corner lead-in adjustment governed by deviationDistanceMm
  if (profile.isRectangular() && profile.width > 0.0 && profile.height > 0.0 &&
      repaired.deviationDistanceMm > 0.0) {
    const double r = std::clamp(profile.cornerRadius, 0.0, 0.49 * std::min(profile.width, profile.height));
    const double fw = std::max(1e-3, profile.width - 2.0 * r);
    const double fh = std::max(1e-3, profile.height - 2.0 * r);
    const double q = 0.5 * std::numbers::pi * r;
    const double perim = std::max(1.0, 2.0 * fw + 2.0 * fh + 4.0 * q);
    const double swingW = std::clamp(repaired.deviationDistanceMm * 0.35, 0.5, 0.40 * fw);
    const double swingH = std::clamp(repaired.deviationDistanceMm * 0.35, 0.5, 0.40 * fh);
    repaired.nodes = {
        {swingW / perim, 180.0, 0.0},
        {(fw - swingW) / perim, 180.0, 0.0},
        {(fw + q + swingH) / perim, 90.0, 0.0},
        {(fw + q + fh - swingH) / perim, 90.0, 0.0},
        {(fw + 2.0 * q + fh + swingW) / perim, 0.0, 0.0},
        {(2.0 * fw + 2.0 * q + fh - swingW) / perim, 0.0, 0.0},
        {(2.0 * fw + 3.0 * q + fh + swingH) / perim, -90.0, 0.0},
        {(2.0 * fw + 3.0 * q + 2.0 * fh - swingH) / perim, -90.0, 0.0},
    };
  } else if ((profile.type == ProfileType::HBeam || profile.type == ProfileType::TSteel) &&
             profile.width > 0.0 && profile.height > 0.0) {
    // Tilt web/stem control nodes away from overhanging flanges using exact multi-tier obstacle clearance
    const CamProfile cp = camProfileFor(profile);
    const double perim = std::max(1.0, profile.perimeter());
    if (const auto webIv = camOpenFaceInterval(cp, CamFace::Web); webIv && webIv->second - webIv->first > 6.0) {
      const double span = webIv->second - webIv->first;
      const double defaultPad = std::min(0.15 * span, 2.0);
      const double rFillet = camOpenWebFilletRadiusMm(cp);
      const double oldRLo = std::clamp((webIv->first + defaultPad) / perim, 0.0, 0.9999);
      const double oldRHi = std::clamp((webIv->second - defaultPad) / perim, 0.0, 0.9999);
      const double baseWebTiltDeg = std::clamp(25.0 + (collarRadiusMm - 14.9) * 0.8, 20.0, 33.0);
      const double hHalf = 0.5 * profile.height;
      const double webClearance = camOpenWebFilletClearanceMm(cp);
      const double yLo = (profile.type == ProfileType::HBeam)
                             ? (-(hHalf - profile.wallThickness) + webClearance)
                             : (-hHalf + 0.5);
      const double yHi = (hHalf - profile.wallThickness) - webClearance;

      std::vector<double> padCandidates{defaultPad};
      if (rFillet > defaultPad + 0.5) {
        const double halfFilletPad = std::min(0.30 * span, 0.5 * rFillet);
        if (halfFilletPad > defaultPad + 0.25) padCandidates.push_back(halfFilletPad);
        const double fullFilletPad = std::min(0.35 * span, rFillet);
        if (fullFilletPad > padCandidates.back() + 0.25) padCandidates.push_back(fullFilletPad);
      }

      // Build dense probe stations covering the full web span plus extra stations inside each R-fillet zone.
      std::vector<double> probeYs;
      if (yHi > yLo + 1e-3) {
        constexpr int kWebStations = 40;
        probeYs.reserve(kWebStations + 24);
        for (int si = 0; si <= kWebStations; ++si) {
          probeYs.push_back(yLo + (yHi - yLo) * (static_cast<double>(si) / kWebStations));
        }
        if (rFillet > 1e-3) {
          const double hInner = hHalf - profile.wallThickness;
          const double topStart = std::max(yLo, hInner - rFillet);
          if (yHi > topStart + 1e-3) {
            for (int fi = 0; fi <= 8; ++fi) {
              probeYs.push_back(topStart + (yHi - topStart) * (static_cast<double>(fi) / 8.0));
            }
          }
          if (profile.type == ProfileType::HBeam) {
            const double botEnd = std::min(yHi, -hInner + rFillet);
            if (botEnd > yLo + 1e-3) {
              for (int fi = 0; fi <= 8; ++fi) {
                probeYs.push_back(yLo + (botEnd - yLo) * (static_cast<double>(fi) / 8.0));
              }
            }
          }
        }
      }

      const double smoothCapDeg = std::clamp(repaired.smoothMaxAngleDeg, 15.0, 43.5);
      double bestTiltDeg = std::min(baseWebTiltDeg, smoothCapDeg);
      double bestPad = defaultPad;
      int bestCollisions = 1000000;
      for (int pass = 0; pass < 2; ++pass) {
        const double passLimitDeg = (pass == 0) ? smoothCapDeg : 43.5;
        for (int stepIdx = 0; stepIdx <= 56; ++stepIdx) {
          const double candTilt = std::min(baseWebTiltDeg, smoothCapDeg) + 0.5 * static_cast<double>(stepIdx);
          if (candTilt > passLimitDeg + 1e-9) break;
          for (double candPad : padCandidates) {
            const double targetRLo = (profile.type == ProfileType::HBeam)
                                         ? std::clamp((webIv->first + candPad) / perim, 0.0, 0.9999)
                                         : oldRLo;
            const double targetRHi = std::clamp((webIv->second - candPad) / perim, 0.0, 0.9999);
            ContourVectorProfile candProf = repaired;
            for (auto &nd : candProf.nodes) {
              if (std::abs(nd.sRatio - oldRLo) <= 1e-4) {
                nd.sRatio = targetRLo;
                if (profile.type == ProfileType::HBeam) nd.angleDeg = 90.0 - candTilt;
              } else if (std::abs(nd.sRatio - oldRHi) <= 1e-4) {
                nd.sRatio = targetRHi;
                nd.angleDeg = 90.0 + candTilt;
              }
            }
            int colCount = 0;
            for (double y : probeYs) {
              const double zFillet = camOpenWebFilletZ(cp, y);
              for (double zSign : {1.0, -1.0}) {
                const Vec3 surfPos{0.0, y, zSign * zFillet};
                const Vec3 fbNorm{0.0, 0.0, zSign};
                const Vec3 n = evaluateOpenProfileVectorNormal(cp, candProf, surfPos, fbNorm);
                if (checkCuttingHeadObstacleCollision(cp, resolvedPreset, surfPos, n,
                                                      candProf.followHeightMm, 0.0, candProf.allowanceMm)) {
                  ++colCount;
                }
              }
            }
            if (colCount < bestCollisions) {
              bestCollisions = colCount;
              bestTiltDeg = candTilt;
              bestPad = candPad;
              if (colCount == 0) break;
            }
          }
          if (bestCollisions == 0) break;
        }
        if (bestCollisions == 0) break;
      }

      const double finalRLo = (profile.type == ProfileType::HBeam)
                                  ? std::clamp((webIv->first + bestPad) / perim, 0.0, 0.9999)
                                  : oldRLo;
      const double finalRHi = std::clamp((webIv->second - bestPad) / perim, 0.0, 0.9999);
      for (auto &nd : repaired.nodes) {
        if (std::abs(nd.sRatio - oldRLo) <= 1e-4) {
          nd.sRatio = finalRLo;
          if (profile.type == ProfileType::HBeam) nd.angleDeg = 90.0 - bestTiltDeg;
        } else if (std::abs(nd.sRatio - oldRHi) <= 1e-4) {
          nd.sRatio = finalRHi;
          nd.angleDeg = 90.0 + bestTiltDeg;
        }
      }
    }
  }

  if (evaluateContourVectorInterference(profile, repaired, &axialErr, &resolvedPreset)) {
    if (outFailureReason) *outFailureReason = axialErr.empty() ? "Auto anti-collision failed to clear interference" : axialErr;
    return false;
  }
  vectorProfile = std::move(repaired);
  return true;
}

PartCorrectionApplyResult applyPartCorrectionStep(
    LibraryPart &source,
    LayerPart &binding,
    const PartCorrectionStep &step,
    const SystemConfig *systemConfig) {
  PartCorrectionStep mutableCopy = step;
  return applyPartCorrectionStep(source, binding, mutableCopy, systemConfig);
}

PartCorrectionApplyResult applyPartCorrectionStep(
    LibraryPart &source,
    LayerPart &binding,
    PartCorrectionStep &step,
    const SystemConfig *systemConfig) {
  if (source.features.features.size() != binding.contours.size()) {
    return {false, false, "Source feature and layer binding counts do not match"};
  }
  const std::optional<std::string> digest = source.acceptedAsset
      ? std::optional<std::string>{io::sha256Hex(source.acceptedAsset->bytes)}
      : std::nullopt;

  switch (step.kind) {
  // =========================================================================
  // PC-01: R corner adjust
  // =========================================================================
  case PartCorrectionOpKind::RCornerAdjust: {
    if (!source.profile.isRectangular()) {
      return {false, false, "R corner adjust is only applicable to rectangular/square section parts"};
    }
    const double currentR = source.profile.cornerRadius;
    const double clampedTarget = std::max(0.0, step.targetCornerRadiusMm);
    const double maxFeasibleR = 0.5 * std::min(source.profile.width, source.profile.height) - 0.05;
    if (!std::isfinite(clampedTarget) || clampedTarget > maxFeasibleR + 1e-9) {
      return {true, false, "Requested corner radius exceeds section half-side"};
    }
    // Native EmpowerTubekit +/-3.0 mm window per invocation around current effective R,
    // while retaining original nominal R on HUD Line 1 (PC-01 OBSERVED).
    if (std::abs(clampedTarget - currentR) > 3.0 + 1e-6) {
      return {true, false, "R corner adjust step exceeds +/-3 mm around current radius"};
    }
    if (std::abs(clampedTarget - currentR) <= 1e-7) {
      return {true, false, "Corner radius unchanged"};
    }

    ensurePreCorrectionCaptured(source);
    if (!source.geometry.nominalCornerRadiusMm) {
      source.geometry.nominalCornerRadiusMm =
          (step.nominalCornerRadiusMm > 0.0) ? step.nominalCornerRadiusMm : currentR;
    }

    // Capture physical 3D coordinates of non-end contours before changing R so side holes stay at exact physical locations
    struct SavedSideContour {
      std::size_t index = 0;
      std::vector<Vec3> pts3D;
      bool isArcCircle = false;
      std::string layerId;
      bool isMark = false;
      bool closed = true;
      FeatureType ftype = FeatureType::FreeformCutout;
      bool openCut = false;
      std::string groupTag;
    };
    std::vector<SavedSideContour> sideContours;
    for (std::size_t i = 0; i < source.features.features.size(); ++i) {
      const auto &f = source.features.features[i];
      const auto &b = binding.contours[i];
      if (b.kind == ContourKind::Cutoff && f.isEndCut()) continue;
      SavedSideContour sc;
      sc.index = i;
      sc.pts3D = f.boundary3D.points;
      sc.layerId = b.layerId;
      sc.isMark = (b.kind == ContourKind::Mark);
      sc.closed = b.closed;
      sc.ftype = f.type;
      sc.openCut = b.openCut;
      sc.groupTag = b.groupTag;
      sideContours.push_back(std::move(sc));
    }

    CamProfile cp = effectiveCamProfile(source);
    cp.cornerRadiusMm = clampedTarget;
    if (camProfilePerimeter(cp).isErr()) {
      return {true, false, "Adjusted corner radius violates section/wall domain"};
    }
    const bool hadThicknessKey = binding.sectionKey.empty() ||
        binding.sectionKey == stockSectionKey(source.profile, true);
    writeBackCamProfile(source, cp);
    binding.sectionKey = stockSectionKey(source.profile, hadThicknessKey);

    auto newMapper = GeometryFactory::createSurfaceMapper();
    newMapper->setTubeProfile(source.profile);
    newMapper->setSeamAngle(source.seamAngle);
    const double newPerim = source.profile.perimeter();

    for (std::size_t i = 0; i < source.features.features.size(); ++i) {
      auto &f = source.features.features[i];
      auto &b = binding.contours[i];
      if (b.kind == ContourKind::Cutoff && f.isEndCut()) {
        const int endIdx = (b.cutoffEnd == CutoffEnd::End ||
                            (b.cutoffEnd == CutoffEnd::Unknown && f.axialPosition > source.profile.length * 0.5)) ? 1 : 0;
        const int keepId = f.id;
        const bool keepEnabled = f.enabled;
        f = rebuildClosedTubeEndCutoff(source, keepId, endIdx, "pc01:r" + std::to_string(static_cast<int>(std::round(clampedTarget * 1000.0))));
        f.enabled = keepEnabled;
        b.closed = true;
        b.openCut = false;
        if (b.groupTag == "special_r0" && clampedTarget > 1e-6) b.groupTag.clear();
      }
    }

    for (const auto &sc : sideContours) {
      if (sc.pts3D.size() < 2) continue;
      CamTwoDContour c2d;
      c2d.layerId = sc.layerId;
      c2d.isMark = sc.isMark;
      c2d.closed = sc.closed;
      Vec2 prev = newMapper->to2D(sc.pts3D.front());
      const Vec2 first = prev;
      for (std::size_t k = 1; k < sc.pts3D.size(); ++k) {
        Vec2 cur = newMapper->to2D(sc.pts3D[k]);
        cur.y += std::round((prev.y - cur.y) / newPerim) * newPerim;
        if (std::hypot(cur.x - prev.x, cur.y - prev.y) <= tol::coincident) continue;
        CamTwoDPrimitive pr; pr.isArc = false; pr.start = prev; pr.end = cur;
        c2d.primitives.push_back(pr);
        prev = cur;
      }
      if (sc.closed && !c2d.primitives.empty()) {
        Vec2 closePt = first;
        closePt.y += std::round((prev.y - closePt.y) / newPerim) * newPerim;
        if (std::hypot(closePt.x - prev.x, closePt.y - prev.y) > tol::coincident) {
          CamTwoDPrimitive pr; pr.isArc = false; pr.start = prev; pr.end = closePt;
          c2d.primitives.push_back(pr);
        }
      }
      if (!c2d.primitives.empty()) {
        const int fid = source.features.features[sc.index].id;
        const bool en = source.features.features[sc.index].enabled;
        source.features.features[sc.index] = buildFeatureFromChartContour(
            source, fid, sc.ftype, c2d, "pc01:side:" + std::to_string(fid));
        source.features.features[sc.index].enabled = en;
      }
    }

    qualifySourceCurves(source, binding, digest);
    return {true, true, {}};
  }

  // =========================================================================
  // PC-02: Mirror across YOZ plane (z_cam -> -z_cam involution)
  // =========================================================================
  case PartCorrectionOpKind::MirrorYoz: {
    CamProfile cp = effectiveCamProfile(source);
    if (camIsAngleLike(cp.kind) && std::abs(cp.widthMm - cp.heightMm) > tol::coincident) {
      return {false, false, "Unequal-leg angle cannot be mirrored without changing canonical leg orientation"};
    }
    ensurePreCorrectionCaptured(source);
    cp.beginBevelDeg = -cp.beginBevelDeg;
    cp.endBevelDeg = -cp.endBevelDeg;
    writeBackCamProfile(source, cp);

    const auto perimRes = camProfilePerimeter(cp);
    if (perimRes.isErr()) return {false, false, perimRes.error().message};
    const double perim = perimRes.value();

    auto mapper = GeometryFactory::createSurfaceMapper();
    mapper->setTubeProfile(source.profile);
    mapper->setSeamAngle(source.seamAngle);

    for (std::size_t i = 0; i < source.features.features.size(); ++i) {
      auto &f = source.features.features[i];
      auto &b = binding.contours[i];
      if (!camIsOpenProfile(cp) && b.kind == ContourKind::Cutoff && f.isEndCut() && b.closed && !b.openCut) {
        const int endIdx = (b.cutoffEnd == CutoffEnd::End ||
                            (b.cutoffEnd == CutoffEnd::Unknown && f.axialPosition > source.profile.length * 0.5)) ? 1 : 0;
        double minAx = std::numeric_limits<double>::infinity();
        double maxAx = -std::numeric_limits<double>::infinity();
        for (const auto &pt : f.boundary3D.points) {
          minAx = std::min(minAx, pt.x);
          maxAx = std::max(maxAx, pt.x);
        }
        const bool hasParametricTilt =
            std::abs(endIdx ? cp.endMiterDeg : cp.beginMiterDeg) > tol::angleDeg ||
            std::abs(endIdx ? cp.endBevelDeg : cp.beginBevelDeg) > tol::angleDeg;
        const bool isNonPlanarSaddle =
            source.geometry.isSTEP() || source.geometry.isDXF() ||
            (!hasParametricTilt && (maxAx - minAx) > 1e-3);
        if (!isNonPlanarSaddle) {
          const int keepId = f.id;
          const bool keepEnabled = f.enabled;
          const std::string keepGroup = b.groupTag;
          f = rebuildClosedTubeEndCutoff(source, keepId, endIdx, "pc02:mirror");
          f.enabled = keepEnabled;
          (void)keepGroup;
          continue;
        }
      }

      for (auto &pt : f.boundary3D.points) {
        if (camIsAngleLike(cp.kind)) std::swap(pt.y, pt.z);
        else pt.z = -pt.z;
      }
      for (auto &pt : b.endBoundary3D) {
        if (camIsAngleLike(cp.kind)) std::swap(pt.y, pt.z);
        else pt.z = -pt.z;
        pt.x = std::round(pt.x * 1e6) * 1e-6;
        pt.y = std::round(pt.y * 1e6) * 1e-6;
        pt.z = std::round(pt.z * 1e6) * 1e-6;
      }
      for (auto &pt : f.innerWallBoundary3D) {
        if (camIsAngleLike(cp.kind)) std::swap(pt.y, pt.z);
        else pt.z = -pt.z;
      }
      for (auto &uv : f.boundary2D.points) {
        uv.y = mirrorS(cp, uv.y, perim);
      }
      // Unwrap boundary2D continuously
      if (!camIsOpenProfile(cp) && f.boundary2D.points.size() >= 2) {
        for (std::size_t k = 1; k < f.boundary2D.points.size(); ++k) {
          f.boundary2D.points[k].y += std::round((f.boundary2D.points[k - 1].y - f.boundary2D.points[k].y) / perim) * perim;
        }
      }

      for (auto &sc : f.sourceCurves.curves) {
        sc.face = mirrorFace(cp, sc.face);
        if (auto *ln = std::get_if<SourceLine2D>(&sc.geometry)) {
          ln->start.y = mirrorS(cp, ln->start.y, perim);
          ln->end.y = mirrorS(cp, ln->end.y, perim);
          if (!camIsOpenProfile(cp)) {
            ln->end.y += std::round((ln->start.y - ln->end.y) / perim) * perim;
          }
        } else if (auto *arc = std::get_if<SourceArc2D>(&sc.geometry)) {
          arc->start.y = mirrorS(cp, arc->start.y, perim);
          arc->center.y = mirrorS(cp, arc->center.y, perim);
          arc->center.y += std::round((arc->start.y - arc->center.y) / perim) * perim;
          arc->sweepDeg = -arc->sweepDeg;
          const double rad = arc->sweepDeg * std::numbers::pi / 180.0;
          const Vec2 v = arc->start - arc->center;
          arc->end = {arc->center.x + v.x * std::cos(rad) - v.y * std::sin(rad),
                      arc->center.y + v.x * std::sin(rad) + v.y * std::cos(rad)};
        } else if (auto *ed = std::get_if<SourceEdge3D>(&sc.geometry)) {
          for (auto &pt : ed->samples) {
            if (camIsAngleLike(cp.kind)) std::swap(pt.y, pt.z);
            else pt.z = -pt.z;
          }
        }
      }

      // Reflection across YOZ has det = -1, which flips 2D orientation (CCW <-> CW).
      // Reverse closed contours so canonical CCW hole winding (lead-in & kerf side) is preserved!
      if (b.closed && !b.openCut) {
        std::reverse(f.boundary3D.points.begin(), f.boundary3D.points.end());
        std::reverse(f.innerWallBoundary3D.begin(), f.innerWallBoundary3D.end());
        std::reverse(f.boundary2D.points.begin(), f.boundary2D.points.end());
        std::reverse(f.sourceCurves.curves.begin(), f.sourceCurves.curves.end());
        for (auto &sc : f.sourceCurves.curves) {
          if (auto *ln = std::get_if<SourceLine2D>(&sc.geometry)) {
            std::swap(ln->start, ln->end);
          } else if (auto *arc = std::get_if<SourceArc2D>(&sc.geometry)) {
            std::swap(arc->start, arc->end);
            arc->sweepDeg = -arc->sweepDeg;
          } else if (auto *ed = std::get_if<SourceEdge3D>(&sc.geometry)) {
            std::reverse(ed->samples.begin(), ed->samples.end());
          }
        }
      }

      // Unwrap boundary2D continuously
      if (!camIsOpenProfile(cp) && f.boundary2D.points.size() >= 2) {
        for (std::size_t k = 1; k < f.boundary2D.points.size(); ++k) {
          f.boundary2D.points[k].y += std::round((f.boundary2D.points[k - 1].y - f.boundary2D.points[k].y) / perim) * perim;
        }
      }

      // Re-chain sequential 2D curves so endpoints link continuously across periodic seam
      if (!camIsOpenProfile(cp) && f.sourceCurves.curves.size() >= 2) {
        for (std::size_t k = 1; k < f.sourceCurves.curves.size(); ++k) {
          auto *prevLn = std::get_if<SourceLine2D>(&f.sourceCurves.curves[k - 1].geometry);
          auto *prevArc = std::get_if<SourceArc2D>(&f.sourceCurves.curves[k - 1].geometry);
          if (!prevLn && !prevArc) continue;
          const Vec2 prevEnd = prevLn ? prevLn->end : prevArc->end;
          if (auto *ln = std::get_if<SourceLine2D>(&f.sourceCurves.curves[k].geometry)) {
            const double sh = std::round((prevEnd.y - ln->start.y) / perim) * perim;
            ln->start.y += sh;
            ln->end.y += sh;
          } else if (auto *arc = std::get_if<SourceArc2D>(&f.sourceCurves.curves[k].geometry)) {
            const double sh = std::round((prevEnd.y - arc->start.y) / perim) * perim;
            arc->start.y += sh;
            arc->end.y += sh;
            arc->center.y += sh;
          }
        }
      }
      f.boundary2D.sourceCurves = f.sourceCurves.curves;
    }

    qualifySourceCurves(source, binding, digest);
    return {true, true, {}};
  }

  // =========================================================================
  // PC-03: Rotate section / Re-rotate
  // =========================================================================
  case PartCorrectionOpKind::RotateSection: {
    if (source.profile.isRectangular()) {
      return {false, false, "Please select an irregularly shaped section part that has not been sampled!"};
    }
    const double deltaDeg = std::remainder(step.rotateAngleDeg, 360.0);
    if (!std::isfinite(deltaDeg) || std::abs(deltaDeg) <= 1e-7) {
      return {true, false, "Rotation angle is 0 deg"};
    }
    CamProfile cp = effectiveCamProfile(source);
    const bool isRound = (cp.kind == CamProfileKind::Circle);
    const bool is180Sym = (cp.kind == CamProfileKind::Ellipse ||
                           cp.kind == CamProfileKind::Stadium ||
                           cp.kind == CamProfileKind::HBeam);
    if (!isRound) {
      if (is180Sym && std::abs(std::abs(deltaDeg) - 180.0) <= 1e-4) {
        // Valid 180-deg section orientation flip
      } else {
        return {false, false, "Selected non-round profile supports canonical 180° upward-edge orientation in 4-axis mode"};
      }
    }

    ensurePreCorrectionCaptured(source);
    source.geometry.lastRotateStepDeg = step.rotateAngleDeg;

    const double rad = deltaDeg * std::numbers::pi / 180.0;
    const double c = std::cos(rad);
    const double s = std::sin(rad);
    const auto rotSlope = [&](double &miterDeg, double &bevelDeg) {
      const double ky = std::tan(miterDeg * std::numbers::pi / 180.0);
      const double kz = std::tan(bevelDeg * std::numbers::pi / 180.0);
      const double nky = ky * c - kz * s;
      const double nkz = ky * s + kz * c;
      miterDeg = std::atan(nky) * 180.0 / std::numbers::pi;
      bevelDeg = std::atan(nkz) * 180.0 / std::numbers::pi;
    };
    rotSlope(cp.beginMiterDeg, cp.beginBevelDeg);
    rotSlope(cp.endMiterDeg, cp.endBevelDeg);
    writeBackCamProfile(source, cp);

    const auto perimRes = camProfilePerimeter(cp);
    if (perimRes.isErr()) return {false, false, perimRes.error().message};
    const double perim = perimRes.value();
    const double dsRound = isRound ? (rad * 0.5 * cp.diameterMm) : (0.5 * perim);

    for (std::size_t i = 0; i < source.features.features.size(); ++i) {
      auto &f = source.features.features[i];
      auto &b = binding.contours[i];
      if (!camIsOpenProfile(cp) && b.kind == ContourKind::Cutoff && f.isEndCut() && b.closed && !b.openCut) {
        const int endIdx = (b.cutoffEnd == CutoffEnd::End ||
                            (b.cutoffEnd == CutoffEnd::Unknown && f.axialPosition > source.profile.length * 0.5)) ? 1 : 0;
        double minAx = std::numeric_limits<double>::infinity();
        double maxAx = -std::numeric_limits<double>::infinity();
        for (const auto &pt : f.boundary3D.points) {
          minAx = std::min(minAx, pt.x);
          maxAx = std::max(maxAx, pt.x);
        }
        const bool hasParametricTilt =
            std::abs(endIdx ? cp.endMiterDeg : cp.beginMiterDeg) > tol::angleDeg ||
            std::abs(endIdx ? cp.endBevelDeg : cp.beginBevelDeg) > tol::angleDeg;
        const bool isNonPlanarSaddle =
            source.geometry.isSTEP() || source.geometry.isDXF() ||
            (!hasParametricTilt && (maxAx - minAx) > 1e-3);
        if (!isNonPlanarSaddle) {
          const int keepId = f.id;
          const bool keepEnabled = f.enabled;
          f = rebuildClosedTubeEndCutoff(source, keepId, endIdx, "pc03:rot");
          f.enabled = keepEnabled;
          continue;
        }
      }

      for (auto &pt : f.boundary3D.points) {
        const double ny = pt.y * c - pt.z * s;
        const double nz = pt.y * s + pt.z * c;
        pt.y = ny;
        pt.z = nz;
      }
      for (auto &pt : b.endBoundary3D) {
        const double ny = pt.y * c - pt.z * s;
        const double nz = pt.y * s + pt.z * c;
        pt.x = std::round(pt.x * 1e6) * 1e-6;
        pt.y = std::round(ny * 1e6) * 1e-6;
        pt.z = std::round(nz * 1e6) * 1e-6;
      }
      for (auto &pt : f.innerWallBoundary3D) {
        const double ny = pt.y * c - pt.z * s;
        const double nz = pt.y * s + pt.z * c;
        pt.y = ny;
        pt.z = nz;
      }
      if (cp.kind == CamProfileKind::HBeam) {
        for (auto &uv : f.boundary2D.points) {
          if (uv.y <= cp.widthMm) uv.y = 2.0 * cp.widthMm - uv.y;
          else if (uv.y <= 2.0 * cp.widthMm) uv.y = 2.0 * cp.widthMm - uv.y;
          else {
            const double webSpan = cp.heightMm - 2.0 * cp.wallMm;
            uv.y = 2.0 * cp.widthMm + (webSpan - (uv.y - 2.0 * cp.widthMm));
          }
        }
        for (auto &sc : f.sourceCurves.curves) {
          if (sc.face == CamFace::Top) sc.face = CamFace::Bottom;
          else if (sc.face == CamFace::Bottom) sc.face = CamFace::Top;
          if (auto *ln = std::get_if<SourceLine2D>(&sc.geometry)) {
            auto mapH = [&](double val) {
              if (val <= 2.0 * cp.widthMm) return 2.0 * cp.widthMm - val;
              const double webSpan = cp.heightMm - 2.0 * cp.wallMm;
              return 2.0 * cp.widthMm + (webSpan - (val - 2.0 * cp.widthMm));
            };
            ln->start.y = mapH(ln->start.y);
            ln->end.y = mapH(ln->end.y);
          } else if (auto *ed = std::get_if<SourceEdge3D>(&sc.geometry)) {
            for (auto &pt : ed->samples) { pt.y = -pt.y; pt.z = -pt.z; }
          }
        }
      } else {
        for (auto &uv : f.boundary2D.points) uv.y += dsRound;
        for (auto &sc : f.sourceCurves.curves) {
          if (auto *ln = std::get_if<SourceLine2D>(&sc.geometry)) {
            ln->start.y += dsRound;
            ln->end.y += dsRound;
          } else if (auto *arc = std::get_if<SourceArc2D>(&sc.geometry)) {
            arc->start.y += dsRound;
            arc->end.y += dsRound;
            arc->center.y += dsRound;
          } else if (auto *ed = std::get_if<SourceEdge3D>(&sc.geometry)) {
            for (auto &pt : ed->samples) {
              const double ny = pt.y * c - pt.z * s;
              const double nz = pt.y * s + pt.z * c;
              pt.y = ny;
              pt.z = nz;
            }
          }
        }
      }
      f.boundary2D.sourceCurves = f.sourceCurves.curves;
    }

    qualifySourceCurves(source, binding, digest);
    return {true, true, {}};
  }

  // =========================================================================
  // PC-04: Draw text (grouped Disrupt OFF vs independent Disrupt ON)
  // =========================================================================
  case PartCorrectionOpKind::DrawText: {
    if (step.glyphContours.empty()) {
      return {false, false, "Draw text produced no glyph outlines"};
    }
    ensurePreCorrectionCaptured(source);
    const std::string rawGrp = step.groupId.empty()
        ? std::to_string(source.features.features.size() + 1)
        : step.groupId;
    const std::string grpTag = step.disruptText
        ? std::string{}
        : (rawGrp.starts_with("text:") ? rawGrp : ("text:" + rawGrp));
    int nextId = allocateNextFeatureId(source);
    int added = 0;
    for (std::size_t gi = 0; gi < step.glyphContours.size(); ++gi) {
      CamTwoDContour gc = step.glyphContours[gi];
      if (gc.primitives.empty()) continue;
      if (gc.layerId.empty()) gc.layerId = step.layerId.empty() ? layerId(1) : step.layerId;
      const FeatureType ftype = gc.isMark ? FeatureType::Mark : FeatureType::FreeformCutout;
      CutFeature feat = buildFeatureFromChartContour(
          source, nextId++, ftype, gc, "pc04:text:" + std::to_string(gi + 1));
      const ContourKind kind = gc.isMark ? ContourKind::Mark : ContourKind::Hole;
      const bool openCut = !gc.isMark && !gc.closed;
      source.features.features.push_back(std::move(feat));
      binding.contours.push_back({std::to_string(nextId - 1), kind, gc.layerId,
                                  gc.closed, gc.closed, CutoffEnd::Unknown,
                                  openCut, grpTag});
      ++added;
    }
    if (added == 0) return {false, false, "No valid text glyph contours could be placed on tube surface"};
    qualifySourceCurves(source, binding, digest);
    return {true, true, {}};
  }

  // =========================================================================
  // PC-05: Drawing wrapping line (2-point surface route + Shift alternate wrap)
  // =========================================================================
  case PartCorrectionOpKind::WrappingLine: {
    const CamProfile cp = effectiveCamProfile(source);
    const auto perimRes = camProfilePerimeter(cp);
    if (perimRes.isErr()) return {false, false, perimRes.error().message};
    const double perim = perimRes.value();
    const bool openProf = camIsOpenProfile(cp);
    const double axMax = axialEnvelopeMaxMm(cp);

    Vec2 p0 = step.startChart;
    Vec2 p1 = step.endChart;
    p0.x = std::clamp(p0.x, tol::coincident * 2.0, axMax - tol::coincident * 2.0);
    p1.x = std::clamp(p1.x, tol::coincident * 2.0, axMax - tol::coincident * 2.0);

    if (!openProf) {
      p0.y = wrapPositive(p0.y, perim);
      const double shortestDs = std::remainder(p1.y - p0.y, perim);
      double chosenDs = shortestDs;
      if (step.shiftAlternateRoute) {
        if (std::abs(shortestDs) <= 1e-6) {
          chosenDs = perim * 0.5;
        } else {
          chosenDs = shortestDs > 0.0 ? (shortestDs - perim) : (shortestDs + perim);
        }
      }
      p1.y = p0.y + chosenDs;
    } else if (step.shiftAlternateRoute) {
      // Orthogonal axis lock on open flat steel faces when Shift is held
      if (std::abs(p1.x - p0.x) >= std::abs(p1.y - p0.y)) p1.y = p0.y;
      else p1.x = p0.x;
    }

    if (std::hypot(p1.x - p0.x, p1.y - p0.y) <= tol::coincident * 4.0) {
      return {true, false, "Start and end points of wrapping line coincide"};
    }

    ensurePreCorrectionCaptured(source);
    const std::string chosenLayer = step.layerId.empty() ? layerId(1) : step.layerId;
    const bool isMark = (chosenLayer == layerId(8));
    CamTwoDContour c2d;
    c2d.layerId = chosenLayer;
    c2d.isMark = isMark;
    c2d.closed = false;

    // Subdivide across sharp rectangular faces so every segment stays within one face interval
    std::vector<double> ts{0.0, 1.0};
    if (!openProf && camHasSharpCorners(cp) && std::abs(p1.y - p0.y) > tol::parallel) {
      const double loY = std::min(p0.y, p1.y);
      const double hiY = std::max(p0.y, p1.y);
      for (double turn = std::floor(loY / perim) - 1.0; turn <= std::ceil(hiY / perim) + 1.0; ++turn) {
        for (double bnd : {0.0, cp.widthMm, cp.widthMm + cp.heightMm, 2.0 * cp.widthMm + cp.heightMm}) {
          const double t = (turn * perim + bnd - p0.y) / (p1.y - p0.y);
          if (t > 1e-6 && t < 1.0 - 1e-6) ts.push_back(t);
        }
      }
      std::sort(ts.begin(), ts.end());
      ts.erase(std::unique(ts.begin(), ts.end(), [](double a, double b) { return std::abs(a - b) <= 1e-5; }), ts.end());
    }
    for (std::size_t k = 1; k < ts.size(); ++k) {
      const Vec2 a{p0.x + (p1.x - p0.x) * ts[k - 1], p0.y + (p1.y - p0.y) * ts[k - 1]};
      const Vec2 b{p0.x + (p1.x - p0.x) * ts[k], p0.y + (p1.y - p0.y) * ts[k]};
      if (std::hypot(b.x - a.x, b.y - a.y) > tol::coincident) {
        CamTwoDPrimitive pr; pr.isArc = false; pr.start = a; pr.end = b;
        c2d.primitives.push_back(pr);
      }
    }
    if (c2d.primitives.empty()) return {true, false, "Degenerate wrapping line"};

    const int fid = allocateNextFeatureId(source);
    CutFeature feat = buildFeatureFromChartContour(
        source, fid, isMark ? FeatureType::Mark : FeatureType::FreeformCutout,
        c2d, "pc05:wrap:" + std::to_string(fid));
    source.features.features.push_back(std::move(feat));
    binding.contours.push_back({std::to_string(fid), isMark ? ContourKind::Mark : ContourKind::Hole,
                                chosenLayer, false, false, CutoffEnd::Unknown, !isMark, {}});
    qualifySourceCurves(source, binding, digest);
    return {true, true, {}};
  }

  // =========================================================================
  // PC-06: Curve segment (1-click closed/open curve subdivision + Ctrl reverse)
  // =========================================================================
  case PartCorrectionOpKind::CurveSegment: {
    const auto bindIt = std::find_if(binding.contours.begin(), binding.contours.end(),
        [&](const auto &b) { return b.localId == step.targetLocalId; });
    if (bindIt == binding.contours.end()) return {true, false, "Target contour not found"};
    const std::size_t idx = static_cast<std::size_t>(std::distance(binding.contours.begin(), bindIt));
    const auto &origFeat = source.features.features[idx];
    const auto origBind = *bindIt;

    std::vector<std::string> origKeys;
    auto prims = extractChartPrimitives(source, origFeat, &origKeys);
    if (prims.empty()) return {true, false, "Target contour has no splittable primitives"};

    double totalLen = 0.0;
    std::vector<double> cum{0.0};
    for (const auto &pr : prims) {
      totalLen += primitiveLength2D(pr);
      cum.push_back(totalLen);
    }
    if (totalLen <= 0.6) return {true, false, "Curve is too short to subdivide"};

    const double ratio = std::clamp(step.splitRatio, 0.0, 1.0);
    const double splitDist = ratio * totalLen;
    // Duplicate/endpoint guard (PC-06: clicking same endpoint/pixel adds no extra split)
    if (splitDist <= 0.25 || (totalLen - splitDist) <= 0.25) {
      return {true, false, "Split point coincides with existing curve start/end"};
    }

    std::vector<CamTwoDPrimitive> partA, partB;
    for (std::size_t i = 0; i < prims.size(); ++i) {
      const double s0 = cum[i], s1 = cum[i + 1], len = s1 - s0;
      if (len <= tol::coincident) continue;
      if (s1 <= splitDist + tol::coincident) {
        partA.push_back(prims[i]);
      } else if (s0 >= splitDist - tol::coincident) {
        partB.push_back(prims[i]);
      } else {
        const double t = std::clamp((splitDist - s0) / len, 0.0, 1.0);
        auto pA = slicePrimitive2D(prims[i], 0.0, t);
        auto pB = slicePrimitive2D(prims[i], t, 1.0);
        if (primitiveLength2D(pA) > tol::coincident) partA.push_back(pA);
        if (primitiveLength2D(pB) > tol::coincident) partB.push_back(pB);
      }
    }
    if (partA.empty() || partB.empty()) return {true, false, "Split produced empty fragment"};
    if (step.ctrlReverse) {
      reversePrimitives2D(partB);
    }

    ensurePreCorrectionCaptured(source);
    const bool isMark = (origBind.kind == ContourKind::Mark);
    const FeatureType ftype = isMark ? FeatureType::Mark : FeatureType::FreeformCutout;
    // Split fragments of closed cutoffs become open Hole/Cut fragments so Merge/Common-line rules stay clean until re-merged
    const ContourKind fragKind = isMark ? ContourKind::Mark
        : (camIsOpenProfile(effectiveCamProfile(source)) && origBind.kind == ContourKind::Cutoff)
            ? ContourKind::Cutoff
            : ContourKind::Hole;
    const CutoffEnd fragEnd = (fragKind == ContourKind::Cutoff) ? origBind.cutoffEnd : CutoffEnd::Unknown;

    std::string effLayer = origBind.layerId;
    if (const auto flIt = step.fragmentLayers.find(origBind.localId); flIt != step.fragmentLayers.end()) {
      effLayer = flIt->second;
    } else {
      step.fragmentLayers[origBind.localId] = effLayer;
    }

    CamTwoDContour cA{effLayer, isMark, false, std::move(partA)};
    CamTwoDContour cB{effLayer, isMark, false, std::move(partB)};

    const int idA = origFeat.id;
    const int idB = allocateNextFeatureId(source);
    CutFeature featA = buildFeatureFromChartContour(source, idA, ftype, cA, "pc06:fragA:" + std::to_string(idA));
    CutFeature featB = buildFeatureFromChartContour(source, idB, ftype, cB, "pc06:fragB:" + std::to_string(idB));

    source.craft.contours.erase(origBind.localId);
    source.features.features[idx] = std::move(featA);
    binding.contours[idx] = {std::to_string(idA), fragKind, effLayer, false, false, fragEnd, !isMark, {}};

    source.features.features.insert(source.features.features.begin() + static_cast<std::ptrdiff_t>(idx + 1), std::move(featB));
    binding.contours.insert(binding.contours.begin() + static_cast<std::ptrdiff_t>(idx + 1),
                            {std::to_string(idB), fragKind, effLayer, false, false, fragEnd, !isMark, {}});

    qualifySourceCurves(source, binding, digest);
    return {true, true, {}};
  }

  // =========================================================================
  // PC-07: Merge connecting line (endpoint chaining + path-only layer & SP-01 preservation)
  // =========================================================================
  case PartCorrectionOpKind::MergeConnectingLine: {
    const double maxDist = std::max(0.0, step.maxDistanceMm);
    std::set<std::string> selectedSet(step.targetLocalIds.begin(), step.targetLocalIds.end());

    struct FragItem {
      std::size_t origIndex = 0;
      std::string localId;
      LayerBinding bind;
      std::vector<CamTwoDPrimitive> prims;
      std::vector<std::string> keys;
      Vec3 start3D{0, 0, 0};
      Vec3 end3D{0, 0, 0};
      bool used = false;
    };

    const CamProfile cp = effectiveCamProfile(source);
    const auto perimRes = camProfilePerimeter(cp);
    if (perimRes.isErr()) return {false, false, perimRes.error().message};
    const double perim = perimRes.value();
    const bool openProf = camIsOpenProfile(cp);
    auto mapper = GeometryFactory::createSurfaceMapper();
    mapper->setTubeProfile(source.profile);
    mapper->setSeamAngle(source.seamAngle);

    std::map<std::string, std::string> capturedLayers = step.fragmentLayers;
    std::map<std::string, std::string> capturedIntersectTags = step.fragmentIntersectTags;
    std::vector<FragItem> pool;
    for (std::size_t i = 0; i < binding.contours.size(); ++i) {
      const auto &b = binding.contours[i];
      const auto &f = source.features.features[i];
      if (b.closed) continue;
      if (!step.applyAll && !selectedSet.contains(b.localId)) continue;
      FragItem item;
      item.origIndex = i;
      item.localId = b.localId;
      item.bind = b;
      if (const auto flIt = capturedLayers.find(b.localId); flIt != capturedLayers.end()) {
        item.bind.layerId = flIt->second;
      } else {
        capturedLayers[b.localId] = b.layerId;
      }
      item.prims = extractChartPrimitives(source, f);
      if (item.prims.empty()) continue;

      // Preserve per-segment layer & SP-01 IntersectHole across live session & .ltcp G3 replay when Only merge the cutting path is ON
      std::string tagSuffix;
      if (step.onlyMergePath) {
        tagSuffix += ":pclayer=" + item.bind.layerId;
        if (const auto itTag = capturedIntersectTags.find(b.localId); itTag != capturedIntersectTags.end()) {
          tagSuffix += itTag->second;
        } else {
          const auto cIt = source.craft.contours.find(b.localId);
          if (cIt != source.craft.contours.end() && cIt->second.intersectHole) {
            Vec3 sumN{0, 0, 0};
            for (const auto &pt3 : f.boundary3D.points) sumN = sumN + mapper->surfaceNormal(pt3);
            const auto mode = cIt->second.intersectHole->mode;
            std::string itag;
            if (mode == IntersectHoleMode::Vertical) {
              itag = (sumN.y >= 0.0 ? ":pcinorm_v+" : ":pcinorm_v-");
            } else if (mode == IntersectHoleMode::Horizontal) {
              itag = (sumN.z >= 0.0 ? ":pcinorm_h+" : ":pcinorm_h-");
            } else {
              const double deg = std::atan2(sumN.z, sumN.y) * 180.0 / std::numbers::pi;
              itag = ":pcinorm_a=" + std::to_string(static_cast<int>(std::llround(deg * 1000.0)));
            }
            capturedIntersectTags[b.localId] = itag;
            tagSuffix += itag;
          }
        }
      }
      for (std::size_t pk = 0; pk < item.prims.size(); ++pk) {
        item.keys.push_back("pc07:m:" + b.localId + ":" + std::to_string(pk + 1) + tagSuffix);
      }
      item.start3D = mapper->to3D(item.prims.front().start);
      item.end3D = mapper->to3D(item.prims.back().end);
      pool.push_back(std::move(item));
    }

    if (pool.size() < 2) {
      return {true, false, "Need at least two open curves in scope to merge"};
    }

    bool anyMerged = false;
    std::set<std::size_t> removeIndices;
    struct ReplacementItem {
      std::size_t anchorOrigIndex = 0;
      CutFeature feat;
      LayerBinding bind;
    };
    std::vector<ReplacementItem> replacements;

    for (std::size_t seedIdx = 0; seedIdx < pool.size(); ++seedIdx) {
      if (pool[seedIdx].used) continue;
      pool[seedIdx].used = true;
      std::vector<CamTwoDPrimitive> chainPrims = pool[seedIdx].prims;
      std::vector<std::string> chainKeys = pool[seedIdx].keys;
      Vec3 head3D = pool[seedIdx].start3D;
      Vec3 tail3D = pool[seedIdx].end3D;
      std::size_t mergedCount = 1;
      const std::string winnerLayer = pool[seedIdx].bind.layerId;
      const bool winnerMark = (pool[seedIdx].bind.kind == ContourKind::Mark);

      bool grew = true;
      while (grew) {
        grew = false;
        double bestDist = maxDist + 1e-6;
        int bestCand = -1;
        int bestAttachMode = 0; // 0: tail->cand.start, 1: tail->cand.end(rev), 2: cand.end->head, 3: cand.start(rev)->head
        for (std::size_t j = 0; j < pool.size(); ++j) {
          if (pool[j].used) continue;
          if ((pool[j].bind.kind == ContourKind::Mark) != winnerMark) continue;
          const double d0 = (tail3D - pool[j].start3D).length();
          const double d1 = (tail3D - pool[j].end3D).length();
          const double d2 = (pool[j].end3D - head3D).length();
          const double d3 = (pool[j].start3D - head3D).length();
          if (d0 <= bestDist) { bestDist = d0; bestCand = static_cast<int>(j); bestAttachMode = 0; }
          if (d1 <= bestDist) { bestDist = d1; bestCand = static_cast<int>(j); bestAttachMode = 1; }
          if (d2 <= bestDist) { bestDist = d2; bestCand = static_cast<int>(j); bestAttachMode = 2; }
          if (d3 <= bestDist) { bestDist = d3; bestCand = static_cast<int>(j); bestAttachMode = 3; }
        }
        if (bestCand >= 0) {
          auto &cand = pool[static_cast<std::size_t>(bestCand)];
          cand.used = true;
          grew = true;
          ++mergedCount;
          removeIndices.insert(cand.origIndex);

          auto cPrims = cand.prims;
          auto cKeys = cand.keys;
          if (bestAttachMode == 1 || bestAttachMode == 3) {
            reversePrimitives2D(cPrims, &cKeys);
          }

          if (bestAttachMode == 0 || bestAttachMode == 1) {
            Vec2 tailUV = chainPrims.back().end;
            const double sh = openProf ? 0.0 : std::round((tailUV.y - cPrims.front().start.y) / perim) * perim;
            for (auto &pr : cPrims) { pr.start.y += sh; pr.end.y += sh; pr.center.y += sh; }
            const double gapUV = std::hypot(cPrims.front().start.x - tailUV.x, cPrims.front().start.y - tailUV.y);
            if (gapUV > tol::roundTrip * 0.5) {
              CamTwoDPrimitive conn; conn.isArc = false; conn.start = tailUV; conn.end = cPrims.front().start;
              chainPrims.push_back(conn);
              chainKeys.push_back("pc07:conn:" + cand.localId + (step.onlyMergePath ? (":pclayer=" + winnerLayer) : std::string{}));
            } else {
              cPrims.front().start = tailUV;
            }
            for (std::size_t m = 0; m < cPrims.size(); ++m) {
              chainPrims.push_back(cPrims[m]);
              chainKeys.push_back(cKeys[m]);
            }
            tail3D = mapper->to3D(chainPrims.back().end);
          } else {
            Vec2 headUV = chainPrims.front().start;
            const double sh = openProf ? 0.0 : std::round((headUV.y - cPrims.back().end.y) / perim) * perim;
            for (auto &pr : cPrims) { pr.start.y += sh; pr.end.y += sh; pr.center.y += sh; }
            const double gapUV = std::hypot(headUV.x - cPrims.back().end.x, headUV.y - cPrims.back().end.y);
            if (gapUV > tol::roundTrip * 0.5) {
              CamTwoDPrimitive conn; conn.isArc = false; conn.start = cPrims.back().end; conn.end = headUV;
              cPrims.push_back(conn);
              cKeys.push_back("pc07:conn:" + cand.localId + (step.onlyMergePath ? (":pclayer=" + cand.bind.layerId) : std::string{}));
            } else {
              cPrims.back().end = headUV;
            }
            cPrims.insert(cPrims.end(), chainPrims.begin(), chainPrims.end());
            cKeys.insert(cKeys.end(), chainKeys.begin(), chainKeys.end());
            chainPrims = std::move(cPrims);
            chainKeys = std::move(cKeys);
            head3D = mapper->to3D(chainPrims.front().start);
          }
        }
      }

      if (mergedCount < 2) continue;
      anyMerged = true;

      // Check whether the merged chain closes upon itself within maxDist (both closed tubes and open profiles)
      bool closesLoop = false;
      {
        const double close3D = (tail3D - head3D).length();
        if (close3D <= maxDist + 1e-6) {
          Vec2 targetClose = chainPrims.front().start;
          if (!openProf) {
            targetClose.y += std::round((chainPrims.back().end.y - targetClose.y) / perim) * perim;
          }
          const double gapClose = std::hypot(targetClose.x - chainPrims.back().end.x, targetClose.y - chainPrims.back().end.y);
          if (gapClose > tol::roundTrip * 0.5) {
            CamTwoDPrimitive conn; conn.isArc = false; conn.start = chainPrims.back().end; conn.end = targetClose;
            chainPrims.push_back(conn);
            chainKeys.push_back("pc07:close:" + pool[seedIdx].localId + (step.onlyMergePath ? (":pclayer=" + winnerLayer) : std::string{}));
          } else {
            chainPrims.back().end = targetClose;
          }
          closesLoop = true;
        }
      }

      const int keepFid = source.features.features[pool[seedIdx].origIndex].id;
      CamTwoDContour merged2D{winnerLayer, winnerMark, closesLoop, std::move(chainPrims)};

      // Detect if a closed loop covering full perimeter at tube end restores an end Cutoff
      bool isRestoredEndCutoff = false;
      CutoffEnd restoredEnd = CutoffEnd::Unknown;
      if (closesLoop && !winnerMark && !openProf) {
        const Vec2 a = merged2D.primitives.front().start;
        const Vec2 b = merged2D.primitives.back().end;
        if (std::abs(std::abs(b.y - a.y) - perim) <= tol::gapClose) {
          double avgX = 0.0;
          for (const auto &pr : merged2D.primitives) avgX += 0.5 * (pr.start.x + pr.end.x);
          avgX /= static_cast<double>(merged2D.primitives.size());
          if (avgX <= 1.0) { isRestoredEndCutoff = true; restoredEnd = CutoffEnd::Start; }
          else if (avgX >= source.profile.length - 1.0) { isRestoredEndCutoff = true; restoredEnd = CutoffEnd::End; }
        }
      }

      const FeatureType ftype = winnerMark ? FeatureType::Mark
          : (isRestoredEndCutoff ? FeatureType::StraightEndCut : FeatureType::FreeformCutout);
      CutFeature mergedFeat = buildFeatureFromChartContour(
          source, keepFid, ftype, merged2D, "pc07:merged:" + std::to_string(keepFid), &chainKeys);

      const ContourKind kind = winnerMark ? ContourKind::Mark
          : (isRestoredEndCutoff ? ContourKind::Cutoff : ContourKind::Hole);
      LayerBinding mergedBind{std::to_string(keepFid), kind, winnerLayer, closesLoop, closesLoop,
                              restoredEnd, !winnerMark && !closesLoop, {}};
      replacements.push_back({pool[seedIdx].origIndex, std::move(mergedFeat), std::move(mergedBind)});
    }

    if (!anyMerged) {
      return {true, false, "No open curve endpoints fell within Merge accuracy"};
    }

    step.fragmentLayers = std::move(capturedLayers);
    step.fragmentIntersectTags = std::move(capturedIntersectTags);
    ensurePreCorrectionCaptured(source);
    for (auto &rep : replacements) {
      source.craft.contours.erase(binding.contours[rep.anchorOrigIndex].localId);
      source.features.features[rep.anchorOrigIndex] = std::move(rep.feat);
      binding.contours[rep.anchorOrigIndex] = std::move(rep.bind);
    }
    for (auto it = removeIndices.rbegin(); it != removeIndices.rend(); ++it) {
      source.craft.contours.erase(binding.contours[*it].localId);
      source.features.features.erase(source.features.features.begin() + static_cast<std::ptrdiff_t>(*it));
      binding.contours.erase(binding.contours.begin() + static_cast<std::ptrdiff_t>(*it));
    }

    qualifySourceCurves(source, binding, digest);
    return {true, true, {}};
  }

  // =========================================================================
  // PC-08: Break up the curve (Open profile L->2, U->3, H->4 independent face paths)
  // =========================================================================
  case PartCorrectionOpKind::BreakCurve: {
    const CamProfile cp = effectiveCamProfile(source);
    if (!camIsOpenProfile(cp) || step.targetLocalIds.empty()) {
      return {true, false, "Break up the curve requires selected open-profile end cutoff(s)"};
    }
    std::set<std::string> targets(step.targetLocalIds.begin(), step.targetLocalIds.end());
    int nextId = allocateNextFeatureId(source);
    bool anyBroken = false;

    // Special handling for H-beam / T-steel where end cutoffs are disjoint per face:
    // selecting any end cutoff at Start/End breaks that end into 4 (H-beam) or 2 (T-steel) independent spans
    if (cp.kind == CamProfileKind::HBeam) {
      std::set<CutoffEnd> selectedEnds;
      for (const auto &b : binding.contours) {
        if (targets.contains(b.localId) && b.kind == ContourKind::Cutoff &&
            b.groupTag != "pc08_broken" && b.cutoffEnd != CutoffEnd::Unknown) {
          selectedEnds.insert(b.cutoffEnd);
        }
      }
      for (CutoffEnd targetEnd : selectedEnds) {
        // Find the Web contour at this end and split it at its midpoint so the end has 4 independent paths (Top, Bottom, Web1, Web2)
        for (std::size_t i = 0; i < binding.contours.size(); ++i) {
          auto &b = binding.contours[i];
          auto &f = source.features.features[i];
          if (b.kind != ContourKind::Cutoff || b.cutoffEnd != targetEnd || b.groupTag == "pc08_broken") continue;
          b.groupTag = "pc08_broken";
          if (!f.sourceCurves.curves.empty() && f.sourceCurves.curves.front().face == CamFace::Web) {
            auto prims = extractChartPrimitives(source, f);
            if (!prims.empty()) {
              ensurePreCorrectionCaptured(source);
              const CamTwoDPrimitive p1 = slicePrimitive2D(prims.front(), 0.0, 0.5);
              const CamTwoDPrimitive p2 = slicePrimitive2D(prims.front(), 0.5, 1.0);
              const int id1 = f.id;
              const int id2 = nextId++;
              CamTwoDContour c1{b.layerId, false, false, {p1}};
              CamTwoDContour c2{b.layerId, false, false, {p2}};
              source.features.features[i] = buildFeatureFromChartContour(source, id1, f.type, c1, "pc08:hweb1:" + std::to_string(id1));
              CutFeature feat2 = buildFeatureFromChartContour(source, id2, f.type, c2, "pc08:hweb2:" + std::to_string(id2));
              binding.contours[i].openCut = true;
              binding.contours[i].groupTag = "pc08_broken";
              source.features.features.insert(source.features.features.begin() + static_cast<std::ptrdiff_t>(i + 1), std::move(feat2));
              binding.contours.insert(binding.contours.begin() + static_cast<std::ptrdiff_t>(i + 1),
                                      {std::to_string(id2), ContourKind::Cutoff, b.layerId, false, false, targetEnd, true, "pc08_broken"});
              anyBroken = true;
              break;
            }
          }
        }
      }
      if (anyBroken) {
        qualifySourceCurves(source, binding, digest);
        return {true, true, {}};
      }
      return {true, false, "Selected H-steel end is already separated"};
    }

    // Connected open profiles: L (Angle/HotRolledAngle -> 2), U/C (Channel/HotRolledChannel/CSteel -> 3)
    for (std::size_t i = 0; i < binding.contours.size(); ++i) {
      const auto origBind = binding.contours[i];
      if (!targets.contains(origBind.localId)) continue;
      if (origBind.kind != ContourKind::Cutoff || origBind.groupTag == "pc08_broken") continue;
      const auto &origFeat = source.features.features[i];
      if (origFeat.sourceCurves.curves.size() < 2) continue;

      // Group source curves by distinct CamFace
      struct FaceSpan {
        CamFace face = CamFace::Left;
        std::vector<SourceCurve> curves;
      };
      std::vector<FaceSpan> spans;
      for (const auto &sc : origFeat.sourceCurves.curves) {
        const CamFace fc = sc.face.value_or(CamFace::Left);
        if (spans.empty() || spans.back().face != fc) {
          spans.push_back({fc, {sc}});
        } else {
          spans.back().curves.push_back(sc);
        }
      }
      if (spans.size() < 2) continue;

      ensurePreCorrectionCaptured(source);
      anyBroken = true;
      source.craft.contours.erase(origBind.localId);

      std::vector<CutFeature> newFeats;
      std::vector<LayerBinding> newBinds;
      for (std::size_t si = 0; si < spans.size(); ++si) {
        CutFeature tmp;
        tmp.sourceCurves.curves = spans[si].curves;
        auto prims = extractChartPrimitives(source, tmp);
        if (prims.empty()) continue;
        const int fid = (si == 0) ? origFeat.id : nextId++;
        CamTwoDContour c2d{origBind.layerId, false, false, std::move(prims)};
        CutFeature built = buildFeatureFromChartContour(
            source, fid, origFeat.type, c2d, "pc08:span:" + std::to_string(fid));
        newFeats.push_back(std::move(built));
        newBinds.push_back({std::to_string(fid), ContourKind::Cutoff, origBind.layerId,
                            false, false, origBind.cutoffEnd, true, "pc08_broken"});
      }
      if (newFeats.size() >= 2) {
        source.features.features[i] = std::move(newFeats.front());
        binding.contours[i] = std::move(newBinds.front());
        for (std::size_t k = 1; k < newFeats.size(); ++k) {
          source.features.features.insert(source.features.features.begin() + static_cast<std::ptrdiff_t>(i + k), std::move(newFeats[k]));
          binding.contours.insert(binding.contours.begin() + static_cast<std::ptrdiff_t>(i + k), std::move(newBinds[k]));
        }
        i += newFeats.size() - 1;
      }
    }

    if (!anyBroken) return {true, false, "No eligible multi-span open-profile cutoff selected"};
    qualifySourceCurves(source, binding, digest);
    return {true, true, {}};
  }

  // =========================================================================
  // PC-09: Split long hole (C-type N-1 open 3-sided paths + 1 closed 4-sided terminal loop)
  // =========================================================================
  case PartCorrectionOpKind::SplitLongHole: {
    const double segLen = std::max(0.01, step.segmentLengthMm);
    const double tolMm = std::max(0.01, step.toleranceMm);
    std::set<std::string> targets(step.targetLocalIds.begin(), step.targetLocalIds.end());
    int nextId = allocateNextFeatureId(source);
    bool anySplit = false;

    for (std::size_t i = 0; i < binding.contours.size(); ++i) {
      const auto origBind = binding.contours[i];
      if (!step.applyAll && !targets.contains(origBind.localId)) continue;
      if (origBind.kind != ContourKind::Hole || !origBind.closed) continue;

      const auto &origFeat = source.features.features[i];
      auto prims = extractChartPrimitives(source, origFeat);
      if (prims.empty()) continue;

      double xMin = std::numeric_limits<double>::infinity();
      double xMax = -std::numeric_limits<double>::infinity();
      double sMin = std::numeric_limits<double>::infinity();
      double sMax = -std::numeric_limits<double>::infinity();
      bool hasLargeArc = false;
      for (const auto &pr : prims) {
        for (double t : {0.0, 0.5, 1.0}) {
          const Vec2 p = evalPrimitive2D(pr, t);
          xMin = std::min(xMin, p.x);
          xMax = std::max(xMax, p.x);
          sMin = std::min(sMin, p.y);
          sMax = std::max(sMax, p.y);
        }
        if (pr.isArc && pr.radiusMm > 0.5 * (sMax - sMin + 1e-3)) hasLargeArc = true;
      }
      const double holeLen = xMax - xMin;
      const double holeWidth = sMax - sMin;
      if (!std::isfinite(holeLen) || !std::isfinite(holeWidth) || holeWidth <= tol::coincident) continue;
      // Only axial long rectangular/oblong holes longer than segLen + tolMm qualify
      if (holeLen <= segLen + tolMm + 1e-9 || holeLen <= holeWidth * 1.05 || hasLargeArc) continue;

      int nPortions = 1;
      std::vector<double> dividers;
      dividers.push_back(xMin);
      if (step.equalParts) {
        // Matches PC-09 G02 (H135 at 44.9->4, 45->3, 45.1->3, 40->4) & Equal-ratio matrix
        nPortions = std::max(1, static_cast<int>(std::ceil((holeLen - 1e-9) / segLen)));
        if (nPortions < 2) continue;
        const double pitch = holeLen / static_cast<double>(nPortions);
        for (int k = 1; k < nPortions; ++k) dividers.push_back(xMin + pitch * static_cast<double>(k));
        dividers.push_back(xMax);
      } else {
        const int fullCount = static_cast<int>(std::floor((holeLen + 1e-9) / segLen));
        const double rem = holeLen - static_cast<double>(fullCount) * segLen;
        if (fullCount <= 0) continue;
        if (rem > tolMm + 1e-7) {
          nPortions = fullCount + 1;
          for (int k = 1; k <= fullCount; ++k) dividers.push_back(xMin + segLen * static_cast<double>(k));
          dividers.push_back(xMax);
        } else {
          nPortions = fullCount;
          if (nPortions < 2) continue;
          for (int k = 1; k < fullCount; ++k) dividers.push_back(xMin + segLen * static_cast<double>(k));
          dividers.push_back(xMax);
        }
      }
      if (nPortions < 2 || dividers.size() != static_cast<std::size_t>(nPortions + 1)) continue;

      ensurePreCorrectionCaptured(source);
      anySplit = true;
      // Process-loss & reset to L1 green on split holes only (PC-09 Section 7)
      source.craft.contours.erase(origBind.localId);
      const std::string resetLayer = layerId(1);

      std::vector<CutFeature> segFeats;
      std::vector<LayerBinding> segBinds;
      for (int pIdx = 0; pIdx < nPortions; ++pIdx) {
        const double xa = dividers[static_cast<std::size_t>(pIdx)];
        const double xb = dividers[static_cast<std::size_t>(pIdx + 1)];
        const bool isTerminal = (pIdx == nPortions - 1);
        const int fid = (pIdx == 0) ? origFeat.id : nextId++;

        CamTwoDContour seg2D;
        seg2D.layerId = resetLayer;
        seg2D.isMark = false;
        seg2D.closed = isTerminal;

        if (!isTerminal) {
          // 3-sided open C/U path: (xb, sMax) -> (xa, sMax) -> (xa, sMin) -> (xb, sMin)
          // Owns lower transverse edge xa; leaves upper divider xb to next segment -> zero double cut!
          seg2D.primitives = {
              {false, {xb, sMax}, {xa, sMax}, {}, 0.0, 0.0},
              {false, {xa, sMax}, {xa, sMin}, {}, 0.0, 0.0},
              {false, {xa, sMin}, {xb, sMin}, {}, 0.0, 0.0},
          };
        } else {
          // Terminal 4-sided closed loop: owns outer top xb AND internal divider xa.
          // Start at midpoint of long edge so straight/angled leads always enter hole interior cleanly.
          const double xMid = 0.5 * (xa + xb);
          seg2D.primitives = {
              {false, {xMid, sMin}, {xb, sMin}, {}, 0.0, 0.0},
              {false, {xb, sMin}, {xb, sMax}, {}, 0.0, 0.0},
              {false, {xb, sMax}, {xa, sMax}, {}, 0.0, 0.0},
              {false, {xa, sMax}, {xa, sMin}, {}, 0.0, 0.0},
              {false, {xa, sMin}, {xMid, sMin}, {}, 0.0, 0.0},
          };
        }

        CutFeature built = buildFeatureFromChartContour(
            source, fid, FeatureType::FreeformCutout, seg2D, "pc09:seg:" + std::to_string(fid));
        segFeats.push_back(std::move(built));
        segBinds.push_back({std::to_string(fid), ContourKind::Hole, resetLayer,
                            isTerminal, isTerminal, CutoffEnd::Unknown, !isTerminal, {}});
      }

      source.features.features[i] = std::move(segFeats.front());
      binding.contours[i] = std::move(segBinds.front());
      for (std::size_t k = 1; k < segFeats.size(); ++k) {
        source.features.features.insert(source.features.features.begin() + static_cast<std::ptrdiff_t>(i + k), std::move(segFeats[k]));
        binding.contours.insert(binding.contours.begin() + static_cast<std::ptrdiff_t>(i + k), std::move(segBinds[k]));
      }
      i += segFeats.size() - 1;
    }

    if (!anySplit) return {true, false, "No qualifying long holes matched segmentation threshold"};
    qualifySourceCurves(source, binding, digest);
    return {true, true, {}};
  }

  // =========================================================================
  // PC-10: Replace as line (narrow rectangular hole <= maxWidthMm -> short-edge midpoint centerline)
  // =========================================================================
  case PartCorrectionOpKind::ReplaceAsLine: {
    const double maxW = std::max(0.0, step.maxWidthMm);
    if (step.targetLocalIds.empty()) return {true, false, "No selected contours for Replace as line"};
    std::set<std::string> targets(step.targetLocalIds.begin(), step.targetLocalIds.end());
    bool anyReplaced = false;

    for (std::size_t i = 0; i < binding.contours.size(); ++i) {
      auto &b = binding.contours[i];
      if (!targets.contains(b.localId)) continue;
      if (b.kind != ContourKind::Hole || !b.closed) continue;

      const auto &f = source.features.features[i];
      auto prims = extractChartPrimitives(source, f);
      if (prims.empty()) continue;

      // Oriented minimum bounding box via longest segment direction in (x, s)
      Vec2 axis{1.0, 0.0};
      double longestSeg = 0.0;
      for (const auto &pr : prims) {
        if (!pr.isArc) {
          const Vec2 d = pr.end - pr.start;
          const double len = d.length();
          if (len > longestSeg) {
            longestSeg = len;
            axis = d / len;
          }
        }
      }
      const Vec2 perp{-axis.y, axis.x};
      const Vec2 origin = prims.front().start;
      double uMin = std::numeric_limits<double>::infinity(), uMax = -std::numeric_limits<double>::infinity();
      double vMin = std::numeric_limits<double>::infinity(), vMax = -std::numeric_limits<double>::infinity();
      for (const auto &pr : prims) {
        for (double t : {0.0, 0.5, 1.0}) {
          const Vec2 rel = evalPrimitive2D(pr, t) - origin;
          const double u = rel.dot(axis);
          const double v = rel.dot(perp);
          uMin = std::min(uMin, u); uMax = std::max(uMax, u);
          vMin = std::min(vMin, v); vMax = std::max(vMax, v);
        }
      }
      const double spanLong = uMax - uMin;
      const double spanShort = vMax - vMin;
      if (!std::isfinite(spanLong) || !std::isfinite(spanShort) || spanShort <= 0.0) continue;
      if (spanShort > maxW + 1e-6 || spanLong <= spanShort * 1.1) continue;

      ensurePreCorrectionCaptured(source);
      anyReplaced = true;
      std::string effLayer = b.layerId;
      if (const auto flIt = step.fragmentLayers.find(b.localId); flIt != step.fragmentLayers.end()) {
        effLayer = flIt->second;
      } else {
        step.fragmentLayers[b.localId] = effLayer;
      }
      const double vMid = 0.5 * (vMin + vMax);
      const Vec2 pStart = origin + axis * uMin + perp * vMid;
      const Vec2 pEnd = origin + axis * uMax + perp * vMid;

      CamTwoDContour line2D;
      line2D.layerId = effLayer;
      line2D.isMark = false;
      line2D.closed = false;
      line2D.primitives = {{false, pStart, pEnd, {}, 0.0, 0.0}};

      const int keepFid = f.id;
      const bool keepEnabled = f.enabled;
      source.craft.contours.erase(b.localId);
      source.features.features[i] = buildFeatureFromChartContour(
          source, keepFid, FeatureType::FreeformCutout, line2D, "pc10:line:" + std::to_string(keepFid));
      source.features.features[i].enabled = keepEnabled;
      b.layerId = effLayer;
      b.closed = false;
      b.planar = false;
      b.openCut = true;
    }

    if (!anyReplaced) return {true, false, "No selected rectangular hole had width <= Maximum width"};
    qualifySourceCurves(source, binding, digest);
    return {true, true, {}};
  }

  // =========================================================================
  // PC-11: Quick set special toolpath (R0 rectangular end cutoff -> 4-side special_r0 path)
  // =========================================================================
  case PartCorrectionOpKind::QuickSpecialToolpath: {
    if (!source.profile.isRectangular() || source.profile.cornerRadius > 1e-6 || step.targetLocalIds.empty()) {
      return {true, false, "Quick set special toolpath requires a selected R0 rectangular tube end contour"};
    }
    std::set<std::string> targets(step.targetLocalIds.begin(), step.targetLocalIds.end());
    bool anySpecial = false;
    for (std::size_t i = 0; i < binding.contours.size(); ++i) {
      auto &b = binding.contours[i];
      if (!targets.contains(b.localId)) continue;
      if (b.kind != ContourKind::Cutoff || !b.closed || b.openCut || b.groupTag == "special_r0") continue;
      auto &f = source.features.features[i];
      if (!f.isEndCut()) continue;

      ensurePreCorrectionCaptured(source);
      anySpecial = true;
      const int endIdx = (b.cutoffEnd == CutoffEnd::End ||
                          (b.cutoffEnd == CutoffEnd::Unknown && f.axialPosition > source.profile.length * 0.5)) ? 1 : 0;
      const int keepId = f.id;
      const bool keepEnabled = f.enabled;
      f = rebuildClosedTubeEndCutoff(source, keepId, endIdx, "pc11:special");
      f.enabled = keepEnabled;
      b.groupTag = "special_r0";
    }
    if (!anySpecial) return {true, false, "No unprocessed R0 end cutoff selected"};
    qualifySourceCurves(source, binding, digest);
    return {true, true, {}};
  }

  // =========================================================================
  // PC-12: Auto anti-collision (4-axis transverse vector solver)
  // =========================================================================
  case PartCorrectionOpKind::AutoAntiCollision: {
    ContourVectorProfile vp = step.vectorProfile;
    const SystemConfig effectiveSys = systemConfig ? *systemConfig : SystemConfig{};
    const CuttingHeadPreset resolvedHead =
        findCuttingHeadPresetByName(effectiveSys, vp.headName)
            .value_or(resolveActiveCuttingHeadPreset(effectiveSys));
    std::string failReason;
    if (vp.nodes.empty() || evaluateContourVectorInterference(source.profile, vp, &failReason, &resolvedHead)) {
      if (!solveAutoAntiCollision4Axis(source.profile, vp, &failReason, &resolvedHead)) {
        return {false, false, failReason};
      }
    }
    step.vectorProfile = vp;
    if (source.geometry.contourVectors.has_value() && *source.geometry.contourVectors == vp) {
      return {true, false, "Contour vectors unchanged"};
    }
    ensurePreCorrectionCaptured(source);
    source.geometry.contourVectors = vp;
    qualifySourceCurves(source, binding, digest);
    return {true, true, {}};
  }

  // =========================================================================
  // PC-13: Manual modify contour vector (4-axis transverse + fail-closed on axial X-tilt)
  // =========================================================================
  case PartCorrectionOpKind::ManualContourVector: {
    ContourVectorProfile vp = step.vectorProfile;
    const SystemConfig effectiveSys = systemConfig ? *systemConfig : SystemConfig{};
    const CuttingHeadPreset resolvedHead =
        findCuttingHeadPresetByName(effectiveSys, vp.headName)
            .value_or(resolveActiveCuttingHeadPreset(effectiveSys));
    std::string axialErr;
    evaluateContourVectorInterference(source.profile, vp, &axialErr, &resolvedHead);
    if (!axialErr.empty()) {
      return {false, false, axialErr};
    }
    step.vectorProfile = vp;
    if (source.geometry.contourVectors.has_value() && *source.geometry.contourVectors == vp) {
      return {true, false, "Contour vectors unchanged"};
    }
    ensurePreCorrectionCaptured(source);
    source.geometry.contourVectors = vp;
    qualifySourceCurves(source, binding, digest);
    return {true, true, {}};
  }
  }

  return {false, false, "Unknown Part correction operation"};
}

void replayPartCorrectionSteps(
    LibraryPart &source,
    LayerPart &binding,
    const std::vector<PartCorrectionStep> &steps,
    const SystemConfig *systemConfig) {
  for (const auto &step : steps) {
    const auto res = applyPartCorrectionStep(source, binding, step, systemConfig);
    if (!res.success) {
      throw LayerError("Part correction replay failed: " + res.diagnostic);
    }
  }
}

} // namespace ltc
