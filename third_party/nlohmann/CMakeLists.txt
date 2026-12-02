set(NLOHMANN_JSON_PINNED_SHA256 "aaf127c04cb31c406e5b04a63f1ae89369fccde6d8fa7cdda1ed4f32dfc5de63")
file(SHA256 "${CMAKE_CURRENT_SOURCE_DIR}/include/nlohmann/json.hpp" NLOHMANN_JSON_ACTUAL_SHA256)
if(NOT NLOHMANN_JSON_ACTUAL_SHA256 STREQUAL NLOHMANN_JSON_PINNED_SHA256)
  message(FATAL_ERROR "Vendored nlohmann/json 3.12.0 does not match its pinned SHA-256")
endif()

add_library(nlohmann_json INTERFACE)
add_library(nlohmann_json::nlohmann_json ALIAS nlohmann_json)
target_include_directories(nlohmann_json INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_compile_features(nlohmann_json INTERFACE cxx_std_11)
