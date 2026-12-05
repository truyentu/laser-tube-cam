# Copy required OCCT DLLs to test output directory (Windows + OCCT)
if(USE_OCCT)
    find_package(OpenCASCADE REQUIRED CONFIG)
    include("${PROJECT_SOURCE_DIR}/cmake/RelocateOcctWindows.cmake")
    if(WIN32)
        get_filename_component(OCCT_ROOT "${OpenCASCADE_DIR}/.." ABSOLUTE)
        set(OCCT_BIN_DIR "${OCCT_ROOT}/win64/vc14/bin")
        if(NOT DEFINED OCCT_3RD)
            set(OCCT_3RD "${OCCT_ROOT}/../3rdparty-vc14-64")
        endif()
    endif()
endif()

add_executable(core_tests
    test_job_file.cpp
    test_cam_job_codec.cpp
    test_cam_job_rejection.cpp
    test_cam_job_assembly.cpp
    test_cam_job_consumer.cpp
    test_cam_path_sampling.cpp
    test_cam_path_scene.cpp
    test_cam_surface.cpp
    test_cam_path.cpp
    test_math_types.cpp
    test_result.cpp
    test_merge.cpp
    test_contour.cpp
    test_tube_profile.cpp
    test_cut_feature.cpp
    test_pipeline_state.cpp
    test_part_draw_spec.cpp
    test_viewport_overlay.cpp
    test_selection_manager.cpp
    test_import_options.cpp
    test_cut_side.cpp
    test_project_layers.cpp
    test_craft_intent.cpp
    test_report_snapshot.cpp
    test_cam_project.cpp
    test_document_state.cpp
    test_r5_authoring.cpp
    test_ltcp.cpp
    test_r5_codec.cpp
    test_project_file.cpp
    test_job_export.cpp
    test_preserve_roll_and_worker.cpp
    test_c187_polygon_core.cpp
)

target_link_libraries(core_tests PRIVATE
    core
    GTest::gtest_main
)

target_link_libraries(core_tests PRIVATE io)

include(GoogleTest)
gtest_discover_tests(core_tests)

