#!/bin/sh
# Cross-compile the core for every installed portability target.
# Verified green 2025-09-28 (debug profile, real exit codes):
#   x86_64-unknown-linux-gnu      -> ELF x86-64 dynamic   (zig cc)
#   aarch64-unknown-linux-musl    -> ELF aarch64 static   (zig cc, self-contained=off)
#   aarch64-linux-android         -> ELF aarch64 android24(NDK r28c clang via androcc)
#   aarch64-unknown-linux-ohos    -> ELF aarch64 OHOS     (DevEco clang via ohoscc)
#   aarch64-apple-darwin          -> Mach-O arm64         (zig cc, libSystem.tbd stubs)
#
# Toolchain layout (all under <root>/.tools):
#   .tools/cargo/bin, .tools/rustup           Rust toolchain
#   .tools/zig/zig.exe                        zig (cc + ar for gnu/musl/darwin)
#   .tools/zigcc.exe                          rsp-aware `zig cc` wrapper
#   .tools/androcc.exe -> %ANDROID_NDK% clang (default C:\Android\ndk\28.2.13676358)
#   .tools/ohoscc.exe  -> %OHOS_SDK% clang    (default DevEco openharmony native)
#   LLVM-MinGW on PATH                        host build-script linker
#
# Run from <root>/core through a path WITHOUT spaces (rustc's @linker-arguments
# file is expanded by zigcc.exe, but a subst drive such as W:\ is still the
# safest route).

set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
export RUSTUP_HOME="$ROOT/.tools/rustup" CARGO_HOME="$ROOT/.tools/cargo"
export PATH="$ROOT/.tools/cargo/bin:$ROOT/.tools:$ROOT/.tools/zig:$PATH"
# LLVM-MinGW is needed for host build-script links:
if [ -d "$ROOT/.tools" ]; then
	for d in "$ROOT"/.tools/llvm-mingw-*/bin; do
		[ -d "$d" ] && PATH="$d:$PATH"
	done
fi
# NDK / DevEco clang for their wrapper linkers:
[ -n "$ANDROID_NDK" ] && PATH="$ANDROID_NDK/toolchains/llvm/prebuilt/windows-x86_64/bin:$PATH"
[ -n "$OHOS_SDK" ] && PATH="$OHOS_SDK/llvm/bin:$PATH"

cd "$ROOT/core"

target=${1:-all}
case "$target" in
all) set -- x86_64-unknown-linux-gnu aarch64-unknown-linux-musl aarch64-linux-android aarch64-unknown-linux-ohos aarch64-apple-darwin ;;
*) set -- "$target" ;;
esac

for t in "$@"; do
	echo "=== $t"
	case "$t" in
	x86_64-unknown-linux-gnu)
		CARGO_TARGET_X86_64_UNKNOWN_LINUX_GNU_LINKER=zigcc ZIGCC_TARGET=x86_64-linux-gnu \
		CC_x86_64_unknown_linux_gnu=zigcc AR_x86_64_unknown_linux_gnu="zig ar" \
		cargo build --target "$t" ;;
	aarch64-unknown-linux-musl)
		RUSTFLAGS="-C link-self-contained=no" \
		CARGO_TARGET_AARCH64_UNKNOWN_LINUX_MUSL_LINKER=zigcc ZIGCC_TARGET=aarch64-linux-musl \
		CC_aarch64_unknown_linux_musl=zigcc AR_aarch64_unknown_linux_musl="zig ar" \
		cargo build --target "$t" ;;
	aarch64-linux-android)
		CARGO_TARGET_AARCH64_LINUX_ANDROID_LINKER=androcc \
		CC_aarch64_linux_android=androcc AR_aarch64_linux_android="llvm-ar" \
		cargo build --target "$t" ;;
	aarch64-unknown-linux-ohos)
		CARGO_TARGET_AARCH64_UNKNOWN_LINUX_OHOS_LINKER=ohoscc \
		CC_aarch64_unknown_linux_ohos=ohoscc AR_aarch64_unknown_linux_ohos="llvm-ar" \
		cargo build --target "$t" ;;
	aarch64-apple-darwin)
		CARGO_TARGET_AARCH64_APPLE_DARWIN_LINKER=zigcc ZIGCC_TARGET=aarch64-macos-none \
		CC_aarch64_apple_darwin=zigcc AR_aarch64_apple_darwin="zig ar" \
		cargo build --target "$t" ;;
	*) echo "no recipe for $t" >&2; exit 2 ;;
	esac
done
