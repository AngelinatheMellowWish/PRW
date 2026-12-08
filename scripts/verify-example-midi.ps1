param()

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$examples = Join-Path $root "Assets\examples"
$manifestPath = Join-Path $examples "manifest.json"

if (-not (Test-Path $manifestPath)) { throw "Missing manifest: $manifestPath" }

$manifest = Get-Content $manifestPath -Raw -Encoding UTF8 | ConvertFrom-Json
$failed = $false

foreach ($entry in $manifest.examples) {
    $pairs = @(
        @{ Path = (Join-Path $examples $entry.file); Expected = $entry.sha256 },
        @{ Path = (Join-Path $examples $entry.sourceFile); Expected = $entry.sourceSha256 }
    )

    foreach ($pair in $pairs) {
        if (-not (Test-Path $pair.Path)) {
            Write-Output "MISSING $($pair.Path)"
            $failed = $true
            continue
        }

        $actual = (Get-FileHash -LiteralPath $pair.Path -Algorithm SHA256).Hash
        if ($actual -ne $pair.Expected) {
            Write-Output "SHA256 MISMATCH $($pair.Path)"
            Write-Output "  expected $($pair.Expected)"
            Write-Output "  actual   $actual"
            $failed = $true
        } else {
            Write-Output "OK $($pair.Path)"
        }
    }
}

if ($failed) { exit 1 }

Write-Output "All example MIDI hashes match manifest.json."
