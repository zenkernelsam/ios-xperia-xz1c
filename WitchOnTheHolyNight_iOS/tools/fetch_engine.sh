#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · 取引擎源码（可复现）
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：初版 —— 把「引擎从哪来、哪个版本、怎么接到 App」固化成一条命令。
#
# 为什么要这个脚本，而不是手工 git clone
# ------------------------------------
#   1. **版本要钉死**：引擎（krkr2 / KrKr2-Next）在活跃开发中，iOS 通路还在改。
#      不写死 commit 就会出现「昨天能跑、今天编译不过」这种最难查的问题。
#   2. **插件是符号链接**：App 的 pubspec 依赖 `plugins/flutter_engine_bridge`，
#      它指向引擎仓库里的同一个插件目录 —— 避免复制一份导致的 API 漂移
#      （插件与 engine_api.h 必须同版本）。链接由本脚本创建，App 侧 pubspec 保持稳定。
#   3. **补丁要能重现**：引擎侧改动（如 iOS 的 CJK 字体注册）以 patches/*.patch
#      形式存放，本脚本按序应用，已应用的会自动跳过。
#
# 用法
#   ./tools/fetch_engine.sh                 # 首次拉取（默认提交）
#   ./tools/fetch_engine.sh --update        # 已有则 fetch 到默认提交
#   ./tools/fetch_engine.sh --ref <commit>  # 指定提交（调试某次上游改动）
#   ./tools/fetch_engine.sh --dir /path     # 引擎放别处（默认 <repo>/_ref/KrKr2-Next）
# =============================================================================
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ENGINE_REPO="${ENGINE_REPO:-https://github.com/reAAAq/KrKr2-Next}"

# 钉死的提交：写死而不是跟 main —— 保证「今天能编、明天也能编」。
# 换提交时请同时更新 docs/DECISION_LOG.md 记录原因。
PINNED_REF="${ENGINE_PINNED_REF:-1abd1ed4e8aec7abd5d2524c3a9ad7886880602f}"

ENGINE_DIR="$ROOT/_ref/KrKr2-Next"
PLUGIN_LINK="$ROOT/app/plugins/flutter_engine_bridge"
REF="$PINNED_REF"
DO_UPDATE="no"

log() { printf '\033[1m==> %s\033[0m\n' "$*"; }
die() { printf '\033[31m[ERROR] %s\033[0m\n' "$*" >&2; exit 1; }

while [ $# -gt 0 ]; do
  case "$1" in
    --update) DO_UPDATE="yes" ;;
    --ref) shift; [ $# -gt 0 ] || die "--ref 需要一个提交号"; REF="$1" ;;
    --ref=*) REF="${1#*=}" ;;
    --dir) shift; [ $# -gt 0 ] || die "--dir 需要一个路径"; ENGINE_DIR="$1" ;;
    --dir=*) ENGINE_DIR="${1#*=}" ;;
    *) die "未知参数：$1（可用：--update / --ref / --dir）" ;;
  esac
  shift
done

log "引擎仓库：$ENGINE_REPO"
log "目标提交：$REF"
log "引擎目录：$ENGINE_DIR"

if [ ! -d "$ENGINE_DIR/.git" ]; then
  log "克隆引擎（浅克隆后按需取指定提交）"
  mkdir -p "$(dirname "$ENGINE_DIR")"
  git clone --filter=blob:none "$ENGINE_REPO" "$ENGINE_DIR"
else
  log "引擎目录已存在，跳过克隆"
fi

cd "$ENGINE_DIR"
if [ "$DO_UPDATE" = "yes" ] || ! git cat-file -e "$REF^{commit}" 2>/dev/null; then
  log "拉取提交 $REF"
  git fetch --depth 1 origin "$REF" 2>/dev/null || git fetch origin
fi
git checkout -q "$REF"
log "当前引擎提交：$(git rev-parse --short HEAD) $(git log -1 --pretty=%s | cut -c1-60)"

# --- 应用本地补丁（幂等）------------------------------------------------------
PATCH_DIR="$ROOT/patches"
if [ -d "$PATCH_DIR" ]; then
  shopt -s nullglob
  for patch in "$PATCH_DIR"/*.patch; do
    if git apply --check --reverse "$patch" >/dev/null 2>&1; then
      log "补丁已应用，跳过：$(basename "$patch")"
    elif git apply --check "$patch" >/dev/null 2>&1; then
      git apply "$patch"
      log "已应用补丁：$(basename "$patch")"
    else
      die "补丁无法应用（上游可能已变）：$(basename "$patch")"
    fi
  done
  shopt -u nullglob
else
  log "无 patches/ 目录，跳过补丁"
fi

# --- 建立插件符号链接 ---------------------------------------------------------
log "建立插件符号链接：app/plugins/flutter_engine_bridge"
mkdir -p "$(dirname "$PLUGIN_LINK")"
ln -sfn "$ENGINE_DIR/bridge/flutter_engine_bridge" "$PLUGIN_LINK"
[ -f "$PLUGIN_LINK/pubspec.yaml" ] || die "符号链接无效：$PLUGIN_LINK"

log "完成。下一步："
echo "    ./tools/build_engine.sh macos   # 本地验证用（macOS 通路最成熟）"
echo "    ./tools/build_engine.sh ios     # iOS 静态库（合并进插件 Libs/）"
