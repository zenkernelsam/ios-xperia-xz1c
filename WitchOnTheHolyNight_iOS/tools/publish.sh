#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · 与「飞牛同步」夹双向搬运（发布 IPA / 取回手机日志）
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：v3 —— 依据 CodeReview 的审查结论重写（修复 3 个高危 + 4 个中危 + 4 个低危）：
#   H1 探测不到飞牛目录时不再静默回落到本地假目录，直接报错退出；
#   H2 失败不再被吞（FAIL 计数 + 末尾统一非 0），--both 时"没有包"也不再连坐跳过取回；
#   H3 清理改为按**版本号**排序（sort -rV），不再按 mtime（曾误删版本更高的包）；
#   M1 取回不再用 -maxdepth 2 扫全夹（会把兄弟项目日志与 .Trash 截图抓回来），
#      改为只扫两个白名单目录的 depth 1；
#   M2 取回幂等（cmp -s 相同则跳过），并把计数改为真实新增数；
#   M3 发布改为"临时名 + 尺寸校验 + 同目录原子改名"，校验通过才清理；dist 保留 2 份；
#   M4 选"最新包"也改为按版本号（避免同 mtime 时结果不确定）；
#   L1 只接受一个参数；L2 缺 lite 会告警；L4 加互斥锁。
#
# 用法
#   ./tools/publish.sh                 # 把 dist/ 里最新的 full/lite 两个 IPA 放过去
#   ./tools/publish.sh --pull          # 取回日志（手机日志 + 面板截图）
#   ./tools/publish.sh --both          # 先发布再取回
#   SYNC_DIR=~/xxx ./tools/publish.sh  # 换同步目录（默认自动探测 CloudStorage/飞牛同步-*）
#
# 目录约定（重要）
#   · IPA 一律投放到 <同步夹>/WitchOnTheHolyNight_iOS/，删旧包也只在该子目录内进行；
#   · 日志/截图仍从 **同步夹根目录** 取（手机导出习惯不变），同时也兼容放进 IPA 子目录。
# =============================================================================
set -uo pipefail
# 允许非 -e：发布/取回是多步骤流程，某一步失败也要把已完成的报出来，
# 由末尾的 FAIL 计数与退出码体现，而不是一失败就静默中断。

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DO_PUBLISH="no"; DO_PULL="no"

if [ $# -gt 1 ]; then
  printf '只接受一个参数（收到 %s 个）：--pull / --both / 不带参数\n' "$#" >&2
  exit 2
fi
case "${1:-}" in
  --pull) DO_PULL="yes" ;;
  --both) DO_PUBLISH="yes"; DO_PULL="yes" ;;
  "")     DO_PUBLISH="yes" ;;
  *) printf '未知参数：%s（可用：--pull / --both）\n' "$1" >&2; exit 2 ;;
esac

# ---------------------------------------------------------------- 同步目录 ---
# 探测不到就**报错退出**（H1）：绝不静默回落到本地目录，否则包会写进手机看不到的地方。
if [ -z "${SYNC_DIR:-}" ]; then
  SYNC_DIR="$(ls -dt "$HOME"/Library/CloudStorage/飞牛同步-* 2>/dev/null | head -1)"
  if [ -z "$SYNC_DIR" ]; then
    printf '找不到飞牛同步目录（%s/Library/CloudStorage/飞牛同步-*）\n' "$HOME" >&2
    printf '请先启动同步客户端，或用 SYNC_DIR=/path/to/同步夹 显式指定\n' >&2
    exit 1
  fi
fi
[ -d "$SYNC_DIR" ] || { printf '同步目录不存在：%s\n' "$SYNC_DIR" >&2; exit 1; }
printf '  同步目录：%s\n' "$SYNC_DIR"

# IPA 投放目录（用户要求）：同步夹下的 WitchOnTheHolyNight_iOS 子目录
IPA_DIR="$SYNC_DIR/WitchOnTheHolyNight_iOS"
OUT_LOG_DIR="$ROOT/work/phone"
OUT_SHOT_DIR="$ROOT/work/phone/shots"
FAIL=0

