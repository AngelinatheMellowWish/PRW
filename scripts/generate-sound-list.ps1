param(
    [string]$Configuration = "Release",
    [string]$Output = "",
    [string]$InstalledOutput = ""
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

if ([string]::IsNullOrWhiteSpace($Output)) {
    $Output = Join-Path $root "docs\AVAILABLE_SOUNDS.md"
}

if ([string]::IsNullOrWhiteSpace($InstalledOutput)) {
    $InstalledOutput = Join-Path $root "docs\INSTALLED_SOUNDS.md"
}

$exe = Join-Path $root "build\PRW_SoundList_artefacts\$Configuration\PRW_SoundList.exe"
cmake --build build --config $Configuration --target PRW_SoundList
if ($LASTEXITCODE -ne 0) { throw "PRW_SoundList build failed" }

& $exe --assets (Join-Path $root "Assets") --out $Output --installed-out $InstalledOutput
if ($LASTEXITCODE -ne 0) { throw "PRW_SoundList failed with exit code $LASTEXITCODE" }

Write-Output "All sounds: $Output"
Write-Output "Installed sounds: $InstalledOutput"
