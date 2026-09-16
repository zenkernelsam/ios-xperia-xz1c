#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · 构建前置体检
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：初版 —— 把「等了很久才失败」的坑前置到 10 秒内暴露。
#
# 为什么需要它
# -----------
#   本工程的首次构建要现编 ffmpeg/opencv4/angle 等 126 个 vcpkg 包（数小时）。
#   而实测踩到的失败全是**环境类**、且都发生在「已经烧掉一段时间之后」：
#     · 缺 pkg-config  → 编到 zlib 的 fixup 阶段才报错；
#     · vcpkg 用 blobless 克隆 → 编到一半报 repo corruption；
#     · cmake 版本差一个补丁号 → 卡在下载 200MB 工具包上；
#     · ninja 不在 PATH → 报的是「找不到 Ninja」，掩盖了真正的 vcpkg 失败。
#   这些问题在**开工前**就能查出来，所以放一个体检在这里。
#
# 用法
#   ./tools/preflight.sh            # 完整体检
#   ./tools/preflight.sh --quiet    # 只输出 失败/警告 项
# 退出码：0 = 无 FAIL（可开工）；1 = 有 FAIL
# =============================================================================
# 允许非 -e：这是**体检**脚本，要跑完全部检查再汇总。
# 一遇错就退出会让你看不到「还有哪些也缺」，而本脚本的价值恰恰是一次说清。
set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ENGINE_DIR="${ENGINE_DIR:-$ROOT/_ref/KrKr2-Next}"
GAME_SRC="${GAME_SRC:-$ROOT/【KRKR】【汉化高压】魔法使之夜}"
PINNED_REF="${ENGINE_PINNED_REF:-1abd1ed4e8aec7abd5d2524c3a9ad7886880602f}"

QUIET="no"
[ "${1:-}" = "--quiet" ] && QUIET="yes"

FAILS=0
WARNS=0

pass() { [ "$QUIET" = "yes" ] || printf '  \033[32m✓\033[0m %s\n' "$*"; }
warn() { WARNS=$((WARNS + 1)); printf '  \033[33m!\033[0m %s\n' "$*"; }
fail() { FAILS=$((FAILS + 1)); printf '  \033[31m✗\033[0m %s\n' "$*"; }
group() { [ "$QUIET" = "yes" ] || printf '\n\033[1m%s\033[0m\n' "$*"; }

have() { command -v "$1" >/dev/null 2>&1; }

# --- 1) 主机与 Xcode ---------------------------------------------------------
group '主机与 Xcode'
if [ "$(uname -s)" = "Darwin" ]; then
  pass "macOS $(sw_vers -productVersion)（$(uname -m)）"
else
  fail "本工程只支持 macOS 构建（当前 $(uname -s)）"
fi

if [ -d "/Applications/Xcode.app" ]; then
  DEV="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"
  if [ -d "$DEV" ]; then
    pass "DEVELOPER_DIR=${DEV}"
  else
    fail "DEVELOPER_DIR 指向不存在的路径：${DEV}"
  fi
  # 本机 xcode-select 常指向 CommandLineTools —— 这不是错误，但必须显式 DEVELOPER_DIR
  if [ "$(xcode-select -p 2>/dev/null)" != "$DEV" ]; then
    warn "xcode-select 指向 $(xcode-select -p 2>/dev/null)：所有 Xcode 相关命令都要显式设置 DEVELOPER_DIR（脚本已默认带上）"
  fi
else
  fail "找不到 /Applications/Xcode.app（iOS/macOS 构建必需）"
fi

if have xcrun; then
  if xcrun --sdk iphoneos --show-sdk-path >/dev/null 2>&1; then
    pass "iOS SDK 可用"
  else
    warn "取不到 iphoneos SDK 路径（iOS 构建阶段才会用到）"
  fi
fi

# --- 2) 构建工具 -------------------------------------------------------------
group '构建工具'

if have cmake; then
  CMAKE_VER="$(cmake --version | head -1 | awk '{print $3}')"
  pass "cmake ${CMAKE_VER}（$(command -v cmake)）"
else
  fail "缺少 cmake"
fi

if [ -x "$ROOT/_ref/ninja-src/ninja" ]; then
  pass "ninja $("$ROOT/_ref/ninja-src/ninja" --version)（工作区内自建）"
elif have ninja; then
  pass "ninja $(ninja --version)（系统）"
