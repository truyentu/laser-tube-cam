add_library(postprocessor_custom STATIC
    CustomPostProcessor.cpp
)

target_include_directories(postprocessor_custom PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(postprocessor_custom PUBLIC postprocessor_api core)

target_compile_features(postprocessor_custom PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(postprocessor_custom PRIVATE /W4)
endif()
