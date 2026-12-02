#pragma once

#include "LtcpFormat.h"

namespace ltc::io {
LtcpDocument decode(std::string_view bytes, const LtcpLimits &limits);
LtcpProject decodeProject(std::string_view bytes, const LtcpLimits &limits);
LtcpJob decodeJob(std::string_view bytes, const LtcpLimits &limits);
} // namespace ltc::io
