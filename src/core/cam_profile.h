#pragma once
#include <optional>
#include <string>

namespace ltc {
// Persisted profile vocabulary. It deliberately keeps profile kinds that the
// current geometry engine cannot yet produce instead of coercing them to Round.
enum class CamProfileKind {
  Circle,
  Square,
  Rectangle,
  Ellipse,
  Stadium,
  Angle,
  Channel,
  HBeam,
  HotRolledAngle,
  HotRolledChannel,
  FlatSteel,
  CSteel,
  TSteel
};

inline const char *camProfileKindName(CamProfileKind kind) {
  switch (kind) {
  case CamProfileKind::Circle: return "circle";
  case CamProfileKind::Square: return "square";
  case CamProfileKind::Rectangle: return "rectangle";
  case CamProfileKind::Ellipse: return "ellipse";
  case CamProfileKind::Stadium: return "stadium";
  case CamProfileKind::Angle: return "angle";
  case CamProfileKind::Channel: return "channel";
  case CamProfileKind::HBeam: return "h-beam";
  case CamProfileKind::HotRolledAngle: return "hot-rolled-angle";
  case CamProfileKind::HotRolledChannel: return "hot-rolled-channel";
  case CamProfileKind::FlatSteel: return "flat-steel";
  case CamProfileKind::CSteel: return "c-steel";
  case CamProfileKind::TSteel: return "t-steel";
  }
  return "unknown";
}

inline std::optional<CamProfileKind> camProfileKindFromName(const std::string &name) {
  if (name == "circle") return CamProfileKind::Circle;
  if (name == "square") return CamProfileKind::Square;
  if (name == "rectangle") return CamProfileKind::Rectangle;
  if (name == "ellipse") return CamProfileKind::Ellipse;
  if (name == "stadium") return CamProfileKind::Stadium;
  if (name == "angle") return CamProfileKind::Angle;
  if (name == "channel") return CamProfileKind::Channel;
  if (name == "h-beam") return CamProfileKind::HBeam;
  if (name == "hot-rolled-angle") return CamProfileKind::HotRolledAngle;
  if (name == "hot-rolled-channel") return CamProfileKind::HotRolledChannel;
  if (name == "flat-steel") return CamProfileKind::FlatSteel;
  if (name == "c-steel") return CamProfileKind::CSteel;
  if (name == "t-steel") return CamProfileKind::TSteel;
  return std::nullopt;
}

struct CamProfile {
  CamProfileKind kind = CamProfileKind::Circle;
  double diameterMm = 0.0;
  double widthMm = 0.0;
  double heightMm = 0.0;
  double cornerRadiusMm = 0.0;
  double lengthMm = 0.0, wallMm = 0.0, seamAngleDeg = 0.0;
  double webThicknessMm = 0.0;
  double tipRadiusMm = 0.0;
  double flangeSlope = 0.0;
  double flangeLengthMm = 0.0;
  // End planes in the part frame; zero is a straight end.
  double beginMiterDeg = 0.0, beginBevelDeg = 0.0;
  double endMiterDeg = 0.0, endBevelDeg = 0.0;

  bool operator==(const CamProfile &) const = default;
};

inline bool camIsOpenProfile(const CamProfile &p) {
  return p.kind == CamProfileKind::Angle ||
         p.kind == CamProfileKind::Channel ||
         p.kind == CamProfileKind::HBeam ||
         p.kind == CamProfileKind::HotRolledAngle ||
         p.kind == CamProfileKind::HotRolledChannel ||
         p.kind == CamProfileKind::FlatSteel ||
         p.kind == CamProfileKind::CSteel ||
         p.kind == CamProfileKind::TSteel;
}
inline bool camIsAngleLike(CamProfileKind kind) {
  return kind == CamProfileKind::Angle || kind == CamProfileKind::HotRolledAngle;
}
inline bool camIsChannelLike(CamProfileKind kind) {
  return kind == CamProfileKind::Channel ||
         kind == CamProfileKind::HotRolledChannel ||
         kind == CamProfileKind::CSteel;
}
inline bool camIsDisjointOpenProfile(CamProfileKind kind) {
  return kind == CamProfileKind::HBeam || kind == CamProfileKind::TSteel;
}
inline double effectiveWebThicknessMm(const CamProfile &p) {
  return p.webThicknessMm>0?p.webThicknessMm:p.wallMm;
}

} // namespace ltc
