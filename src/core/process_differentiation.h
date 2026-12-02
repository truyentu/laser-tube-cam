#pragma once
#include "tube_document.h"
namespace ltc {
// Atomic at the caller's document transaction boundary. Returns false on no-op.
bool applyProcessDifferentiation(LibraryPart &,LayerPart &,const ProcessLabelsConfig &);
}
