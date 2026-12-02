#pragma once
#include "CamPathProducer.h"

namespace ltc::camdetail {
inline constexpr std::size_t segmentBudget = 250000;
inline constexpr double windingBudget = 1000000;
using Segments = Result<std::vector<CamPathSegment>,CamPathError>;
using Check = Result<bool,CamPathError>;
CamPathError error(CamPathIssue,const char *);
double perimeter(const CamProfile &);
std::optional<CamFace> faceAt(const CamProfile &,double s);
SurfaceNode first(const ChartCurve &);
SurfaceNode last(const ChartCurve &);
Segments splitPrimitive(const CamProfile &,const SourceCurve &,CamPathRole,
                        std::optional<double> bound = std::nullopt,
                        std::optional<CamFace> preferredFace = std::nullopt);
Segments projectEdge(const CamProfile &,const SourceCurve &,CamPathRole,
                     std::optional<ChartPoint> previous);
} // namespace ltc::camdetail
