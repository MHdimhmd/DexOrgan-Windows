param([string]$Config = "release")
$ErrorActionPreference = "Stop"
Set-Location (Split-Path $PSScriptRoot -Parent)
cmake --preset "windows-x64-$Config"; if ($LASTEXITCODE) { exit 1 }
cmake --build --preset "windows-x64-$Config"; if ($LASTEXITCODE) { exit 1 }
ctest --preset "windows-x64-$Config"; exit $LASTEXITCODE
