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
    # Host must be gnullvm too: Cargo builds build scripts/proc macros for the
    # host triple, and a GNU host would still demand -lgcc_eh/-lgcc which the
    # LLVM-MinGW compiler-rt/libunwind runtime does not provide.
    $env:RUSTUP_TOOLCHAIN = '1.98.1-x86_64-pc-windows-gnullvm'
    $env:CARGO_BUILD_TARGET = 'x86_64-pc-windows-gnullvm'
}
$shadowLlvm = Join-Path $shadowTools 'llvm-mingw-20260908-ucrt-x86_64/bin'
if (Test-Path -LiteralPath $shadowLlvm) {
    $env:PATH = $shadowLlvm + ';' + $env:PATH
    $env:CC_x86_64_pc_windows_gnullvm = Join-Path $shadowLlvm 'x86_64-w64-mingw32-clang.exe'
    $env:AR_x86_64_pc_windows_gnullvm = Join-Path $shadowLlvm 'llvm-ar.exe'
    $env:CARGO_TARGET_X86_64_PC_WINDOWS_GNULLVM_LINKER = $env:CC_x86_64_pc_windows_gnullvm
    # rustc's gnullvm spec passes -lunwind, and ld.lld prefers the libunwind.dll.a
    # import library in both the bundled self-contained dir and LLVM-MinGW. That
    # leaves the binary needing libunwind.dll at runtime. A -L path with only the
    # real static archive is searched first, so unwinding is linked in instead.
    # Encoded rustflags keep the space in the project path intact.
    $shadowStatic = Join-Path $shadowTools 'lib-static'
    if (Test-Path -LiteralPath (Join-Path $shadowStatic 'libunwind.a')) {
        # +crt-static links libunwind.a (and the CRT) in, so the exe needs no
        # runtime DLL beside it - the single-file deployment shape.
        $env:CARGO_ENCODED_RUSTFLAGS = "-C" + [char]0x1f + "target-feature=+crt-static" +
            [char]0x1f + "-L" + [char]0x1f + $shadowStatic
    }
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
# Independent interop peers (xray, sing-box): test counterparts only, nothing
# under core/ links or imports them.
Get-ChildItem -LiteralPath (Join-Path $shadowTools 'peers') -Directory -ErrorAction SilentlyContinue |
    ForEach-Object { $env:PATH = $_.FullName + ';' + $env:PATH }
