#pragma once
#include "import_options.h"
#include <cstdint>
#include <string>
#include <vector>

namespace ltc {
// Immutable accepted input, copied with a source workset. The original path
// never supplies replacement bytes during Save.
struct SourceAsset {
  std::string id, mediaType;
  std::string originalName;
  std::vector<std::uint8_t> bytes;
  ImportOptions options;
  bool operator==(const SourceAsset &) const = default;
};
}
