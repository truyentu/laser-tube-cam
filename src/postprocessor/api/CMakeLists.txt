add_library(postprocessor_api INTERFACE)

target_include_directories(postprocessor_api INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(postprocessor_api INTERFACE core)
