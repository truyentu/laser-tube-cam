#pragma once
#include "LtcpTypes.h"
#include "LtcpJob.h"
#include "CamJobCodec.h"
#include <core/cam_project.h>
#include <map>
#include <optional>
#include <string_view>
#include <variant>

namespace ltc::io {
struct LtcpProject {
  CamProject project;
  std::vector<LtcpAsset> assets;
  std::optional<LtcpResumeContext> resumeContext;
  std::string engineSignature = "declared-by-build";
  // Each value is opaque JSON retained semantically, without a JSON dependency
  // in the core authoring model. Keys belong to optional vendor extensions.
  std::map<std::string, std::string> extensions;

  bool operator==(const LtcpProject &) const = default;
};

struct LtcpDocument {
  LtcpKind kind = LtcpKind::Project;
  std::variant<LtcpProject, LtcpJob, CamJobDocument> payload;
};

std::string sha256Hex(const std::vector<std::uint8_t> &bytes);
std::string base64Encode(const std::vector<std::uint8_t> &bytes);
std::vector<std::uint8_t> base64Decode(std::string_view encoded);

void validateProject(const LtcpProject &document, const LtcpLimits &limits = {});
void validateJob(const LtcpJob &document, const LtcpLimits &limits = {});

std::string encodeProject(const LtcpProject &document,
                          const LtcpLimits &limits = {});
std::string encodeJob(const LtcpJob &document,
                      const LtcpLimits &limits = {});
LtcpDocument decode(std::string_view bytes, const LtcpLimits &limits = {});
LtcpProject decodeProject(std::string_view bytes, const LtcpLimits &limits = {});
LtcpJob decodeJob(std::string_view bytes, const LtcpLimits &limits = {});

} // namespace ltc::io
