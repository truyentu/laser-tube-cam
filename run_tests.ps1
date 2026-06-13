# run_tests.ps1 — Run all unit tests with correct DLL paths
$env:Path = "C:\OpenCASCADE\occt-vc144-64\win64\vc14\bin;" +
            "C:\OpenCASCADE\3rdparty-vc14-64\tbb-2021.13.0-x64\bin;" +
            "C:\OpenCASCADE\3rdparty-vc14-64\freetype-2.13.3-x64\bin;" +
            "C:\OpenCASCADE\3rdparty-vc14-64\freeimage-3.18.0-x64\bin;" +
            $env:Path

$testDir = "E:\DEV_CONTEXT_PROJECTs\general_asking\laser_asking\build\bin\Debug"
$failed = 0

$tests = @(
    "core_tests", "geometry_tests", "import_tests", "recognition_tests",
    "unwrap_tests", "toolpath_tests", "compensation_tests", "ordering_tests",
    "machine_tests", "postprocessor_tests", "pipeline_tests"
)

foreach ($t in $tests) {
    Write-Host "=== $t ===" -ForegroundColor Cyan
    & "$testDir\$t.exe" --gtest_brief=1
    if ($LASTEXITCODE -ne 0) { $failed++ }
}

Write-Host ""
if ($failed -eq 0) {
    Write-Host "=== ALL PASSED ===" -ForegroundColor Green
} else {
    Write-Host "=== $failed test suite(s) FAILED ===" -ForegroundColor Red
}
