# Copy required OCCT DLLs to test output directory (Windows + OCCT)
if(USE_OCCT AND WIN32)
    get_filename_component(OCCT_ROOT "${OpenCASCADE_DIR}/.." ABSOLUTE)
    set(OCCT_BIN_DIR "${OCCT_ROOT}/win64/vc14/bin")
    set(OCCT_3RD_DIR "${OCCT_ROOT}/../../3rdparty-vc14-64")
endif()

add_executable(core_tests
    test_math_types.cpp
    test_result.cpp
    test_contour.cpp
    test_tube_profile.cpp
    test_cut_feature.cpp
    test_pipeline_state.cpp
    test_part_draw_spec.cpp
    test_viewport_overlay.cpp
    test_selection_manager.cpp
    test_import_options.cpp
    test_cut_side.cpp
)

target_link_libraries(core_tests PRIVATE
    core
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(core_tests)

# Geometry tests
add_executable(geometry_tests
    test_surface_mapper.cpp
    test_curve_operations.cpp
    test_dxf_reader.cpp
    test_part_builder.cpp
)

target_link_libraries(geometry_tests PRIVATE
    geometry_occt
    GTest::gtest_main
)

# Import tests
add_executable(import_tests
    test_contour_builder.cpp
    test_dxf_import.cpp
)

target_link_libraries(import_tests PRIVATE
    import
    geometry_occt
    GTest::gtest_main
)

# Recognition tests
add_executable(recognition_tests
    test_recognition.cpp
)

target_link_libraries(recognition_tests PRIVATE
    recognition
    geometry_occt
    GTest::gtest_main
)

# Unwrap & Wrap tests
add_executable(unwrap_tests
    test_unwrap.cpp
    test_dxf_wrap.cpp
)

target_link_libraries(unwrap_tests PRIVATE
    unwrap
    wrapping
    geometry_occt
    GTest::gtest_main
)

# Toolpath tests
add_executable(toolpath_tests
    test_toolpath.cpp
)

target_link_libraries(toolpath_tests PRIVATE
    toolpath
    core
    GTest::gtest_main
)

gtest_discover_tests(toolpath_tests)

# Compensation tests
add_executable(compensation_tests
    test_compensation.cpp
)

target_link_libraries(compensation_tests PRIVATE
    compensation
    geometry_occt
    GTest::gtest_main
)

# Ordering tests
add_executable(ordering_tests
    test_ordering.cpp
)

target_link_libraries(ordering_tests PRIVATE
    ordering
    core
    GTest::gtest_main
)

gtest_discover_tests(ordering_tests)

# Kinematics tests
add_executable(machine_tests
    test_kinematics.cpp
)

target_link_libraries(machine_tests PRIVATE
    machine
    geometry_occt
    GTest::gtest_main
)

# Post-processor tests
add_executable(postprocessor_tests
    test_postprocessor.cpp
)

target_link_libraries(postprocessor_tests PRIVATE
    postprocessor_custom
    core
    GTest::gtest_main
)

gtest_discover_tests(postprocessor_tests)

# Pipeline integration tests
add_executable(pipeline_tests
    test_pipeline.cpp
)

target_link_libraries(pipeline_tests PRIVATE
    pipeline
    GTest::gtest_main
)

# For tests that link OCCT: use add_test (avoid build-time exe discovery)
# Set PATH environment so ctest finds DLLs at runtime
if(USE_OCCT AND WIN32)
    set(OCCT_PATH_ENV "PATH=${OCCT_BIN_DIR}\;$ENV{PATH}")

    add_test(NAME geometry_tests COMMAND geometry_tests)
    set_tests_properties(geometry_tests PROPERTIES ENVIRONMENT "${OCCT_PATH_ENV}")

    add_test(NAME import_tests COMMAND import_tests)
    set_tests_properties(import_tests PROPERTIES ENVIRONMENT "${OCCT_PATH_ENV}")

    add_test(NAME recognition_tests COMMAND recognition_tests)
    set_tests_properties(recognition_tests PROPERTIES ENVIRONMENT "${OCCT_PATH_ENV}")

    add_test(NAME unwrap_tests COMMAND unwrap_tests)
    set_tests_properties(unwrap_tests PROPERTIES ENVIRONMENT "${OCCT_PATH_ENV}")

    add_test(NAME compensation_tests COMMAND compensation_tests)
    set_tests_properties(compensation_tests PROPERTIES ENVIRONMENT "${OCCT_PATH_ENV}")

    add_test(NAME machine_tests COMMAND machine_tests)
    set_tests_properties(machine_tests PROPERTIES ENVIRONMENT "${OCCT_PATH_ENV}")

    add_test(NAME pipeline_tests COMMAND pipeline_tests)
    set_tests_properties(pipeline_tests PROPERTIES ENVIRONMENT "${OCCT_PATH_ENV}")
else()
    gtest_discover_tests(geometry_tests)
    gtest_discover_tests(import_tests)
    gtest_discover_tests(recognition_tests)
    gtest_discover_tests(unwrap_tests)
    gtest_discover_tests(compensation_tests)
    gtest_discover_tests(machine_tests)
    gtest_discover_tests(pipeline_tests)
endif()
