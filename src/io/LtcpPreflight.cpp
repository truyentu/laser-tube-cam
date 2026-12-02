#include "LtcpPreflight.h"
#include "Base64.h"
#include "LtcpJsonPointer.h"
#include <nlohmann/json.hpp>
#include <set>
#include <algorithm>

namespace ltc::io {
namespace {
using json = nlohmann::json;
struct Preflight final : nlohmann::json_sax<json> {
  struct Frame { bool object; std::string path, key; size_t count = 0; std::set<std::string> keys; };
  const LtcpLimits &limits;
  std::vector<Frame> frames;
  size_t nodes = 0, budget = 0, assets = 0, placements = 0, points = 0, segments = 0;
  explicit Preflight(const LtcpLimits &limits) : limits(limits) {}
  [[noreturn]] static void limit(const std::string &path) { throw LtcpError(LtcpErrorCode::LimitExceeded,path.empty()?"/":path,"JSON allocation budget exceeded"); }
  void charge(size_t bytes, const std::string &path) {
    if (bytes > limits.maxDecodedBudgetBytes - std::min(budget,limits.maxDecodedBudgetBytes)) limit(path);
    budget += bytes;
  }
  std::string next() {
    if (++nodes > limits.maxNodes) limit("/");
    std::string path;
    if (!frames.empty()) {
      auto &parent = frames.back();
      if (parent.object) path = parent.path + "/" + jsonPointerToken(parent.key);
      else {
        path = parent.path + "/" + std::to_string(parent.count++);
        if ((parent.path == "/parts" || parent.path == "/job/sources" || parent.path == "/job/paths") &&
            parent.count > limits.maxParts) limit(parent.path);
        if (parent.path.ends_with("/placements") && ++placements > limits.maxPlacements) limit(parent.path);
        if (parent.path.ends_with("/points") && ++points > limits.maxPathPoints) limit(parent.path);
        if (parent.path.starts_with("/job/paths/") && parent.path.ends_with("/segments") &&
            ++segments > limits.maxPathPoints) limit(parent.path);
      }
    }
    if (path.starts_with("/job/paths/") &&
        (path.ends_with("/curve/start") || path.ends_with("/curve/end") || path.ends_with("/curve/center")) &&
        ++points > limits.maxPathPoints) limit(path);
    charge(64,path); // bounded node/reference overhead, in addition to string/asset bytes
    return path;
  }
  bool null() override { next(); return true; }
  bool boolean(bool) override { next(); return true; }
  bool number_integer(number_integer_t) override { next(); return true; }
  bool number_unsigned(number_unsigned_t) override { next(); return true; }
  bool number_float(number_float_t, const string_t&) override { next(); return true; }
  bool string(string_t &value) override {
    const auto path = next();
    if (path.starts_with("/assets/") && path.ends_with("/bytes")) {
      size_t decoded;
      try { decoded = base64DecodedSize(value); }
      catch (const LtcpError &e) { throw LtcpError(e.code,path,e.what()); }
      if (decoded > limits.maxDecodedAssetBytes - std::min(assets,limits.maxDecodedAssetBytes)) limit(path);
      assets += decoded; charge(decoded,path);
    } else charge(value.size(),path);
    return true;
  }
  bool binary(binary_t&) override { return false; }
  bool start(bool object) {
    const auto path = next();
    if (frames.size() >= limits.maxDepth) limit(path);
    frames.push_back({object,path,{}}); return true;
  }
  bool start_object(size_t) override { return start(true); }
  bool end_object() override { frames.pop_back(); return true; }
  bool start_array(size_t) override { return start(false); }
  bool end_array() override { frames.pop_back(); return true; }
  bool key(string_t &value) override {
    auto &frame = frames.back();
    const auto path = frame.path + "/" + jsonPointerToken(value);
    charge(value.size()+64,path);
    if (!frame.keys.insert(value).second) throw LtcpError(LtcpErrorCode::DuplicateKey,path,"Duplicate JSON object key");
    frame.key = value; return true;
  }
  bool parse_error(size_t, const std::string&, const nlohmann::detail::exception&) override { return false; }
};
}
void preflightJson(std::string_view bytes, const LtcpLimits &limits) {
  if (bytes.size() > limits.maxEncodedBytes) throw LtcpError(LtcpErrorCode::LimitExceeded,"/","Encoded file limit exceeded");
  Preflight sax(limits);
  if (!json::sax_parse(bytes.begin(),bytes.end(),&sax)) throw LtcpError(LtcpErrorCode::Syntax,"/","Invalid JSON");
}
}
