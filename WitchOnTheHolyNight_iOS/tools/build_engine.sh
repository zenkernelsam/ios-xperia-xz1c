#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · 编译引擎（macOS / iOS）
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：初版 —— 把引擎编译与「产物落到哪」固化成两条命令。
#
# 关键背景（决定了这个脚本为什么要做两件很不一样的事）
# --------------------------------------------------
#   · **macOS**：引擎产出 `libengine_api.dylib`（动态库），由 App 在运行时加载，
#     打包时需要拷进 .app/Frameworks 并 ad-hoc 重签名 —— 所以这里只负责编出来，
#     拷进包的动作在 tools/build_app.sh。
#   · **iOS**：引擎产出**静态库**，必须**合并**成两个 .a 交给 CocoaPods 链接
#     （见插件 podspec 的 vendored_libraries）：
#        libengine_project.a  引擎自身代码（且要 -force_load，保证静态初始化器都跑）
#        libengine_vendors.a  第三方（vcpkg）库
#     这个「合并 + 去重」的规则不是我拍的，而是照搬引擎自带的
#     `build/build_ios.sh`（它踩过重复符号的坑，排除表里有注释说明）。
#     直接调它的脚本会连带编译它自己的 Flutter 示例 App，所以这里只抽取引擎部分。
#
# 依赖工具（都不装到系统里，全部在工作区内）：
#   cmake（系统）+ ninja（工作区自建，见 _ref/ninja-src）
#   vcpkg（工作区 _ref/vcpkg，见 tools/setup_toolchain.sh）
#
# 用法
#   ./tools/build_engine.sh macos [debug|release]   # 默认 release
#   ./tools/build_engine.sh ios   [debug|release]
# 环境变量
#   JOBS=8            并行任务数
#   VCPKG_ROOT=...    覆盖 vcpkg 位置
# =============================================================================
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ENGINE_DIR="${ENGINE_DIR:-$ROOT/_ref/KrKr2-Next}"
LOG_DIR="$ROOT/work/logs"
JOBS="${JOBS:-$(sysctl -n hw.ncpu 2>/dev/null || echo 4)}"

PLATFORM="${1:-}"
BUILD_TYPE="${2:-release}"

log() { printf '\033[1m==> %s\033[0m\n' "$*"; }
die() { printf '\033[31m[ERROR] %s\033[0m\n' "$*" >&2; exit 1; }

case "$PLATFORM" in
  macos|ios) ;;
  *) die "用法：$0 <macos|ios> [debug|release]" ;;
esac
case "$BUILD_TYPE" in
  debug|release) ;;
  *) die "构建类型只能是 debug 或 release（收到：${BUILD_TYPE}）" ;;
esac

[ -d "$ENGINE_DIR" ] || die "找不到引擎目录：${ENGINE_DIR}（先跑 ./tools/fetch_engine.sh）"

# --- 工具链定位（优先工作区内自建，避免污染系统）-------------------------------
# 把 Homebrew 的位置补进 PATH：
#   · /opt/homebrew/bin：vcpkg 编某些包（实测 zlib）时需要 pkg-config，只会在 PATH 上找；
#   · libtool 的 gnubin：autotools port 需要 libtoolize，而 Apple 只提供 libtool，
#     不提供 libtoolize（实测 gperf 就卡在这里，报缺 autoconf/automake）；
#   · bison 的 bin：引擎的 TJS2 语法文件写了 %require "3.8.2"，而 /usr/bin/bison 是
#     Apple 自带的 2.3，会在 ninja 第一步直接失败（实测报 require bison 3.8.2）。
#     Homebrew 的 bison 是 keg-only，不会自动进 PATH，必须显式加。
for d in /opt/homebrew/opt/libtool/libexec/gnubin /opt/homebrew/opt/bison/bin /opt/homebrew/bin /usr/local/bin; do
  case ":$PATH:" in
    *":$d:"*) ;;
    *) [ -d "$d" ] && PATH="$d:$PATH" ;;
  esac
done
export PATH

if [ -x "$ROOT/_ref/ninja-src/ninja" ]; then
  export PATH="$ROOT/_ref/ninja-src:$PATH"
