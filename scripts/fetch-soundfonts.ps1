param(
    [string]$Destination = "",
    [switch]$IncludeErhu,
    [switch]$IncludeSynth,
    [switch]$IncludeGmBanks,
    [switch]$IncludeExtra,
    [string]$ErhuArchive = "",
    [switch]$Force
)

# Downloads the bundled sound resources that are intentionally kept out of git.
# GeneralUser GS is required for the default instrument set; Erhu is optional.

$ErrorActionPreference = "Stop"
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$root = Split-Path -Parent $PSScriptRoot

if ([string]::IsNullOrWhiteSpace($Destination)) {
    $Destination = Join-Path $root "Assets\soundfonts"
}

New-Item -ItemType Directory -Force -Path $Destination | Out-Null

function Get-Sha256([string]$Path) {
    return (Get-FileHash -Algorithm SHA256 -LiteralPath $Path).Hash.ToUpperInvariant()
}

function Save-TextFile([string]$Path, [string]$Text) {
    Set-Content -LiteralPath $Path -Value $Text -Encoding UTF8
}

function Download-Verified([string]$Uri, [string]$Path, [string]$Sha256) {
    if (-not $Force -and (Test-Path -LiteralPath $Path)) {
        $existing = Get-Sha256 $Path

        if ($existing -eq $Sha256) {
            Write-Output "OK (cached): $Path"
            return
        }

        throw "Existing file hash mismatch: $Path`nExpected $Sha256`nActual   $existing`nRe-run with -Force to replace it."
    }

    $temp = "$Path.download"
    if (Test-Path -LiteralPath $temp) { Remove-Item -LiteralPath $temp -Force }

    Write-Output "Downloading $Uri"
    Invoke-WebRequest -UseBasicParsing -Uri $Uri -OutFile $temp -TimeoutSec 300

    $actual = Get-Sha256 $temp

    if ($actual -ne $Sha256) {
        Remove-Item -LiteralPath $temp -Force
        throw "SHA-256 mismatch for $Uri`nExpected $Sha256`nActual   $actual"
    }

    Move-Item -LiteralPath $temp -Destination $Path -Force
    Write-Output "Downloaded: $Path"
}

function Download-Mirrored([string]$Uri, [string]$Path) {
    $urls = @( "https://ghfast.top/$Uri", $Uri )

    foreach ($url in $urls) {
        Write-Output "Downloading $url"

        if (Get-Command curl.exe -ErrorAction SilentlyContinue) {
            & curl.exe -L --fail --retry 3 --max-time 900 -o $Path $url

            if ($LASTEXITCODE -eq 0) { return }
        } else {
            try {
                Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $Path -TimeoutSec 900
                return
            } catch {
                Write-Warning "Download failed: $($_.Exception.Message)"
            }
        }

        if (Test-Path -LiteralPath $Path) { Remove-Item -LiteralPath $Path -Force }
    }

    throw "Could not download $Uri"
}

function Expand-SevenZip([string]$Archive, [string]$Destination) {
    if (-not (Get-Command tar.exe -ErrorAction SilentlyContinue)) {
        throw "tar.exe is required to extract FreePats .7z archives."
    }

    & tar.exe -xf $Archive -C $Destination

    if ($LASTEXITCODE -ne 0) {
        throw "Could not extract $Archive"
    }
}

function Download-Direct([string]$Uri, [string]$Path) {
    if (Get-Command curl.exe -ErrorAction SilentlyContinue) {
        & curl.exe -L --fail --retry 3 --max-time 1800 -o $Path $Uri

        if ($LASTEXITCODE -eq 0) { return }
    } else {
        Invoke-WebRequest -UseBasicParsing -Uri $Uri -OutFile $Path -TimeoutSec 1800
        return
    }

    throw "Could not download $Uri"
}

# --- GeneralUser GS (required) -------------------------------------------------

$guCommit = "97049183643d5fc5a9322a69c5b09efb667c6c3a"
$guBase = "https://raw.githubusercontent.com/mrbumpy409/GeneralUser-GS/$guCommit"
$guSha = "9575028C7A1F589F5770FCCC8CFF2734566AF40CD26ED836944E9A5152688CFE"
$guSf2 = Join-Path $Destination "GeneralUser-GS.sf2"
$guLicense = Join-Path $Destination "GeneralUser-GS-LICENSE.txt"

Download-Verified "$guBase/GeneralUser-GS.sf2" $guSf2 $guSha