# 互斥锁（L4）：无人值守与手工同时跑时，A 的删除可能干掉 B 正在写的目标
LOCK_DIR="$ROOT/work/.publish.lock"
if ! mkdir "$LOCK_DIR" 2>/dev/null; then
  printf '  另一个 publish 实例正在运行（%s）；若确认没有，可删除该目录后重试\n' \
    "$LOCK_DIR" >&2
  exit 1
fi
trap 'rmdir "$LOCK_DIR" 2>/dev/null' EXIT

# 按**版本号**取最新（M4：同 mtime 时 ls -t 的结果不确定）
# 用法：newest_version_ipa <目录> <glob>；输出绝对路径（无匹配则空）
newest_version_ipa() {
  ls -1 "$1"/$2 2>/dev/null \
    | awk -F_ '{v=$NF; sub(/\.ipa$/,"",v); printf "%s\t%s\n", v, $0}' \
    | sort -k1,1 -rV | head -1 | cut -f2-
}

# ---------------------------------------------------------------- 发布 IPA ---
if [ "$DO_PUBLISH" = "yes" ]; then
  full="$(newest_version_ipa "$ROOT/dist" "WitchOnTheHolyNight_*.ipa")"
  lite="$(newest_version_ipa "$ROOT/dist" "WitchOnTheHolyNight-lite_*.ipa")"

  if [ -z "$full" ] && [ -z "$lite" ]; then
    printf '  ✗ dist/ 里没有任何 IPA，先构建（本轮不清理任何旧包）\n' >&2
    FAIL=$((FAIL + 1))
  else
    if [ -z "$full" ]; then
      printf '  ⚠ dist/ 里没有完整包，本次只发布 lite\n' >&2
      FAIL=$((FAIL + 1))
    fi
    [ -n "$lite" ] || printf '  ⚠ dist/ 里没有 lite 包，本次只发布完整包\n' >&2

    if ! mkdir -p "$IPA_DIR"; then
      printf '  ✗ 无法创建投放目录：%s\n' "$IPA_DIR" >&2
      FAIL=$((FAIL + 1))
    else
      # M3：临时名 + 尺寸校验 + 同目录原子改名；只有全部成功才清理旧包
      cp_ok="yes"
      for src in "$full" "$lite"; do
        [ -n "$src" ] || continue
        base="$(basename "$src")"
        tmp="$IPA_DIR/.staging-$$-$base"
        if cp -f "$src" "$tmp" && \
           [ "$(stat -f%z "$src")" = "$(stat -f%z "$tmp")" ]; then
          mv -f "$tmp" "$IPA_DIR/$base"
          printf '  ✓ 已发布 %s (%s) → WitchOnTheHolyNight_iOS/\n' \
            "$base" "$(du -h "$src" | cut -f1)"
        else
          printf '  ✗ 发布失败或不完整（已放弃本轮清理）：%s\n' "$base" >&2
          rm -f "$tmp"
          cp_ok="no"; FAIL=$((FAIL + 1))
        fi
      done

      if [ "$cp_ok" = "yes" ]; then
        # 钉住回退版本：dist/.keep 里每行一个版本号（如 1.0.48），
        # 对应 `*_<版本>.ipa` 在任何清理里都不删。曾把用户要留的包
        # 当「旧包」清掉 —— 回退源一没，真机上连对照组都没有。
        KEEP_FILE="$ROOT/dist/.keep"
        is_pinned() { # 参数：basename；命中钉住版本返回 0
          local base="$1" v
          [ -f "$KEEP_FILE" ] || return 1
          while IFS= read -r v; do
            v="${v%%#*}"; v="$(printf '%s' "$v" | tr -d '[:space:]')"
            [ -n "$v" ] || continue
            case "$base" in *"_$v.ipa") return 0 ;; esac
          done < "$KEEP_FILE"
          return 1
        }
        # 清理：只动 IPA 子目录，按**版本号**保留最新两份（H3），
        # 并且显式排除本轮刚发布的文件与钉住版本（防呆）。
        for pat in "WitchOnTheHolyNight_*.ipa" "WitchOnTheHolyNight-lite_*.ipa"; do
          ls -1 "$IPA_DIR"/$pat 2>/dev/null \
            | awk -F_ '{v=$NF; sub(/\.ipa$/,"",v); printf "%s\t%s\n", v, $0}' \
            | sort -k1,1 -rV | tail -n +3 | cut -f2- \
            | while IFS= read -r old; do
                ob="$(basename "$old")"
                case " $(basename "${full:-/nonexistent}") $(basename "${lite:-/nonexistent}") " in
                  *" $ob "*) continue ;;
                esac
                if is_pinned "$ob"; then
                  printf '  · 钉住保留 %s\n' "$ob"; continue
                fi
                rm -f "$old" && printf '  · 清理旧包 %s\n' "$ob"
              done
        done
        # 本机 dist 保留最新两份（M3：它是唯一的回滚源，不能只留一份）
        for pat in "WitchOnTheHolyNight_*.ipa" "WitchOnTheHolyNight-lite_*.ipa"; do
          ls -1 "$ROOT"/dist/$pat 2>/dev/null \
            | awk -F_ '{v=$NF; sub(/\.ipa$/,"",v); printf "%s\t%s\n", v, $0}' \
            | sort -k1,1 -rV | tail -n +3 | cut -f2- \
            | while IFS= read -r old; do
                ob="$(basename "$old")"
                if is_pinned "$ob"; then
                  printf '  · 钉住保留本机 %s\n' "$ob"; continue
                fi
                rm -f "$old" && printf '  · 清理本机 dist 旧包 %s\n' "$ob"
              done
        done
      fi
    fi
  fi
