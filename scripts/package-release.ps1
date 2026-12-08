param(
    [string]$Configuration = "Release",
    [string]$Version = "0.5.1",
    [string]$Vst3Source = "",
    [switch]$IncludeExtraSounds
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

cmake --build build --config $Configuration --target PRW_App
if ($LASTEXITCODE -ne 0) { throw "Release build failed" }

$soundListScript = Join-Path $PSScriptRoot "generate-sound-list.ps1"
if (Test-Path -LiteralPath $soundListScript) {
    & $soundListScript -Configuration $Configuration
    if ($LASTEXITCODE -ne 0) { throw "Sound list generation failed" }
}

$stage = Join-Path $root "dist\PRW-$Version-win64"
$zip = Join-Path $root "dist\PRW-$Version-win64.zip"

if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Force -Path $stage | Out-Null

$artefacts = Join-Path $root "build\PRW_App_artefacts\$Configuration"
Copy-Item (Join-Path $artefacts "PRW.exe") $stage
$scanHost = Join-Path $artefacts "PRW_PluginScanHost.exe"
if (Test-Path $scanHost) { Copy-Item $scanHost $stage }
Get-ChildItem $artefacts -Filter *.dll | ForEach-Object { Copy-Item $_.FullName $stage }

$soundFont = Join-Path $root "Assets\test\VintageDreamsWaves-v2.sf2"
if (Test-Path $soundFont) {
    Copy-Item $soundFont $stage
    Copy-Item (Join-Path $root "Assets\test\COPYRIGHT.txt") $stage
}

$soundFontDirectory = Join-Path $stage "soundfonts"
New-Item -ItemType Directory -Force -Path $soundFontDirectory | Out-Null

$generalUserSoundFont = Join-Path $root "Assets\soundfonts\GeneralUser-GS.sf2"
if (Test-Path $generalUserSoundFont) {
    Copy-Item $generalUserSoundFont $soundFontDirectory
    Copy-Item (Join-Path $root "Assets\soundfonts\GeneralUser-GS-LICENSE.txt") $soundFontDirectory
} else {
    Write-Warning "GeneralUser-GS.sf2 is missing; run scripts/fetch-soundfonts.ps1 before packaging."
}

$erhuDirectory = Join-Path $root "Assets\soundfonts\erhu"
if (Test-Path $erhuDirectory) {
    Copy-Item $erhuDirectory (Join-Path $soundFontDirectory "erhu") -Recurse -Force
}

foreach ($optionalDir in @("synth", "gm")) {
    $source = Join-Path $root "Assets\soundfonts\$optionalDir"
    if (Test-Path $source) {
        Copy-Item $source (Join-Path $soundFontDirectory $optionalDir) -Recurse -Force
    }
}

if ($IncludeExtraSounds) {
    $extraSounds = Join-Path $root "Assets\soundfonts\cowsynth"
    if (Test-Path $extraSounds) {
        Copy-Item $extraSounds (Join-Path $soundFontDirectory "cowsynth") -Recurse -Force
    }
}

$catalog = Join-Path $root "Assets\soundfonts\catalog.json"
if (Test-Path $catalog) {
    Copy-Item $catalog $soundFontDirectory
}

$examples = Join-Path $root "Assets\examples"
if (Test-Path $examples) {
    Copy-Item $examples (Join-Path $stage "examples") -Recurse -Force
}

$synthPresets = Join-Path $root "Assets\synth"
if (Test-Path $synthPresets) {
    Copy-Item $synthPresets (Join-Path $stage "synth") -Recurse -Force
}

$i18nDirectory = Join-Path $root "Assets\i18n"
if (Test-Path $i18nDirectory) {
    Copy-Item $i18nDirectory (Join-Path $stage "i18n") -Recurse -Force
}

$vst3SourceDir = $Vst3Source
if ([string]::IsNullOrWhiteSpace($vst3SourceDir)) {
    $defaultVst3 = Join-Path $root "Assets\vst3"
    if (Test-Path $defaultVst3) { $vst3SourceDir = $defaultVst3 }
}
if (-not [string]::IsNullOrWhiteSpace($vst3SourceDir) -and (Test-Path $vst3SourceDir)) {
    $vst3Stage = Join-Path $stage "vst3"
    New-Item -ItemType Directory -Force -Path $vst3Stage | Out-Null
    Copy-Item (Join-Path $vst3SourceDir "*") $vst3Stage -Recurse -Force
    Write-Output "Bundled VST3 plugins: $vst3Stage"
}

Copy-Item (Join-Path $root "LICENSE") $stage
Copy-Item (Join-Path $root "docs\USER_GUIDE.md") $stage
if (Test-Path (Join-Path $root "docs\USER_GUIDE_BEGINNER.md")) {
    Copy-Item (Join-Path $root "docs\USER_GUIDE_BEGINNER.md") $stage
}
Copy-Item (Join-Path $root "docs\licenses.md") $stage
if (Test-Path (Join-Path $root "docs\QA_CHECKLIST.md")) {
    Copy-Item (Join-Path $root "docs\QA_CHECKLIST.md") $stage
}
$availableSounds = Join-Path $root "docs\AVAILABLE_SOUNDS.md"
if (Test-Path $availableSounds) {
    Copy-Item $availableSounds (Join-Path $stage "AVAILABLE_SOUNDS.md")
}

$installedSounds = Join-Path $root "docs\INSTALLED_SOUNDS.md"
if (Test-Path $installedSounds) {
    Copy-Item $installedSounds (Join-Path $stage "INSTALLED_SOUNDS.md")
}

$readme = @"
PRW $Version (Windows x64)
Run: PRW.exe
Bundled runtime DLLs: sfizz.dll, libfluidsynth-3.dll, SDL3.dll, sndfile.dll
Bundled instruments: soundfonts/GeneralUser-GS.sf2 (+ license), VintageDreamsWaves-v2.sf2
Instrument catalog: soundfonts/catalog.json (Apply a missing entry to locate its file)
Map supports per-track key switches, velocity boundaries and velocity-layer strength.
Optional erhu: run scripts/fetch-soundfonts.ps1 -IncludeErhu before packaging.
Bundled VST3: installer copies vst3/ into the per-user VST3 folder (if present).
Examples: examples/winter.mid, examples/ruslan.mid (use the Examples button).
User guide: USER_GUIDE.md and USER_GUIDE_BEGINNER.md (中文 / English)
License: AGPL-3.0-or-later (see LICENSE). Third-party licenses: licenses.md
If PRW fails to start, install the Microsoft Visual C++ 2015-2022 x64 Redistributable.
"@
Set-Content -Path (Join-Path $stage "README.txt") -Value $readme -Encoding UTF8

if (Test-Path $zip) { Remove-Item $zip -Force }
Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zip

$verifyScript = Join-Path $PSScriptRoot "verify-package.ps1"
if (Test-Path -LiteralPath $verifyScript) {
    & $verifyScript -PackagePath $stage -Version $Version -ZipPath $zip
    if ($LASTEXITCODE -ne 0) { throw "Package verification failed" }
}

Write-Output "Staged: $stage"
Write-Output "Zip:    $zip"
