add_library(worker_core STATIC
    WorkerCommands.cpp
)

target_include_directories(worker_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(worker_core PUBLIC
    pipeline
    import
    io
    core
    geometry_occt
    nlohmann_json::nlohmann_json
)

target_compile_features(worker_core PUBLIC cxx_std_20)

if(USE_OCCT)
    find_package(OpenCASCADE REQUIRED CONFIG)
    include("${PROJECT_SOURCE_DIR}/cmake/RelocateOcctWindows.cmake")
    target_include_directories(worker_core PRIVATE ${OpenCASCADE_INCLUDE_DIR})
    target_compile_definitions(worker_core PUBLIC LTC_HAS_OCCT=1)
endif()

if(MSVC)
    target_compile_options(worker_core PRIVATE /W4)
endif()

add_executable(laser-cam-worker
    main.cpp
)

target_link_libraries(laser-cam-worker PRIVATE
    worker_core
)

target_compile_features(laser-cam-worker PRIVATE cxx_std_20)

if(MSVC)
    target_compile_options(laser-cam-worker PRIVATE /W4)
endif()

# Windows: deploy OCCT + 3rdparty runtime DLLs next to laser-cam-worker.exe (ZERO Qt6)
if(WIN32 AND USE_OCCT)
    get_filename_component(OCCT_ROOT "${OpenCASCADE_DIR}/.." ABSOLUTE)
    set(OCCT_BIN "${OCCT_ROOT}/win64/vc14/bin")
    get_filename_component(OCCT_3RD "${OCCT_ROOT}/../3rdparty-vc14-64" ABSOLUTE)

    file(GLOB WORKER_OCCT_DLLS "${OCCT_BIN}/*.dll")
    if(WORKER_OCCT_DLLS)
        add_custom_command(TARGET laser-cam-worker POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${WORKER_OCCT_DLLS}
                $<TARGET_FILE_DIR:laser-cam-worker>
            COMMENT "Deploying OCCT runtime DLLs for laser-cam-worker"
        )
    endif()

    file(GLOB WORKER_3RD_BINS LIST_DIRECTORIES true
        "${OCCT_3RD}/tbb-*/bin"
        "${OCCT_3RD}/jemalloc-*/bin"
        "${OCCT_3RD}/freetype-*/bin"
        "${OCCT_3RD}/freeimage-*/bin"
        "${OCCT_3RD}/openvr-*/bin"
        "${OCCT_3RD}/openvr-*/bin/win64"
        "${OCCT_3RD}/ffmpeg-*/bin"
    )
    set(WORKER_3RD_DLLS "")
    foreach(bindir ${WORKER_3RD_BINS})
        file(GLOB _dlls "${bindir}/*.dll")
        list(FILTER _dlls EXCLUDE REGEX "_debug\\.dll$")
        list(APPEND WORKER_3RD_DLLS ${_dlls})
    endforeach()
    if(WORKER_3RD_DLLS)
        add_custom_command(TARGET laser-cam-worker POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${WORKER_3RD_DLLS}
                $<TARGET_FILE_DIR:laser-cam-worker>
            COMMENT "Deploying OCCT 3rdparty runtime DLLs for laser-cam-worker"
        )
    endif()
endif()
