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

$occtBaseUrl = 'https://github.com/Open-Cascade-SAS/OCCT/releases/download/V7_9_0'
foreach ($archiveName in @('occt-vc144-64.zip', '3rdparty-vc14-64.zip')) {
    $archive = Get-SdkArchive "$occtBaseUrl/$archiveName" $archiveName
    Write-Host "Extracting $archiveName"
    Expand-Archive -LiteralPath $archive -DestinationPath $sdkDir -Force
}

Write-Host "SDKs installed in $sdkDir"
Write-Host 'Next: .\build_project.ps1 -Preset windows-cam'
