add_library(recognition STATIC
    RecognitionStage.cpp
    FeatureClassifier.cpp
)

target_include_directories(recognition PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(recognition PUBLIC
    core
    geometry_api
)

target_compile_features(recognition PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(recognition PRIVATE /W4)
endif()
