# Repeatable in-project toolchain bootstrap for ShadowCore-Windows.
# Installs nothing outside .tools\; run once after cloning (or after the tools
# are wiped) and then dot-source windows-env.ps1 for builds.
#
#   powershell -ExecutionPolicy Bypass -File core\scripts\bootstrap-windows.ps1
#
# What it does and why:
#   * rustup toolchain 1.98.1-x86_64-pc-windows-gnullvm — Cargo builds build
#     scripts and proc macros for the HOST triple. A -gnu host would demand
#     -lgcc_eh/-lgcc which the LLVM-MinGW compiler-rt/libunwind runtime does
#     not ship, so host and target must both be gnullvm.
#   * .tools\lib-static\libunwind.a — rustc's gnullvm spec passes -lunwind and
#     ld.lld prefers the libunwind.dll.a import library, leaving the binary
#     needing libunwind.dll at runtime. A -L dir holding only the real static
#     archive is searched first, so the exe keeps only OS DLL imports.

$ErrorActionPreference = 'Stop'
$scriptRoot = $PSScriptRoot
. (Join-Path $scriptRoot 'windows-env.ps1')

$toolchain = '1.98.1-x86_64-pc-windows-gnullvm'
rustup toolchain install $toolchain --component clippy,rustfmt
if ($LASTEXITCODE -ne 0) { throw "rustup toolchain install $toolchain failed" }

$shadowTools = Join-Path (Split-Path -Parent (Split-Path -Parent $scriptRoot)) '.tools'
$llvmLib = Join-Path $shadowTools 'llvm-mingw-20260908-ucrt-x86_64\x86_64-w64-mingw32\lib'
$staticDir = Join-Path $shadowTools 'lib-static'
New-Item -ItemType Directory -Force -Path $staticDir | Out-Null
$src = Join-Path $llvmLib 'libunwind.a'
$dst = Join-Path $staticDir 'libunwind.a'
if (-not (Test-Path -LiteralPath $src)) { throw "LLVM-MinGW libunwind.a missing at $src" }
if (-not (Test-Path -LiteralPath $dst) -or
    (Get-FileHash $src).Hash -ne (Get-FileHash $dst).Hash) {
    Copy-Item -LiteralPath $src -Destination $dst
    Write-Host "staged static libunwind -> $dst"
}

rustc -Vv
cargo -V
Write-Host 'bootstrap complete'
