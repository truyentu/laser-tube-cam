param([string]$RuntimeSource, [switch]$DryRun)
$ErrorActionPreference = 'Stop'
$workspace = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$skillSource = (Resolve-Path -LiteralPath (Join-Path $workspace 'docs\skills\inspire')).Path
$skillDestination = 'C:\Users\admin\.agents\skills\inspire'
$skillFiles = @(Get-ChildItem -LiteralPath $skillSource -Recurse -File | Where-Object { $_.FullName -notmatch '[\\/](__pycache__|\.runtime)[\\/]' })
if (-not (Test-Path -LiteralPath (Join-Path $skillSource 'scripts\capture.mjs'))) { throw 'Incomplete package' }
foreach ($file in $skillFiles) { if ($file.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Source file is a reparse point' } }
if (Test-Path -LiteralPath $skillDestination) { if ((Get-Item -LiteralPath $skillDestination).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Destination is a reparse point' } }
$runtimeFiles = @()
if ($RuntimeSource) {
    $RuntimeSource = (Resolve-Path -LiteralPath $RuntimeSource).Path
    if (-not (Test-Path -LiteralPath (Join-Path $RuntimeSource 'python.exe'))) { throw 'Prepared Python runtime missing' }
    $runtimeFiles = @(Get-ChildItem -LiteralPath $RuntimeSource -Recurse -File | Where-Object { $_.FullName -notmatch '[\\/]__pycache__[\\/]' })
}
if ($DryRun) { [PSCustomObject]@{status='DRY_RUN';destination=$skillDestination;portableFiles=$skillFiles.Count;runtimeFiles=$runtimeFiles.Count;behavior='Backup existing skill; copy package files; preserve all unlisted files; verify hashes'} | ConvertTo-Json; return }
$evidenceRoot = Join-Path $workspace 'debug_output\inspire-upgrade'
$backupRoot = Join-Path $evidenceRoot ('install-backup-' + (Get-Date -Format 'yyyyMMdd-HHmmss-ffff'))
New-Item -ItemType Directory -Path $backupRoot | Out-Null
if (Test-Path -LiteralPath $skillDestination) {
    Copy-Item -LiteralPath $skillDestination -Destination (Join-Path $backupRoot 'inspire') -Recurse
    $backupHashes = @(Get-ChildItem -LiteralPath (Join-Path $backupRoot 'inspire') -File -Recurse | ForEach-Object { [PSCustomObject]@{file=$_.FullName.Substring($backupRoot.Length + 1);sha256=(Get-FileHash -Algorithm SHA256 -LiteralPath $_.FullName).Hash} })
    $backupHashes | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $backupRoot 'HASHES.json') -Encoding UTF8
}
function Copy-VerifiedFiles($files, [string]$from, [string]$to) {
    foreach ($file in $files) {
        $relative = $file.FullName.Substring($from.Length).TrimStart('\')
        $target = Join-Path $to $relative
        $ancestor = Split-Path -Parent $target
        while ($ancestor -and (Test-Path -LiteralPath $ancestor)) {
            if ((Get-Item -LiteralPath $ancestor).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Destination ancestor is a reparse point: $ancestor" }
            $ancestor = Split-Path -Parent $ancestor
        }
        if (Test-Path -LiteralPath $target) { if ((Get-Item -LiteralPath $target).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Destination file is a reparse point: $target" } }
        New-Item -ItemType Directory -Path (Split-Path -Parent $target) -Force | Out-Null
        Copy-Item -LiteralPath $file.FullName -Destination $target -Force
        $sourceHash = (Get-FileHash -Algorithm SHA256 -LiteralPath $file.FullName).Hash
        $installedHash = (Get-FileHash -Algorithm SHA256 -LiteralPath $target).Hash
        if ($sourceHash -ne $installedHash) { throw "Installed hash mismatch: $relative" }
        [PSCustomObject]@{file=$relative;sha256=$installedHash}
    }
}
$verified = @(Copy-VerifiedFiles $skillFiles $skillSource $skillDestination)
$runtimeVerified = @()
if ($RuntimeSource) { $runtimeVerified = @(Copy-VerifiedFiles $runtimeFiles $RuntimeSource (Join-Path $skillDestination '.runtime\python')) }
$result = [PSCustomObject]@{status='INSTALLED';destination=$skillDestination;backup=$backupRoot;files=$verified;runtime=$runtimeVerified;preserved_unlisted_files=$true}
$report = Join-Path $evidenceRoot 'installation.json'
$result | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $report -Encoding UTF8
[PSCustomObject]@{status=$result.status;destination=$result.destination;backup=$backupRoot;portableFiles=$verified.Count;runtimeFiles=$runtimeVerified.Count;report=$report} | ConvertTo-Json