if (-not $Force -and (Test-Path -LiteralPath $guLicense)) {
    Write-Output "OK (cached): $guLicense"
} else {
    $licenseText = $null

    for ($attempt = 1; $attempt -le 3 -and $null -eq $licenseText; ++$attempt) {
        try {
            $licenseText = (Invoke-WebRequest -UseBasicParsing -Uri "$guBase/documentation/LICENSE.txt" -TimeoutSec 120).Content
        } catch {
            Write-Warning "License download attempt $attempt failed: $($_.Exception.Message)"
            Start-Sleep -Seconds 2
        }
    }

    if ($null -eq $licenseText) {
        throw "Could not download the GeneralUser GS license from $guBase/documentation/LICENSE.txt"
    }

    Save-TextFile $guLicense $licenseText
    Write-Output "License: $guLicense"
}

# --- Erhu (optional, about 80 MB) ---------------------------------------------

if ($IncludeErhu) {
    $erhuCommit = "6615047b2fd06126877483e97b8bb4af9d00b080"
    $erhuGitHub = "https://github.com/sfzinstruments/aliexpress-erhu/archive/$erhuCommit.zip"
    $erhuDirectory = Join-Path $Destination "erhu"
    $erhuProgram = Join-Path $erhuDirectory "Programs\02-erhu_long.sfz"
    $erhuSamples = Join-Path $erhuDirectory "Samples"

    if (-not $Force -and (Test-Path -LiteralPath $erhuProgram) -and (Test-Path -LiteralPath $erhuSamples)) {
        Write-Output "OK (cached): $erhuProgram"
    } else {
        $tempRoot = Join-Path ([System.IO.Path]::GetTempPath()) ("prw-erhu-" + [guid]::NewGuid().ToString("N"))
        $zipPath = "$tempRoot.zip"

        New-Item -ItemType Directory -Force -Path $tempRoot | Out-Null

        try {
            if (-not [string]::IsNullOrWhiteSpace($ErhuArchive)) {
                if (-not (Test-Path -LiteralPath $ErhuArchive)) {
                    throw "Erhu archive not found: $ErhuArchive"
                }

                Copy-Item -LiteralPath $ErhuArchive -Destination $zipPath -Force
            } else {
                $urls = @( "https://ghfast.top/$erhuGitHub", $erhuGitHub )
                $downloaded = $false

                foreach ($url in $urls) {
                    Write-Output "Downloading $url"

                    if (Get-Command curl.exe -ErrorAction SilentlyContinue) {
                        & curl.exe -L --fail --retry 3 --max-time 900 -o $zipPath $url

                        if ($LASTEXITCODE -eq 0) {
                            $downloaded = $true
                            break
                        }
                    } else {
                        try {
                            Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $zipPath -TimeoutSec 900
                            $downloaded = $true
                            break
                        } catch {
                            Write-Warning "Download failed: $($_.Exception.Message)"
                        }
                    }

                    if (Test-Path -LiteralPath $zipPath) { Remove-Item -LiteralPath $zipPath -Force }
                }

                if (-not $downloaded -or -not (Test-Path -LiteralPath $zipPath)) {
                    throw "Could not download the erhu archive."
                }
            }

            Expand-Archive -LiteralPath $zipPath -DestinationPath $tempRoot -Force

            $extracted = Get-ChildItem -LiteralPath $tempRoot -Directory | Select-Object -First 1

            if ($null -eq $extracted) {
                throw "Erhu archive did not contain a top-level directory."
            }

            if (Test-Path -LiteralPath $erhuDirectory) {
                Remove-Item -LiteralPath $erhuDirectory -Recurse -Force
            }

            New-Item -ItemType Directory -Force -Path $erhuDirectory | Out-Null
            Get-ChildItem -LiteralPath $extracted.FullName -Force |
                Where-Object { $_.Name -ne ".gitattributes" } |
                ForEach-Object { Copy-Item -LiteralPath $_.FullName -Destination $erhuDirectory -Recurse -Force }

            $licensePath = Join-Path $erhuDirectory "LICENSE"

            if (Test-Path -LiteralPath $licensePath) {
                $erhuLicenseText = Get-Content -LiteralPath $licensePath -Raw
                Save-TextFile (Join-Path $erhuDirectory "LICENSE.txt") $erhuLicenseText
                Remove-Item -LiteralPath $licensePath -Force
            }

            $erhuReadme = Join-Path $erhuDirectory "readme.txt"

            if (Test-Path -LiteralPath $erhuReadme) {
                $readmeText = Get-Content -LiteralPath $erhuReadme -Raw
                Save-TextFile $erhuReadme $readmeText
            }

            if (-not (Test-Path -LiteralPath $erhuProgram)) {
                throw "Erhu install is incomplete; expected $erhuProgram"
            }

            Write-Output "Erhu installed: $erhuDirectory"
        } finally {
            if (Test-Path -LiteralPath $zipPath) { Remove-Item -LiteralPath $zipPath -Force }
            if (Test-Path -LiteralPath $tempRoot) { Remove-Item -LiteralPath $tempRoot -Recurse -Force }
        }
    }
}

