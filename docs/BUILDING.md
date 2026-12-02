# Build on Windows after copying the project

Generated solutions copied from another computer must be regenerated because their CMake cache and project references contain absolute paths. The original `build/` solution was regenerated on this computer on 2026-11-08 and now uses the local SDKs. `build-test/` remains an old copied build directory.

If Visual Studio was already displaying the original build errors, close its current solution and reopen `build/laser-tube-cam.sln` to reload the regenerated projects. The original cache and solution were backed up in `out/legacy-build-backup-9e9e36af/` before regeneration.

Requirements: Visual Studio 2022 with Desktop development with C++ and CMake tools. The scripts find Visual Studio's bundled CMake when it is not on PATH.

## Core without Qt/OpenCASCADE SDK

From PowerShell in the project directory:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build_project.ps1
.\run_tests.bat
```

Open the newly generated solution at `out/build/windows-core/laser-tube-cam.sln` if you prefer Visual Studio. This build does not include the GUI or real STEP/solid modeling. OCCT-only tests are included when `USE_OCCT=ON`.

## Full CAM application

The copied runtime binaries use Qt 6.8.3 MSVC 2022 x64 and OCCT 7.9.0. SDKs need headers, `.lib` files and CMake package files; the DLLs beside the old executable are insufficient for compilation.

To download matching SDKs into `out/sdk/` without changing system directories:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\setup_sdks.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\build_project.ps1 -Preset windows-cam
.\run_tests.bat -BuildDir out\build\windows-cam
.\run_ui.bat
```

For SDKs installed elsewhere, pass their locations explicitly:

```powershell
.\build_project.ps1 -Preset windows-cam -QtDir 'C:\SDKs\Qt\6.8.3\msvc2022_64' -OcctDir 'C:\SDKs\occt-vc144-64\cmake'
```

`-QtDir` is the Qt kit root; `-OcctDir` contains `OpenCASCADEConfig.cmake`. CTest discovers OCCT's third-party runtime folders at configure time. Set `OCCT_3RD` in the CMake cache if those runtimes are not beside the OCCT SDK.

The OCCT 7.9.0 Windows package exports some third-party link paths from its build server. `cmake/RelocateOcctWindows.cmake` rebinds those target properties to the local SDK at configure time; the downloaded package remains unchanged.

The CAM solution is `out/build/windows-cam/laser-tube-cam.sln`. Build output is in `out/build/windows-cam/bin/Debug/`. For Release, add `-Configuration Release` to build/tests and run `run_ui.bat Release`.

The generated CAM solution selects `laser-tube-cam-ui` as its initial startup project. Open that new solution in Visual Studio and use F5 to debug the app.

The repaired original solution at `build/laser-tube-cam.sln` is also usable on this computer. Test that location with `.\run_tests.bat -BuildDir build`. Reload an already open Visual Studio solution after regeneration; cached errors from previously loaded projects do not confirm the regenerated files are still broken.

In Visual Studio, choose **File > Close Solution**, then **File > Open > Project/Solution** and select `build/laser-tube-cam.sln` in this project directory. Select **Debug / x64**, press **Ctrl+Shift+B** to build, then **F5** to debug `laser-tube-cam-ui`. If a saved IDE preference selects a different startup project, right-click `laser-tube-cam-ui` and choose **Set as Startup Project**.

Verified on 2026-11-08 at the original `build/` location: Debug build and incremental build exit 0, 156 CTest entries / 210 GoogleTest cases pass, and runtime imports for 38 application/plugin/DLL files resolve locally or through Windows. Copied intermediate ownership metadata still emits MSB8028 warnings; existing intermediates were preserved. Interactive GUI operation has not been verified. Build/test logs are in `out/legacy-build.log`, `out/legacy-build-incremental.log`, and `out/legacy-tests.log`.

The SDK downloader uses the [official Qt 6.8.3 repository](https://download.qt.io/online/qtsdkrepository/windows_x86/desktop/qt6_683/qt6_683/qt.qt6.683.win64_msvc2022_64/), [OCCT 7.9.0 release assets](https://github.com/Open-Cascade-SAS/OCCT/releases/tag/V7_9_0), and the [7-Zip console extractor](https://www.7-zip.org/download.html). It checks Qt's published SHA1 before extracting. All SDKs/downloads/builds remain under the ignored `out/` directory.

## Using a 1366 x 768 display

The CAM application starts maximized and computes its restored window size from Qt's available screen work area. The ribbon automatically collapses Part Correction, Graphic Process and, if needed, Help into dropdown menus when width is limited. Generate, Export and Simulate remain direct buttons. Groups expand again when space permits; a horizontal scrollbar remains as a fallback for still narrower windows. Parts and Layers scroll when their contents exceed the available space. Drag the dock separators to adjust Parts width or Results height.

Both Debug executables were rebuilt after this adjustment: `build/bin/Debug/laser-tube-cam-ui.exe` and `out/build/windows-cam/bin/Debug/laser-tube-cam-ui.exe`. `run_ui.bat` opens the latter. The exact original `build/bin/Debug` executable was measured on a 1366 x 768 screen: its client is 1366 x 705, ribbon horizontal overflow is zero, and all 15 visible ribbon tool buttons are inside the ribbon. The CAM suite passes 156 CTest entries / 210 cases. Full visual rendering and other Windows display scales remain unverified because screenshot capture timed out. Details and diagnostics: `docs/plan-ui-1366x768.md`.

## Moving the project again

Generated build directories still contain absolute paths: do not copy/reuse them as a development environment. Configure a new directory with `cmake -S . -B out/build/new-location` and the desired options, or regenerate a preset after explicitly backing up its previous build directory. Keep local machine SDK settings in `CMakeUserPresets.json`, which is ignored by Git.
