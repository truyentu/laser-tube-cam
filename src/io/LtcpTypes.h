#pragma once
#include <core/cam_ids.h>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ltc::io {
enum class LtcpKind { Project, Job };
enum class JobScope { Current, Checked, All };

enum class LtcpErrorCode {
  Syntax,
  DuplicateKey,
  UnsupportedVersion,
  UnsupportedKind,
  UnsupportedCapability,
  TypeMismatch,
  MissingField,
  InvalidValue,
  LimitExceeded,
  DuplicateId,
  DanglingReference,
  AssetHashMismatch,
  EmptyResults,
  StaleResults,
  NoCurrentResult,
  NoCheckedResults,
  RequiredCapabilityMissing
};

struct LtcpError : std::runtime_error {
  LtcpErrorCode code;
  std::string path;

  LtcpError(LtcpErrorCode code, std::string path, std::string message)
      : std::runtime_error(std::move(message)), code(code), path(std::move(path)) {}
};

struct LtcpLimits {
  std::size_t maxEncodedBytes = 128u * 1024u * 1024u;
  std::size_t maxDecodedAssetBytes = 32u * 1024u * 1024u;
  std::size_t maxParts = 4096;
  std::size_t maxPlacements = 100000;
  std::size_t maxPathPoints = 1000000;
  std::size_t maxDepth = 64;
  std::size_t maxNodes = 1000000;
  std::size_t maxDecodedBudgetBytes = 32u * 1024u * 1024u;
};

struct LtcpAsset {
  AssetId id;
  std::string mediaType;
  std::string originalName;
  std::vector<std::uint8_t> bytes;
  std::string sha256;

  bool operator==(const LtcpAsset &) const = default;
};

struct LtcpResumeContext {
  std::string partId;
  std::string resultId;
  std::string layerId;

  bool operator==(const LtcpResumeContext &) const = default;
};

} // namespace ltc::io