# --- FreePats CC0 synthesizer pack (optional, about 180 MB archives) ----------

if ($IncludeSynth) {
    $synthDirectory = Join-Path $Destination "synth"

    $banks = @(
        @{ id = "lately-bass"; url = "https://github.com/freepats/lately-bass/releases/download/2024-04-09/LatelyBass-SF2-20240409.7z"; sha = "5AF4595187632A98E802893DE32456BEB6F0F865C20258C3EC35FF890B7F995E" },
        @{ id = "synth-bass-1"; url = "https://github.com/freepats/synth-bass-1/releases/download/2019-07-23/SynthBass1-SF2-20190723.7z"; sha = "E8CF609B349A86D1002F47512C5E1A69FA44C2C8694B2D439B97617450340C1C" },
        @{ id = "synth-bass-2"; url = "https://github.com/freepats/synth-bass-2/releases/download/2021-04-05/SynthBass2-SF2-20210405.7z"; sha = "3B31B23CDEFC5A72615251053C2FC618A0E2CB41D470308A97C697B120B59A9B" },
        @{ id = "synth-strings-1"; url = "https://github.com/freepats/synth-strings-1/releases/download/2020-05-28/SynthStrings1-SF2-20200528.7z"; sha = "1FED457941EFBD6E1DECA6937D1859DB7920946709732265426785E9E11BCF55" },
        @{ id = "synth-strings-2"; url = "https://github.com/freepats/synth-strings-2/releases/download/2020-05-28/SynthStrings2-SF2-20200528.7z"; sha = "177BC949C6BDDDA59091594D06495B2AC0615D233A50D0AF449A0D8893CAA72D" },
        @{ id = "synth-brass-1"; url = "https://github.com/freepats/synth-brass-1/releases/download/2021-04-26/SynthBrass1-SF2-20210426.7z"; sha = "CE2876F93F7C3ADED4A163DFA787CB708025023F80AEB01D178799A09F750E8E" },
        @{ id = "synth-brass-2"; url = "https://github.com/freepats/synth-brass-2/releases/download/2024-06-10/SynthBrass2-SF2-20240610.7z"; sha = "D094CD3067EFD057FDBBA0CC9CA831496FA9331580544AE943CB1DCA9DA476B1" },
        @{ id = "synth-square"; url = "https://github.com/freepats/synth-square/releases/download/2020-05-12/SynthSquare-SF2-20200512.7z"; sha = "CCE71A511F839C31675B7B606F62E7B7613FFC75A587898BD671F0ED1AB48974" },
        @{ id = "synth-calliope"; url = "https://github.com/freepats/synth-calliope/releases/download/2020-05-12/SynthCalliope-SF2-20200512.7z"; sha = "B2B7C66F8770E2B3DB9D5115048A4A91747417332193FB57705E24C2AFB5C3D9" },
        @{ id = "synth-fifths"; url = "https://github.com/freepats/synth-fifths/releases/download/2020-05-19/SynthFifths-SF2-20200519.7z"; sha = "15CAE1EAE1F4D2ABC438DD552DF4846F5DD978B85EF2C14F962465E55E5EA0AC" },
        @{ id = "synth-bass-lead"; url = "https://github.com/freepats/synth-bass-lead/releases/download/2020-05-22/SynthBassLead-SF2-20200522.7z"; sha = "A1556A8A431C64D2D9309D6E60D815F33E905A364E60DA1C8CD9E273212F2711" },
        @{ id = "sweep-pad"; url = "https://github.com/freepats/sweep-pad/releases/download/2019-08-13/SweepPad-SF2-20190813.7z"; sha = "2A2EB595B47E780FC633391F756E972E87512D61ADCB9564C3C27B9FFCA3FB63" },
        @{ id = "synth-pad-choir"; url = "https://github.com/freepats/synth-pad-choir/releases/download/2020-05-16/SynthPadChoir-SF2-20200516.7z"; sha = "4A6024721615D15BEDFF030A7E8259D380FDCEF51F2A223961C69DFBBBDB39F1" },
        @{ id = "new-age"; url = "https://github.com/freepats/new-age/releases/download/2019-07-30/NewAge-SF2-20190730.7z"; sha = "016C4B1C3053CDF1067DBE4A0C3A4A8CEB1AE5DE31433EDDE27785F35C3387F4" },
        @{ id = "synth-pad-bowed"; url = "https://github.com/freepats/synth-pad-bowed/releases/download/2019-07-19/SynthPadBowed-SF2-20190719.7z"; sha = "70A1DB4B7BD33CAF1F37187E29FF367D8C78D7043A6E36CF1B5E99F72412BB56" },
        @{ id = "synth-crystal"; url = "https://github.com/freepats/synth-crystal/releases/download/2019-08-12/SynthCrystal-SF2-20190812.7z"; sha = "98BAE7A0043801B1AE43A5F26D35FA425E0CB7CD1581B9B7E69C39302A2501A0" },
        @{ id = "synth-soundtrack"; url = "https://github.com/freepats/synth-soundtrack/releases/download/20200521/SynthSoundtrack-SF2-20200521.7z"; sha = "3465A2BA04EB8F1AF9904DC2355079AEB93FEF515DEAFB81970851B37FEFBD9D" },
        @{ id = "synth-scifi"; url = "https://github.com/freepats/synth-scifi/releases/download/2020-05-17/SynthSciFi-SF2-20200517.7z"; sha = "BC4A7508F8E4E6CD463250FB58BF1A362A0E7E57EADDD042B246D6A79FCE8FE1" },
        @{ id = "synth-goblins"; url = "https://github.com/freepats/synth-goblins/releases/download/2020-06-12/SynthGoblins-SF2-20200612.7z"; sha = "01B0BE2F96FA2ACFFE96A4AF51A38E36834C7505835D31A04DC48129F366A1D0" },
        @{ id = "fm-piano1"; url = "https://github.com/freepats/fm-piano1/releases/download/2019-09-16/FM-Piano1-SF2-20190916.7z"; sha = "543774E268E00EAF13968C53D9A42EADA7F13564E559D51534ED552507C971AD" },
        @{ id = "fm-piano2"; url = "https://github.com/freepats/fm-piano2/releases/download/2016-11-12/FM-Piano2-SF2-20161112.7z"; sha = "2BEC869D1B0E44A171ECD2016B4999B935F618ECA5B5F74344E072E49F80A4E4" }
    )

    foreach ($bank in $banks) {
        $bankDirectory = Join-Path $synthDirectory $bank.id
        $target = Join-Path $bankDirectory ($bank.id + ".sf2")

        if (-not $Force -and (Test-Path -LiteralPath $target)) {
            Write-Output "OK (cached): $target"
            continue
        }

        $tempRoot = Join-Path ([System.IO.Path]::GetTempPath()) ("prw-synth-" + $bank.id + "-" + [guid]::NewGuid().ToString("N"))
        $archive = "$tempRoot.7z"

        New-Item -ItemType Directory -Force -Path $tempRoot | Out-Null

        try {
            Download-Mirrored $bank.url $archive

            $actual = Get-Sha256 $archive

            if ($actual -ne $bank.sha) {
                throw "SHA-256 mismatch for $($bank.id)`nExpected $($bank.sha)`nActual   $actual"
            }

            Expand-SevenZip $archive $tempRoot

            $sf2 = Get-ChildItem -LiteralPath $tempRoot -Recurse -Filter *.sf2 | Select-Object -First 1

            if ($null -eq $sf2) {
                throw "Archive for $($bank.id) did not contain an .sf2 file."
            }

            if (Test-Path -LiteralPath $bankDirectory) {
                Remove-Item -LiteralPath $bankDirectory -Recurse -Force
            }

            New-Item -ItemType Directory -Force -Path $bankDirectory | Out-Null
            Copy-Item -LiteralPath $sf2.FullName -Destination $target -Force

            Get-ChildItem -LiteralPath $sf2.Directory -Filter *.txt |
                ForEach-Object { Copy-Item -LiteralPath $_.FullName -Destination $bankDirectory -Force }

            Write-Output "Synth installed: $target"
        } finally {
            if (Test-Path -LiteralPath $archive) { Remove-Item -LiteralPath $archive -Force }
            if (Test-Path -LiteralPath $tempRoot) { Remove-Item -LiteralPath $tempRoot -Recurse -Force }
        }
    }
}

