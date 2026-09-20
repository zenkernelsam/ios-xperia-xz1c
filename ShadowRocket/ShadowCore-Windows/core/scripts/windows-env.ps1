# Dot-source this file before cargo/go commands. All portable tools and caches
# stay in this project; no machine/user PATH or registry settings are changed.
$shadowRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
if ((Split-Path -Leaf $shadowRoot) -ne 'ShadowCore-Windows') {
    throw 'This environment belongs only to ShadowCore-Windows.'
}
$shadowTools = Join-Path $shadowRoot '.tools'
$env:CARGO_TARGET_DIR = Join-Path $shadowRoot 'core/target'
New-Item -ItemType Directory -Force -Path (Join-Path $shadowTools 'tmp') | Out-Null
$env:TEMP = Join-Path $shadowTools 'tmp'
$env:TMP = $env:TEMP
if (Test-Path -LiteralPath (Join-Path $shadowTools 'cargo/bin/cargo.exe')) {
    $env:CARGO_HOME = Join-Path $shadowTools 'cargo'
    $env:RUSTUP_HOME = Join-Path $shadowTools 'rustup'
    $env:PATH = (Join-Path $shadowTools 'cargo/bin') + ';' + $env:PATH
    # Use LLVM's Windows CRT and unwind runtime, with native Winsock I/O.
    $env:CARGO_BUILD_TARGET = 'x86_64-pc-windows-gnullvm'
}
$shadowLlvm = Join-Path $shadowTools 'llvm-mingw-20260908-ucrt-x86_64/bin'
if (Test-Path -LiteralPath $shadowLlvm) {
    $env:PATH = $shadowLlvm + ';' + $env:PATH
    $env:CC_x86_64_pc_windows_gnullvm = Join-Path $shadowLlvm 'x86_64-w64-mingw32-clang.exe'
    $env:AR_x86_64_pc_windows_gnullvm = Join-Path $shadowLlvm 'llvm-ar.exe'
    $env:CARGO_TARGET_X86_64_PC_WINDOWS_GNULLVM_LINKER = $env:CC_x86_64_pc_windows_gnullvm
}
if (Test-Path -LiteralPath (Join-Path $shadowTools 'go/bin/go.exe')) {
    $env:PATH = (Join-Path $shadowTools 'go/bin') + ';' + $env:PATH
    $env:GOPATH = Join-Path $shadowTools 'gopath'
    $env:GOCACHE = Join-Path $shadowTools 'go-cache'
    $env:GOENV = Join-Path $shadowTools 'goenv'
    # Go exposes GOTELEMETRYDIR as read-only. This supported test override is
    # what its own test runner uses to keep telemetry files in a work directory.
    $env:TEST_TELEMETRY_DIR = Join-Path $shadowTools 'go-telemetry'
}
