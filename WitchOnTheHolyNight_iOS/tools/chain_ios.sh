#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · iOS 段无人值守链条
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：初版 —— 与 macOS 的 unattended_night.sh 分开写，原因有二：
#   1) 不碰已经在用的 macOS 流水线（改运行中的脚本会让 bash 行为不可预测）；
#   2) iOS 的步骤不同：要合并静态库、要出两个 IPA、要过 verify_ipa.sh 自查。
#
# 阶段
#   A. 等 iOS 引擎静态库（没有在跑的构建就自己启动一次，可续跑，限 2 次重启）
#   B. build_app.sh ios release（不带资源：资源交给 build_ipa.sh 放，布局只有一处真相）
#   C. build_ipa.sh --both（full + lite）→ 每个都跑 verify_ipa.sh 自查
#   D. 写报告 + git 备份
#
# 刻意不做需要人判断的事：装机、LiveContainer 导入、看画面 —— 那些留给人。
#
# 用法
#   nohup ./tools/chain_ios.sh > work/logs/chain_ios_console.log 2>&1 &
#   ./tools/chain_ios.sh --skip-build     # 已有静态库，直接从 B 开始
# 进度
#   tail -f work/logs/chain_ios_console.log
# =============================================================================
set -uo pipefail
# 允许非 -e：链条要把每阶段跑完并逐段记录成败，而不是一遇错就退出。

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
LOG_DIR="$ROOT/work/logs"
LOCK="$LOG_DIR/.chain_ios.lock"
PIPELINE_LOG="$LOG_DIR/chain_ios_pipeline.log"
REPORT="$ROOT/docs/IOS_CHAIN_REPORT.md"
ENGINE_LOG="$LOG_DIR/engine_ios_release.log"
LIBS_DIR="$ROOT/_ref/KrKr2-Next/bridge/flutter_engine_bridge/ios/Libs"
LIB_A="$LIBS_DIR/libengine_project.a"
LIB_B="$LIBS_DIR/libengine_vendors.a"

SKIP_BUILD="no"
while [ $# -gt 0 ]; do
  case "$1" in
    --skip-build) SKIP_BUILD="yes" ;;
    *) printf '未知参数：%s（可用 --skip-build）\n' "$1" >&2; exit 2 ;;
  esac
  shift
done

mkdir -p "$LOG_DIR"

if [ -f "$LOCK" ]; then
  OLD_PID="$(cat "$LOCK" 2>/dev/null || echo '')"
  if [ -n "$OLD_PID" ] && kill -0 "$OLD_PID" 2>/dev/null; then
    echo "已有 iOS 链条在运行（PID=${OLD_PID}），本次退出。"
    exit 0
  fi
  echo "发现陈旧锁（PID=${OLD_PID:-未知} 已不在），继续。"
fi
echo $$ > "$LOCK"
trap 'rm -f "$LOCK"' EXIT

say() { printf '[%s] %s\n' "$(date '+%H:%M:%S')" "$*" | tee -a "$PIPELINE_LOG"; }
stage() { printf '\n===== %s =====\n' "$*" | tee -a "$PIPELINE_LOG"; }

# 构建是否还在跑（统一判据：必须含 build_engine.sh 本身，否则 ninja 阶段会误判）
builder_alive() {
  pgrep -f "tools/build_engine.sh" >/dev/null 2>&1 \
    || pgrep -f "vcpkg install --triplet arm64-ios" >/dev/null 2>&1 \
    || pgrep -f "cmake --preset iOS Release Config" >/dev/null 2>&1 \
    || pgrep -f "ninja" >/dev/null 2>&1
}

libs_ready() { [ -f "$LIB_A" ] && [ -f "$LIB_B" ]; }

RESULT="未开始"
FAILURE_STAGE=""
say "iOS 链条启动（PID=$$）"

# --- 阶段 A：等/启动 iOS 引擎构建 ------------------------------------------------
stage '阶段 A：iOS 引擎静态库'
if [ "$SKIP_BUILD" = "yes" ]; then
  say '按参数跳过构建阶段'
elif libs_ready; then
  say '静态库已存在，跳过构建阶段'
