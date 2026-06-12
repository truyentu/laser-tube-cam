add_library(unwrap STATIC
    UnwrapStage.cpp
)

target_include_directories(unwrap PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(unwrap PUBLIC core geometry_api)

target_compile_features(unwrap PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(unwrap PRIVATE /W4)
endif()