fi
command -v ninja >/dev/null 2>&1 || die "找不到 ninja。可执行：cd _ref && git clone https://github.com/ninja-build/ninja ninja-src && cd ninja-src && python3 configure.py --bootstrap"
command -v pkg-config >/dev/null 2>&1 || command -v pkgconf >/dev/null 2>&1 || \
  die "找不到 pkg-config/pkgconf（是 vcpkg 的硬依赖，缺了会在编到一半时失败）。修复：HOMEBREW_NO_AUTO_UPDATE=1 brew install pkg-config"
# autotools 三件套 + libtoolize：vcpkg 的 vcpkg_make_configure 会对 autotools port
# 跑 autoreconf，缺了就在搬到某个 port 时失败（实测 gperf）。
command -v autoconf >/dev/null 2>&1 || die "找不到 autoconf（autotools port 必需）。修复：HOMEBREW_NO_AUTO_UPDATE=1 brew install autoconf automake autoconf-archive libtool"
command -v automake >/dev/null 2>&1 || die "找不到 automake。修复：HOMEBREW_NO_AUTO_UPDATE=1 brew install autoconf automake autoconf-archive libtool"
command -v libtoolize >/dev/null 2>&1 || command -v glibtoolize >/dev/null 2>&1 || \
  die "找不到 libtoolize/glibtoolize。修复：HOMEBREW_NO_AUTO_UPDATE=1 brew install libtool（并将 /opt/homebrew/opt/libtool/libexec/gnubin 加入 PATH）"
# bison 版本：引擎的 .y 文件要求 ≥ 3.8.2，Apple 自带的是 2.3（会直接编译失败）。
if command -v bison >/dev/null 2>&1; then
  BISON_VER="$(bison --version 2>/dev/null | head -1 | awk '{print $NF}')"
  BISON_MAJOR_MINOR="$(printf '%s' "${BISON_VER}" | cut -d. -f1,2)"
  if [ "$(printf '%s\n%s\n' "${BISON_MAJOR_MINOR}" "3.8" | sort -V | tail -1)" = "3.8" ] \
     || [ "${BISON_MAJOR_MINOR}" = "3.8" ]; then
    log "bison 版本 OK：${BISON_VER}（$(command -v bison)）"
  else
    die "bison 版本过低：${BISON_VER}（需 ≥ 3.8.2，Apple 自带的是 2.3）。修复：HOMEBREW_NO_AUTO_UPDATE=1 brew install bison（Homebrew 的 bison 是 keg-only，靠本脚本加 PATH 生效）"
  fi
fi

if [ -z "${VCPKG_ROOT:-}" ]; then
  if [ -d "$ROOT/_ref/vcpkg" ]; then
    VCPKG_ROOT="$ROOT/_ref/vcpkg"
  else
    die "未设置 VCPKG_ROOT，且 $ROOT/_ref/vcpkg 不存在（先跑 ./tools/setup_toolchain.sh）"
  fi
fi
export VCPKG_ROOT
[ -x "$VCPKG_ROOT/vcpkg" ] || die "vcpkg 未 bootstrap：$VCPKG_ROOT/vcpkg"

# vcpkg 侧的 iOS 修复（补丁 0006/0007）—— 只有 iOS 需要。
# 为何要在这里兜底：_ref/vcpkg 是我们管理的克隆，重新拉取/更新后会丢掉这些修复，
# 而它们一旦缺失，iOS 构建会在 autotools 端口上**卡死**：autotools 误以为不是交叉编译，
# 就去**运行** iOS 目标的可执行文件，而那种二进制在 macOS 上不是运行失败、
# 是卡在内核态（状态 U，连 kill -9 都无效）→ configure 永挂、CPU 0%。
#   0006：vcpkg_configure_make.cmake 的 Apple 分支改用 --host=<arch>-apple-ios
#   0007：libiconv 端口预设 gt_cv_locale_en_utf8，跳过 gnulib 的“编译并运行”检查
apply_vcpkg_patch() {
  local patch_name="$1" marker="$2" target_file="$3" label="$4"
  [ -f "$VCPKG_ROOT/$target_file" ] || return 0
  if grep -q "$marker" "$VCPKG_ROOT/$target_file"; then
    return 0
  fi
  log "应用 vcpkg 修复（${label}）：$patch_name"
  ( cd "$VCPKG_ROOT" && git apply "$ROOT/patches/vcpkg/$patch_name" ) \
    || die "补丁应用失败：${patch_name}（手动：cd _ref/vcpkg && git apply ../../patches/vcpkg/${patch_name}）"
}

