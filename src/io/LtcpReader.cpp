#include "LtcpReader.h"
#include "Base64.h"
#include "LtcpValidation.h"
#include "LtcpAuthoring.h"
#include "LtcpPreflight.h"
#include "LtcpJsonPointer.h"
#include "CamJobJson.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <utility>

namespace ltc::io {
namespace {
using json = nlohmann::json;

[[noreturn]] void fail(LtcpErrorCode code, const std::string &path, const std::string &message) {
  throw LtcpError(code, path, message);
}
void knownFields(const json &object, const std::string &path, std::initializer_list<const char *> names) {
  if (!object.is_object()) fail(LtcpErrorCode::TypeMismatch,path,"Expected object");
  const std::set<std::string> allowed(names.begin(),names.end());
  for (const auto &[key,value] : object.items())
    if (!allowed.contains(key)) fail(LtcpErrorCode::InvalidValue,path+"/"+jsonPointerToken(key),"Unknown authoring field; use extensions for optional data");
}
const json &required(const json &object, const char *name, const std::string &path) {
  if (!object.is_object() || !object.contains(name)) fail(LtcpErrorCode::MissingField, path + "/" + name, "Required field is missing");
  return object.at(name);
}
const json &objectField(const json &object, const char *name, const std::string &path) {
  const auto &value = required(object, name, path);
  if (!value.is_object()) fail(LtcpErrorCode::TypeMismatch, path + "/" + name, "Expected object");
  return value;
}
const json &arrayField(const json &object, const char *name, const std::string &path) {
  const auto &value = required(object, name, path);
  if (!value.is_array()) fail(LtcpErrorCode::TypeMismatch, path + "/" + name, "Expected array");
  return value;
}
std::string stringValue(const json &value, const std::string &path) {
  if (!value.is_string()) fail(LtcpErrorCode::TypeMismatch, path, "Expected string");
  return value.get<std::string>();
}
bool boolValue(const json &value, const std::string &path) {
  if (!value.is_boolean()) fail(LtcpErrorCode::TypeMismatch, path, "Expected boolean");
  return value.get<bool>();
}
std::uint64_t uintValue(const json &value, const std::string &path) {
  if (value.is_number_unsigned()) return value.get<std::uint64_t>();
  if (value.is_number_integer() && value.get<std::int64_t>() >= 0) return value.get<std::uint64_t>();
  fail(LtcpErrorCode::TypeMismatch, path, "Expected non-negative integer");
}
int intValue(const json &value, const std::string &path) {
  const auto result = uintValue(value, path);
  if (result > static_cast<std::uint64_t>((std::numeric_limits<int>::max)()))
    fail(LtcpErrorCode::InvalidValue, path, "Integer is out of range");
  return static_cast<int>(result);
}
double numberValue(const json &value, const std::string &path) {
  if (!value.is_number()) fail(LtcpErrorCode::TypeMismatch, path, "Expected number");
  const auto result = value.get<double>();
  if (!std::isfinite(result)) fail(LtcpErrorCode::InvalidValue, path, "Number must be finite");
  return result;
}
std::vector<std::string> stringArray(const json &value, const std::string &path) {
  if (!value.is_array()) fail(LtcpErrorCode::TypeMismatch, path, "Expected string array");
  std::vector<std::string> result; result.reserve(value.size());
  for (std::size_t i = 0; i < value.size(); ++i) result.push_back(stringValue(value[i], path + "/" + std::to_string(i)));
  return result;
}
void common(const json &root, const char *kind, const std::string &path, std::string &engineSignature) {
  if (!root.is_object()) fail(LtcpErrorCode::TypeMismatch, path, "Root must be an object");
  const auto version = stringValue(required(root, "formatVersion", path), path + "/formatVersion");
  if (version != "2.0") fail(LtcpErrorCode::UnsupportedVersion, path + "/formatVersion", "Only formatVersion 2.0 is supported");
  const auto actualKind = stringValue(required(root, "kind", path), path + "/kind");
  if (actualKind != kind) fail(LtcpErrorCode::UnsupportedKind, path + "/kind", "Unexpected LTCP document kind");
  if (actualKind=="cam-project")
    knownFields(root,path,{"formatVersion","kind","units","generator","project","parts","layers","results","assets","resumeContext","capabilities","extensions"});
  else knownFields(root,path,{"formatVersion","kind","units","generator","job","capabilities","extensions"});
  const auto &unit = objectField(root, "units", path);
  const std::vector<std::pair<const char *, const char *>> expected = {
      {"length", "mm"}, {"angle", "deg"}, {"feedrate", "mm/min"},
      {"power", "W"}, {"pierceTime", "ms"}, {"estimatedTime", "s"}};
  for (const auto &[name, value] : expected)
    if (stringValue(required(unit, name, path + "/units"), path + "/units/" + name) != value)
      fail(LtcpErrorCode::InvalidValue, path + "/units/" + name, "Unsupported unit");
  const auto &generator = objectField(root, "generator", path);
  stringValue(required(generator, "name", path + "/generator"), path + "/generator/name");
  stringValue(required(generator, "version", path + "/generator"), path + "/generator/version");
  engineSignature = stringValue(required(generator, "engineSignature", path + "/generator"), path + "/generator/engineSignature");
  if (root.contains("capabilities")) {
    const auto &capabilities = root.at("capabilities");
    if (!capabilities.is_object()) fail(LtcpErrorCode::TypeMismatch, path + "/capabilities", "Expected object");
    if (capabilities.contains("required")) {
      const auto values = stringArray(capabilities.at("required"), path + "/capabilities/required");
      std::set<std::string> seen;
      for (const auto& value : values) {
        if (actualKind != "cam-project" || value != "result-merge/1.0")
          fail(LtcpErrorCode::UnsupportedCapability, path + "/capabilities/required", "Required capability is not accepted");
        if (!seen.insert(value).second)
          fail(LtcpErrorCode::InvalidValue, path + "/capabilities/required", "Duplicate required capability");
      }
    }
  }
}
JobScope jobScope(const std::string &value, const std::string &path) {
  if (value == "Current") return JobScope::Current;
  if (value == "Checked") return JobScope::Checked;
  if (value == "All") return JobScope::All;
  fail(LtcpErrorCode::InvalidValue, path, "Unknown job scope");
}

LtcpProject parseProject(const json &root, const LtcpLimits &limits) {
  LtcpProject document;
  common(root, "cam-project", "", document.engineSignature);
  document.project = readAuthoring(root);
  const bool hasMerge = std::any_of(document.project.results.begin(), document.project.results.end(),
    [](const auto& result) { return !result.mergeGroups.empty(); });
  if (hasMerge) {
    const auto required = root.contains("capabilities") && root.at("capabilities").contains("required")
      ? stringArray(root.at("capabilities").at("required"), "/capabilities/required") : std::vector<std::string>{};
    if (std::find(required.begin(), required.end(), "result-merge/1.0") == required.end())
      fail(LtcpErrorCode::RequiredCapabilityMissing, "/capabilities/required", "Merge metadata requires result-merge/1.0");
  }

  const auto &assets = arrayField(root, "assets", ""); document.assets.reserve(assets.size());
  std::size_t decodedBytes = 0;
  for (std::size_t i = 0; i < assets.size(); ++i) {
    const auto &value = assets[i]; const auto path = "/assets/" + std::to_string(i); LtcpAsset asset;
    knownFields(value,path,{"id","mediaType","originalName","sha256","bytes"});
    asset.id = stringValue(required(value, "id", path), path + "/id");
    asset.mediaType = stringValue(required(value, "mediaType", path), path + "/mediaType");
    asset.originalName = stringValue(required(value, "originalName", path), path + "/originalName");
    asset.sha256 = stringValue(required(value, "sha256", path), path + "/sha256");
    if (asset.sha256.size() != 64 || asset.sha256.find_first_not_of("0123456789abcdef") != std::string::npos)
      fail(LtcpErrorCode::AssetHashMismatch, path + "/sha256", "Asset requires a lowercase SHA-256 digest");
    const auto encoded = stringValue(required(value, "bytes", path), path + "/bytes");
    const auto size = base64DecodedSize(encoded);
    if (size > limits.maxDecodedAssetBytes - std::min(decodedBytes, limits.maxDecodedAssetBytes))
      fail(LtcpErrorCode::LimitExceeded, path + "/bytes", "Decoded asset limit exceeded");
    asset.bytes = base64Decode(encoded);
    decodedBytes += asset.bytes.size(); document.assets.push_back(std::move(asset));
  }
  if (root.contains("resumeContext") && !root.at("resumeContext").is_null()) {
    const auto &resume = root.at("resumeContext");
    try {
      const LtcpResumeContext context{
        stringValue(required(resume, "partId", "/resumeContext"), "/resumeContext/partId"),
        stringValue(required(resume, "resultId", "/resumeContext"), "/resumeContext/resultId"),
        stringValue(required(resume, "layerId", "/resumeContext"), "/resumeContext/layerId")};
      if (validResumeContext(document,context)) document.resumeContext=context;
    } catch (const LtcpError &) { document.resumeContext.reset(); }
  }
  if (root.contains("extensions")) {
    const auto &extensions=objectField(root,"extensions","");
    for (const auto &[key,value] : extensions.items()) document.extensions[key]=value.dump();
  }
  validateProject(document, limits);
  return document;
}

LtcpJob parseJob(const json &root, const LtcpLimits &limits) {
  LtcpJob document; common(root, "cam-job", "", document.engineSignature);
  const auto &job = objectField(root, "job", "");
  document.scope = jobScope(stringValue(required(job, "scope", "/job"), "/job/scope"), "/job/scope");
  document.experimental = boolValue(required(job, "experimental", "/job"), "/job/experimental");
  const auto &results = arrayField(job, "results", "/job");
  document.results.reserve(results.size());
  for (std::size_t i = 0; i < results.size(); ++i) {
    const auto &value = results[i]; const auto path = "/job/results/" + std::to_string(i); LtcpJobResult result;
    result.id = stringValue(required(value, "id", path), path + "/id");
    result.partIds = stringArray(required(value, "partIds", path), path + "/partIds");
    result.order = stringArray(required(value, "order", path), path + "/order");
    const auto &placements = arrayField(value, "placements", path); result.placements.reserve(placements.size());
    for (std::size_t j = 0; j < placements.size(); ++j) {
      const auto &item = placements[j]; const auto placementPath = path + "/placements/" + std::to_string(j);
      result.placements.push_back({stringValue(required(item, "id", placementPath), placementPath + "/id"),
        stringValue(required(item, "partId", placementPath), placementPath + "/partId"),
        numberValue(required(item, "offsetMm", placementPath), placementPath + "/offsetMm"),
        numberValue(required(item, "rotationDeg", placementPath), placementPath + "/rotationDeg")});
    }
    const auto &points = arrayField(value, "points", path); result.points.reserve(points.size());
    for (std::size_t j = 0; j < points.size(); ++j) {
      const auto &item = points[j]; const auto pointPath = path + "/points/" + std::to_string(j);
      result.points.push_back({numberValue(required(item, "x", pointPath), pointPath + "/x"),
        numberValue(required(item, "a", pointPath), pointPath + "/a"),
        numberValue(required(item, "feedrate", pointPath), pointPath + "/feedrate"),
        numberValue(required(item, "power", pointPath), pointPath + "/power"),
        intValue(required(item, "type", pointPath), pointPath + "/type")});
    }
    result.staleReasons = stringArray(required(value, "staleReasons", path), path + "/staleReasons");
    document.results.push_back(std::move(result));
  }
  validateJob(document, limits);
  return document;
}

LtcpDocument parseDocument(std::string_view bytes, const LtcpLimits &limits) {
  preflightJson(bytes,limits);
  json root;
  try { root=json::parse(bytes.begin(),bytes.end()); }
  catch (const json::exception &) { fail(LtcpErrorCode::Syntax,"/","Invalid JSON"); }
  const auto kind = stringValue(required(root, "kind", ""), "/kind");
  if (kind == "cam-project") return {LtcpKind::Project, parseProject(root, limits)};
  if (kind == "cam-job" && root.contains("jobSchema"))
    return {LtcpKind::Job, readCamJobEnvelope(root, limits)};
  if (kind == "cam-job") return {LtcpKind::Job, parseJob(root, limits)};
  fail(LtcpErrorCode::UnsupportedKind, "/kind", "Unknown LTCP document kind");
}
}

LtcpDocument decode(std::string_view bytes, const LtcpLimits &limits) { return parseDocument(bytes, limits); }

LtcpProject decodeProject(std::string_view bytes, const LtcpLimits &limits) {
  auto document = decode(bytes, limits);
  if (document.kind != LtcpKind::Project) fail(LtcpErrorCode::UnsupportedKind, "/kind", "Expected cam-project");
  return std::get<LtcpProject>(std::move(document.payload));
}

LtcpJob decodeJob(std::string_view bytes, const LtcpLimits &limits) {
  auto document = decode(bytes, limits);
  if (document.kind != LtcpKind::Job) fail(LtcpErrorCode::UnsupportedKind, "/kind", "Expected cam-job");
  if (!std::holds_alternative<LtcpJob>(document.payload))
    fail(LtcpErrorCode::UnsupportedKind, "/jobSchema", "Typed cam-job requires decodeCamJob");
  return std::get<LtcpJob>(std::move(document.payload));
}

} // namespace ltc::io
