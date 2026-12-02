# Detached CAM orchestration has no machine/postprocessor dependency.
add_library(cam_producer STATIC CamGeneration.cpp SourceGeometry.cpp SourceCurveProvenance.cpp PartCorrectionProducer.cpp)
target_include_directories(cam_producer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(cam_producer PUBLIC core io geometry_api geometry_occt recognition toolpath compensation)
target_compile_features(cam_producer PUBLIC cxx_std_20)
if(MSVC)
    target_compile_options(cam_producer PRIVATE /W4)
endif()

add_library(pipeline STATIC
    PipelineRunner.cpp
)

target_include_directories(pipeline PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(pipeline PUBLIC
    cam_producer
    core
    io
    geometry_api
    geometry_occt
    recognition
    unwrap
    wrapping
    toolpath
    compensation
    ordering
    machine
    postprocessor_custom
)

target_compile_features(pipeline PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(pipeline PRIVATE /W4)
endif()
