#pragma once
#include "LtcpTypes.h"

namespace ltc::io {
struct LtcpPoint {
  double x = 0.0;
  double a = 0.0;
  double feedrate = 0.0;
  double power = 0.0;
  int type = 0;

  bool operator==(const LtcpPoint &) const = default;
};

struct LtcpJobPlacement {
  std::string id;
  PartId partId;
  double offsetMm = 0.0;
  double rotationDeg = 0.0;

  bool operator==(const LtcpJobPlacement &) const = default;
};

struct LtcpJobResult {
  ResultId id;
  std::vector<PartId> partIds;
  std::vector<std::string> order;
  std::vector<LtcpJobPlacement> placements;
  std::vector<LtcpPoint> points;
  std::vector<std::string> staleReasons;

  bool operator==(const LtcpJobResult &) const = default;
};

struct LtcpJob {
  JobScope scope = JobScope::Current;
  std::vector<LtcpJobResult> results;
  // A job fixture can be encoded before G4 is closed, but it is never a
  // production export until the normal/arc/units producer gate is accepted.
  bool experimental = true;
  std::string engineSignature = "declared-by-build";

  bool operator==(const LtcpJob &) const = default;
};

} // namespace ltc::io
