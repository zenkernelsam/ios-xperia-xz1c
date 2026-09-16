#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · 一键跑全部测试
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：初版 —— 把三套测试收成一个入口，免得「记得跑哪一个」。
#
# 三套测试各自解决什么（都针对**已经真实踩过**的失败类型）
# ------------------------------------------------------
#   1. **Python（tools/tests/test_xp3_tool.py）**：把 P0 的三条地基事实钉成断言
#      （XP3 可逆、脚本是 UTF-16LE、`.tft` 是 2870 字形的日文集），
#      并回归解密语义里那个「重复查表」的坑。
#   2. **脚本（tools/tests/test_scripts.sh）**：静态守门（语义/兼容性/严格模式）
#      + 参数拒绝路径 + 沙箱里真跑 prepare_cjk_font.sh 的功能与幂等。
#   3. **Dart（app/test）**：资源定位与迁移、日志分级与轮转、坐标换算、
#      以及引擎启动顺序与**帧通路降级**（用假桥注入）。
#
# 用法
#   ./tools/test_all.sh              # 全部（Python 抽样 400 条，约 1-2 分钟）
#   ./tools/test_all.sh --full-data  # Python 做全量校验（8908 条 / 1 GiB，较慢）
#   ./tools/test_all.sh --fast       # 跳过 Python 的抽查（只跑纯函数部分）
# =============================================================================
# 允许非 -e：这是**测试汇总**脚本，必须把三套都跑完再统一报结果。
# 一遇失败就退出的话，你就只能一次修一个问题，看不到全局。
set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"

SAMPLE=400
MODE=""
for arg in "$@"; do
  case "$arg" in
    --full-data) SAMPLE=0 ;;
    --fast) MODE="fast" ;;
    *) printf '未知参数：%s（可用 --full-data / --fast）\n' "$arg" >&2; exit 1 ;;
  esac
done

FAILED=()
run() {
  local name="$1"; shift
  printf '\n\033[1m▶ %s\033[0m\n' "$name"
  if "$@"; then
    printf '\033[32m✔ %s 通过\033[0m\n' "$name"
  else
    printf '\033[31m✘ %s 失败\033[0m\n' "$name"
    FAILED+=("$name")
  fi
}

# --- 1) Python：XP3 工具链 ----------------------------------------------------
if [ "$MODE" = "fast" ]; then
  # --fast：把 GAME_SRC 指到不存在的位置 → 依赖真实数据的用例自动 skip，
  # 只跑纯函数部分（magic 嗅探、编码探测）。
  # 注意不要改 WON_SAMPLE：在 Python 测试里 0 表示“全量”，不是“不做”。
  export GAME_SRC="$ROOT/__no_data__"
  run 'XP3 工具链测试（纯函数部分）' \
    python3 "$ROOT/tools/tests/test_xp3_tool.py"
else
  export WON_SAMPLE="$SAMPLE"
  run "XP3 工具链测试（抽查 ${SAMPLE} 条/归档）" \
    python3 "$ROOT/tools/tests/test_xp3_tool.py"
fi

# --- 2) Shell 脚本 ------------------------------------------------------------
run '脚本冒烟测试（静态守门 + 沙箱功能 + 幂等）' \
  bash "$ROOT/tools/tests/test_scripts.sh"

# --- 3) Dart / Flutter -------------------------------------------------------
run 'flutter analyze（静态分析须全绿）' \
  bash -c "cd '$ROOT/app' && flutter analyze"
run 'flutter test（单元与烟雾测试）' \
  bash -c "cd '$ROOT/app' && flutter test"

# --- 汇总 ---------------------------------------------------------------------
printf '\n\033[1m========================================\033[0m\n'
if [ ${#FAILED[@]} -eq 0 ]; then
  printf '\033[32m全部套件通过 ✓\033[0m\n'
  exit 0
fi
printf '\033[31m有套件失败：\033[0m\n'
for f in "${FAILED[@]}"; do printf '  · %s\n' "$f"; done
exit 1
