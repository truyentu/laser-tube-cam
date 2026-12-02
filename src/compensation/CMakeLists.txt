add_library(compensation STATIC
    CompensationStage.cpp
    CamCraftProducer.cpp
    CamCraftGeometry.cpp
    CamCraftValidation.cpp
    CamCraftIntersections.cpp
    CamCraftOffset.cpp
    CamCraftExtended.cpp
    CamCraftStart.cpp
    CamCraftJoints.cpp
    CamCraftLeads.cpp
    CamCraftLeadValidation.cpp
    CamCraftCheckLead.cpp
    CamCraftSpecial.cpp
)

target_include_directories(compensation PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(compensation PUBLIC core geometry_api geometry_occt toolpath)

target_compile_features(compensation PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(compensation PRIVATE /W4)
endif()
