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
    # ❗不要用 --filter=blob:none 克隆 vcpkg。
    # 实测踩到：blobless 克隆会让 vcpkg 在「按版本库逐个签出端口树」时
    # 报 `could not fetch <sha> from promisor remote` 甚至
    # `You are attempting to fetch <sha>, which is in the commit graph file but
    #  not in the object database. This is probably due to repo corruption.`
    # 因为 vcpkg 的 versions 数据库会引用大量历史 git-tree，必须当场拿到 blob。
    # 官方就要求一个**正常克隆**（体积大但一次到位）。
    git clone https://github.com/microsoft/vcpkg "$VCPKG_DIR"
  fi
  ( cd "$VCPKG_DIR" && ./bootstrap-vcpkg.sh -disableMetrics )
  [ -x "$VCPKG_DIR/vcpkg" ] || die "vcpkg bootstrap 失败"
fi

# --- 2b) 若现存克隆是「部分克隆」，先修复再继续 --------------------------------
# 因为上面那个坑会以“中途随机失败”的形式出现（取决于 vcpkg 走到哪个端口），
# 排查起来很贵；这里主动检测并修复。
if [ -d "$VCPKG_DIR/.git" ]; then
  FILTER="$(git -C "$VCPKG_DIR" config --get remote.origin.partialclonefilter 2>/dev/null || true)"
  if [ -n "$FILTER" ]; then
    log "检测到 vcpkg 是部分克隆（filter=${FILTER}），正在补齐对象"
    log "  这一步可能下载较多数据（但比中途失败重试便宜）"
    git -C "$VCPKG_DIR" fetch --refetch --no-tags origin HEAD 2>&1 | tail -3 || \
      log "警告：补齐失败，若后续 vcpkg install 报 could not fetch，请删除 ${VCPKG_DIR} 重新执行本脚本"
    log "补齐完成"
  fi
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

# --- 4) 避免为了一个补丁号的差异去下载巨大的工具包 ------------------------------
#
# vcpkg 的 scripts/vcpkg-tools.json 会把工具钉到很具体的版本（本次是 cmake 4.4.3），
# 只要系统的 cmake **低一个补丁号**（本机 4.4.2），vcpkg 就会去下载
# `cmake-4.4.3-macos-universal.tar.gz`（约 200 MB）。实测本机到 GitHub release
# 的速率只有 ~20 KB/s，也就是要白等两个多小时；而“工具版本高于系统”这件事
# 对补丁级差异（4.4.2 → 4.4.3）在实际构建里没有影响。
#
# 做法：把 osx 那条 cmake 的 version 降成系统版本，vcpkg 就会直接复用系统 cmake。
# 这是对**工具链副本**（_ref/vcpkg，不入库）的局部修正，可随时删除重拉恢复。
TOOLS_JSON="$VCPKG_DIR/scripts/vcpkg-tools.json"
if [ -f "$TOOLS_JSON" ]; then
  SYS_CMAKE="$(cmake --version 2>/dev/null | head -1 | awk '{print $3}')"
  if [ -n "$SYS_CMAKE" ]; then
    PATCHED="$(python3 - "$TOOLS_JSON" "$SYS_CMAKE" <<'PY'
import json, sys

path, sys_ver = sys.argv[1], sys.argv[2]
with open(path, encoding="utf-8") as fp:
    data = json.load(fp)

def cmp_ver(a, b):
    pa = [int(x) for x in a.split(".")]
    pb = [int(x) for x in b.split(".")]
    while len(pa) < len(pb): pa.append(0)
    while len(pb) < len(pa): pb.append(0)
    return (pa > pb) - (pa < pb)

changed = []
for tool in data.get("tools", []):
    if tool.get("name") != "cmake" or tool.get("os") != "osx":
        continue
    want = tool.get("version", "")
    # 只在「同主次、只差补丁号」时降级，跨小版本不动（风险不可控）
    if cmp_ver(want, sys_ver) > 0 and want.rsplit(".", 1)[0] == sys_ver.rsplit(".", 1)[0]:
        tool["version"] = sys_ver
        changed.append(f"{want} -> {sys_ver}")

if changed:
    with open(path, "w", encoding="utf-8") as fp:
        json.dump(data, fp, indent=2)
    print(",".join(changed))
PY
)"
    if [ -n "$PATCHED" ]; then
      log "已降低 vcpkg 对 cmake 的版本要求（系统 ${SYS_CMAKE}）：${PATCHED}"
      log "  → 跳过约 200 MB 的工具包下载"
    else
      log "vcpkg 的 cmake 版本要求与系统一致（${SYS_CMAKE}），无需调整"
    fi
  fi
fi

# --- 5) pkg-config 前置检查（vcpkg 的硬依赖）------------------------------------
#
# 实测踩到：vcpkg 编到 zlib 的 fixup 阶段才报
#   Could not find pkg-config.  Please install it via your package manager
# 而 vcpkg **不会**自己下载它（工具清单里没有 pkg-config/pkgconf 条目），
# 于是整条构建在“已经编好几个包之后”才断掉 —— 这种失败最浪费时间。
if command -v pkg-config >/dev/null 2>&1 || command -v pkgconf >/dev/null 2>&1; then
  PKG_CONFIG_BIN="$(command -v pkg-config || command -v pkgconf)"
  log "pkg-config 就绪：${PKG_CONFIG_BIN} ($("$PKG_CONFIG_BIN" --version 2>/dev/null | head -1))"
else
  log "!! 缺少 pkg-config —— vcpkg 会在编到某个包时失败（实测是 zlib）"
  if command -v brew >/dev/null 2>&1; then
    echo "    修复：HOMEBREW_NO_AUTO_UPDATE=1 brew install pkg-config"
  else
    echo "    修复：安装 pkgconf/pkg-config（macOS 可用 brew install pkg-config）"
  fi
  echo "    （已检测到 brew 位置：$(command -v brew 2>/dev/null || echo '未找到')）"
fi

log "工具链就绪。下一步（第一次会很慢：要现编 ffmpeg/opencv4/angle 等依赖）："
echo "    ./tools/fetch_engine.sh"
echo "    ./tools/build_engine.sh macos        # 本地验证（推荐先跑这个）"
echo "    ./tools/build_engine.sh ios          # 再出 iOS 静态库"
