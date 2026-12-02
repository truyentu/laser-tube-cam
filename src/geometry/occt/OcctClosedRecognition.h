#pragma once
#ifdef LTC_HAS_OCCT
#include <geometry/api/ITubeAnalyzer.h>
#include <TopoDS_Shape.hxx>
namespace ltc {
std::optional<TubeInfo> recognizeOcctClosedSection(const TopoDS_Shape &, bool onlyOuterWall = false);
}
#endif
