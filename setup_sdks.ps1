# Install the SDK versions used by the copied binaries, inside this project.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$downloadDir = Join-Path $PSScriptRoot 'out\downloads'
$sdkDir = Join-Path $PSScriptRoot 'out\sdk'
New-Item -ItemType Directory -Path $downloadDir, $sdkDir -Force | Out-Null

function Get-SdkArchive([string]$Uri, [string]$Name) {
    $destination = Join-Path $downloadDir $Name
    if (-not (Test-Path -LiteralPath $destination)) {
        Write-Host "Downloading $Name"
        Invoke-WebRequest -UseBasicParsing -Uri $Uri -OutFile "$destination.partial"
        Move-Item -LiteralPath "$destination.partial" -Destination $destination
    }
    return $destination
}

$sevenZip = Get-SdkArchive 'https://github.com/ip7z/7zip/releases/download/26.06/7zr.exe' '7zr.exe'
$qtArchiveName = '6.8.3-0-202503201308qtbase-Windows-Windows_11_23H2-MSVC2022-Windows-Windows_11_23H2-X86_64.7z'
$qtBaseUrl = 'https://download.qt.io/online/qtsdkrepository/windows_x86/desktop/qt6_683/qt6_683/qt.qt6.683.win64_msvc2022_64'
$qtArchive = Get-SdkArchive "$qtBaseUrl/$qtArchiveName" 'qt-6.8.3-msvc2022-qtbase.7z'
$qtHashFile = Get-SdkArchive "$qtBaseUrl/$qtArchiveName.sha1" 'qt-6.8.3-msvc2022-qtbase.sha1'
$expectedQtHash = (Get-Content -LiteralPath $qtHashFile -Raw).Trim()
if ((Get-FileHash -LiteralPath $qtArchive -Algorithm SHA1).Hash -ine $expectedQtHash) {
    throw 'Qt archive checksum does not match the official download.'
}

$qtDir = Join-Path $sdkDir 'qt'
New-Item -ItemType Directory -Path $qtDir -Force | Out-Null
& $sevenZip x $qtArchive "-o$qtDir" -y -bso0 -bsp0
if ($LASTEXITCODE -ne 0) { throw 'Qt SDK extraction failed.' }

$occtBaseUrl = 'https://github.com/Open-Cascade-SAS/OCCT/releases/download/V7_9_3'
$occtArchive = Get-SdkArchive "$occtBaseUrl/opencascade-7.9.3-vc14-64.zip" 'opencascade-7.9.3-vc14-64.zip'
$occtTargetDir = Join-Path $sdkDir 'occt-7.9.3-vc14-64'
if (-not (Test-Path -LiteralPath (Join-Path $occtTargetDir 'cmake\OpenCASCADEConfig.cmake'))) {
    Write-Host 'Extracting opencascade-7.9.3-vc14-64.zip'
    $tmpExtract = Join-Path $sdkDir ('_extract_occt_793_' + [Guid]::NewGuid().ToString('N').Substring(0, 8))
    New-Item -ItemType Directory -Path $tmpExtract -Force | Out-Null
    Expand-Archive -LiteralPath $occtArchive -DestinationPath $tmpExtract -Force
    $cfg = Get-ChildItem -Path $tmpExtract -Recurse -Filter 'OpenCASCADEConfig.cmake' | Select-Object -First 1
    if (-not $cfg) { throw 'OpenCASCADEConfig.cmake not found inside opencascade-7.9.3-vc14-64.zip' }
    $extractedRoot = Split-Path -Parent (Split-Path -Parent $cfg.FullName)
    Move-Item -LiteralPath $extractedRoot -Destination $occtTargetDir
    if ((Test-Path -LiteralPath $tmpExtract) -and ((Get-ChildItem -Path $tmpExtract -Force).Count -eq 0)) {
        [IO.Directory]::Delete($tmpExtract)
    }
}

$thirdPartyArchive = Get-SdkArchive "$occtBaseUrl/3rdparty-vc14-64.zip" '3rdparty-vc14-64.zip'
if (-not (Test-Path -LiteralPath (Join-Path $sdkDir '3rdparty-vc14-64'))) {
    Write-Host 'Extracting 3rdparty-vc14-64.zip'
    Expand-Archive -LiteralPath $thirdPartyArchive -DestinationPath $sdkDir -Force
}

Write-Host "SDKs installed in $sdkDir"
Write-Host 'Next: .\build_project.ps1 -Preset windows-cam'
