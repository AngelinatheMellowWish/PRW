param(
    [Parameter(Mandatory = $true)]
    [string]$PackagePath,
    [string]$Version = "",
    [string]$ZipPath = "",
    [string]$ExpectedZipSha256 = "",
    [string]$SetupPath = "",
    [string]$ExpectedSetupSha256 = "",
    [switch]$Strict
)

$ErrorActionPreference = "Stop"

$script:failures = 0
$script:checks = 0

function Pass([string]$message) {
    $script:checks++
    Write-Host ("[ OK ] " + $message) -ForegroundColor Green
}

function Fail([string]$message) {
    $script:checks++
    $script:failures++
    Write-Host ("[FAIL] " + $message) -ForegroundColor Red
}

function Info([string]$message) {
    Write-Host ("[INFO] " + $message)
}

function Test-Mz([string]$path) {
    try {
        $stream = [System.IO.File]::OpenRead($path)
        try {
            $bytes = New-Object byte[] 2
            $read = $stream.Read($bytes, 0, 2)
            return ($read -eq 2 -and $bytes[0] -eq 0x4D -and $bytes[1] -eq 0x5A)
        } finally {
            $stream.Dispose()
        }
    } catch {
        return $false
    }
}

function Check-Hash([string]$path, [string]$expected, [string]$label) {
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {
        Fail ($label + " not found: " + $path)
        return
    }

    $hash = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash

    if ([string]::IsNullOrWhiteSpace($expected)) {
        Info ($label + " SHA256 = " + $hash)
        return
    }

    if ($hash -ieq $expected) {
        Pass ($label + " SHA256 matches")
    } else {
        Fail ($label + " SHA256 mismatch: got " + $hash + " expected " + $expected)
    }
}

if (-not (Test-Path -LiteralPath $PackagePath -PathType Container)) {
    Write-Host ("[FAIL] package directory not found: " + $PackagePath) -ForegroundColor Red
    exit 1
}

Info ("Verifying package: " + (Resolve-Path -LiteralPath $PackagePath).Path)

$required = @(
    "PRW.exe",
    "PRW_PluginScanHost.exe",
    "sfizz.dll",
    "libfluidsynth-3.dll",
    "SDL3.dll",
    "sndfile.dll",
    "i18n\zh.json",
    "soundfonts\GeneralUser-GS.sf2",
    "soundfonts\GeneralUser-GS-LICENSE.txt",
    "soundfonts\catalog.json",
    "VintageDreamsWaves-v2.sf2",
    "examples\winter.mid",
    "examples\ruslan.mid",
    "LICENSE",
    "README.txt",
    "USER_GUIDE.md",
    "USER_GUIDE_BEGINNER.md",
    "AVAILABLE_SOUNDS.md",
    "INSTALLED_SOUNDS.md",
    "licenses.md"
)

foreach ($relative in $required) {
    $path = Join-Path $PackagePath $relative

    if (Test-Path -LiteralPath $path -PathType Leaf) {
        Pass ("present: " + $relative)
    } else {
        Fail ("missing: " + $relative)
    }
}

foreach ($binary in @("PRW.exe", "PRW_PluginScanHost.exe", "sfizz.dll", "libfluidsynth-3.dll", "SDL3.dll", "sndfile.dll")) {
    $path = Join-Path $PackagePath $binary

    if (Test-Path -LiteralPath $path -PathType Leaf) {
        if (Test-Mz $path) {
            Pass ($binary + " is a PE (MZ) binary")
        } else {
            Fail ($binary + " is not a valid PE (MZ) binary")
        }
    }
}

$exe = Join-Path $PackagePath "PRW.exe"

if (Test-Path -LiteralPath $exe -PathType Leaf) {
    $info = (Get-Item -LiteralPath $exe).VersionInfo
    $fileVersion = $info.FileVersion
    $productVersion = $info.ProductVersion
    Info ("PRW.exe FileVersion=" + $fileVersion + " ProductVersion=" + $productVersion)

    if (-not [string]::IsNullOrWhiteSpace($Version)) {
        if (($fileVersion -like ($Version + "*")) -or ($productVersion -like ($Version + "*"))) {
            Pass ("version matches " + $Version)
        } else {
            Fail ("version mismatch: expected " + $Version + ", got File=" + $fileVersion + " Product=" + $productVersion)
        }
    }
}

$cowsynth = Join-Path $PackagePath "soundfonts\cowsynth"

if (Test-Path -LiteralPath $cowsynth) {
    if ($Strict) {
        Fail "default package should not contain soundfonts/cowsynth"
    } else {
        Info "optional cowsynth pack present"
    }
}

if (-not [string]::IsNullOrWhiteSpace($ZipPath)) {
    Check-Hash $ZipPath $ExpectedZipSha256 "package zip"
}

if (-not [string]::IsNullOrWhiteSpace($SetupPath)) {
    Check-Hash $SetupPath $ExpectedSetupSha256 "installer"
}

Write-Host ""

if ($script:failures -gt 0) {
    Write-Host ("FAILED: " + $script:failures + " of " + $script:checks + " checks failed") -ForegroundColor Red
    exit 1
}

Write-Host ("PASSED: " + $script:checks + " checks") -ForegroundColor Green
exit 0