# --- MIT GM banks (optional, about 350 MB) ------------------------------------

if ($IncludeGmBanks) {
    $gmDirectory = Join-Path $Destination "gm"
    New-Item -ItemType Directory -Force -Path $gmDirectory | Out-Null

    $banks = @(
        @{
            id = "FluidR3_GM"
            url = "https://github.com/pianobooster/fluid-soundfont/releases/download/v3.1/FluidR3_GM.sf2"
            sha = "74594E8F4250680ADF590507A306655A299935343583256F3B722C48A1BC1CB0"
            size = 148398306
            licenseUrl = "https://raw.githubusercontent.com/pianobooster/fluid-soundfont/main/COPYING"
        },
        @{
            id = "MuseScore_General"
            url = "https://ftp.osuosl.org/pub/musescore/soundfont/MuseScore_General/MuseScore_General.sf2"
            sha = "EE51D2C4B1525E70F19A45909C4FD7A2E26D91D115FA89DBF5A6BC413D8B9BF3"
            size = 215614036
            licenseUrl = "https://download.musescore.com/pub/musescore/soundfont/MuseScore_General/MuseScore_General_License.md"
        }
    )

    foreach ($bank in $banks) {
        $target = Join-Path $gmDirectory ($bank.id + ".sf2")
        $license = Join-Path $gmDirectory ($bank.id + "-LICENSE.txt")

        if (-not $Force -and (Test-Path -LiteralPath $target)) {
            Write-Output "OK (cached): $target"
        } else {
            $temp = "$target.download"

            try {
                if ($bank.id -eq "FluidR3_GM") {
                    Download-Mirrored $bank.url $temp
                } else {
                    Download-Direct $bank.url $temp
                }

                $actual = Get-Sha256 $temp

                if ($actual -ne $bank.sha) {
                    throw "SHA-256 mismatch for $($bank.id)`nExpected $($bank.sha)`nActual   $actual"
                }

                Move-Item -LiteralPath $temp -Destination $target -Force
                Write-Output "GM bank installed: $target"
            } finally {
                if (Test-Path -LiteralPath $temp) { Remove-Item -LiteralPath $temp -Force }
            }
        }

        if (-not (Test-Path -LiteralPath $license)) {
            try {
                Download-Direct $bank.licenseUrl $license
            } catch {
                Write-Warning "Could not download the $($bank.id) license: $($_.Exception.Message)"
            }
        }
    }
}

