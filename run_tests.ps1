[CmdletBinding()]
param(
    [string]$BuildDir = 'out\build\windows-core',
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Debug'
)

$ErrorActionPreference = 'Stop'
if (-not [IO.Path]::IsPathRooted($BuildDir)) {
    $BuildDir = Join-Path $PSScriptRoot $BuildDir
}
if (-not (Test-Path -LiteralPath (Join-Path $BuildDir 'CTestTestfile.cmake'))) {
    throw "No configured tests in '$BuildDir'. Run .\build_project.ps1 first."
}

$cmakeExe = & (Join-Path $PSScriptRoot 'cmake\find-cmake.ps1')
$ctestExe = Join-Path (Split-Path -Parent $cmakeExe) 'ctest.exe'
& $ctestExe --test-dir $BuildDir -C $Configuration --output-on-failure --no-tests=error
exit $LASTEXITCODE
