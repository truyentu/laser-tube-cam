add_executable(core_tests
    test_math_types.cpp
    test_result.cpp
    test_contour.cpp
    test_tube_profile.cpp
    test_cut_feature.cpp
    test_pipeline_state.cpp
)

target_link_libraries(core_tests PRIVATE
    core
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(core_tests)