# --- Optional Karoryfer Cowsynth SFZ pack (CC0) ------------------------------

if ($IncludeExtra) {
    $extraDirectory = Join-Path $Destination "cowsynth"
    $extraProgram = Join-Path $extraDirectory "cowsynth_baggy.sfz"

    if (-not $Force -and (Test-Path -LiteralPath $extraProgram)) {
        Write-Output "OK (cached): $extraProgram"
    } else {
        $tmp = Join-Path ([System.IO.Path]::GetTempPath()) ("prw-cowsynth-" + [guid]::NewGuid().ToString("N"))
        $zip = "$tmp.zip"
        try {
            Download-Mirrored "https://github.com/sfzinstruments/karoryfer.cowsynth/archive/5a5b5afc2dabbe54cf9d75ab64711ce01862b42c.zip" $zip
            $actual = Get-Sha256 $zip
            $expected = "7406AE9C39CBC0A6D072D6FC8676F910096FAEC84E1325EDA777C936D7E198CB"
            if ($actual -ne $expected) { throw "Cowsynth hash mismatch: $actual" }
            Expand-Archive -LiteralPath $zip -DestinationPath $tmp -Force
            $top = Get-ChildItem -LiteralPath $tmp -Directory | Select-Object -First 1
            if ($null -eq $top) { throw "Cowsynth archive has no top-level directory." }
            if (Test-Path -LiteralPath $extraDirectory) { Remove-Item -LiteralPath $extraDirectory -Recurse -Force }
            New-Item -ItemType Directory -Force -Path $extraDirectory | Out-Null
            Get-ChildItem -LiteralPath $top.FullName -Force | ForEach-Object {
                Copy-Item -LiteralPath $_.FullName -Destination $extraDirectory -Recurse -Force
            }
            Write-Output "Cowsynth installed: $extraDirectory"
        } finally {
            if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip -Force }
            if (Test-Path -LiteralPath $tmp) { Remove-Item -LiteralPath $tmp -Recurse -Force }
        }
    }
}

Write-Output ""
Write-Output "Sound resources ready in: $Destination"
Write-Output "Re-run scripts/package-release.ps1 to include them in the portable build."
