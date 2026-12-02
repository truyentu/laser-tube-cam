add_library(ordering STATIC
    OrderingStage.cpp
    ResultOrderOptimizer.cpp
)

target_include_directories(ordering PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(ordering PUBLIC core)

target_compile_features(ordering PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(ordering PRIVATE /W4)
endif()
