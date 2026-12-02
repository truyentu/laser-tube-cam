#pragma once
#include <geometry/api/IDxfReader.h>
#include <core/source_curve.h>

namespace ltc {
std::vector<SourceCurve> entitySourceCurves(const DxfEntity &, const std::string &fallbackKey,
                                            bool decodeBulgedPolylines = false);
SourceCurve reversedSourceCurve(SourceCurve);
} // namespace ltc