# 把补丁应用到**引擎仓库**（用于引擎侧的 overlay 端口等；重拉引擎后会丢，所以幂等兜底）
apply_engine_patch() {
  local patch_name="$1" marker="$2" target_file="$3" label="$4"
  [ -f "$ENGINE_DIR/$target_file" ] || return 0
  if grep -q "$marker" "$ENGINE_DIR/$target_file"; then
    return 0
  fi
  log "应用引擎侧修复（${label}）：$patch_name"
  ( cd "$ENGINE_DIR" && git apply "$ROOT/patches/$patch_name" ) \
    || die "补丁应用失败：${patch_name}（手动：cd _ref/KrKr2-Next && git apply ../../patches/${patch_name}）"
}
if [ "$PLATFORM" = "ios" ]; then
  apply_vcpkg_patch "0006-vcpkg-ios-autotools-host.patch" "patch 0006" \
    "scripts/cmake/vcpkg_configure_make.cmake" "iOS autotools host"
  # ★ 注意：libiconv 的修复必须落在**引擎的 overlay 端口**目录，而不是 vcpkg 工作区。
  # 实测四轮才找到原因：versioning 模式下 vcpkg **不读工作区的 ports/**，
  # 它从 git 快照物化端口（buildtrees/versioning_/versions/<port>/<hash>/），
  # 所以改 _ref/vcpkg/ports/libiconv/ 完全无效；必须做成 overlay 端口。
  # 同理，overlay 端口内容要取自 vcpkg-configuration.json 的 baseline 提交（1.18#1），
  # 因为工作区那份是 1.19（比 baseline 新），根本不是一个端口。
  apply_engine_patch "0008-libiconv-ios-overlay-port.patch" "patch 0007" \
    "vcpkg/ports/libiconv/portfile.cmake" "libiconv iOS locale 检查"
  apply_engine_patch "0009-gettext-libintl-ios-overlay-port.patch" "patch 0009" \
    "vcpkg/ports/gettext-libintl/portfile.cmake" "gettext-libintl iOS locale 检查"
fi

# 二进制缓存固定到工作区内：
# 默认位置是 ~/.cache/vcpkg/archives，实测会涨到几百 MB 并落在工作区之外；
# 这里指到 _ref/vcpkg-cache，删 _ref/ 就等于完全清干净（不往 home 写东西）。
export VCPKG_DEFAULT_BINARY_CACHE="$ROOT/_ref/vcpkg-cache"
mkdir -p "$VCPKG_DEFAULT_BINARY_CACHE"

# 本机 xcode-select 指向 CommandLineTools，涉及 Xcode 的命令都要显式指定
export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"

if [ "$PLATFORM" = "macos" ]; then
  CAP="$(printf '%s' "${BUILD_TYPE:0:1}" | tr '[:lower:]' '[:upper:]')${BUILD_TYPE:1}"
  CONFIG_PRESET="MacOS $CAP Config"
  BUILD_PRESET="MacOS $CAP Build"
  BUILD_DIR="$ENGINE_DIR/out/macos/$BUILD_TYPE"
  ARTIFACT="$BUILD_DIR/bridge/engine_api/libengine_api.dylib"
else
  CAP="$(printf '%s' "${BUILD_TYPE:0:1}" | tr '[:lower:]' '[:upper:]')${BUILD_TYPE:1}"
  CONFIG_PRESET="iOS $CAP Config"
  BUILD_PRESET="iOS $CAP Build"
  BUILD_DIR="$ENGINE_DIR/out/ios/$BUILD_TYPE"
  ARTIFACT="$BUILD_DIR/bridge/engine_api/libengine_api.a"
fi

mkdir -p "$LOG_DIR"
LOG="$LOG_DIR/engine_${PLATFORM}_${BUILD_TYPE}.log"

log "平台=$PLATFORM 类型=$BUILD_TYPE 并行=$JOBS"
log "VCPKG_ROOT=$VCPKG_ROOT"
log "引擎目录=$ENGINE_DIR"
log "日志=$LOG"

cd "$ENGINE_DIR"

