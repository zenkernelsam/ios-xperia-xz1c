# Git Bash counterpart to windows-env.ps1: same project-local toolchain, same
# variables. Source it - `. core/scripts/windows-env.sh` - before cargo, go, or
# the bash gates. Nothing touches the system PATH or registry.
# shellcheck shell=bash

_shadow_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
_shadow_tools="$_shadow_root/.tools"

# Native tools (cargo.exe, go.exe, clang.exe) cannot read MSYS paths: a value
# that survives the environment untranslated — anything not shaped like a bare
# path, e.g. "-L\x1f/c/..." — reaches the native process verbatim and silently
# fails to match. cygpath -m converts every native-facing value up front so the
# toolchain never depends on MSYS's selective path translation.
_shadow_win() { cygpath -m "$1"; }

if [ -f "$_shadow_tools/cargo/bin/cargo.exe" ]; then
    export RUSTUP_HOME="$(_shadow_win "$_shadow_tools/rustup")"
    export CARGO_HOME="$(_shadow_win "$_shadow_tools/cargo")"
    export PATH="$_shadow_tools/cargo/bin:$PATH"
    # Host must be gnullvm too: Cargo builds build scripts/proc macros for the
    # host triple, and a GNU host would still demand -lgcc_eh/-lgcc which the
    # LLVM-MinGW compiler-rt/libunwind runtime does not provide.
    export RUSTUP_TOOLCHAIN='1.98.1-x86_64-pc-windows-gnullvm'
    export CARGO_BUILD_TARGET='x86_64-pc-windows-gnullvm'
    export CARGO_TARGET_DIR="$(_shadow_win "$_shadow_root/core/target")"
fi

_shadow_llvm="$_shadow_tools/llvm-mingw-20260908-ucrt-x86_64/bin"
if [ -d "$_shadow_llvm" ]; then
    _shadow_llvm_win="$(_shadow_win "$_shadow_llvm")"
    export PATH="$_shadow_llvm:$PATH"
    export CC_x86_64_pc_windows_gnullvm="$_shadow_llvm_win/x86_64-w64-mingw32-clang.exe"
    export AR_x86_64_pc_windows_gnullvm="$_shadow_llvm_win/llvm-ar.exe"
    export CARGO_TARGET_X86_64_PC_WINDOWS_GNULLVM_LINKER="$CC_x86_64_pc_windows_gnullvm"
    # rustc's gnullvm spec passes -lunwind, and ld.lld prefers the
    # libunwind.dll.a import library in both the bundled self-contained dir and
    # LLVM-MinGW. That leaves the binary needing libunwind.dll at runtime. A -L
    # path with only the real static archive is searched first, so unwinding is
    # linked in instead. \x1f is the encoded-rustflags separator; the path must
    # be a native path or the flag arrives untranslated and never matches.
    if [ -f "$_shadow_tools/lib-static/libunwind.a" ]; then
        export CARGO_ENCODED_RUSTFLAGS="-C"$'\x1f'"target-feature=+crt-static"$'\x1f'"-L"$'\x1f'"$(_shadow_win "$_shadow_tools/lib-static")"
        # MSYS rewrites env vars that look like paths when a native process is
        # spawned; a composite value like "-L\x1fC:/..." is mangled into
        # "C:C:/Program Files/Git/...", a directory that does not exist, and
        # the -L silently does nothing. Exempt this variable so the flag
        # reaches cargo byte-for-byte.
        export MSYS2_ENV_CONV_EXCL="${MSYS2_ENV_CONV_EXCL:+$MSYS2_ENV_CONV_EXCL;}CARGO_ENCODED_RUSTFLAGS"
    fi
fi

if [ -f "$_shadow_tools/go/bin/go.exe" ]; then
    export PATH="$_shadow_tools/go/bin:$PATH"
    export GOPATH="$(_shadow_win "$_shadow_tools/gopath")"
    export GOCACHE="$(_shadow_win "$_shadow_tools/go-cache")"
    export GOENV="$(_shadow_win "$_shadow_tools/goenv")"
    export TEST_TELEMETRY_DIR="$(_shadow_win "$_shadow_tools/go-telemetry")"
fi

# Independent interop peers (xray, sing-box): test counterparts only, nothing
# under core/ links or imports them.
for _peer_dir in "$_shadow_tools"/peers/*/; do
    if [ -d "$_peer_dir" ]; then
        export PATH="$_peer_dir:$PATH"
    fi
done

if [ -d "$_shadow_tools/tmp" ]; then
    export TMP="$(_shadow_win "$_shadow_tools/tmp")"
    export TEMP="$(_shadow_win "$_shadow_tools/tmp")"
fi
