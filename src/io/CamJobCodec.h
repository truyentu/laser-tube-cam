#pragma once
#include "LtcpTypes.h"
#include <core/cam_job.h>
#include <map>
#include <string>
#include <string_view>

namespace ltc::io {
struct CamJobDocument {
    CamJob job;
    std::map<std::string,std::string> extensions;
};
std::string encodeCamJob(const CamJobDocument &, const LtcpLimits &limits = {});
CamJobDocument decodeCamJob(std::string_view, const LtcpLimits &limits = {});
void validateCamJob(const CamJob &, const LtcpLimits &limits = {});
} // namespace ltc::io