fi

# -------------------------------------------------------------- 取回日志 ---
if [ "$DO_PULL" = "yes" ]; then
  mkdir -p "$OUT_LOG_DIR" "$OUT_SHOT_DIR"
  n=0
  # M1：不用 -maxdepth 2 扫全夹（会把兄弟项目的日志与 .Trash 截图抓回来），
  #     只扫两个白名单目录的 depth 1；隐藏文件（.DS_Store 等）跳过。
  pull_one() { # 参数：源文件、目标目录、是否图片
    src="$1"; dst_dir="$2"; is_img="$3"
    base="$(basename "$src")"
    case "$base" in
      .*) return 0 ;;
      *old_macos*|*archive*) return 0 ;;
    esac
    dst="$dst_dir/$base"
    if [ -f "$dst" ] && cmp -s "$src" "$dst"; then
      printf '  = 无变化 %s\n' "$base"
      return 0
    fi
    if cp -f "$src" "$dst"; then
      n=$((n + 1))
      if [ "$is_img" = "yes" ]; then
        printf '  ✓ 取回截图 %s\n' "$base"
      else
        printf '  ✓ 取回日志 %s (%s)\n' "$base" "$(du -h "$src" | cut -f1)"
      fi
    else
      printf '  ✗ 取回失败 %s\n' "$base" >&2
      FAIL=$((FAIL + 1))
    fi
  }

  for d in "$SYNC_DIR" "$IPA_DIR"; do
    [ -d "$d" ] || continue
    while IFS= read -r f; do
      [ -n "$f" ] && pull_one "$f" "$OUT_LOG_DIR" "no"
    done < <(find "$d" -maxdepth 1 -type f -iname "*.log" 2>/dev/null)
    while IFS= read -r f; do
      [ -n "$f" ] && pull_one "$f" "$OUT_SHOT_DIR" "yes"
    done < <(find "$d" -maxdepth 1 -type f \( -iname "*.png" -o -iname "*.jpg" -o -iname "*.jpeg" \) 2>/dev/null)
  done

  [ "$n" -gt 0 ] || printf '  （没有新日志/截图，或与本地完全相同）\n'
  printf '  → 存放位置：%s\n' "$OUT_LOG_DIR"
fi

if [ "$FAIL" -gt 0 ]; then
  printf '完成，但有 %d 个失败项（详见上面的 ✗ 行）\n' "$FAIL" >&2
  exit 1
fi