else
  if builder_alive; then
    say '检测到 iOS 构建在运行，转为等待（不重复启动）'
  else
    say '没有在跑的 iOS 构建，启动一次（可续跑：已编好的包不重编）'
    export PATH="/opt/homebrew/opt/libtool/libexec/gnubin:/opt/homebrew/opt/bison/bin:/opt/homebrew/bin:$PATH"
    export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"
    nohup "$ROOT/tools/build_engine.sh" ios release >> "$ENGINE_LOG" 2>&1 &
    say "已启动 build_engine.sh ios，PID=$!"
  fi

  RESTARTS=0
  POLL=0
  DEADLINE=$(( $(date +%s) + 10 * 3600 ))   # 最多等 10 小时
  while ! libs_ready; do
    if [ "$(date +%s)" -ge "$DEADLINE" ]; then
      say '等待超过 10 小时仍无 iOS 静态库，停止'
      RESULT="失败"; FAILURE_STAGE="阶段 A：等待 iOS 构建超时"
      break
    fi
    POLL=$((POLL + 1))
    if ! builder_alive; then
      if [ "$RESTARTS" -lt 2 ]; then
        RESTARTS=$((RESTARTS + 1))
        say "构建进程已不在且未见静态库 —— 第 ${RESTARTS}/2 次重启（已编好的包不重编）"
        export PATH="/opt/homebrew/opt/libtool/libexec/gnubin:/opt/homebrew/opt/bison/bin:/opt/homebrew/bin:$PATH"
        export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"
        nohup "$ROOT/tools/build_engine.sh" ios release >> "$ENGINE_LOG" 2>&1 &
        sleep 30
      else
        say "已重启 2 次仍无静态库，停止 —— 需人工看日志：${ENGINE_LOG}"
        RESULT="失败"; FAILURE_STAGE="阶段 A：构建反复失败"
        break
      fi
    fi
    # 每 10 分钟一次心跳：安装计数 + 最新日志行，便于判断是否卡住
    if [ $((POLL % 10)) -eq 0 ]; then
      COUNT="$(ls "$ROOT/_ref/KrKr2-Next/out/ios/release/vcpkg_installed/arm64-ios/share" 2>/dev/null | wc -l | tr -d ' ')"
      say "心跳：arm64-ios 已装 ${COUNT:-?} 个包；最后一行：$(tail -1 "$ENGINE_LOG" 2>/dev/null | cut -c1-80)"
    fi
    sleep 60
  done
  libs_ready && say 'iOS 静态库已就绪（libengine_project.a + libengine_vendors.a）'
fi

# --- 阶段 B：构建 iOS App -------------------------------------------------------
if [ "$RESULT" = "未开始" ] && libs_ready; then
  stage '阶段 B：构建 iOS App（不带资源，资源交给 build_ipa 放）'
  export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"
  if "$ROOT/tools/build_app.sh" ios release >> "$PIPELINE_LOG" 2>&1; then
    say 'iOS App 构建完成'
  else
    say 'iOS App 构建失败（见上方日志）'
    RESULT="失败"; FAILURE_STAGE="阶段 B：build_app.sh ios"
  fi
fi

# --- 阶段 C：出双 IPA + 自查 ----------------------------------------------------
IPA_SUMMARY='未执行'
if [ "$RESULT" = "未开始" ]; then
  stage '阶段 C：出双 IPA（full + lite）并逐个自查'
  if "$ROOT/tools/build_ipa.sh" --both >> "$PIPELINE_LOG" 2>&1; then
    IPA_SUMMARY='两个 IPA 都已产出'
  else
    IPA_SUMMARY='出包过程有失败（见日志）'
  fi
  # 无论出包是否报错，只要有产物就逐个自查（自查结果比“脚本返回码”更有信息量）
  for f in "$ROOT"/dist/*.ipa; do
    [ -f "$f" ] || continue
    if "$ROOT/tools/verify_ipa.sh" "$f" >> "$PIPELINE_LOG" 2>&1; then
      say "自查通过：$(basename "$f")"
    else
      say "自查有问题：$(basename "$f")（见日志；这属于最需要人看的情况）"
    fi
  done
  RESULT="完成"
fi

# --- 阶段 D：报告 + 备份 --------------------------------------------------------
stage '阶段 D：写报告 + git 备份'
{
  printf '# iOS 段无人值守结果\n\n'
  printf -- '- 运行时间：%s\n' "$(date '+%Y-%m-%d %H:%M:%S')"
  printf -- '- 静态库：%s\n' "$(libs_ready && echo '已就绪' || echo '未就绪')"
  printf -- '- 链条结果：%s\n' "$RESULT"
  [ -n "$FAILURE_STAGE" ] && printf -- '- 失败阶段：%s\n' "$FAILURE_STAGE"
  printf -- '- IPA：%s\n' "$IPA_SUMMARY"
  printf '\n## 产物\n\n'
  for f in "$ROOT"/dist/*.ipa; do
    [ -f "$f" ] || continue
    printf -- '- `%s`（%s）\n' "${f##*/}" "$(du -h "$f" | cut -f1)"
  done
  printf '\n## 关键日志\n\n'
  printf -- '- 引擎构建：`work/logs/engine_ios_release.log`\n'
  printf -- '- 链条全程：`work/logs/chain_ios_pipeline.log`\n'
  printf '\n## 尾部摘要（最后 30 行）\n\n```\n'
  tail -30 "$PIPELINE_LOG" 2>/dev/null
  printf '\n```\n'
} > "$REPORT"
say "报告已写入：${REPORT}"

"$ROOT/tools/git_checkpoint.sh" --file "$REPORT" >/dev/null 2>&1 \
  && say '已 git 备份（提交内容为本次报告）' \
  || say 'git 备份未完成（报告已在磁盘上，稍后可手工提交）'

say "iOS 链条结束：${RESULT}$([ -n "$FAILURE_STAGE" ] && echo "（${FAILURE_STAGE}）")"
