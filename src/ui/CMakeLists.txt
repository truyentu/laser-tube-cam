set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

add_executable(laser-tube-cam-ui
    main.cpp
    MainWindow.cpp
    DocumentController.cpp
    FeatureTreeWidget.cpp
    ParamsPanel.cpp
    PipelineWorker.cpp
    LogWidget.cpp
    LinuxCncComm.cpp
    MachineStatusBar.cpp
    MachineControlPanel.cpp
    AlarmBar.cpp
    dialogs/MachineConfigDialog.cpp
    dialogs/PreferencesDialog.cpp
    dialogs/PostProcessorDialog.cpp
    TubeViewerWidget.cpp
    AnimationController.cpp
)

target_include_directories(laser-tube-cam-ui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(laser-tube-cam-ui PRIVATE
    pipeline
    import
    Qt6::Widgets
    Qt6::Network
)

# OCCT visualization libs for 3D viewer
if(USE_OCCT)
    find_package(OpenCASCADE REQUIRED CONFIG)
    target_link_libraries(laser-tube-cam-ui PRIVATE
        TKOpenGl TKV3d TKService TKPrim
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
            $<TARGET_FILE_DIR:laser-tube-cam-ui>
    )

    # Qt platform plugin (required for windows)
    add_custom_command(TARGET laser-tube-cam-ui POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:laser-tube-cam-ui>/platforms"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "C:/Qt/6.8.3/msvc2022_64/plugins/platforms/qwindowsd.dll"
            "C:/Qt/6.8.3/msvc2022_64/plugins/platforms/qwindows.dll"
            "$<TARGET_FILE_DIR:laser-tube-cam-ui>/platforms/"
    )

    # OCCT + 3rdparty DLLs
    if(USE_OCCT)
        get_filename_component(OCCT_ROOT "${OpenCASCADE_DIR}/.." ABSOLUTE)
        set(OCCT_BIN "${OCCT_ROOT}/win64/vc14/bin")
        set(OCCT_3RD "C:/OpenCASCADE/3rdparty-vc14-64")
        set(TBB_BIN "${OCCT_3RD}/tbb-2021.13.0-x64/bin")
        set(FT_BIN "${OCCT_3RD}/freetype-2.13.3-x64/bin")

        # Copy ALL OCCT + 3rdparty DLLs (avoid selective copy issues)
        file(GLOB OCCT_ALL_DLLS "${OCCT_BIN}/*.dll")
        foreach(dll ${OCCT_ALL_DLLS})
            add_custom_command(TARGET laser-tube-cam-ui POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${dll}"
                    $<TARGET_FILE_DIR:laser-tube-cam-ui>
            )
        endforeach()

        # All 3rdparty runtime DLLs OCCT needs
        set(OCCT_3RD_BINS
            "${OCCT_3RD}/tbb-2021.13.0-x64/bin"
            "${OCCT_3RD}/freetype-2.13.3-x64/bin"
            "${OCCT_3RD}/freeimage-3.18.0-x64/bin"
            "${OCCT_3RD}/jemalloc-vc14-64/bin"
            "${OCCT_3RD}/openvr-1.14.15-64/bin"
            "${OCCT_3RD}/ffmpeg-3.3.4-64/bin"
        )
        foreach(bindir ${OCCT_3RD_BINS})
            file(GLOB _3RD_DLLS "${bindir}/*.dll")
            foreach(dll ${_3RD_DLLS})
                add_custom_command(TARGET laser-tube-cam-ui POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${dll}"
                        $<TARGET_FILE_DIR:laser-tube-cam-ui>
                )
            endforeach()
        endforeach()

        # TBB (debug + release)
        add_custom_command(TARGET laser-tube-cam-ui POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${TBB_BIN}/tbb12.dll"
                "${TBB_BIN}/tbb12_debug.dll"
                "${TBB_BIN}/tbbmalloc.dll"
                "${TBB_BIN}/tbbmalloc_debug.dll"
                $<TARGET_FILE_DIR:laser-tube-cam-ui>
        )

        # Freetype
        add_custom_command(TARGET laser-tube-cam-ui POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${FT_BIN}/freetype.dll"
                $<TARGET_FILE_DIR:laser-tube-cam-ui>
        )

        # Jemalloc
        add_custom_command(TARGET laser-tube-cam-ui POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${OCCT_3RD}/jemalloc-vc14-64/bin/jemalloc.dll"
                $<TARGET_FILE_DIR:laser-tube-cam-ui>
        )

        # FreeImage
        add_custom_command(TARGET laser-tube-cam-ui POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${OCCT_3RD}/freeimage-3.18.0-x64/bin/FreeImage.dll"
                $<TARGET_FILE_DIR:laser-tube-cam-ui>
        )
    endif()
endif()
