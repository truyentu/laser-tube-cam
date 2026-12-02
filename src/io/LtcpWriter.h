#pragma once

#include "LtcpFormat.h"

namespace ltc::io {
std::string encodeProject(const LtcpProject &document, const LtcpLimits &limits);
std::string encodeJob(const LtcpJob &document, const LtcpLimits &limits);
} // namespace ltc::io
