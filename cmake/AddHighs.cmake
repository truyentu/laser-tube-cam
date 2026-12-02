# Static, offline-vendored HiGHS v1.9.0 (MIT License) integration for r65-M5 1D Multi-Stock Nesting.
# Strictly isolated via EXCLUDE_FROM_ALL with BUILD_TESTING=OFF so zero third-party tests pollute CTest.

enable_language(C)

set(_ltc_saved_build_testing "${BUILD_TESTING}")
set(_ltc_saved_build_shared "${BUILD_SHARED_LIBS}")
set(_ltc_saved_cxx_flags_debug "${CMAKE_CXX_FLAGS_DEBUG}")
set(_ltc_saved_c_flags_debug "${CMAKE_C_FLAGS_DEBUG}")

if(MSVC)
    # Optimize third-party numerical solver internals in Debug builds while keeping
    # identical /MDd CRT & _ITERATOR_DEBUG_LEVEL=2 ABI compatibility with all targets.
    string(REGEX REPLACE "/RTC[1su]|/Od|/Ob0" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REGEX REPLACE "/RTC[1su]|/Od|/Ob0" "" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /O2 /Ob2")
    set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} /O2 /Ob2")
endif()

set(FAST_BUILD ON CACHE BOOL "HiGHS fast static build" FORCE)
set(BUILD_CXX ON CACHE BOOL "HiGHS C++ library" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "Disable HiGHS internal tests" FORCE)
set(ALL_TESTS OFF CACHE BOOL "Disable HiGHS internal tests" FORCE)
set(BUILD_EXTRA_UNIT_TESTS OFF CACHE BOOL "Disable HiGHS extra tests" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "Disable HiGHS examples" FORCE)
set(BUILD_CXX_EXAMPLE OFF CACHE BOOL "Disable HiGHS C++ examples" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build HiGHS as static library" FORCE)
set(ZLIB OFF CACHE BOOL "Disable optional zlib in HiGHS" FORCE)
set(FORTRAN OFF CACHE BOOL "Disable Fortran in HiGHS" FORCE)
set(CSHARP OFF CACHE BOOL "Disable CSharp in HiGHS" FORCE)
set(PYTHON_BUILD_SETUP OFF CACHE BOOL "Disable Python in HiGHS" FORCE)

set(BUILD_TESTING OFF)
set(BUILD_SHARED_LIBS OFF)

add_subdirectory(
    "${PROJECT_SOURCE_DIR}/third_party/highs"
    "${PROJECT_BINARY_DIR}/third_party/highs"
    EXCLUDE_FROM_ALL
)

set(BUILD_TESTING "${_ltc_saved_build_testing}")
set(BUILD_SHARED_LIBS "${_ltc_saved_build_shared}")
set(CMAKE_CXX_FLAGS_DEBUG "${_ltc_saved_cxx_flags_debug}")
set(CMAKE_C_FLAGS_DEBUG "${_ltc_saved_c_flags_debug}")

if(TARGET highs)
    set_target_properties(highs PROPERTIES EXCLUDE_FROM_ALL TRUE)
    target_compile_definitions(highs PUBLIC LIBHIGHS_STATIC_DEFINE)
    if(MSVC)
        target_compile_options(highs PRIVATE /W0 /MP)
    endif()
endif()
foreach(_highs_aux_tgt highs-bin cxx_example call_highs_from_c call_highs_from_cpp)
    if(TARGET ${_highs_aux_tgt})
        set_target_properties(${_highs_aux_tgt} PROPERTIES EXCLUDE_FROM_ALL TRUE)
    endif()
endforeach()
