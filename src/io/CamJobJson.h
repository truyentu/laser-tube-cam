#pragma once
#include "CamJobCodec.h"
#include <nlohmann/json.hpp>

namespace ltc::io {
// Private dispatch seam: callers must run streaming preflight before DOM parse.
CamJobDocument readCamJobEnvelope(const nlohmann::json &, const LtcpLimits &);
} // namespace ltc::io
