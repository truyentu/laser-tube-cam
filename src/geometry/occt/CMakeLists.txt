# geometry_occt — implementations of geometry interfaces
# Currently does NOT require OpenCASCADE (pure C++ math implementations)
# OCCT dependency will be added when TubeAnalyzer/StepReader get real implementations

add_library(geometry_occt STATIC
    OcctSurfaceMapper.cpp
    OcctCurveOperations.cpp
    OcctTubeAnalyzer.cpp
    OcctStepReader.cpp
    DxfReader.cpp
    GeometryFactoryImpl.cpp
)

target_include_directories(geometry_occt PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(geometry_occt PUBLIC
    geometry_api
    core
)

target_compile_features(geometry_occt PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(geometry_occt PRIVATE /W4)
endif()
