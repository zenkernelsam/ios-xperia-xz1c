#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · 工作区内工具链准备（ninja + vcpkg）
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：初版 —— 复刻本次「不污染系统」的安装方式。
#
# 为什么不用 brew / 不装到系统
# --------------------------
#   1. 本机是虚拟机、`/usr/local/bin` 在沙箱里写不进去（实测 cp 失败）；
#   2. 装到工作区内**可随项目一起删**，也不会影响机器上其它工程；
#   3. vcpkg 的默认下载目录就在它自己仓库里（`downloads/`），所以连缓存
#      都留在工作区，重装/迁移只需拷一个目录。
#
# 本脚本做三件事（都幂等）：
#   1. `_ref/ninja-src`：从源码编译 ninja（引擎的 CMake preset 指定了 Ninja 生成器）；
#   2. `_ref/vcpkg`：克隆并 bootstrap（引擎通过 $VCPKG_ROOT 找它）；
#   3. 打印后续步骤与实际耗时提示（依赖要现编，第一次很久）。
#
# 用法
#   ./tools/setup_toolchain.sh
# =============================================================================
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REF_DIR="$ROOT/_ref"
NINJA_DIR="$REF_DIR/ninja-src"
VCPKG_DIR="$REF_DIR/vcpkg"

log() { printf '\033[1m==> %s\033[0m\n' "$*"; }
die() { printf '\033[31m[ERROR] %s\033[0m\n' "$*" >&2; exit 1; }

mkdir -p "$REF_DIR"

# 本机 xcode-select 指向 CommandLineTools，编译类命令要显式指定 Xcode
export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"

# --- 1) ninja ----------------------------------------------------------------
if [ -x "$NINJA_DIR/ninja" ]; then
  log "ninja 已存在：$("$NINJA_DIR/ninja" --version)"
else
  log "编译 ninja（从源码，约 1 分钟）"
  if [ ! -d "$NINJA_DIR/.git" ]; then
    git clone --depth 1 https://github.com/ninja-build/ninja "$NINJA_DIR"
  fi
  ( cd "$NINJA_DIR" && python3 configure.py --bootstrap )
  [ -x "$NINJA_DIR/ninja" ] || die "ninja 编译失败"
  log "ninja 就绪：$("$NINJA_DIR/ninja" --version)"
fi

# --- 2) vcpkg ----------------------------------------------------------------
if [ -x "$VCPKG_DIR/vcpkg" ]; then
  log "vcpkg 已存在：$("$VCPKG_DIR/vcpkg" version | head -1)"
else
  log "克隆并 bootstrap vcpkg"
  if [ ! -d "$VCPKG_DIR/.git" ]; then
    # 用 blobless 克隆：保留完整历史（vcpkg 要按 manifest 的 baseline 取包清单），
    # 但不下载文件内容，体积小很多。
    git clone --filter=blob:none https://github.com/microsoft/vcpkg "$VCPKG_DIR"
  fi
  ( cd "$VCPKG_DIR" && ./bootstrap-vcpkg.sh -disableMetrics )
  [ -x "$VCPKG_DIR/vcpkg" ] || die "vcpkg bootstrap 失败"
fi

# --- 3) 交叉校验引擎清单里的 baseline 是否可达 --------------------------------
MANIFEST="$ROOT/_ref/KrKr2-Next/vcpkg.json"
CONFIG="$ROOT/_ref/KrKr2-Next/vcpkg-configuration.json"
if [ -f "$CONFIG" ]; then
  BASELINE="$(python3 -c "import json,sys;print(json.load(open(sys.argv[1]))['default-registry']['baseline'])" "$CONFIG" 2>/dev/null || true)"
  if [ -n "$BASELINE" ] && [ -d "$VCPKG_DIR/.git" ]; then
    if git -C "$VCPKG_DIR" cat-file -e "$BASELINE^{commit}" 2>/dev/null; then
      log "引擎清单 baseline 可达：${BASELINE:0:12}"
    else
      # baseline 不在本地历史里会导致 vcpkg 报错且信息晦涩，这里提前说清楚
      log "警告：引擎清单 baseline ${BASELINE:0:12} 不在本地 vcpkg 历史中，正在补取"
      git -C "$VCPKG_DIR" fetch --filter=blob:none origin "$BASELINE" || \
        log "警告：补取失败，vcpkg install 时可能报 baseline 不存在"
    fi
  fi
  [ -f "$MANIFEST" ] && log "引擎依赖清单：$MANIFEST"
fi

log "工具链就绪。下一步（第一次会很慢：要现编 ffmpeg/opencv4/angle 等依赖）："
echo "    ./tools/fetch_engine.sh"
echo "    ./tools/build_engine.sh macos        # 本地验证（推荐先跑这个）"
echo "    ./tools/build_engine.sh ios          # 再出 iOS 静态库"
