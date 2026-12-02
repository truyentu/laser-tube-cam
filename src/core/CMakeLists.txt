add_library(core STATIC
    cam_job_assembly.cpp
    cam_job_validation.cpp
    cam_job_path_checks.cpp
    cam_job_consumer.cpp
    cam_path_sampling.cpp
    cam_path_scene.cpp
    cam_surface.cpp
    process_differentiation.cpp
    cam_path_validation.cpp
    math_types.cpp
    contour.cpp
    tube_profile.cpp
    cut_feature.cpp
    cut_side.cpp
    selection_manager.cpp
    project_layers.cpp
    craft_intent.cpp
    layer_import.cpp
    layer_preview.cpp
    result_workflow.cpp
    result_scene.cpp
    report_snapshot.cpp
    document_state.cpp
    cam_project.cpp
    job_preview.cpp
    smart_draw.cpp
    railing_authoring.cpp
    system_config.cpp
    report_excel_writer.cpp
    nest_solver_highs.cpp
)

target_link_libraries(core PRIVATE highs)
target_include_directories(core SYSTEM PRIVATE
    "${PROJECT_SOURCE_DIR}/third_party/highs/src"
    "${PROJECT_BINARY_DIR}/third_party/highs"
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
