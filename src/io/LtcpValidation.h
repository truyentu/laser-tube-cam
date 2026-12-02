#pragma once

#include "LtcpFormat.h"

namespace ltc::io {
bool validResumeContext(const LtcpProject &, const LtcpResumeContext &);
}

namespace ltc::io {
void validateProject(const LtcpProject &document, const LtcpLimits &limits);
void validateJob(const LtcpJob &document, const LtcpLimits &limits);
} // namespace ltc::io
