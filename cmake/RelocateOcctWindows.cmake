# The official OCCT 7.9.0 Windows package exports third-party paths from
# its build server. Rebind those imported-target properties to this SDK.
if(WIN32)
    set(OCCT_3RD "${OpenCASCADE_INSTALL_PREFIX}/../3rdparty-vc14-64" CACHE PATH
        "OpenCASCADE third-party runtime libraries")
    foreach(_occt_target IN LISTS OpenCASCADE_LIBRARIES)
        if(TARGET ${_occt_target})
            foreach(_occt_property INTERFACE_LINK_DIRECTORIES INTERFACE_LINK_LIBRARIES)
                get_target_property(_occt_value ${_occt_target} ${_occt_property})
                if(_occt_value)
                    string(REPLACE "C:/work/occt/3rdparty-vc14-64" "${OCCT_3RD}"
                        _occt_relocated "${_occt_value}")
                    set_property(TARGET ${_occt_target} PROPERTY
                        ${_occt_property} "${_occt_relocated}")
                endif()
            endforeach()
        endif()
    endforeach()
endif()
