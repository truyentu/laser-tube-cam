#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace ltc::io {
std::string base64Encode(const std::vector<std::uint8_t> &bytes);
std::vector<std::uint8_t> base64Decode(std::string_view encoded);
std::size_t base64DecodedSize(std::string_view encoded);
std::string sha256Hex(const std::vector<std::uint8_t> &bytes);
} // namespace ltc::io
