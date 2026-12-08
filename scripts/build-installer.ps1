param(
    [string]$Version = "0.5.1",
    [switch]$SkipPackage
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

$stage = Join-Path $root "dist\PRW-$Version-win64"

if (-not $SkipPackage -and -not (Test-Path $stage)) {
    Write-Output "Staging folder missing; running package-release.ps1..."
    & powershell -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot "package-release.ps1") -Version $Version
    if ($LASTEXITCODE -ne 0) { throw "package-release.ps1 failed" }
}

$candidates = @(
    "$env:ProgramFiles\Inno Setup 6\ISCC.exe",
    "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
    "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe"
)

$iscc = $candidates | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1

if (-not $iscc) {
    $command = Get-Command ISCC.exe -ErrorAction SilentlyContinue
    if ($command) { $iscc = $command.Source }
}

if (-not $iscc) {
    Write-Output "Inno Setup 6 (ISCC.exe) not found."
    Write-Output "Install it from https://jrsoftware.org/isdl.php, then rerun:"
    Write-Output "  powershell -ExecutionPolicy Bypass -File scripts/build-installer.ps1 -Version $Version"
    exit 1
}

Write-Output "Using ISCC: $iscc"
& $iscc "/DAppVersion=$Version" "/DStagedDir=..\dist\PRW-$Version-win64" (Join-Path $root "installer\prw.iss")
if ($LASTEXITCODE -ne 0) { throw "Inno Setup compilation failed" }

$setup = Join-Path $root "dist\PRW-$Version-setup.exe"
if (Test-Path $setup) {
    Write-Output "Installer: $setup"
} else {
    Write-Output "Installer compiled. Check dist/ for the output."
}
