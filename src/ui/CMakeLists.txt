set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network PrintSupport)

add_executable(laser-tube-cam-ui
    main.cpp
    IndustrialHmiTheme.cpp
    LayoutDiagnostics.cpp
    PersistenceDiagnostics.cpp
    Wave1ADiagnostics.cpp
    Wave1BDiagnostics.cpp
    Wave2ADiagnostics.cpp
    Wave2BDiagnostics.cpp
    Wave3ADiagnostics.cpp
    JobDiagnostics.cpp
    CraftViewportDiagnostics.cpp
    ViewTools.cpp
    ViewPathScene.cpp
    ViewDiagnostics.cpp
    ManualMergeDiagnostics.cpp
    MainWindowView.cpp
    MainWindowManualMerge.cpp
    LayerReviewScene.cpp
    MainWindow.cpp
    CamGenerationFlow.cpp
    CraftPickFlow.cpp
    MainWindowCraft.cpp
    PartCorrectionFlow.cpp
    JobExportFlow.cpp
    CompanionSessionBridge.cpp
    DocumentController.cpp
    PortableProjectCapture.cpp
    AcceptedSourceFile.cpp
    ProjectPersistence.cpp
    PortableProjectRestore.cpp
    ProjectSessionFlow.cpp
    FeatureTreeWidget.cpp
    ParamsPanel.cpp
    PipelineWorker.cpp
    LogWidget.cpp
    RibbonToolbar.cpp
    RibbonToolbarLayout.cpp
    RibbonGroup.cpp
    PartsListWidget.cpp
    LayerContextWidget.cpp
    PlacementStripWidget.cpp
    LayerPanelWidget.cpp
    NestingResultsWidget.cpp
    dialogs/PreferencesDialog.cpp
    dialogs/PostProcessorDialog.cpp
    dialogs/ImportDialog.cpp
    dialogs/LayerDialogs.cpp
    dialogs/BasicCraftDialogs.cpp
    dialogs/GraphicProcessDialogs.cpp
    dialogs/StandardPartDialog.cpp
    dialogs/ProfileSteelDialog.cpp
    dialogs/WrappingPartDialog.cpp
    dialogs/CreateNestedHolesDialog.cpp
    dialogs/DrawPartDialog.cpp
    dialogs/QuickCreatePartDialog.cpp
    dialogs/TwoDEditingDialog.cpp
    dialogs/AddRailingPartDialog.cpp
    dialogs/StairRailingDialog.cpp
    dialogs/ManageProcessLabelsDialog.cpp
    dialogs/ImportLayerDialog.cpp
    dialogs/ResultExportDialog.cpp
    dialogs/ReportsDialog.cpp
    dialogs/QuotationConfigDialog.cpp
    dialogs/SystemConfigDialogs.cpp
    dialogs/PartCorrectionDialogs.cpp
    ReportDocumentRenderer.cpp
    TubeViewerWidget.cpp
    SimulationTrajectory.cpp
    AnimationController.cpp
    resources.qrc
)

# An optional output name permits side-by-side review builds while a user's
# previous executable is still open. The target and normal output name stay stable.
set(LTC_UI_OUTPUT_NAME "" CACHE STRING "Optional executable name for local UI review")
if(LTC_UI_OUTPUT_NAME)
    set_target_properties(laser-tube-cam-ui PROPERTIES OUTPUT_NAME "${LTC_UI_OUTPUT_NAME}")
    # Review builds need no incremental-link database. Keep existing artifacts;
    # avoiding another .ilk allocation also works on the constrained local disk.
    if(MSVC)
        target_link_options(laser-tube-cam-ui PRIVATE /INCREMENTAL:NO)
    endif()
endif()

