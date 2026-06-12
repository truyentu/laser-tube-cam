add_library(wrapping STATIC
    DxfWrapStage.cpp
)

target_include_directories(wrapping PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(wrapping PUBLIC core geometry_api)

target_compile_features(wrapping PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(wrapping PRIVATE /W4)
endif()
