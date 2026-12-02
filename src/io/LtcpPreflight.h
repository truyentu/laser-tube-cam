#pragma once
#include "LtcpFormat.h"
namespace ltc::io {
// Streaming resource/duplicate-key validation before constructing a JSON DOM.
void preflightJson(std::string_view, const LtcpLimits &);
}