if [ ! -f "$BUILD_DIR/build.ninja" ]; then
  log "配置 CMake（preset：${CONFIG_PRESET}，首次会触发 vcpkg 编译全部依赖，耗时很长）"
  # ENABLE_TESTS/BUILD_TOOLS 关掉：验证阶段只要引擎本体
  #
  # 显式给 CMAKE_MAKE_PROGRAM：预设的生成器是 Ninja，默认靠 PATH 找。
  # 实测踩到过：vcpkg 失败中断一次 configure 后，第二次会报
  # “unable to find a build program corresponding to Ninja” —— 那是**连带报错**，
  # 真正的失败原因在 vcpkg 日志里。显式给路径可以彻底消除这类噪声。
  EXTRA_ARGS=("-DENABLE_TESTS=OFF" "-DBUILD_TOOLS=OFF")
  # 注意：数组**必须非空** 才能直接展开。macOS 自带的是 bash 3.2，
  # 在 set -u 下展开空数组 "${arr[@]}" 会报 unbound variable（bash 4.4+ 才修）。
  if [ -x "$ROOT/_ref/ninja-src/ninja" ]; then
    EXTRA_ARGS+=("-DCMAKE_MAKE_PROGRAM=$ROOT/_ref/ninja-src/ninja")
  fi
  # 显式指定 bison：CMakeCache 里可能缓存了上一次找到的 /usr/bin/bison(2.3)，
  # 只改 PATH 不一定能覆盖缓存值 —— 实测就是这里被绊住。
  if [ -x /opt/homebrew/opt/bison/bin/bison ]; then
    EXTRA_ARGS+=("-DBISON_EXECUTABLE=/opt/homebrew/opt/bison/bin/bison")
  fi
  cmake --preset "$CONFIG_PRESET" "${EXTRA_ARGS[@]}" 2>&1 | tee "$LOG"
else
  log "构建目录已配置，跳过 configure"
fi

log "开始编译（日志追加到 ${LOG}）"
cmake --build --preset "$BUILD_PRESET" -- -j"$JOBS" 2>&1 | tee -a "$LOG"

[ -f "$ARTIFACT" ] || die "编译结束但找不到产物：${ARTIFACT}（见 ${LOG}）"
log "引擎产物就绪：$ARTIFACT ($(du -h "$ARTIFACT" | cut -f1))"

# --- 产物自检（不启动引擎就能判定）---------------------------------------------
# 为什么加这一步：产物可能存在但“内容不对”（例如编译中途被掐断只剩半截），
# 而那种失败会拖到装 App/跑游戏时才暴露，归因成本高得多。
#   · 符号：引擎的 C API 是否真的导出（否则 FFI 永远起不来）；
#   · 字符串：我们的字体诊断补丁是否编进去（否则日志里根本不会有 [won-font]）。
check_engine_artifact() {
  local lib="$1" label="$2"
  # 实测（1.0.50 构建）：libtool 刚写完 27MB 的 .a 瞬间，nm/strings 偶发
  # 读不到完整目录 → 两条检查同时误报「找不到」。重试两次再判失败。
  local i sym_ok=no font_ok=no
  for i in 1 2 3; do
    if nm -g "$lib" 2>/dev/null | grep -q "engine_open_game_async"; then
      sym_ok=yes
    fi
    if strings -a "$lib" 2>/dev/null | grep -q "won-font"; then
      font_ok=yes
    fi
    [ "$sym_ok" = yes ] && [ "$font_ok" = yes ] && break
    sleep 1
  done
  if [ "$sym_ok" = yes ]; then
    log "  ✓ ${label}：引擎 C API 符号存在（engine_open_game_async）"
  else
    log "  ! ${label}：找不到 engine_open_game_async —— 产物可能不完整，建议重新编译"
  fi
  if [ "$font_ok" = yes ]; then
    log "  ✓ ${label}：字体诊断补丁已编入（字符串 [won-font] 存在）"
  else
    log "  ! ${label}：产物里没有 [won-font] 字符串 —— 补丁未生效？检查 patches/ 是否已应用"
  fi
}
check_engine_artifact "$ARTIFACT" "macOS"

