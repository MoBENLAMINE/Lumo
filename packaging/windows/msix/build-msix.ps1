# Packs Nilo into a Microsoft Store package (.msix), from a folder made by `cmake --install`.
#   ./build-msix.ps1 -Source C:\path\to\Nilo -Version 1.0.0 -Output C:\out
# The package is unsigned: the Store signs it when it is submitted in Partner Center.
param(
    [Parameter(Mandatory)] [string] $Source,
    [Parameter(Mandatory)] [string] $Version,
    [string] $Output = (Get-Location).Path
)
$ErrorActionPreference = 'Stop'

if ($Version -notmatch '^\d+\.\d+\.\d+$') { throw "Version must be x.y.z, got '$Version'" }
# The Store refuses a first part of 0 (app package requirements): 0.x.y is not accepted.
if ([int]($Version.Split('.')[0]) -eq 0) { throw "Version $Version starts with 0: the Store needs a first part above 0 (for example 1.0.0)" }
$Here = Split-Path -Parent $MyInvocation.MyCommand.Path
$Source = (Resolve-Path $Source).Path
if (-not (Test-Path (Join-Path $Source 'bin\nilo.exe'))) { throw "No bin\nilo.exe in $Source" }

# makeappx.exe comes with the Windows SDK (preinstalled on windows-latest runners).
$makeappx = Get-ChildItem 'C:\Program Files (x86)\Windows Kits\10\bin' -Recurse -Filter makeappx.exe -ErrorAction SilentlyContinue |
    Where-Object { $_.FullName -match '\\x64\\' } | Sort-Object FullName -Descending | Select-Object -First 1
if (-not $makeappx) { throw 'makeappx.exe not found: install the Windows 10/11 SDK' }

$stage = Join-Path ([IO.Path]::GetTempPath()) 'nilo-msix'
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Path $stage | Out-Null
Copy-Item (Join-Path $Source '*') $stage -Recurse -Force
Copy-Item (Join-Path $Here 'Assets') (Join-Path $stage 'Assets') -Recurse -Force

# The manifest wants four parts: the Store reserves the last one for its own builds, so it stays 0.
$manifest = (Get-Content (Join-Path $Here 'AppxManifest.xml.in') -Raw -Encoding UTF8).Replace('@VERSION@', "$Version.0")
[IO.File]::WriteAllText((Join-Path $stage 'AppxManifest.xml'), $manifest, (New-Object Text.UTF8Encoding $false))

New-Item -ItemType Directory -Path $Output -Force | Out-Null
$package = Join-Path (Resolve-Path $Output).Path "Nilo-$Version.msix"
if (Test-Path $package) { Remove-Item $package -Force }
& $makeappx.FullName pack /d $stage /p $package /o
if ($LASTEXITCODE -ne 0) { throw "makeappx failed with exit code $LASTEXITCODE" }
Write-Host "Package: $package"
