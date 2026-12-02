cmake_minimum_required(VERSION 3.25)
project(laser-tube-cam
    VERSION 0.1.0
    LANGUAGES CXX
    DESCRIPTION "CAM software for laser tube cutting"
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build options
option(BUILD_TESTS "Build unit tests" ON)
option(BUILD_UI "Build Qt UI (requires Qt6)" OFF)
option(BUILD_WORKER "Build headless laser-cam-worker executable (zero Qt6)" OFF)
option(USE_OCCT "Build geometry engine (requires OpenCascade)" OFF)

if(MSVC)
    add_compile_options(/MP)
endif()

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Offline-pinned JSON dependency selected by ADR-002.
add_subdirectory(third_party/nlohmann)

# Offline-vendored HiGHS v1.9.0 (MIT) static solver for r65-M5 1D Multi-Stock Nesting.
include(cmake/AddHighs.cmake)

# Core library (always built)
add_subdirectory(src/core)
add_subdirectory(src/io)

# Geometry interfaces (header-only, always available)
add_subdirectory(src/geometry/api)

# Geometry implementations (pure C++ math — no OCCT dependency yet)
add_subdirectory(src/geometry/occt)

# Import module
add_subdirectory(src/import)

# Recognition module
add_subdirectory(src/recognition)

# Unwrap module
add_subdirectory(src/unwrap)

# Wrapping module
add_subdirectory(src/wrapping)

# Toolpath module
add_subdirectory(src/toolpath)

# Compensation module
add_subdirectory(src/compensation)

# Ordering module
add_subdirectory(src/ordering)

# Machine kinematics module
add_subdirectory(src/machine)

# Post-processor modules
add_subdirectory(src/postprocessor/api)
add_subdirectory(src/postprocessor/custom)

# Pipeline orchestrator
add_subdirectory(src/pipeline)

# Headless CLI worker (zero Qt6)
if(BUILD_WORKER)
    add_subdirectory(src/worker)
endif()

# Qt UI (optional)
if(BUILD_UI)
    add_subdirectory(src/ui)
endif()

# Tests
if(BUILD_TESTS)
    enable_testing()
    include(cmake/FetchGoogleTest.cmake)
    add_subdirectory(tests)
endif()
