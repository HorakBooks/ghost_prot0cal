# deploy.ps1 - copy the latest Bureau: Ghost Protocol build to the connected Flipper Zero and launch it.
#
# One-time setup:   py -m pip install --upgrade ufbt colorlog pyserial
#                   ufbt update
# Build first:      ufbt            (builds and also copies the result to dist\)
#                   ufbt launch     (builds into ufbt's own folder and uploads; no dist\ copy)
# Usage:            .\deploy.ps1                 (uses the NEWEST build, auto-detects the port)
#                   .\deploy.ps1 -Port COM5      (if auto-detect fails)
#                   .\deploy.ps1 -Fap path\to\file.fap   (upload a specific file)
# Close qFlipper first - it holds the USB serial port.

param(
    [string]$Port   = "auto",
    [string]$Fap    = "",
    [string]$Target = "/ext/apps/Games/ghost_protocol.fap"
)
$ErrorActionPreference = "Stop"

# ufbt's home folder (default %USERPROFILE%\.ufbt, or UFBT_HOME if set)
$ufbtHome = if ($env:UFBT_HOME) { $env:UFBT_HOME } else { Join-Path $env:USERPROFILE ".ufbt" }

# Pick the newest real build: dist\ (from 'ufbt') or ufbt's build folder (from 'ufbt launch').
# The old ghost_protocol.fap in the repo root is never used automatically.
if (-not $Fap) {
    $candidates = @(
        (Join-Path $PSScriptRoot "dist\ghost_protocol.fap"),
        (Join-Path $ufbtHome "build\ghost_protocol.fap")
    ) | Where-Object { Test-Path $_ } | ForEach-Object { Get-Item $_ } |
        Sort-Object LastWriteTime -Descending
    if (-not $candidates) {
        throw "No build found. Run 'ufbt' in this folder first, then try again."
    }
    $Fap = $candidates[0].FullName
    Write-Host ("Newest build: {0}  ({1})" -f $Fap, $candidates[0].LastWriteTime)
}
if (-not (Test-Path $Fap)) { throw "Can't find $Fap" }

# Find runfap.py inside the ufbt SDK
$runfap = Get-ChildItem -Path $ufbtHome -Recurse -Filter "runfap.py" -ErrorAction SilentlyContinue |
          Select-Object -First 1
if (-not $runfap) {
    throw "ufbt SDK not found in $ufbtHome. Run:  py -m pip install --upgrade ufbt  then  ufbt update"
}

# Pick a Python that has the upload script's libraries (colorlog + pyserial).
# Prefer the Python bundled with ufbt's toolchain, fall back to the system 'py' launcher.
$pythons = @()
$toolchainPy = Get-Item (Join-Path $ufbtHome "toolchain\*\python\python.exe") -ErrorAction SilentlyContinue |
               Select-Object -First 1
if ($toolchainPy) { $pythons += $toolchainPy.FullName }
$pythons += "py"

$python = $null
foreach ($c in $pythons) {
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
