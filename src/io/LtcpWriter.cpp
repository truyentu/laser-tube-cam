#include "LtcpWriter.h"
#include "Base64.h"
#include "LtcpValidation.h"
#include "LtcpAuthoring.h"
#include "LtcpPreflight.h"
#include "LtcpJsonPointer.h"
#include <nlohmann/json.hpp>

static_assert(NLOHMANN_JSON_VERSION_MAJOR == 3 &&
              NLOHMANN_JSON_VERSION_MINOR == 12 &&
              NLOHMANN_JSON_VERSION_PATCH == 0,
              "LTCP requires the pinned nlohmann/json 3.12.0 dependency");

namespace ltc::io {
namespace {
using json = nlohmann::json;

json units() {
  return {{"length", "mm"}, {"angle", "deg"}, {"feedrate", "mm/min"},
          {"power", "W"}, {"pierceTime", "ms"}, {"estimatedTime", "s"}};
}
std::string kindName(LtcpKind kind) { return kind == LtcpKind::Project ? "cam-project" : "cam-job"; }
std::string scopeName(JobScope scope) {
  switch (scope) { case JobScope::Current: return "Current"; case JobScope::Checked: return "Checked"; case JobScope::All: return "All"; }
  return "Current";
}
json projectPayload(const LtcpProject &document, const LtcpLimits &limits) {
  auto authoring = writeAuthoring(document.project);
  json assets = json::array();
  for (const auto &item : document.assets) {
    const auto digest = sha256Hex(item.bytes);
    if (!item.sha256.empty() && item.sha256 != digest)
      throw LtcpError(LtcpErrorCode::AssetHashMismatch, "/assets/sha256", "Asset digest does not match bytes");
    assets.push_back({{"id", item.id}, {"mediaType", item.mediaType}, {"originalName", item.originalName},
                      {"sha256", digest}, {"bytes", base64Encode(item.bytes)}});
  }
  json resume = nullptr;
  if (document.resumeContext && validResumeContext(document,*document.resumeContext)) resume = {{"partId", document.resumeContext->partId},
                                        {"resultId", document.resumeContext->resultId},
                                        {"layerId", document.resumeContext->layerId}};
  json payload = {{"formatVersion", "2.0"}, {"kind", kindName(LtcpKind::Project)}, {"units", units()},
          {"generator", {{"name", "laser_asking-cam"}, {"version", "0.1.0"},
                          {"engineSignature", document.engineSignature}}},
          {"project", authoring.at("project")}, {"parts", authoring.at("parts")},
          {"layers", authoring.at("layers")}, {"results", authoring.at("results")}, {"assets", assets},
          {"resumeContext", resume}};
  for (const auto& result : document.project.results)
    if (!result.mergeGroups.empty()) {
      payload["capabilities"] = {{"required", json::array({"result-merge/1.0"})}};
      break;
    }
  if (!document.extensions.empty()) {
    auto extensions=json::object();
    for (const auto &[key,value] : document.extensions) {
      try { preflightJson(value,limits); }
      catch (const LtcpError &e) { throw LtcpError(e.code,"/extensions/"+jsonPointerToken(key),e.what()); }
      try { extensions[key]=json::parse(value); }
      catch (const json::exception &) { throw LtcpError(LtcpErrorCode::InvalidValue,"/extensions/"+jsonPointerToken(key),"Invalid extension JSON"); }
    }
    payload["extensions"]=std::move(extensions);
  }
  return payload;
}
json jobPayload(const LtcpJob &document) {
  json results = json::array();
  for (const auto &item : document.results) {
    json placements = json::array(), points = json::array();
    for (const auto &placement : item.placements)
      placements.push_back({{"id", placement.id}, {"partId", placement.partId},
                            {"offsetMm", placement.offsetMm}, {"rotationDeg", placement.rotationDeg}});
    for (const auto &point : item.points)
      points.push_back({{"x", point.x}, {"a", point.a}, {"feedrate", point.feedrate},
                        {"power", point.power}, {"type", point.type}});
    results.push_back({{"id", item.id}, {"partIds", item.partIds}, {"order", item.order},
                       {"placements", placements}, {"points", points}, {"staleReasons", item.staleReasons}});
  }
  return {{"formatVersion", "2.0"}, {"kind", kindName(LtcpKind::Job)}, {"units", units()},
          {"generator", {{"name", "laser_asking-cam"}, {"version", "0.1.0"},
                          {"engineSignature", document.engineSignature}}},
          {"job", {{"scope", scopeName(document.scope)}, {"experimental", document.experimental},
                    {"results", results}}}};
}
std::string finish(const json &value, const LtcpLimits &limits) {
  std::string encoded;
  try { encoded=value.dump(2); }
  catch (const json::exception &) { throw LtcpError(LtcpErrorCode::InvalidValue,"/","Invalid JSON value or UTF-8"); }
  if (encoded.size() > limits.maxEncodedBytes)
    throw LtcpError(LtcpErrorCode::LimitExceeded, "/", "Encoded file limit exceeded");
  preflightJson(encoded,limits);
  return encoded;
}
}

std::string encodeProject(const LtcpProject &document, const LtcpLimits &limits) {
  validateProject(document, limits);
  return finish(projectPayload(document, limits), limits);
}

std::string encodeJob(const LtcpJob &document, const LtcpLimits &limits) {
  validateJob(document, limits);
  return finish(jobPayload(document), limits);
}

} // namespace ltc::io
