#pragma once
#include <toolpath/CamPathProducer.h>

namespace ltc {
// Detached accepted-intent composition; raw source geometry is never mutated.
Result<CamSourcePaths,CamPathError> applyCamCraft(const CamPart &,const CamSourcePaths &);
} // namespace ltc
