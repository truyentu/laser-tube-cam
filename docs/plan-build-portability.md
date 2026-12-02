# Build portability after copying the project

Date: 2026-11-08

Goal: build from the current source location without reusing generated Visual Studio/CMake files from the former E: drive.

Scope: build configuration and launcher scripts. Keep existing source changes and copied build directories intact. No machine commands.

- [x] Reproduce the old build failure: CMake cache and generated solution reference the missing E: source directory.
- [x] Add source-relative CMake presets with separate core and CAM build directories under out/build/.
- [x] Find the installed Visual Studio CMake executable and reuse existing GoogleTest sources for offline configuration.
- [x] Update test and UI launchers to use the new build directories and preserve failing exit codes.
- [x] Configure, compile and test current core sources on the new computer (202/202 tests pass).
- [x] Resolve GUI SDK prerequisites and remove machine-specific deployment paths.
- [x] Document exact commands, verification results and remaining prerequisites in docs/BUILDING.md.

Findings during the clean build:

- The no-OCCT implementation defined `setAxisHint()` but its class declaration was inside `LTC_HAS_OCCT`; move the override declaration outside that guard so the supported no-SDK configuration compiles.
- Solid-building tests require OCCT and were being registered in the no-SDK build. Keep them enabled only when `USE_OCCT=ON`; retain all math/DXF/pipeline tests in the core build.
- Matching SDKs are being installed locally: Qt 6.8.3 MSVC 2022 x64 and OCCT 7.9.0 with its third-party runtime bundle.
- The official OCCT 7.9.0 Windows CMake exports contain `C:/work/occt/3rdparty-vc14-64` from its build server. Rebind imported target link directories/libraries to the configured local `OCCT_3RD` directory in both geometry and UI scopes.
- CTest's `ENVIRONMENT` previously split Windows PATH into dozens of entries. Add the SDK's third-party runtime folders and escape all semicolons so it remains one PATH entry.
- OpenVR's runtime is in `bin/win64`, not directly `bin`; include it when deploying the CAM executable.
- Both existing recognition failures reproduce on a clean OCCT build: `getCutLoops()` proceeds to classify/bound a null shape. Return no loops for an uninitialized analyzer, matching the existing empty-analyzer regression tests.

Verification:

- Windows core Debug configure/build: pass; 202 GoogleTest cases pass.
- Windows CAM Debug configure/build: pass; 156 CTest entries / 210 GoogleTest cases pass.
- The two empty-analyzer recognition tests were reproduced failing before the guard and pass after it.
- Runtime dependency audit: 38 application/plugin/DLL files resolve their imports locally or through Windows.
- Generated Visual Studio projects contain no old E: project paths or OCCT build-server paths.
- PowerShell syntax and git diff whitespace checks pass.
- Release builds and interactive GUI behavior were not exercised in this migration check.

## Follow-up: Visual Studio still using the copied build directory

The user's repeated error log and Visual Studio Error List still referenced the generated projects in `build/`. Creating `out/build/windows-cam` did not update that previously opened solution.

- [x] Back up the original `build/CMakeCache.txt` and solution in `out/legacy-build-backup-9e9e36af/`.
- [x] Reset only generated cache contents, keeping the cache backup, all source files, dependency sources and existing binaries.
- [x] Regenerate `build/` with the current source path and local Qt/OCCT SDKs; active projects in the main solution contain no old E: references. The unused old `googletest-subbuild` is retained; GoogleTest source override bypasses it.
- [x] Build and run tests through this regenerated legacy location: Debug build and incremental build exit 0; 156 CTest entries / 210 GoogleTest cases pass. Runtime import audit passes for 38 files under `build/bin/Debug`.
- [x] Document reopening/reloading the existing Visual Studio solution. IDE reload itself was not confirmed because window capture timed out; the user must close and reopen the regenerated solution.

Remaining limitation: copied intermediate ownership metadata still emits MSB8028 warnings during incremental build. Existing intermediates were preserved. The active generated projects have no old E: or OCCT build-server paths; build and tests pass. Logs: `out/legacy-build.log`, `out/legacy-build-incremental.log`, `out/legacy-tests.log`.
