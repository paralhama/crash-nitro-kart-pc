# Assembles the player package: the runner built from engine/ plus the files
# that ship beside it (README.txt, play.bat, controller.bmp, PUT_ISO_HERE/).
#
#   powershell -ExecutionPolicy Bypass -File .\tools\publish.ps1
#   powershell -ExecutionPolicy Bypass -File .\tools\publish.ps1 -Zip
#
# Nothing taken from the disc is ever copied into the package.

param(
    [string]$Engine,
    [string]$Out,
    [switch]$NoBuild,
    [switch]$KeepAvx2,
    [switch]$Zip,
    [string]$BootState
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
if (-not $Engine) { $Engine = Join-Path $root "engine" }
$Engine = [IO.Path]::GetFullPath($Engine)
if (-not $Out) { $Out = Join-Path $root "dist\Crash Nitro Kart" }
$Out = [IO.Path]::GetFullPath($Out)

function ConvertTo-BashPath([string]$path) {
    $full = [IO.Path]::GetFullPath($path)
    if ($full -match '^([A-Za-z]):\\(.*)$') {
        return "/" + $matches[1].ToLower() + "/" + ($matches[2] -replace '\\', '/')
    }
    return ($full -replace '\\', '/')
}

function Quote-Bash([string]$text) {
    return "'" + ($text -replace "'", "'\''") + "'"
}

if (-not $NoBuild) {
    $bash = @(
        (Join-Path $env:ProgramFiles "Git\bin\bash.exe"),
        (Join-Path ${env:ProgramFiles(x86)} "Git\bin\bash.exe")
    ) | Where-Object { $_ -and (Test-Path -LiteralPath $_) } | Select-Object -First 1
    if (-not $bash) {
        $cmd = Get-Command bash.exe -ErrorAction SilentlyContinue
        if ($cmd) { $bash = $cmd.Source }
    }
    if (-not $bash) { throw "bash not found: install Git for Windows and try again" }

    $env:PS2_AVX2 = if ($KeepAvx2) { "1" } else { "0" }
    Write-Host "== one-file runner (PS2_AVX2=$($env:PS2_AVX2))"
    & $bash -lc "cd $(Quote-Bash (ConvertTo-BashPath $Engine)) && bash scripts/pack_runner.sh cnk"
    if ($LASTEXITCODE -ne 0) { throw "scripts/pack_runner.sh failed" }
}

$packDir = Join-Path $Engine "build\pack-cnk"
$runner = Get-ChildItem $packDir -Filter "ps2run.exe" -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $runner) { throw "build\pack-cnk\ps2run.exe not found: run .\tools\build.ps1 first" }

if (Test-Path -LiteralPath $Out) { Remove-Item -LiteralPath $Out -Recurse -Force }
New-Item -ItemType Directory -Force $Out | Out-Null

Copy-Item -LiteralPath $runner.FullName (Join-Path $Out "CrashNitroKart.exe") -Force
Get-ChildItem $packDir -Filter *.dll -ErrorAction SilentlyContinue |
    Copy-Item -Destination $Out -Force

# Files that ship beside the executable, kept at the repository root.
foreach ($name in @("README.txt", "play.bat", "controller.bmp")) {
    $source = Join-Path $root $name
    if (Test-Path -LiteralPath $source) {
        Copy-Item -LiteralPath $source (Join-Path $Out $name) -Force
    } else {
        Write-Warning "$name is missing at the repository root"
    }
}

$isoReadme = Join-Path $root "PUT_ISO_HERE\README.txt"
if (Test-Path -LiteralPath $isoReadme) {
    New-Item -ItemType Directory -Force (Join-Path $Out "PUT_ISO_HERE") | Out-Null
    Copy-Item -LiteralPath $isoReadme (Join-Path $Out "PUT_ISO_HERE\README.txt") -Force
}

# Optional: the built-in menu state (host/boot_state.cpp). Without it the port
# boots normally instead of opening at the menu on a first start.
if ($BootState) {
    if (-not (Test-Path -LiteralPath $BootState)) { throw "boot state not found: $BootState" }
    $sizeFile = [IO.Path]::ChangeExtension($BootState, ".size")
    if (-not (Test-Path -LiteralPath $sizeFile)) { throw "plain size not found: $sizeFile" }
    $plain = (Get-Content -LiteralPath $sizeFile -Raw).Trim()
    $exe = Join-Path $Out "CrashNitroKart.exe"
    & python (Join-Path $PSScriptRoot "embed_boot_state.py") --exe $exe --blob $BootState --plain-size $plain
    if ($LASTEXITCODE -ne 0) { throw "embed_boot_state.py failed" }
    & python (Join-Path $PSScriptRoot "embed_boot_state.py") --exe $exe --check
    if ($LASTEXITCODE -ne 0) { throw "the built-in menu state did not verify" }
}

# Safety net: the package must never carry guest data.
$banned = Get-ChildItem $Out -Recurse -File |
          Where-Object { $_.Name -match '^(SLUS_|SYSTEM\.CNF)' -or $_.Extension -in '.iso', '.elf', '.img', '.bin' }
if ($banned) {
    $names = ($banned | ForEach-Object { $_.FullName }) -join "`n"
    throw "refusing to ship guest data in the package:`n$names"
}

$mb = [math]::Round(((Get-ChildItem $Out -Recurse -File | Measure-Object Length -Sum).Sum) / 1MB, 1)
Write-Host ""
Write-Host ("package ready: {0} ({1} MB)" -f $Out, $mb)
Get-ChildItem $Out | ForEach-Object { "  " + $_.Name }

if ($Zip) {
    # $zip would be the same variable as the -Zip switch (PowerShell ignores case).
    $zipPath = Join-Path (Split-Path -Parent $Out) "CrashNitroKart-PC.zip"
    if (Test-Path -LiteralPath $zipPath) { Remove-Item -LiteralPath $zipPath -Force }
    Compress-Archive -Path $Out -DestinationPath $zipPath -CompressionLevel Optimal
    Write-Host ("zip: {0} ({1} MB)" -f $zipPath, [math]::Round((Get-Item $zipPath).Length / 1MB, 1))
}
