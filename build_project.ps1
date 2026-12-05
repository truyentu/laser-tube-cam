[CmdletBinding()]
param(
    [ValidateSet('windows-core', 'windows-worker', 'windows-cam')]
    [string]$Preset = 'windows-core',
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Debug',
    [string]$QtDir,
    [string]$OcctDir,
    [string]$Target,
    [switch]$ConfigureOnly
)

$ErrorActionPreference = 'Stop'
$cmakeExe = & (Join-Path $PSScriptRoot 'cmake\find-cmake.ps1')
$configureArgs = @('--preset', $Preset)

if ($Preset -eq 'windows-cam') {
    if (-not $QtDir) {
        $localQt = Join-Path $PSScriptRoot 'out\sdk\qt'
        if (Test-Path -LiteralPath "$localQt\lib\cmake\Qt6\Qt6Config.cmake") { $QtDir = $localQt }
    }
}
if ($Preset -eq 'windows-cam' -or $Preset -eq 'windows-worker') {
    if (-not $OcctDir) {
        $localOcct = Join-Path $PSScriptRoot 'out\sdk\occt-7.9.3-vc14-64\cmake'
        if (Test-Path -LiteralPath "$localOcct\OpenCASCADEConfig.cmake") { $OcctDir = $localOcct }
    }
}
if ($QtDir) {
    $configureArgs += "-DQt6_DIR=$QtDir/lib/cmake/Qt6"
}
if ($OcctDir) {
    $configureArgs += "-DOpenCASCADE_DIR=$OcctDir"
}

# Reuse dependency SOURCE files copied with the project; never reuse its cache.
foreach ($relativePath in @('build\_deps\googletest-src', 'build-test\_deps\googletest-src', 'out\build\windows-core\_deps\googletest-src')) {
    $googleTestSource = Join-Path $PSScriptRoot $relativePath
    if (Test-Path -LiteralPath (Join-Path $googleTestSource 'CMakeLists.txt')) {
        $configureArgs += "-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=$googleTestSource"
        break
    }
}

Push-Location -LiteralPath $PSScriptRoot
try {
    & $cmakeExe @configureArgs
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    if (-not $ConfigureOnly) {
        $buildPreset = "$Preset-$($Configuration.ToLowerInvariant())"
        $buildArgs = @('--build', '--preset', $buildPreset, '--parallel')
        if ($Target) {
            $buildArgs += @('--target', $Target)
        }
        & $cmakeExe @buildArgs
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
    Write-Host "Build directory: $(Join-Path $PSScriptRoot "out\build\$Preset")"
} finally {
    Pop-Location
}
