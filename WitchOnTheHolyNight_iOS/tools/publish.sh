#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · 与「飞牛同步」夹双向搬运（发布 IPA / 取回手机日志）
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：初版 —— 用户要求走「飞牛同步夹」中转：我把新 IPA 放进去（他手机下载装
#       LiveContainer），他把手机日志放进同一个夹子（我直接取来分析），省掉人工
#       来回传文件。
#
# 用法
#   ./tools/publish.sh                 # 把 dist/ 里最新的 full/lite 两个 IPA 放过去
#   ./tools/publish.sh --pull          # 取回日志（手机日志 + 面板截图）
#   ./tools/publish.sh --both          # 先发布再取回
#   SYNC_DIR=~/xxx ./tools/publish.sh  # 换同步目录（默认 ~/Documents/WitchOnTheHolyNight）
#
# 约定（重要）
#   · 我放过去的东西：dist 里**最新**的 WitchOnTheHolyNight_*.ipa 与 *-lite_*.ipa，
#     文件名保持原样（含版本号，便于区分形态）。
#   · 他放过去的东西：手机导出的日志（名字随意，含 WitchOnTheHolyNight 与 .log 即
#     可），以及可选的运行面板截图（*.png/*.jpg）。
#   · 我取回后放到 work/phone/（日志）与 work/phone/shots/（截图），避免和本机
#     macOS 的运行日志混在一起 —— 以前就因为这个误判过“macOS 也坏了”。
# =============================================================================
set -uo pipefail
# 允许非 -e：发布/取回是多步骤流程，某一步失败也要把已完成的报出来，
# 由末尾的结果与退出码体现，而不是一失败就静默中断。

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# 同步目录：优先环境变量；否则**自动探测** CloudStorage 下的飞牛同步目录
# （用户给任务改过几次名字：同步任务2 / HomeNAS …，所以不能写死一个路径）。
if [ -z "${SYNC_DIR:-}" ]; then
  SYNC_DIR="$(ls -dt "$HOME"/Library/CloudStorage/飞牛同步-* 2>/dev/null | head -1)"
  [ -n "$SYNC_DIR" ] || SYNC_DIR="$HOME/Documents/WitchOnTheHolyNight"
fi
# IPA 投放目录（用户要求）：同步夹下的 WitchOnTheHolyNight_iOS 子目录。
#   · 新包一律放这里；删旧包也只在这个子目录里做；
#   · 日志/截图仍从同步夹根目录取（手机导出习惯不变）。
IPA_DIR="$SYNC_DIR/WitchOnTheHolyNight_iOS"
mkdir -p "$IPA_DIR" 2>/dev/null
OUT_LOG_DIR="$ROOT/work/phone"
OUT_SHOT_DIR="$ROOT/work/phone/shots"

DO_PUBLISH="no"; DO_PULL="no"
case "${1:-}" in
  --pull) DO_PULL="yes" ;;
  --both) DO_PUBLISH="yes"; DO_PULL="yes" ;;
  "")     DO_PUBLISH="yes" ;;
  *) printf '未知参数：%s（可用：--pull / --both）\n' "$1" >&2; exit 2 ;;
esac

[ -d "$SYNC_DIR" ] || mkdir -p "$SYNC_DIR"
[ -d "$SYNC_DIR" ] || { echo "同步目录不可用：$SYNC_DIR" >&2; exit 1; }

# ---------------------------------------------------------------- 发布 IPA ---
if [ "$DO_PUBLISH" = "yes" ]; then
  full="$(ls -t "$ROOT"/dist/WitchOnTheHolyNight_*.ipa 2>/dev/null | head -1)"
  lite="$(ls -t "$ROOT"/dist/WitchOnTheHolyNight-lite_*.ipa 2>/dev/null | head -1)"
  [ -n "$full" ] || { echo "dist/ 里没有完整包，先构建" >&2; exit 1; }
  cp -f "$full" "$IPA_DIR/" || exit 1
  printf '  ✓ 已发布 %s (%s) → WitchOnTheHolyNight_iOS/\n' "$(basename "$full")" "$(du -h "$full" | cut -f1)"
  if [ -n "$lite" ]; then
    cp -f "$lite" "$IPA_DIR/" || exit 1
    printf '  ✓ 已发布 %s (%s) → WitchOnTheHolyNight_iOS/\n' "$(basename "$lite")" "$(du -h "$lite" | cut -f1)"
  fi
  # 顺手清理：同一形态只留最新两份，避免同步夹越积越大（只动 IPA 子目录）
  for pat in "WitchOnTheHolyNight_*.ipa" "WitchOnTheHolyNight-lite_*.ipa"; do
    # shellcheck disable=SC2012
    ls -t "$IPA_DIR"/$pat 2>/dev/null | tail -n +3 | while IFS= read -r old; do
      rm -f "$old" && printf '  · 清理旧包 %s\n' "$(basename "$old")"
    done
  done
  # 本机 dist 同样只留最新一对（用户明确要求：除同步夹外，工作区 dist 也要清）
  for pat in "WitchOnTheHolyNight_*.ipa" "WitchOnTheHolyNight-lite_*.ipa"; do
    ls -t "$ROOT"/dist/$pat 2>/dev/null | tail -n +2 | while IFS= read -r old; do
      rm -f "$old" && printf '  · 清理本机 dist 旧包 %s\n' "$(basename "$old")"
    done
  done
fi

# -------------------------------------------------------------- 取回日志 ---
if [ "$DO_PULL" = "yes" ]; then
  mkdir -p "$OUT_LOG_DIR" "$OUT_SHOT_DIR"
  n=0
  # shellcheck disable=SC2044
  while IFS= read -r f; do
    case "$(basename "$f")" in
      *old_macos*|*archive*) continue ;;   # 归档的东西不重复搬
    esac
    cp -f "$f" "$OUT_LOG_DIR/" && n=$((n + 1)) &&
      printf '  ✓ 取回日志 %s (%s)\n' "$(basename "$f")" "$(du -h "$f" | cut -f1)"
  done < <(find "$SYNC_DIR" -maxdepth 2 -type f \( -iname "*WitchOnTheHolyNight*.log" -o -iname "*.log" \) 2>/dev/null)

  while IFS= read -r f; do
    cp -f "$f" "$OUT_SHOT_DIR/" && n=$((n + 1)) &&
      printf '  ✓ 取回截图 %s\n' "$(basename "$f")"
  done < <(find "$SYNC_DIR" -maxdepth 2 -type f \( -iname "*.png" -o -iname "*.jpg" -o -iname "*.jpeg" \) 2>/dev/null)

  [ "$n" -gt 0 ] || echo "  （同步夹里暂时没有新日志/截图：${SYNC_DIR}）"
  printf '  → 存放位置：%s\n' "$OUT_LOG_DIR"
fi
