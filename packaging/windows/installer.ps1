# Makes Lumo-<version>-setup.exe next to lumo.iss, with Inno Setup (installed if missing).
param([Parameter(Mandatory)][string]$Source, [Parameter(Mandatory)][string]$Version)
$ErrorActionPreference = 'Stop'
$iscc = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
if (-not (Test-Path $iscc)) { choco install innosetup --yes --no-progress | Out-Host }
& $iscc "/DVersion=$Version" "/DSource=$Source" "$PSScriptRoot\lumo.iss"
if ($LASTEXITCODE -ne 0) { throw "Inno Setup failed ($LASTEXITCODE)" }
