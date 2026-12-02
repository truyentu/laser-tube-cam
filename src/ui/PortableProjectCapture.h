#pragma once
#include <core/tube_document.h>
#include <io/LtcpFormat.h>

namespace ltc {
inline constexpr const char *portableEngineSignature = "ltc-authoring-circle-dxf-step-v1";
io::LtcpProject capturePortableProject(const TubeDocument &);
void captureResultInputs(TubeDocument &, const std::string &resultId);
}
