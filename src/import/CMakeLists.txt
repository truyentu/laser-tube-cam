add_library(import STATIC
    StepImportStage.cpp
    DxfImportStage.cpp
    ContourBuilder.cpp
    SourceEntityCurves.cpp
)

target_include_directories(import PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(import PUBLIC
    core
    geometry_api
)

target_compile_features(import PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(import PRIVATE /W4)
endif()
