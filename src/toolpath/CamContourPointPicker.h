#pragma once
#include "CamPathProducer.h"
namespace ltc {
struct CamContourPointHit {
    ContourRef contour;
    double arclengthMm=0,normalizedRatio=0,distance3DMm=0;
    Vec3 position;
};
std::optional<CamContourPointHit> projectPointToCamContours(
    const CamPart &,const CamSourcePaths &,Vec3 picked,double pickToleranceMm,
    std::optional<ContourRef> preferred=std::nullopt);
}
