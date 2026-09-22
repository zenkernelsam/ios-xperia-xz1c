# R002-F01 gates: build the release binary with the project-local gnullvm /
# LLVM-MinGW toolchain, then prove two things about it:
#   1. it does not import libunwind.dll (the static archive must win), and
#   2. it starts on a cleaned PATH that has none of .tools in it — the binary
#      must carry everything it needs, not lean on the build environment.
# Usage: bash core/scripts/verify-runtime.sh   (logs to core/artifacts/R002/)
# shellcheck shell=bash
set -u

_shadow_scripts="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
_core="$(cd "$_shadow_scripts/.." && pwd)"
_root="$(cd "$_core/.." && pwd)"
. "$_shadow_scripts/windows-env.sh"

_log="$_core/artifacts/R002"
mkdir -p "$_log"
cd "$_core"
_fail=0

echo "== toolchain =="
rustc --version
cargo --version
"$CC_x86_64_pc_windows_gnullvm" --version | head -1
echo "CARGO_ENCODED_RUSTFLAGS: $(printf '%s' "$CARGO_ENCODED_RUSTFLAGS" | cat -v)"

echo "== cargo build --release =="
cargo build --release 2>&1 | tee "$_log/build-release.log" | tail -5
_build=${PIPESTATUS[0]}
echo "BUILD_EXIT=$_build"
[ "$_build" -eq 0 ] || exit "$_build"

_exe="$_root/core/target/x86_64-pc-windows-gnullvm/release/shadowcore.exe"
[ -f "$_exe" ] || { echo "MISSING: $_exe"; exit 2; }

echo "== gate 1: no libunwind.dll import =="
"$_shadow_tools/llvm-mingw-20260908-ucrt-x86_64/bin/llvm-readobj.exe" \
    --coff-imports "$_exe" | tee "$_log/coff-imports.log" | \
    grep -iE 'Name:.*\.dll' || true
if grep -qi 'libunwind\.dll' "$_log/coff-imports.log"; then
    echo "GATE1_FAIL: libunwind.dll imported"
    _fail=1
else
    echo "GATE1_OK: no libunwind.dll import"
fi

echo "== gate 2: independent launch on a cleaned PATH =="
# A PATH with only the Windows system dirs: none of .tools can be found, so a
# binary that still needs libunwind.dll (or any bundled DLL) fails to start.
_clean_path="/c/Windows/System32:/c/Windows:/c/Windows/System32/Wbem"
for _arg in "-version" "-tun-loopback"; do
    echo "-- shadowcore.exe $_arg (cleaned PATH)"
    PATH="$_clean_path" "$_exe" "$_arg" 2>&1 | tee -a "$_log/clean-launch.log" | tail -4
    _rc=${PIPESTATUS[0]}
    echo "LAUNCH_${_arg#-}_EXIT=$_rc"
    [ "$_rc" -eq 0 ] || _fail=1
done

echo "RUNTIME_GATES: $([ $_fail -eq 0 ] && echo PASS || echo FAIL)"
exit $_fail
