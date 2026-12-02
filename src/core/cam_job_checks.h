#pragma once
#include <core/cam_job.h>
#include <core/result.h>

namespace ltc::jobdetail {
using Check = Result<bool,CamPathError>;
inline constexpr std::size_t expansionLimit=1000000;
Check checkSourcePaths(const CamJob &);
Check checkResultPaths(const CamJob &);
} // namespace ltc::jobdetail
