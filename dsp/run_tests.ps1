$ErrorActionPreference = 'Stop'
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$BuildDir = Join-Path $ScriptDir 'build'
New-Item -ItemType Directory -Force -Path $BuildDir | Out-Null

$SrcFiles = @(
    (Join-Path $ScriptDir 'src\metronome_engine.cpp'),
    (Join-Path $ScriptDir 'src\yin_pitch_detector.cpp'),
    (Join-Path $ScriptDir 'src\auto_bpm_detector.cpp'),
    (Join-Path $ScriptDir 'src\dsp_bridge.cpp'),
    (Join-Path $ScriptDir 'tests\dsp_tests.cpp')
)
$IncludeDir = Join-Path $ScriptDir 'include'
$OutExe = Join-Path $BuildDir 'dsp_tests.exe'

$clang = Get-Command clang++ -ErrorAction SilentlyContinue
$gpp = Get-Command g++ -ErrorAction SilentlyContinue
$cl = Get-Command cl -ErrorAction SilentlyContinue

if ($clang) {
    Write-Host "Compiling with clang++..."
    & $clang.Source -std=c++17 -O2 -Wall -Wextra -I $IncludeDir @SrcFiles -o $OutExe
} elseif ($gpp) {
    Write-Host "Compiling with g++..."
    & $gpp.Source -std=c++17 -O2 -Wall -Wextra -I $IncludeDir @SrcFiles -o $OutExe
} elseif ($cl) {
    Write-Host "Compiling with MSVC cl.exe..."
    & $cl.Source /std:c++17 /O2 /EHsc /W4 /I $IncludeDir @SrcFiles "/Fe:$OutExe"
} else {
    Write-Host "No C++ compiler found in PATH (clang++, g++, or cl)." -ForegroundColor Yellow
    Write-Host "Install LLVM/Clang on Windows with:  winget install LLVM.LLVM" -ForegroundColor Cyan
    Write-Host "Then reopen PowerShell and run:       .\dsp\run_tests.ps1" -ForegroundColor Cyan
    exit 2
}

if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

Write-Host "Running DSP unit tests..."
& $OutExe
exit $LASTEXITCODE
