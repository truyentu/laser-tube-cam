#pragma once

#include <core/cam_path.h>
#include <core/cam_profile.h>
#include <core/result.h>

namespace ltc {
// Validates the entire primitive, including rectangular interior face bounds.
Result<bool, CamPathError> validateChartCurve(const CamProfile &, const ChartCurve &);
} // namespace ltc
