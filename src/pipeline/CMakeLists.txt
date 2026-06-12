add_library(pipeline STATIC
    PipelineRunner.cpp
)

target_include_directories(pipeline PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(pipeline PUBLIC
    core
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
