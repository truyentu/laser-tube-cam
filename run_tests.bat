@echo off
set PATH=C:\OpenCASCADE\occt-vc144-64\win64\vc14\bin;^
C:\OpenCASCADE\3rdparty-vc14-64\freetype-2.13.3-x64\bin;^
C:\OpenCASCADE\3rdparty-vc14-64\tbb-2021.13.0-x64\bin;^
C:\OpenCASCADE\3rdparty-vc14-64\freeimage-3.18.0-x64\bin;^
C:\OpenCASCADE\3rdparty-vc14-64\tcltk-8.6.15-x64\bin;^
C:\OpenCASCADE\3rdparty-vc14-64\jemalloc-vc14-64\bin;^
C:\OpenCASCADE\3rdparty-vc14-64\zlib-1.2.8-vc14-64\bin;^
%PATH%
set TESTDIR=E:\DEV_CONTEXT_PROJECTs\general_asking\laser_asking\build\bin\Debug

echo === core_tests ===
"%TESTDIR%\core_tests.exe" --gtest_brief=1
echo === geometry_tests ===
"%TESTDIR%\geometry_tests.exe" --gtest_brief=1
echo === import_tests ===
"%TESTDIR%\import_tests.exe" --gtest_brief=1
echo === recognition_tests ===
"%TESTDIR%\recognition_tests.exe" --gtest_brief=1
echo === unwrap_tests ===
"%TESTDIR%\unwrap_tests.exe" --gtest_brief=1
echo === toolpath_tests ===
"%TESTDIR%\toolpath_tests.exe" --gtest_brief=1
echo === compensation_tests ===
"%TESTDIR%\compensation_tests.exe" --gtest_brief=1
echo === ordering_tests ===
"%TESTDIR%\ordering_tests.exe" --gtest_brief=1
echo === machine_tests ===
"%TESTDIR%\machine_tests.exe" --gtest_brief=1
echo === postprocessor_tests ===
"%TESTDIR%\postprocessor_tests.exe" --gtest_brief=1
echo === pipeline_tests ===
"%TESTDIR%\pipeline_tests.exe" --gtest_brief=1
echo.
echo === ALL DONE ===
