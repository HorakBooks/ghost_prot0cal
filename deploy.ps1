# deploy.ps1 - copy ghost_protocol.fap to the connected Flipper Zero and launch it.
#
# One-time setup:   py -m pip install --upgrade ufbt colorlog pyserial
#                   ufbt update
# Usage:            .\deploy.ps1                 (uses dist\ghost_protocol.fap after 'ufbt', auto-detects port)
#                   .\deploy.ps1 -Port COM5      (if auto-detect fails)
# Close qFlipper first - it holds the USB serial port.

param(
    [string]$Port   = "auto",
    [string]$Fap    = "",
    [string]$Target = "/ext/apps/Games/ghost_protocol.fap"
)
$ErrorActionPreference = "Stop"

# Default: the fresh ufbt build in dist\, else the prebuilt .fap in the repo root.
if (-not $Fap) {
    $built = Join-Path $PSScriptRoot "dist\ghost_protocol.fap"
    $Fap = if (Test-Path $built) { $built } else { Join-Path $PSScriptRoot "ghost_protocol.fap" }
}

if (-not (Test-Path $Fap)) { throw "Can't find $Fap" }

# Find runfap.py inside the ufbt SDK (default %USERPROFILE%\.ufbt, or UFBT_HOME if set)
$ufbtHome = if ($env:UFBT_HOME) { $env:UFBT_HOME } else { Join-Path $env:USERPROFILE ".ufbt" }
$runfap = Get-ChildItem -Path $ufbtHome -Recurse -Filter "runfap.py" -ErrorAction SilentlyContinue |
          Select-Object -First 1
if (-not $runfap) {
    throw "ufbt SDK not found in $ufbtHome. Run:  py -m pip install --upgrade ufbt  then  ufbt update"
}

# Pick a Python that has the upload script's libraries (colorlog + pyserial).
# Prefer the Python bundled with ufbt's toolchain, fall back to the system 'py' launcher.
$candidates = @()
$toolchainPy = Get-Item (Join-Path $ufbtHome "toolchain\*\python\python.exe") -ErrorAction SilentlyContinue |
               Select-Object -First 1
if ($toolchainPy) { $candidates += $toolchainPy.FullName }
$candidates += "py"

$python = $null
foreach ($c in $candidates) {
    & $c -c "import colorlog, serial" 2>$null
    if ($LASTEXITCODE -eq 0) { $python = $c; break }
}
if (-not $python) {
    throw "Python is missing the upload libraries. Run:  py -m pip install colorlog pyserial   then try again."
}

Write-Host "Uploading $Fap -> $Target (port: $Port)"
& $python $runfap.FullName -p $Port -s $Fap -t $Target
if ($LASTEXITCODE -ne 0) { throw "Upload failed (exit code $LASTEXITCODE)" }
Write-Host "Done - Bureau: Ghost Protocol should now be running on the Flipper."
