#pragma once

#include <cstdint>
#include <string>

namespace ltc {

// Stable identifiers are persisted values. They must never be derived from a
// displayed row number or a process-local pointer/handle.
using StableId = std::string;
using ProjectId = StableId;
using PartId = StableId;
using LayerId = StableId;
using ResultId = StableId;
using AssetId = StableId;

inline bool isValidStableId(const std::string &value) {
  if (value.empty()) return false;
  for (std::size_t i = 0; i < value.size();) {
    const auto c = static_cast<unsigned char>(value[i++]);
    std::uint32_t code = c, minimum = 0;
    std::size_t extra = 0;
    if (c >= 0xf0 && c <= 0xf4) { code = c & 7; minimum = 0x10000; extra = 3; }
    else if (c >= 0xe0 && c <= 0xef) { code = c & 15; minimum = 0x800; extra = 2; }
    else if (c >= 0xc2 && c <= 0xdf) { code = c & 31; minimum = 0x80; extra = 1; }
    else if (c >= 0x80) return false;
    if (extra > value.size() - i) return false;
    for (std::size_t j = 0; j < extra; ++j) {
      const auto tail = static_cast<unsigned char>(value[i++]);
      if ((tail & 0xc0) != 0x80) return false;
      code = (code << 6) | (tail & 63);
    }
    if (code < minimum || code < 32 || (code >= 127 && code <= 159) ||
        code > 0x10ffff || (code >= 0xd800 && code <= 0xdfff)) return false;
  }
  return true;
}

} // namespace ltc
