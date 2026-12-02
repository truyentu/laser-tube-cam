#pragma once

#include <nlohmann/json.hpp>

namespace ltc::worker {

inline constexpr const char *kWorkerVersion = "1.0.0";
inline constexpr const char *kWorkerProtocol = "laser-cam-worker-v1";

nlohmann::json executeSelfCheck();
nlohmann::json executeRequest(const nlohmann::json &request);
int runCli(int argc, char *argv[]);

} // namespace ltc::worker
