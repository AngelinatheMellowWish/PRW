param(
    [switch]$SkipPrepare
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$examples = Join-Path $root "Assets\examples"
$sources = Join-Path $examples "sources"
$manifestPath = Join-Path $examples "manifest.json"

if (-not (Test-Path $manifestPath)) { throw "Missing manifest: $manifestPath" }
if (-not (Test-Path $sources)) { New-Item -ItemType Directory -Path $sources | Out-Null }

$manifest = Get-Content $manifestPath -Raw -Encoding UTF8 | ConvertFrom-Json

$downloads = @{
    "sources/vivaldi-winter-pdmx.mid" = "https://scorebase.org/scores/120971/file/mid?download=true"
    "sources/glinka-ruslan-pdmx.mxl" = "https://scorebase.org/scores/35871/file/mxl?download=true"
}

foreach ($entry in $manifest.examples) {
    $destination = Join-Path $examples $entry.sourceFile
    $url = $downloads[$entry.sourceFile]

    if ([string]::IsNullOrWhiteSpace($url)) { throw "No download URL for $($entry.sourceFile)" }

    Write-Output "Downloading $url"
    Invoke-WebRequest -Uri $url -OutFile $destination -UseBasicParsing -TimeoutSec 120

    $actual = (Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash
    if ($actual -ne $entry.sourceSha256) {
        Remove-Item -LiteralPath $destination -Force
        throw "Source SHA256 mismatch for $($entry.sourceFile): expected $($entry.sourceSha256), got $actual"
    }

    Write-Output "Verified source $($entry.sourceFile)"
}

if (-not $SkipPrepare) {
    $python = Get-Command python -ErrorAction SilentlyContinue
    if (-not $python) { throw "Python 3 is required to prepare the example MIDI files." }

    $previousPreference = $ErrorActionPreference
    $ErrorActionPreference = "Continue"

    $deps = python -W ignore -c "import mido, music21; print('ok')" 2>&1 | Out-String
    $depsExit = $LASTEXITCODE

    if ($depsExit -ne 0 -or $deps -notmatch "ok") {
        $ErrorActionPreference = $previousPreference
        throw "Missing Python packages. Run: python -m pip install mido music21"
    }

    & python -W ignore (Join-Path $PSScriptRoot "prepare-example-midi.py") 2>&1 | ForEach-Object { Write-Output $_ }
    $prepareExit = $LASTEXITCODE
    $ErrorActionPreference = $previousPreference

    if ($prepareExit -ne 0) { throw "prepare-example-midi.py failed" }
}

& powershell -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot "verify-example-midi.ps1")
if ($LASTEXITCODE -ne 0) { throw "Example MIDI verification failed" }

Write-Output "Example MIDI files are ready."