if(BUILD_UI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets PrintSupport)
    add_executable(g4_geometry_tests
        qt_persistence_main.cpp
        test_cam_generation_ui.cpp
        test_cam_curve_provenance.cpp
        test_cam_path_producer.cpp
        test_cam_producer_edges.cpp
        test_cam_producer_sources.cpp
        test_cam_craft_start.cpp
        test_cam_craft_geometry.cpp
        test_cam_craft_edges.cpp
        test_cam_craft_sources.cpp
        test_wave2a_composition.cpp
        test_wave2a_lead_check.cpp
        test_wave2a_picker.cpp
        test_cam_job_actual.cpp
        test_cam_viewport_ui.cpp
        ../src/ui/CamGenerationFlow.cpp
        ../src/ui/CraftPickFlow.cpp
        ../src/ui/JobExportFlow.cpp
        ../src/ui/DocumentController.cpp
        ../src/ui/PipelineWorker.cpp
        ../src/ui/PortableProjectCapture.cpp
        ../src/ui/PortableProjectRestore.cpp
        ../src/ui/AcceptedSourceFile.cpp
        ../src/ui/ProjectPersistence.cpp
    )
    set_target_properties(g4_geometry_tests PROPERTIES AUTOMOC ON)
    target_include_directories(g4_geometry_tests PRIVATE ../src ../src/ui)
    target_link_libraries(g4_geometry_tests PRIVATE pipeline import io_qt Qt6::Widgets GTest::gtest)
    if(USE_OCCT)
        find_package(OpenCASCADE REQUIRED CONFIG)
        include("${PROJECT_SOURCE_DIR}/cmake/RelocateOcctWindows.cmake")
        target_include_directories(g4_geometry_tests PRIVATE ${OpenCASCADE_INCLUDE_DIR})
    endif()
    if(MSVC)
        target_link_options(g4_geometry_tests PRIVATE /INCREMENTAL:NO)
    endif()
    gtest_discover_tests(g4_geometry_tests WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" DISCOVERY_TIMEOUT 30)
    add_executable(atomic_store_tests test_atomic_store.cpp test_job_file_disk.cpp)
    target_link_libraries(atomic_store_tests PRIVATE io_qt GTest::gtest_main)
    gtest_discover_tests(atomic_store_tests WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" DISCOVERY_TIMEOUT 30)
    add_executable(persistence_ui_tests
        qt_persistence_main.cpp
        test_persistence_ui.cpp
        test_project_controller_file.cpp
        test_project_disk_flow.cpp
        test_persistence_edges.cpp
        test_g3_reconstruction.cpp
        ../src/ui/ProjectSessionFlow.cpp
        ../src/ui/dialogs/LayerDialogs.cpp
        ../src/ui/PortableProjectRestore.cpp
        ../src/ui/CamGenerationFlow.cpp
        ../src/ui/CraftPickFlow.cpp
        ../src/ui/JobExportFlow.cpp
        ../src/ui/DocumentController.cpp
        ../src/ui/PipelineWorker.cpp
        ../src/ui/PortableProjectCapture.cpp
        ../src/ui/AcceptedSourceFile.cpp
        ../src/ui/ProjectPersistence.cpp
    )
    set_target_properties(persistence_ui_tests PROPERTIES AUTOMOC ON)
    target_include_directories(persistence_ui_tests PRIVATE ../src ../src/ui)
    target_link_libraries(persistence_ui_tests PRIVATE pipeline import io_qt Qt6::Widgets GTest::gtest)
    if(USE_OCCT)
        find_package(OpenCASCADE REQUIRED CONFIG)
        include("${PROJECT_SOURCE_DIR}/cmake/RelocateOcctWindows.cmake")
        target_include_directories(persistence_ui_tests PRIVATE ${OpenCASCADE_INCLUDE_DIR})
    endif()
    if(MSVC)
        target_link_options(persistence_ui_tests PRIVATE /INCREMENTAL:NO)
    endif()
    gtest_discover_tests(persistence_ui_tests WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" DISCOVERY_TIMEOUT 30)
    add_executable(layer_ui_tests
        test_manual_merge_ui.cpp
        test_view_tools_ui.cpp
        test_view_pseudo.cpp
        ../src/ui/ViewTools.cpp
        ../src/ui/ViewPathScene.cpp
        ../src/ui/MainWindowView.cpp
        ../src/ui/MainWindowCraft.cpp
        ../src/ui/MainWindowManualMerge.cpp
        test_job_export_edges_ui.cpp
        test_job_export_ui.cpp
        test_reports_ui.cpp
        test_reports_dialog_ui.cpp
        test_workflow_ui.cpp
        test_craft_ui.cpp
        test_cam_viewer_ui.cpp
        test_wave2a_pick_ui.cpp
        test_wave2a_process_ui.cpp
        test_part_correction_flow.cpp
        test_part_correction_ui.cpp
        test_part_correction_closure_ui.cpp
        test_advanced_nest_and_sim_closure_ui.cpp
        test_system_config_and_reports_closure_ui.cpp
        test_full_product_rc_burnin_r64.cpp
        test_rea_upgrade_r65.cpp
        test_industrial_hmi_r66.cpp
        test_hbeam_fillet_and_safe_order_r71.cpp
        test_smart_draw_ui.cpp
        test_addpart_7of7_ui.cpp
        test_special_craft_closure_ui.cpp
        test_c187_companion_ui.cpp
        test_layer_ui.cpp
        ../src/ui/CamGenerationFlow.cpp
        ../src/ui/CraftPickFlow.cpp
        ../src/ui/PartCorrectionFlow.cpp
        ../src/ui/JobExportFlow.cpp
        ../src/ui/CompanionSessionBridge.cpp
        ../src/ui/DocumentController.cpp
        ../src/ui/PortableProjectCapture.cpp
        ../src/ui/AcceptedSourceFile.cpp
        ../src/ui/ProjectSessionFlow.cpp
        ../src/ui/PortableProjectRestore.cpp
        ../src/ui/ProjectPersistence.cpp
        ../src/ui/PipelineWorker.cpp
        ../src/ui/dialogs/LayerDialogs.cpp
        ../src/ui/dialogs/BasicCraftDialogs.cpp
        ../src/ui/dialogs/GraphicProcessDialogs.cpp
        ../src/ui/dialogs/StandardPartDialog.cpp
        ../src/ui/dialogs/ProfileSteelDialog.cpp
        ../src/ui/dialogs/WrappingPartDialog.cpp
        ../src/ui/dialogs/CreateNestedHolesDialog.cpp
        ../src/ui/dialogs/DrawPartDialog.cpp
        ../src/ui/dialogs/QuickCreatePartDialog.cpp
        ../src/ui/dialogs/TwoDEditingDialog.cpp
        ../src/ui/dialogs/AddRailingPartDialog.cpp
        ../src/ui/dialogs/StairRailingDialog.cpp
        ../src/ui/dialogs/ManageProcessLabelsDialog.cpp
        ../src/ui/dialogs/ImportLayerDialog.cpp
        ../src/ui/dialogs/ResultExportDialog.cpp
        ../src/ui/dialogs/ReportsDialog.cpp
        ../src/ui/dialogs/QuotationConfigDialog.cpp
        ../src/ui/dialogs/SystemConfigDialogs.cpp
        ../src/ui/dialogs/PartCorrectionDialogs.cpp
        ../src/ui/ReportDocumentRenderer.cpp
        ../src/ui/IndustrialHmiTheme.cpp
        ../src/ui/PartsListWidget.cpp
        ../src/ui/LayerContextWidget.cpp
        ../src/ui/PlacementStripWidget.cpp
        ../src/ui/NestingResultsWidget.cpp
        ../src/ui/LogWidget.cpp
        ../src/ui/RibbonToolbar.cpp
        ../src/ui/RibbonToolbarLayout.cpp
        ../src/ui/RibbonGroup.cpp
        ../src/ui/MainWindow.cpp
        ../src/ui/TubeViewerWidget.cpp
        ../src/ui/SimulationTrajectory.cpp
        ../src/ui/AnimationController.cpp
        ../src/ui/FeatureTreeWidget.cpp
        ../src/ui/ParamsPanel.cpp
        ../src/ui/LayerPanelWidget.cpp
        ../src/ui/LayerReviewScene.cpp
        ../src/ui/dialogs/ImportDialog.cpp
        ../src/ui/dialogs/PreferencesDialog.cpp
        ../src/ui/dialogs/PostProcessorDialog.cpp
        ../src/ui/resources.qrc
    )
    set_target_properties(layer_ui_tests PROPERTIES AUTOMOC ON AUTORCC ON)
    target_include_directories(layer_ui_tests PRIVATE ../src ../src/ui)
    target_link_libraries(layer_ui_tests PRIVATE pipeline import io_qt Qt6::Widgets Qt6::PrintSupport GTest::gtest)
    if(WIN32)
        add_custom_command(TARGET layer_ui_tests POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:Qt6::PrintSupport>
                $<TARGET_FILE_DIR:layer_ui_tests>
        )
    endif()
    if(USE_OCCT)
        find_package(OpenCASCADE REQUIRED CONFIG)
        include("${PROJECT_SOURCE_DIR}/cmake/RelocateOcctWindows.cmake")
        target_include_directories(layer_ui_tests PRIVATE ${OpenCASCADE_INCLUDE_DIR})
        target_link_libraries(layer_ui_tests PRIVATE TKOpenGl TKV3d TKService TKPrim TKDEIGES)
        target_compile_definitions(layer_ui_tests PRIVATE LTC_HAS_OCCT=1)
    endif()
    if(MSVC)
        target_link_options(layer_ui_tests PRIVATE /INCREMENTAL:NO)
    endif()
    # Persistent diagnostic fixtures live under the workspace debug_output, both
    # for direct execution from the project and for CTest.
    # Qt's first Windows startup can exceed GTest's 5-second discovery default
    # while the linker/deployment is busy. This does not alter test timeouts.
    gtest_discover_tests(layer_ui_tests WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" DISCOVERY_TIMEOUT 30)

    # Exercise the actual import widgets and preview boundary. The other UI
    # tests do not need to link an OCCT viewer.
    add_executable(import_ui_tests
        ../src/ui/ViewTools.cpp
        ../src/ui/PortableProjectRestore.cpp
        ../src/ui/ProjectPersistence.cpp
        test_import_ui.cpp
        ../src/ui/CamGenerationFlow.cpp
        ../src/ui/CraftPickFlow.cpp
        ../src/ui/JobExportFlow.cpp
        ../src/ui/DocumentController.cpp
        ../src/ui/PortableProjectCapture.cpp
        ../src/ui/AcceptedSourceFile.cpp
        ../src/ui/PipelineWorker.cpp
        ../src/ui/dialogs/ImportDialog.cpp
        ../src/ui/IndustrialHmiTheme.cpp
        ../src/ui/TubeViewerWidget.cpp
        ../src/ui/SimulationTrajectory.cpp
    )
    set_target_properties(import_ui_tests PROPERTIES AUTOMOC ON)
    target_include_directories(import_ui_tests PRIVATE ../src ../src/ui)
    target_link_libraries(import_ui_tests PRIVATE pipeline import io_qt Qt6::Widgets GTest::gtest)
    if(USE_OCCT)
        find_package(OpenCASCADE REQUIRED CONFIG)
        include("${PROJECT_SOURCE_DIR}/cmake/RelocateOcctWindows.cmake")
        target_include_directories(import_ui_tests PRIVATE ${OpenCASCADE_INCLUDE_DIR})
        target_link_libraries(import_ui_tests PRIVATE TKOpenGl TKV3d TKService TKPrim TKDEIGES)
        target_compile_definitions(import_ui_tests PRIVATE LTC_HAS_OCCT=1)
    endif()
    if(MSVC)
        target_link_options(import_ui_tests PRIVATE /INCREMENTAL:NO)
    endif()
    gtest_discover_tests(import_ui_tests WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" DISCOVERY_TIMEOUT 30)
endif()

# Geometry tests
add_executable(geometry_tests
    test_surface_mapper.cpp
    test_curve_operations.cpp
    test_dxf_reader.cpp
)

# Building real solids requires OCCT; the no-SDK build only has a stub builder.
if(USE_OCCT)
    target_sources(geometry_tests PRIVATE test_part_builder.cpp test_c187_polygon_occt.cpp)
    target_include_directories(geometry_tests PRIVATE ${OpenCASCADE_INCLUDE_DIR})
endif()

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
if(USE_OCCT)
    target_include_directories(recognition_tests PRIVATE ${OpenCASCADE_INCLUDE_DIR})
endif()

target_link_libraries(recognition_tests PRIVATE
    recognition
    import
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
    test_c187_cutoff_extended.cpp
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
    file(GLOB OCCT_RUNTIME_DIRS LIST_DIRECTORIES true
        "${OCCT_3RD}/tbb-*/bin"
        "${OCCT_3RD}/jemalloc-*/bin"
        "${OCCT_3RD}/freetype-*/bin"
        "${OCCT_3RD}/freeimage-*/bin"
        "${OCCT_3RD}/ffmpeg-*/bin"
        "${OCCT_3RD}/openvr-*/bin/win64"
    )
    # ENVIRONMENT is a CMake list: escape every PATH separator, not only the first.
    set(OCCT_RUNTIME_PATH "${OCCT_BIN_DIR};${OCCT_RUNTIME_DIRS};$ENV{PATH}")
    string(REPLACE ";" "\\;" OCCT_PATH_ENV "PATH=${OCCT_RUNTIME_PATH}")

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

    if(BUILD_WORKER)
        add_executable(worker_tests
            test_preserve_roll_and_worker.cpp
        )
        target_compile_definitions(worker_tests PRIVATE LTC_HAS_OCCT=1 LTC_HAS_WORKER=1)
        target_include_directories(worker_tests PRIVATE ${OpenCASCADE_INCLUDE_DIR})
        target_link_libraries(worker_tests PRIVATE
            worker_core
            pipeline
            import
            geometry_occt
            TKPrim
            TKBO
            TKDESTEP
            TKXSBase
            TKDE
            TKBRep
            TKMath
            TKernel
            GTest::gtest_main
        )
        add_test(NAME worker_tests COMMAND worker_tests)
        set_tests_properties(worker_tests PROPERTIES ENVIRONMENT "${OCCT_PATH_ENV}")
    endif()
else()
    gtest_discover_tests(geometry_tests)
    gtest_discover_tests(import_tests)
    gtest_discover_tests(recognition_tests)
    gtest_discover_tests(unwrap_tests)
    gtest_discover_tests(compensation_tests)
    gtest_discover_tests(machine_tests)
    gtest_discover_tests(pipeline_tests)
endif()
