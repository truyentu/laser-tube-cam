add_library(machine STATIC
    KinematicsStage.cpp
)

target_include_directories(machine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(machine PUBLIC core geometry_api)

target_compile_features(machine PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(machine PRIVATE /W4)
endif()
