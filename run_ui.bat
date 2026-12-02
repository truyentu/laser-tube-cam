@echo off
setlocal
set "CONFIGURATION=Debug"
if not "%~1"=="" set "CONFIGURATION=%~1"
set "UIEXE=%~dp0out\build\windows-cam\bin\%CONFIGURATION%\laser-tube-cam-ui.exe"
if not exist "%UIEXE%" (
    echo CAM executable was not found. Configure and build windows-cam first.
    echo See docs\BUILDING.md for Qt and OpenCASCADE SDK setup.
    exit /b 1
)
start "" "%UIEXE%"
