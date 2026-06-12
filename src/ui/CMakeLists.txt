set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(laser-tube-cam-ui
    main.cpp
    MainWindow.cpp
)

target_include_directories(laser-tube-cam-ui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(laser-tube-cam-ui PRIVATE
    pipeline
    import
    Qt6::Widgets
)

# Windows: deploy Qt DLLs next to exe
if(WIN32)
    add_custom_command(TARGET laser-tube-cam-ui POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:Qt6::Core>
            $<TARGET_FILE:Qt6::Gui>
            $<TARGET_FILE:Qt6::Widgets>
            $<TARGET_FILE_DIR:laser-tube-cam-ui>
    )
endif()
