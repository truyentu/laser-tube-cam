#include "Base64.h"
#include "LtcpFormat.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <iomanip>
#include <sstream>

namespace ltc::io {

namespace {
constexpr char kBase64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::uint32_t rotr(std::uint32_t value, std::uint32_t amount) {
  return (value >> amount) | (value << (32u - amount));
}

class Sha256 {
public:
  Sha256() {
    state_ = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
              0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
  }

  void update(const std::uint8_t *data, std::size_t size) {
    const auto total = size;
    while (size != 0) {
      const auto take = std::min(size, block_.size() - used_);
      std::memcpy(block_.data() + used_, data, take);
      used_ += take; data += take; size -= take;
      if (used_ == block_.size()) { transform(block_.data()); used_ = 0; }
    }
    bitLength_ += static_cast<std::uint64_t>(total) * 8u;
  }

  std::array<std::uint8_t, 32> finish() {
    const auto originalBits = bitLength_;
    block_[used_++] = 0x80u;
    if (used_ > 56) {
      while (used_ < 64) block_[used_++] = 0;
      transform(block_.data()); used_ = 0;
    }
    while (used_ < 56) block_[used_++] = 0;
    for (int i = 7; i >= 0; --i) block_[used_++] = static_cast<std::uint8_t>(originalBits >> (i * 8));
    transform(block_.data());
    std::array<std::uint8_t, 32> result{};
    for (std::size_t i = 0; i < state_.size(); ++i) {
      result[i * 4] = static_cast<std::uint8_t>(state_[i] >> 24);
      result[i * 4 + 1] = static_cast<std::uint8_t>(state_[i] >> 16);
      result[i * 4 + 2] = static_cast<std::uint8_t>(state_[i] >> 8);
      result[i * 4 + 3] = static_cast<std::uint8_t>(state_[i]);
    }
    return result;
  }

private:
  std::array<std::uint32_t, 8> state_{};
  std::array<std::uint8_t, 64> block_{};
  std::size_t used_ = 0;
  std::uint64_t bitLength_ = 0;

  void transform(const std::uint8_t *block) {
    static constexpr std::array<std::uint32_t, 64> k = {
      0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
      0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
      0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
      0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
      0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
      0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
      0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
      0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u};
    std::array<std::uint32_t, 64> w{};
    for (std::size_t i = 0; i < 16; ++i)
      w[i] = (static_cast<std::uint32_t>(block[i * 4]) << 24) |
             (static_cast<std::uint32_t>(block[i * 4 + 1]) << 16) |
             (static_cast<std::uint32_t>(block[i * 4 + 2]) << 8) |
             static_cast<std::uint32_t>(block[i * 4 + 3]);
    for (std::size_t i = 16; i < 64; ++i) {
      const auto s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
      const auto s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    auto a=state_[0], b=state_[1], c=state_[2], d=state_[3], e=state_[4], f=state_[5], g=state_[6], h=state_[7];
    for (std::size_t i = 0; i < 64; ++i) {
      const auto s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
      const auto ch = (e & f) ^ ((~e) & g);
      const auto t1 = h + s1 + ch + k[i] + w[i];
      const auto s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
      const auto maj = (a & b) ^ (a & c) ^ (b & c);
      const auto t2 = s0 + maj;
      h=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
    }
    state_[0]+=a; state_[1]+=b; state_[2]+=c; state_[3]+=d;
    state_[4]+=e; state_[5]+=f; state_[6]+=g; state_[7]+=h;
  }
};

int decodeChar(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+') return 62;
  if (c == '/') return 63;
  return -1;
}
}

std::string base64Encode(const std::vector<std::uint8_t> &bytes) {
  std::string result;
  result.reserve(((bytes.size() + 2) / 3) * 4);
  for (std::size_t i = 0; i < bytes.size(); i += 3) {
    const auto remaining = bytes.size() - i;
    const std::uint32_t value = (static_cast<std::uint32_t>(bytes[i]) << 16) |
      (remaining > 1 ? static_cast<std::uint32_t>(bytes[i + 1]) << 8 : 0u) |
      (remaining > 2 ? static_cast<std::uint32_t>(bytes[i + 2]) : 0u);
    result.push_back(kBase64[(value >> 18) & 63]);
    result.push_back(kBase64[(value >> 12) & 63]);
    result.push_back(remaining > 1 ? kBase64[(value >> 6) & 63] : '=');
    result.push_back(remaining > 2 ? kBase64[value & 63] : '=');
  }
  return result;
}

std::size_t base64DecodedSize(std::string_view encoded) {
  if (encoded.size() % 4 != 0) throw LtcpError(LtcpErrorCode::InvalidValue, "/assets/bytes", "Invalid base64 length");
  for (std::size_t i = 0; i < encoded.size(); i += 4) {
    const int a = decodeChar(encoded[i]);
    const int b = decodeChar(encoded[i + 1]);
    const int c = encoded[i + 2] == '=' ? -2 : decodeChar(encoded[i + 2]);
    const int d = encoded[i + 3] == '=' ? -2 : decodeChar(encoded[i + 3]);
    const bool final = i + 4 == encoded.size();
    if (a < 0 || b < 0 || c == -1 || d == -1 || (!final && (c == -2 || d == -2)) ||
        (c == -2 && d != -2) || (c == -2 && (b & 15) != 0) || (d == -2 && c >= 0 && (c & 3) != 0))
      throw LtcpError(LtcpErrorCode::InvalidValue, "/assets/bytes", "Invalid base64 character or padding");
  }
  const auto padding = encoded.empty() ? 0u : encoded.back() != '=' ? 0u : encoded[encoded.size()-2] == '=' ? 2u : 1u;
  return (encoded.size() / 4) * 3 - padding;
}

std::vector<std::uint8_t> base64Decode(std::string_view encoded) {
  const auto size = base64DecodedSize(encoded);
  std::vector<std::uint8_t> result;
  result.reserve(size);
  for (std::size_t i = 0; i < encoded.size(); i += 4) {
    const int a = decodeChar(encoded[i]), b = decodeChar(encoded[i+1]);
    const int c = encoded[i+2] == '=' ? -2 : decodeChar(encoded[i+2]);
    const int d = encoded[i+3] == '=' ? -2 : decodeChar(encoded[i+3]);
    const auto value = (static_cast<std::uint32_t>(a) << 18) |
                       (static_cast<std::uint32_t>(b) << 12) |
                       (static_cast<std::uint32_t>(c < 0 ? 0 : c) << 6) |
                       static_cast<std::uint32_t>(d < 0 ? 0 : d);
    result.push_back(static_cast<std::uint8_t>(value >> 16));
    if (c != -2) result.push_back(static_cast<std::uint8_t>(value >> 8));
    if (d != -2) result.push_back(static_cast<std::uint8_t>(value));
  }
  return result;
}

std::string sha256Hex(const std::vector<std::uint8_t> &bytes) {
  Sha256 sha;
  sha.update(bytes.data(), bytes.size());
  const auto digest = sha.finish();
  std::ostringstream out;
  out << std::hex << std::setfill('0');
  for (const auto b : digest) out << std::setw(2) << static_cast<unsigned>(b);
  return out.str();
}

} // namespace ltc::io
