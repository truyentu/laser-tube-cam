$ErrorActionPreference = 'Stop'
$runtimeRoot = Join-Path $PSScriptRoot '..\debug_output\inspire-upgrade\runtime'
New-Item -ItemType Directory -Path $runtimeRoot -Force | Out-Null
$runtimeRoot = (Resolve-Path -LiteralPath $runtimeRoot).Path
$pythonRoot = Join-Path $runtimeRoot 'python'
$pythonExe = Join-Path $pythonRoot 'python.exe'
if (-not (Test-Path -LiteralPath $pythonExe)) {
    $archive = Join-Path $runtimeRoot 'python-3.13.9-embed-amd64.zip'
    Invoke-WebRequest -UseBasicParsing -Uri 'https://www.python.org/ftp/python/3.13.9/python-3.13.9-embed-amd64.zip' -OutFile $archive
    Expand-Archive -LiteralPath $archive -DestinationPath $pythonRoot
    $pth = Join-Path $pythonRoot 'python313._pth'
    $content = [IO.File]::ReadAllText($pth).Replace('#import site', 'import site')
    [IO.File]::WriteAllText($pth, $content)
}
$getPip = Join-Path $runtimeRoot 'get-pip.py'
if (-not (Test-Path -LiteralPath (Join-Path $pythonRoot 'Lib\site-packages\pip'))) {
    Invoke-WebRequest -UseBasicParsing -Uri 'https://bootstrap.pypa.io/get-pip.py' -OutFile $getPip
    & $pythonExe $getPip --disable-pip-version-check
    if ($LASTEXITCODE -ne 0) { throw 'Isolated pip setup failed' }
}
& $pythonExe -m pip install --disable-pip-version-check 'pymupdf>=1.24,<2' 'pillow>=10,<14' 'pyyaml>=6,<7'
if ($LASTEXITCODE -ne 0) { throw 'Isolated PDF dependencies installation failed' }
& $pythonExe -c "import sys,pymupdf,PIL,yaml,json; print(json.dumps(dict(python=sys.version,pymupdf=pymupdf.VersionBind,pillow=PIL.__version__,pyyaml=yaml.__version__)))"