else
  fail "缺少 ninja —— 修复：./tools/setup_toolchain.sh"
fi

if have pkg-config || have pkgconf; then
  PKG="$(command -v pkg-config || command -v pkgconf)"
  pass "pkg-config ${PKG}（$("$PKG" --version 2>/dev/null | head -1)）"
else
  fail "缺少 pkg-config/pkgconf —— vcpkg 会编到一半才失败。修复：HOMEBREW_NO_AUTO_UPDATE=1 brew install pkg-config"
fi

# autotools：vcpkg 会对 autotools 类 port 跑 autoreconf（实测 gperf 因缺它们而失败）。
# libtoolize 特别容易漏：Apple 只提供 libtool，而 autotools 要的是 libtoolize。
MISSING_AUTOTOOLS=()
for t in autoconf automake; do
  have "$t" || MISSING_AUTOTOOLS+=("$t")
done
if ! have libtoolize && ! have glibtoolize; then
  MISSING_AUTOTOOLS+=('libtoolize(=libtool)')
fi
if [ ${#MISSING_AUTOTOOLS[@]} -eq 0 ]; then
  pass "autotools 就绪（autoconf/automake/libtoolize）"
else
  fail "缺少 autotools 组件：${MISSING_AUTOTOOLS[*]} —— vcpkg 会在搬到某个 port 时失败。修复：HOMEBREW_NO_AUTO_UPDATE=1 brew install autoconf automake autoconf-archive libtool"
fi

# bison：引擎的 TJS2 语法文件写了 %require "3.8.2"，而 /usr/bin/bison 是 Apple 自带的 2.3
# —— 实测它让 ninja 第一步就失败（第三个“缺宿主工具”的坑，前两个是 pkg-config / autotools）。
# Homebrew 的 bison 是 keg-only，不会自动进 PATH，所以这里同时报出实际用的路径。
if have bison; then
  BISON_VER="$(bison --version 2>/dev/null | head -1 | awk '{print $NF}')"
  BISON_MM="$(printf '%s' "${BISON_VER}" | cut -d. -f1,2)"
  if [ "$(printf '%s\n%s\n' "${BISON_MM}" "3.8" | sort -V | tail -1)" = "3.8" ]; then
    pass "bison ${BISON_VER}（$(command -v bison)）"
  else
    fail "bison 版本过低：${BISON_VER}（需 ≥3.8.2）—— TJS2 解析表生成会失败。修复：HOMEBREW_NO_AUTO_UPDATE=1 brew install bison"
  fi
else
  fail "缺少 bison —— 引擎编译必需。修复：HOMEBREW_NO_AUTO_UPDATE=1 brew install bison"
fi

if have flutter; then
  pass "flutter $(flutter --version 2>/dev/null | head -1 | awk '{print $2}')"
else
  fail "缺少 flutter"
fi

for c in python3 git zip unzip ditto plutil; do
  if have "$c"; then pass "${c} 可用"; else fail "缺少 ${c}"; fi
done

# --- 3) vcpkg -----------------------------------------------------------------
group 'vcpkg'
VCPKG_DIR="${VCPKG_ROOT:-$ROOT/_ref/vcpkg}"
if [ -x "$VCPKG_DIR/vcpkg" ]; then
  pass "vcpkg 可执行：$("$VCPKG_DIR/vcpkg" version 2>/dev/null | head -1)"
  FILTER="$(git -C "$VCPKG_DIR" config --get remote.origin.partialclonefilter 2>/dev/null || true)"
  if [ -n "$FILTER" ]; then
    # 注意：这里只告警而不判失败。因为 config 里带着 filter 并不等于缺对象 ——
    # 本机已经执行过一次 `git fetch --refetch` 补齐（build_engine.sh 能正常跑到
    # 编依赖阶段就是证据），而那个 config 项不会因补齐而消失，无法据此区分状态。
    warn "vcpkg 是部分克隆（filter=${FILTER}）—— 若 vcpkg install 报 could not fetch / repo corruption，跑 ./tools/setup_toolchain.sh 会自动补齐对象"
  else
    pass "vcpkg 是完整克隆"
  fi
  # 引擎 manifest 的 baseline 必须在本仓库历史里
  CONF="$ENGINE_DIR/vcpkg-configuration.json"
  if [ -f "$CONF" ]; then
    BASELINE="$(python3 -c "import json,sys;print(json.load(open(sys.argv[1]))['default-registry']['baseline'])" "$CONF" 2>/dev/null || true)"
    if [ -n "$BASELINE" ] && git -C "$VCPKG_DIR" cat-file -e "${BASELINE}^{commit}" 2>/dev/null; then
      pass "引擎清单 baseline 可达（${BASELINE:0:12}）"
    else
      warn "引擎清单 baseline 不在本地 vcpkg 历史中（vcpkg install 时可能报错）"
    fi
  fi
else
  fail "vcpkg 未就绪 —— 修复：./tools/setup_toolchain.sh"
fi

# --- 4) 磁盘与资源 -------------------------------------------------------------
group '磁盘'
FREE_GB="$(df -g / | awk 'NR==2 {print $4}')"
if [ "${FREE_GB:-0}" -ge 60 ]; then
  pass "可用磁盘 ${FREE_GB} GB"
elif [ "${FREE_GB:-0}" -ge 30 ]; then
  warn "可用磁盘 ${FREE_GB} GB —— vcpkg 依赖+构建树经常要 20GB 以上，建议留足 60GB"
else
  fail "可用磁盘仅 ${FREE_GB} GB —— 不足以完成首次构建"
fi

# --- 5) 引擎源码 --------------------------------------------------------------
group '引擎源码'
if [ -d "$ENGINE_DIR/.git" ]; then
  HEAD_SHA="$(git -C "$ENGINE_DIR" rev-parse HEAD 2>/dev/null)"
  if [ "$HEAD_SHA" = "$PINNED_REF" ]; then
    pass "引擎提交与钉定值一致（${HEAD_SHA:0:8}）"
  else
    warn "引擎提交 ${HEAD_SHA:0:8} ≠ 钉定 ${PINNED_REF:0:8}（换过版本？记得在 DECISION_LOG 记一笔）"
  fi
else
  fail "找不到引擎源码 —— 修复：./tools/fetch_engine.sh"
fi

if [ -e "$ROOT/app/plugins/flutter_engine_bridge/pubspec.yaml" ]; then
  pass "插件符号链接有效"
else
  fail "插件符号链接缺失或失效 —— 修复：./tools/fetch_engine.sh"
fi

# --- 6) 游戏资源 --------------------------------------------------------------
group '游戏资源'
if [ -d "$GAME_SRC" ]; then
  MISSING=()
  for f in data.xp3 启动游戏.xp3 image.xp3 bg.xp3 rule.xp3 fg.xp3 sound.xp3 bgm.xp3 patch.tjs xp3filter.tjs; do
    [ -f "$GAME_SRC/$f" ] || MISSING+=("$f")
  done
  if [ ${#MISSING[@]} -eq 0 ]; then
    TOTAL="$(du -sm "$GAME_SRC" | cut -f1)"
    pass "8 个归档 + 包外脚本齐备（${TOTAL} MB）"
  else
    fail "资源目录缺少：${MISSING[*]}"
  fi

  if [ -f "$GAME_SRC/font/DroidSansFallback.ttf" ]; then
    pass "CJK 字体就位（$(du -h "$GAME_SRC/font/DroidSansFallback.ttf" | cut -f1)）"
  else
    warn "缺 CJK 字体 —— 中文会显示成方框。修复：./tools/prepare_cjk_font.sh"
  fi
  if grep -q 'default_font' "$GAME_SRC/Kirikiroid2Preference.xml" 2>/dev/null; then
    pass "字体偏好已写入（default_font）"
  else
    warn "缺 Kirikiroid2Preference.xml 里的 default_font —— 同上，跑一次 prepare_cjk_font.sh"
  fi

  if [ -f "$GAME_SRC/模拟器/Kirikiroid2_1.3.9.apk" ]; then
    pass "安卓 APK 在位（里面带 CJK 字体，prepare_cjk_font.sh 依赖它）"
  else
    warn "找不到游戏自带的安卓 APK（只在需要重新提取 CJK 字体时才用到）"
  fi
else
  fail "找不到游戏资源目录：${GAME_SRC}（可用 GAME_SRC 环境变量指定）"
fi

# --- 汇总 ---------------------------------------------------------------------
printf '\n\033[1m体检结果：%d 项失败，%d 项警告\033[0m\n' "$FAILS" "$WARNS"
if [ "$FAILS" -gt 0 ]; then
  echo '有必须解决的问题，先别开工（否则大概率烧掉几小时才失败）。'
  exit 1
fi
echo '可以开工 ✓'
