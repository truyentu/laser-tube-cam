#pragma once
#include "tube_document.h"
namespace ltc {
// Computes flange thick root zone width L_root on H-beam / T-steel.
// When forceCustomFormula is true (or config.hBeamCustom is true), uses
// L_root = min(0.85 * W, t_w + N * R + 2 * x); otherwise uses recommendation rule.
double hBeamRootZoneWidthMm(const CamProfile &p, const ProcessLabelsConfig &config, bool forceCustomFormula = false);
// Atomic at the caller's document transaction boundary. Returns false on no-op.
bool applyProcessDifferentiation(LibraryPart &,LayerPart &,const ProcessLabelsConfig &);
}
