#pragma once
#ifdef LTC_HAS_OCCT
#include <core/tube_profile.h>
#include <TopoDS_Wire.hxx>
#include <TopoDS_Face.hxx>
namespace ltc {
// Exact planar outer or inward-offset section, oriented with normal +X.
TopoDS_Wire occtSectionWire(const TubeProfile &, double x, double inset=0);
TopoDS_Wire occtOpenSectionWire(const TubeProfile &, double x);
TopoDS_Face occtSectionFace(const TubeProfile &, double x);
}
#endif
