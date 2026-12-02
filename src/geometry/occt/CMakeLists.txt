# geometry_occt — implementations of geometry interfaces
# Links OpenCASCADE when USE_OCCT=ON for STEP import and tube analysis

add_library(geometry_occt STATIC
    OcctSurfaceMapper.cpp
    OcctCurveOperations.cpp
    OcctTubeAnalyzer.cpp
    OcctSourceCurves.cpp
    OcctStepReader.cpp
    OcctPartBuilder.cpp
    OcctSectionWires.cpp
    OcctAxisCandidates.cpp
    OcctClosedRecognition.cpp
    OcctOpenProfileRecognition.cpp
    DxfReader.cpp
    GeometryFactoryImpl.cpp
)

target_include_directories(geometry_occt PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(geometry_occt PUBLIC
    geometry_api
    core
)

target_compile_features(geometry_occt PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(geometry_occt PRIVATE /W4)
endif()

# OpenCASCADE integration
if(USE_OCCT)
    find_package(OpenCASCADE REQUIRED CONFIG)
    include("${PROJECT_SOURCE_DIR}/cmake/RelocateOcctWindows.cmake")

    target_compile_definitions(geometry_occt PUBLIC LTC_HAS_OCCT=1)

    target_include_directories(geometry_occt PRIVATE
        ${OpenCASCADE_INCLUDE_DIR}
    )

    target_link_libraries(geometry_occt PRIVATE
        # Foundation
        TKernel
        TKMath

        # Modeling Data
        TKG2d
        TKG3d
        TKBRep
        TKGeomBase

        # Modeling Algorithms
        TKGeomAlgo
        TKTopAlgo
        TKShHealing

        # Data Exchange (OCCT 7.9 naming)
        TKDESTEP
        TKDE
        TKXSBase

        # Primitives + Boolean + Fillet (part builder — draw part)
        TKPrim
        TKBO
        TKFillet
    )
endif()
