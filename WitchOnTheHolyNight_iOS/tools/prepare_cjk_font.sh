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
# 本脚本做两件事（都幂等）：
#   1. 从游戏自带的安卓 APK 里取出 assets/DroidSansFallback.ttf → <game>/font/
#   2. 在 <game>/Kirikiroid2Preference.xml 里写入 default_font 指向它
#      （合并式写入，不覆盖文件里已有的其它设置，改动前先备份）
#
# 用法
#   ./tools/prepare_cjk_font.sh            # 默认从游戏自带的 APK 里取
#   ./tools/prepare_cjk_font.sh --apk <路径>
#   GAME_SRC=/path ./tools/prepare_cjk_font.sh
#
# 幂等性：字体已存在且体积一致→跳过提取；偏好项已正确→不改文件。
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

# 注意：这里**不能**用 exit 0 提前退出 —— 第二步（写偏好文件）还没做。
# 第一版就是这么写的，结果「字体已存在」时会静默跳过字体注册，
# 表现成「脚本说成功、游戏里却还是方框字」。
NEED_EXTRACT="yes"
if [ -f "$DEST" ]; then
  src_size="$(unzip -l "$APK" 2>/dev/null | awk '$4=="assets/'"$FONT_NAME"'" {print $1}')"
  dst_size="$(wc -c < "$DEST" | tr -d ' ')"
  if [ -n "$src_size" ] && [ "$src_size" = "$dst_size" ]; then
    log "字体已存在且体积一致，跳过提取：${DEST}（${dst_size} 字节）"
    NEED_EXTRACT="no"
  else
    log "字体已存在但体积不一致（现有 ${dst_size}），重新提取"
  fi
fi

if [ "$NEED_EXTRACT" = "yes" ]; then
  log "从 APK 提取 assets/${FONT_NAME}"
  unzip -o -j "$APK" "assets/${FONT_NAME}" -d "$FONT_DIR" >/dev/null
  [ -f "$DEST" ] || die "提取失败：${DEST} 不存在"

  # 校验：必须真的是 TrueType（0x00010000 / 'true' / 'OTTO'）
  magic="$(head -c 4 "$DEST" | xxd -p)"
  case "$magic" in
    00010000|74727565|4f54544f) log "字体魔数校验通过：${magic}" ;;
    *) die "提取出来的不是 TrueType 字体（魔数 ${magic}），请确认 APK 版本" ;;
  esac
fi

size_h="$(du -h "$DEST" | cut -f1)"
# 注意：下面必须写 ${DEST} 而不能写 $DEST —— 紧跟全角括号时 bash 会把多字节
# 字符当成变量名的一部分，报 unbound variable。本脚本第一次运行就是这样挂的。
log "完成：${DEST}（${size_h}）"

# --- 第二步：写「每种游戏自己的偏好」告诉引擎用这个字体 -------------------------
#
# 为什么不需要改引擎代码（这一点当初判断错了，源码查清后更正）：
#   引擎的字体链在 cpp/core/visual/FontImpl.cpp 的 TVPInitFontNames() 里，顺序是
#     1. 每种游戏的偏好配置 default_font（**第一优先，命中即 break**）
#     2. App 路径下的 default.ttf/.ttc/.otf/.otc
#     3. Windows: msyh/simhei；macOS: PingFang.ttc…；iOS: 走 CoreText 取系统字体
#   而这份「每种游戏的偏好」文件名是 Kirikiroid2Preference.xml，
#   由 EngineLoop::StartupFrom() 在启动时自动加载（取的是启动路径的所在目录）。
#   于是把 default_font 指向我们的字体即可 —— 它同时还是**唯一**被枚举的字体，
#   因此 TVPDefaultFontName（= 最后枚举到的字体，FontImpl.cpp:357）也会指向它，
#   游戏请求的 Windows 字体名（MS ゴシック 等）在本机不存在时会回退到它。
#
#   附带收益：这条链会 break，于是 iOS 上「优先取 Hiragino Sans（日文）」那段
#   不会被触发 —— 日文字体对简体字（为/这/孩）覆盖不全，正是我们要避开的。
PREF_FILE="${GAME_SRC}/Kirikiroid2Preference.xml"
FONT_REL="font/${FONT_NAME}"

if ! command -v python3 >/dev/null 2>&1; then
  log "警告：没有 python3，跳过偏好文件写入。请手工创建 ${PREF_FILE}："
  printf '    <Item key="default_font" value="%s"/>\n' "${FONT_REL}"
else
  python3 - "$PREF_FILE" "$FONT_REL" <<'PY'
import sys, os
import xml.etree.ElementTree as ET

path, font_rel = sys.argv[1], sys.argv[2]
WANTED = {"default_font": font_rel}

def build_root():
    root = ET.Element("GlobalPreference")
    return root

if os.path.exists(path):
    try:
        tree = ET.parse(path)
        root = tree.getroot()
        if root is None or root.tag != "GlobalPreference":
            print(f"!! 现有 {path} 根节点不是 <GlobalPreference>，为安全起见不修改")
            print(f"   请手工加入：<Item key=\"default_font\" value=\"{font_rel}\"/>")
            sys.exit(2)
    except Exception as err:
        print(f"!! 解析 {path} 失败（{err}），为安全起见不修改")
        sys.exit(2)
else:
    root = build_root()

changed = []
for key, value in WANTED.items():
    found = None
    for item in root.findall("Item"):
        if item.get("key") == key:
            found = item
            break
    if found is None:
        ET.SubElement(root, "Item", {"key": key, "value": value})
        changed.append(f"新增 {key}={value}")
    elif found.get("value") != value:
        changed.append(f"更新 {key}: {found.get('value')} → {value}")
        found.set("value", value)

if not changed:
    print("偏好文件已是最新，无需改动")
    sys.exit(0)

# 保留声明与缩进；写前先备份（这个文件可能还有别的设置）
if os.path.exists(path):
    backup = path + ".bak"
    with open(path, "r", encoding="utf-8") as src, open(backup, "w", encoding="utf-8") as dst:
        dst.write(src.read())
    print(f"已备份原文件 → {backup}")

tree = ET.ElementTree(root)
ET.indent(tree, space="  ")
tree.write(path, encoding="utf-8", xml_declaration=True)
print("偏好文件已写入：")
for line in changed:
    print("  · " + line)
PY
fi

log "完成。这一步之后："
echo "    资源目录里应当有 font/${FONT_NAME}"
echo "    以及记录 default_font 指针的 Kirikiroid2Preference.xml"
echo "    两者都要跟着资源一起走（迁移到 Documents / 拷进 lite 包）。"
