add_library(core STATIC
    math_types.cpp
    contour.cpp
    tube_profile.cpp
    cut_feature.cpp
    cut_side.cpp
    selection_manager.cpp
)

target_include_directories(core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..  # allows: #include <core/math_types.h>
)

target_compile_features(core PUBLIC cxx_std_20)

# MSVC specific: enable /W4
if(MSVC)
    target_compile_options(core PRIVATE /W4)
endif()
