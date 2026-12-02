#pragma once
#ifdef LTC_HAS_OCCT
#include <geometry/api/ITubeAnalyzer.h>
#include <TopoDS_Shape.hxx>
namespace ltc {
// Input is axis-aligned and envelope-centered. Commit the canonical axial
// roll only after a complete material-section match at an intact station.
std::optional<TubeInfo> recognizeOcctOpenProfile(TopoDS_Shape &);
}
#endif