# --- iOS：合并静态库交给插件 ---------------------------------------------------
if [ "$PLATFORM" = "ios" ]; then
  PLUGIN_LIBS="$ENGINE_DIR/bridge/flutter_engine_bridge/ios/Libs"
  mkdir -p "$PLUGIN_LIBS"
  # ★ 必须用 **Apple 的 libtool**（/usr/bin/libtool），不能只写 `libtool`：
  # 本脚本为了 autotools 端口把 Homebrew 的 gnubin 放进了 PATH，那里也有一个
  # `libtool`（GNU libtool），而它**不认 -static** —— 表现为合并时
  #   libtool: error: unrecognised option: '-static'
  # 于是“引擎已编完但静态库合并失败”，链条会误以为构建没产出而反复重启（实测踩到）。
  LIBTOOL=/usr/bin/libtool
  [ -x "$LIBTOOL" ] || die "找不到 Apple 的 libtool：$LIBTOOL"
  TMP="$(mktemp -d)"
  trap 'rm -rf "$TMP"' EXIT

  log "收集引擎自身静态库（排除 vcpkg 与 plugins 顶层，规则同 build_ios.sh）"
  PROJECT_LIBS=()
  while IFS= read -r -d '' lib; do
    PROJECT_LIBS+=("$lib")
  done < <(find "$BUILD_DIR" -name "*.a" \
             -not -path "*/vcpkg_installed/*" \
             -not -path "*/cpp/plugins/*" -print0)
  [ ${#PROJECT_LIBS[@]} -gt 0 ] || die "没找到任何引擎静态库，编译可能没真正产出"
  log "  引擎库 ${#PROJECT_LIBS[@]} 个"

  "$LIBTOOL" -static -o "$TMP/base.a" "${PROJECT_LIBS[@]}"
  ar t "$TMP/base.a" | sort -u > "$TMP/objs.txt"

  # 深层插件子库（如 psdparse）里可能有不在 base 里的唯一 .o —— 必须补进来
  UNIQUE_OBJS=()
  while IFS= read -r -d '' sublib; do
    dir="$TMP/x_$(basename "$sublib" .a)"
    mkdir -p "$dir"
    (cd "$dir" && ar x "$sublib")
    for obj in "$dir"/*.o; do
      [ -f "$obj" ] || continue
      name="$(basename "$obj")"
      if ! grep -qx "$name" "$TMP/objs.txt"; then
        UNIQUE_OBJS+=("$obj")
      fi
    done
  done < <(find "$BUILD_DIR/cpp/plugins" -mindepth 3 -name "*.a" -print0 2>/dev/null)

  if [ ${#UNIQUE_OBJS[@]} -gt 0 ]; then
    log "  插件子库唯一目标文件 ${#UNIQUE_OBJS[@]} 个，一并合并"
    "$LIBTOOL" -static -o "$PLUGIN_LIBS/libengine_project.a" "$TMP/base.a" "${UNIQUE_OBJS[@]}"
  else
    cp "$TMP/base.a" "$PLUGIN_LIBS/libengine_project.a"
  fi
  log "  → $PLUGIN_LIBS/libengine_project.a"

  # vcpkg 第三方库；排除会导致重复符号的子集库（原脚本注释里的坑）
  VCPKG_LIB_DIR="$BUILD_DIR/vcpkg_installed/arm64-ios/lib"
  VCPKG_EXCLUDE='^(libpng\.a|libjpeg\.a|libwebpdecoder\.a|libharfbuzz-subset\.a)$'
  VCPKG_LIBS=()
  if [ -d "$VCPKG_LIB_DIR" ]; then
    while IFS= read -r -d '' lib; do
      base="$(basename "$lib")"
      if printf '%s' "$base" | grep -qE "$VCPKG_EXCLUDE"; then
        log "  跳过重复子集库：$base"
        continue
      fi
      VCPKG_LIBS+=("$lib")
    done < <(find "$VCPKG_LIB_DIR" -maxdepth 1 -name "*.a" -print0)
  fi
  [ ${#VCPKG_LIBS[@]} -gt 0 ] || die "没找到 vcpkg 静态库：$VCPKG_LIB_DIR"
  log "  第三方库 ${#VCPKG_LIBS[@]} 个"
  "$LIBTOOL" -static -o "$PLUGIN_LIBS/libengine_vendors.a" "${VCPKG_LIBS[@]}"
  log "  → $PLUGIN_LIBS/libengine_vendors.a"

  check_engine_artifact "$PLUGIN_LIBS/libengine_project.a" "iOS项目库"

  log "iOS 引擎库就绪。下一步：./tools/build_app.sh ios"
else
  log "macOS 引擎就绪。下一步：./tools/build_app.sh macos（会把 dylib 拷进 .app 并 ad-hoc 签名）"
fi