set_property(DIRECTORY "${PROJECT_SOURCE_DIR}" PROPERTY VS_STARTUP_PROJECT laser-tube-cam-ui)
set_property(TARGET laser-tube-cam-ui PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")

# Machine Mode (LinuxCNC control) — tách riêng, OFF cho CAM build (ADR-001).
# Bật lại: cmake -DBUILD_MACHINE_MODE=ON. Code giữ nguyên, không xóa.
option(BUILD_MACHINE_MODE "Include machine control (LinuxCNC)" OFF)
if(BUILD_MACHINE_MODE)
    target_sources(laser-tube-cam-ui PRIVATE
        LinuxCncComm.cpp
        MachineStatusBar.cpp
        MachineControlPanel.cpp
        AlarmBar.cpp
        dialogs/MachineConfigDialog.cpp
    )
    target_compile_definitions(laser-tube-cam-ui PRIVATE LTC_ENABLE_MACHINE_MODE=1)
endif()

target_include_directories(laser-tube-cam-ui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(laser-tube-cam-ui PRIVATE
    pipeline
    import
    io_qt
    Qt6::Widgets
    Qt6::Network
    Qt6::PrintSupport
)

# OCCT visualization libs for 3D viewer
if(USE_OCCT)
    find_package(OpenCASCADE REQUIRED CONFIG)
    include("${PROJECT_SOURCE_DIR}/cmake/RelocateOcctWindows.cmake")
    target_link_libraries(laser-tube-cam-ui PRIVATE
        TKOpenGl TKV3d TKService TKPrim TKDEIGES
    )
    target_include_directories(laser-tube-cam-ui PRIVATE
        ${OpenCASCADE_INCLUDE_DIR}
    )
    target_compile_definitions(laser-tube-cam-ui PRIVATE LTC_HAS_OCCT=1)
endif()

# Windows: deploy DLLs next to exe
if(WIN32)
    # Qt DLLs
    add_custom_command(TARGET laser-tube-cam-ui POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:Qt6::Core>
            $<TARGET_FILE:Qt6::Gui>
            $<TARGET_FILE:Qt6::Widgets>
            $<TARGET_FILE:Qt6::Network>
            $<TARGET_FILE:Qt6::PrintSupport>
            $<TARGET_FILE_DIR:laser-tube-cam-ui>
    )

    # Qt platform plugin (required for windows)
    add_custom_command(TARGET laser-tube-cam-ui POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:laser-tube-cam-ui>/platforms"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:Qt6::QWindowsIntegrationPlugin>
            "$<TARGET_FILE_DIR:laser-tube-cam-ui>/platforms/"
        VERBATIM
    )

    # OCCT + 3rdparty DLLs (serialized via laser-cam-worker when BUILD_WORKER=ON to avoid parallel copy_if_different races)
    if(USE_OCCT)
        if(TARGET laser-cam-worker)
            add_dependencies(laser-tube-cam-ui laser-cam-worker)
        else()
            get_filename_component(OCCT_ROOT "${OpenCASCADE_DIR}/.." ABSOLUTE)
            set(OCCT_BIN "${OCCT_ROOT}/win64/vc14/bin")
            get_filename_component(OCCT_3RD "${OCCT_ROOT}/../3rdparty-vc14-64" ABSOLUTE)

            # Copy ALL OCCT + 3rdparty DLLs (avoid selective copy issues)
            file(GLOB OCCT_ALL_DLLS "${OCCT_BIN}/*.dll")
            foreach(dll ${OCCT_ALL_DLLS})
                add_custom_command(TARGET laser-tube-cam-ui POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${dll}"
                        $<TARGET_FILE_DIR:laser-tube-cam-ui>
                )
            endforeach()

            # All 3rdparty runtime DLLs OCCT needs (Release only)
            file(GLOB OCCT_3RD_BINS LIST_DIRECTORIES true
                "${OCCT_3RD}/tbb-*/bin"
                "${OCCT_3RD}/freetype-*/bin"
                "${OCCT_3RD}/freeimage-*/bin"
                "${OCCT_3RD}/jemalloc-*/bin"
                "${OCCT_3RD}/openvr-*/bin"
                "${OCCT_3RD}/openvr-*/bin/win64"
                "${OCCT_3RD}/ffmpeg-*/bin"
            )
            foreach(bindir ${OCCT_3RD_BINS})
                file(GLOB _3RD_DLLS "${bindir}/*.dll")
                list(FILTER _3RD_DLLS EXCLUDE REGEX "_debug\\.dll$")
                foreach(dll ${_3RD_DLLS})
                    add_custom_command(TARGET laser-tube-cam-ui POST_BUILD
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            "${dll}"
                            $<TARGET_FILE_DIR:laser-tube-cam-ui>
                    )
                endforeach()
            endforeach()
        endif()
    endif()
endif()
