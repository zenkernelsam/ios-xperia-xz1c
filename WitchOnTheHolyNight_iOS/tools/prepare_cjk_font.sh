#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · 准备中文出字所需的 CJK 字体
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：初版 —— 落地 P0 报告 §6.2 得出的硬需求。
#
# 为什么必须有这一步（不是可选优化）
# --------------------------------
#   事实链（都实测过，见 docs/P0_PROBE_REPORT.md §6.2）：
#     1. 游戏确实在用预渲染位图字体：override/kagwindow.override.tjs 里显式调用
#        `.mapPrerenderedFont("筑紫明朝d.tft")`；
#     2. 但那 30 个 `.tft` 是**原版日文字形集**（30 个文件字形数完全一致 = 2870，
#        中文样本里 为/这/孩/谧/发 全部缺失）；
#     3. 所以中文正文只能走**宿主机提供的 CJK TrueType**；
#     4. 而游戏自己的 8 个 .xp3 里**一个字体文件都没有**（已逐归档确认）。
#   安卓能显示中文，是因为 Kirikiroid2 的 APK 内置了
#   `assets/DroidSansFallback.ttf`（7.2 MB，Apache-2.0）。
#
#   本脚本把那同一个字体取出来，放进游戏资源目录的 `font/` 子目录。
#   放这里的理由：引擎按 storage 名读文件，资源目录是它一定能访问到的地方；
#   而且它会跟着资源一起被拷进 Documents（lite 包流程里资源是整体搬家的）。
#
# 用法
#   ./tools/prepare_cjk_font.sh            # 默认从游戏自带的 APK 里取
#   ./tools/prepare_cjk_font.sh --apk <路径>
#   GAME_SRC=/path ./tools/prepare_cjk_font.sh
#
# 幂等：目标已存在且体积一致则跳过。
# =============================================================================
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GAME_SRC="${GAME_SRC:-$ROOT/【KRKR】【汉化高压】魔法使之夜}"
APK="${GAME_SRC}/模拟器/Kirikiroid2_1.3.9.apk"
FONT_NAME="DroidSansFallback.ttf"

log() { printf '\033[1m==> %s\033[0m\n' "$*"; }
die() { printf '\033[31m[ERROR] %s\033[0m\n' "$*" >&2; exit 1; }

while [ $# -gt 0 ]; do
  case "$1" in
    --apk) shift; [ $# -gt 0 ] || die "--apk 需要一个路径"; APK="$1" ;;
    --apk=*) APK="${1#*=}" ;;
    *) die "未知参数：$1（可用：--apk）" ;;
  esac
  shift
done

# 资源目录里的字体子目录（刻意用 font/ 而不是散在根上：资源根目录已经有
# 8 个 .xp3 与两个 .tjs，再堆文件不利于看清「哪些是原始资源、哪些是我们加的」）
FONT_DIR="${GAME_SRC}/font"
DEST="${FONT_DIR}/${FONT_NAME}"

[ -d "$GAME_SRC" ] || die "找不到游戏资源目录：${GAME_SRC}（可用 GAME_SRC 环境变量指定）"
[ -f "$APK" ] || die "找不到安卓模拟器 APK：$APK
它里面带着本工程要用的 CJK 字体（游戏自带的 8 个 xp3 内没有任何字体文件）。"

mkdir -p "$FONT_DIR"

if [ -f "$DEST" ]; then
  src_size="$(unzip -l "$APK" 2>/dev/null | awk '$4=="assets/'"$FONT_NAME"'" {print $1}')"
  dst_size="$(wc -c < "$DEST" | tr -d ' ')"
  if [ -n "$src_size" ] && [ "$src_size" = "$dst_size" ]; then
    log "字体已存在且体积一致，跳过：${DEST}（${dst_size} 字节）"
    exit 0
  fi
  log "字体已存在但体积不一致（现有 ${dst_size}），重新提取"
fi

log "从 APK 提取 assets/${FONT_NAME}"
unzip -o -j "$APK" "assets/${FONT_NAME}" -d "$FONT_DIR" >/dev/null
[ -f "$DEST" ] || die "提取失败：$DEST 不存在"

# 校验：必须真的是 TrueType（0x00010000 / 'true' / 'OTTO'）
magic="$(head -c 4 "$DEST" | xxd -p)"
case "$magic" in
  00010000|74727565|4f54544f) log "字体魔数校验通过：${magic}" ;;
  *) die "提取出来的不是 TrueType 字体（魔数 ${magic}），请确认 APK 版本" ;;
esac

size_h="$(du -h "$DEST" | cut -f1)"
# 注意：下面必须写 ${DEST} 而不能写 $DEST —— 紧跟全角括号时 bash 会把多字节
# 字符当成变量名的一部分，报 unbound variable。本脚本第一次运行就是这样挂的。
log "完成：${DEST}（${size_h}）"
echo ""
echo "注意：这个 font/ 目录是**我们新增的资源**，不是游戏原始内容。"
echo "      · 它必须跟着资源一起走：迁移到 Documents / 拷贝到 lite 包时都要带上；"
echo "      · 引擎侧需要在启动早期把它注册进字体系统（System.addFont / --cjk-font），"
echo "        否则中文会显示成方框 —— 注册逻辑见 patches/ 下的引擎补丁。"
