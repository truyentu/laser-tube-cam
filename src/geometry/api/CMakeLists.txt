# geometry_api is INTERFACE (header-only) — no .cpp files
add_library(geometry_api INTERFACE)

target_include_directories(geometry_api INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../..
)

target_link_libraries(geometry_api INTERFACE core)
