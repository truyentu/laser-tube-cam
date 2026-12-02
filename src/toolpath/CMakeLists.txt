add_library(toolpath STATIC
    ToolpathStage.cpp
    DirectionAssigner.cpp
    StartPointSelector.cpp
    CamPathProducer.cpp
    CamChartPrimitives.cpp
    CamEdgeProjection.cpp
    CamContourPointPicker.cpp
)

target_include_directories(toolpath PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(toolpath PUBLIC core geometry_api)

target_compile_features(toolpath PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(toolpath PRIVATE /W4)
endif()
