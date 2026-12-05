# Official OCCT 7.9.x Windows packages may export third-party paths from
# their build server. Rebind any hardcoded third-party prefix to this SDK.
if(WIN32)
    get_filename_component(_occt_3rd_default "${OpenCASCADE_INSTALL_PREFIX}/../3rdparty-vc14-64" ABSOLUTE)
    set(OCCT_3RD "${_occt_3rd_default}")
    foreach(_occt_target IN LISTS OpenCASCADE_LIBRARIES)
        if(TARGET ${_occt_target})
            foreach(_occt_property INTERFACE_LINK_DIRECTORIES INTERFACE_LINK_LIBRARIES)
                get_target_property(_occt_value ${_occt_target} ${_occt_property})
                if(_occt_value)
                    string(REGEX REPLACE "[A-Za-z]:/[^;\"']*/3rdparty-vc14-64" "${OCCT_3RD}"
                        _occt_relocated "${_occt_value}")
                    set_property(TARGET ${_occt_target} PROPERTY
                        ${_occt_property} "${_occt_relocated}")
                endif()
            endforeach()
        endif()
    endforeach()
endif()
