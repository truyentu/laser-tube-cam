add_library(compensation STATIC
    CompensationStage.cpp
)

target_include_directories(compensation PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(compensation PUBLIC core geometry_api)

target_compile_features(compensation PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(compensation PRIVATE /W4)
endif()
