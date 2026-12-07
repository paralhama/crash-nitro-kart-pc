# Translates the game from your own ISO and builds the one-file runner.
#
#   powershell -ExecutionPolicy Bypass -File .\tools\build.ps1 -Iso "C:\path\Crash Nitro Kart.iso"
#
# The engine source is engine/. Everything the build generates (generated/,
# games/, build/, third_party/) is ignored by git: nothing taken from the disc
# is ever committed. A normal build leaves the 1.0-1.4 film patch out, so the
# intro and the cutscenes play when they are on. See BUILD.md.

param(
    [Parameter(Mandatory = $true)][string]$Iso,
    [string]$Engine,
    [switch]$SkipSetup,
    [switch]$NoExplore,
    # The translation-time "did not play" patch used by the 1.0-1.4 packages.
    # It must stay off: it silences every .sfd, even with cutscenes = on. The
    # runtime already hides the files when cutscenes are off.
    [switch]$FilmPatch,
    [switch]$KeepAvx2,
    [int]$Jobs = 0
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
if (-not $Engine) { $Engine = Join-Path $root "engine" }
$Engine = [IO.Path]::GetFullPath($Engine)
if (-not (Test-Path -LiteralPath (Join-Path $Engine "CMakeLists.txt"))) {
    throw "engine not found at $Engine (expected CMakeLists.txt there)"
}
if (-not (Test-Path -LiteralPath $Iso)) { throw "ISO not found: $Iso" }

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

$bash = @(
    (Join-Path $env:ProgramFiles "Git\bin\bash.exe"),
    (Join-Path ${env:ProgramFiles(x86)} "Git\bin\bash.exe")
) | Where-Object { $_ -and (Test-Path -LiteralPath $_) } | Select-Object -First 1
if (-not $bash) {
    $cmd = Get-Command bash.exe -ErrorAction SilentlyContinue
    if ($cmd) { $bash = $cmd.Source }
}
if (-not $bash) { throw "bash not found: install Git for Windows and try again" }

# A released build runs on any x64 PC: AVX2 is off unless asked for.
$env:PS2_AVX2 = if ($KeepAvx2) { "1" } else { "0" }
if ($Jobs -gt 0) { $env:PS2_JOBS = "$Jobs" }

$engineBash = Quote-Bash (ConvertTo-BashPath $Engine)
$isoBash = Quote-Bash (ConvertTo-BashPath $Iso)

if (-not $SkipSetup) {
    Write-Host "== dependencies (llvm-mingw, SDL2, wgpu, DXC, ...)"
    & $bash -lc "cd $engineBash && bash scripts/setup.sh --native-only"
    if ($LASTEXITCODE -ne 0) { throw "scripts/setup.sh failed" }
}

$portArgs = @("--native-only")
if ($NoExplore) { $portArgs += "--no-explore" }
if ($FilmPatch) {
    $pnach = Join-Path $PSScriptRoot "cnk-skip-movies.pnach"
    if (-not (Test-Path -LiteralPath $pnach)) { throw "patch not found: $pnach" }
    Write-Warning "applying the 1.0-1.4 film patch: no .sfd plays, even with cutscenes = on"
    $portArgs += @("--pnach", (Quote-Bash (ConvertTo-BashPath $pnach)))
}

Write-Host "== translating and building (PS2_AVX2=$($env:PS2_AVX2))"
& $bash -lc "cd $engineBash && bash scripts/port.sh cnk $isoBash $($portArgs -join ' ')"
if ($LASTEXITCODE -ne 0) { throw "scripts/port.sh failed" }

Write-Host "== one-file runner"
& $bash -lc "cd $engineBash && bash scripts/pack_runner.sh cnk"
if ($LASTEXITCODE -ne 0) { throw "scripts/pack_runner.sh failed" }

Write-Host ""
Write-Host "runner: $(Join-Path $Engine 'build\pack-cnk\ps2run.exe')"
Write-Host "next:   powershell -ExecutionPolicy Bypass -File .\tools\publish.ps1"
