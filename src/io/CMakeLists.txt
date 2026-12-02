add_library(io STATIC
    CamJobCodec.cpp
    CamJobValidation.cpp
    Base64.cpp
    LtcpValidation.cpp
    LtcpWriter.cpp
    LtcpReader.cpp
    LtcpAuthoring.cpp
    LtcpPreflight.cpp
    AtomicFileStore.cpp
    JobFile.cpp
    ProjectFile.cpp
)

target_include_directories(io PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(io PUBLIC core nlohmann_json::nlohmann_json)
target_compile_features(io PUBLIC cxx_std_20)

if(MSVC)
  target_compile_options(io PRIVATE /W4)
endif()

if(BUILD_UI)
  find_package(Qt6 REQUIRED COMPONENTS Core)
  add_library(io_qt STATIC QtAtomicFileStore.cpp)
  target_link_libraries(io_qt PUBLIC io Qt6::Core)
  target_compile_features(io_qt PUBLIC cxx_std_20)
  if(MSVC)
    target_compile_options(io_qt PRIVATE /W4)
  endif()
endif()
