#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · 无人值守流水线（等构建 → 装 App → 冒烟 → 汇报备份）
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：初版 —— 让机器在无人值守时继续往下走，而不是停在「依赖编完」那一步。
#
# 为什么需要它
# -----------
#   本工程的推进是「长构建 → 验证 → 再决策」的循环。若没人盯着，构建一结束就停在
#   那里，第二天回来还得手工接着做。这个脚本把**不需要人判断的那几步**串起来：
#
#     阶段 A：等引擎依赖+本体编译结束（若没有在跑的构建，则自己启动一次，可续跑）
#     阶段 B：把资源打进 macOS App（--with-game，约 1 GiB）
#     阶段 C：跑冒烟脚本（自动断言 + 截图；截图失败不计入失败）
#     阶段 D：写一份结果报告 + git 备份（只 add 本工程目录）
#
#   需要人判断的地方它**不做**，只把证据留好：
#     · 「中文是出字还是方框」——需要看图，脚本只负责生成图并核对日志；
#     · 任何需要改代码的修复——留给白天。
#
# 安全性（都是刻意的）
#   · 单实例锁：同一时间只跑一个无人值守流水线，避免两个构建互相踩；
#   · 只读判断 + 只调用本仓库已有脚本，不删除任何东西；
#   · 阶段失败即停，并在报告里写清失败点与日志位置（不会反复重试烧机器）；
#   · 备份走 git_checkpoint.sh（只 add 本工程，且拒绝提交外来文件）。
#
# 用法
#   nohup ./tools/unattended_night.sh > work/logs/unattended_console.log 2>&1 &
#   ./tools/unattended_night.sh --max-wait-hours 8      # 等构建的最长时间
#   ./tools/unattended_night.sh --skip-build            # 已有产物，直接从阶段 B 开始
# 查看进度
#   tail -f work/logs/unattended_console.log
#   cat docs/UNATTENDED_REPORT.md
# =============================================================================
set -uo pipefail
# 允许非 -e：流水线要把每个阶段跑完并逐段记录成败，而不是一遇错就退出（退出就没人接着做了）。

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
LOG_DIR="$ROOT/work/logs"
LOCK="$LOG_DIR/.unattended.lock"
PIPELINE_LOG="$LOG_DIR/unattended_pipeline.log"
REPORT="$ROOT/docs/UNATTENDED_REPORT.md"
BUILD_LOG="$LOG_DIR/build_macos_outer.log"
ENGINE_LOG="$LOG_DIR/engine_macos_release.log"
ARTIFACT="$ROOT/_ref/KrKr2-Next/out/macos/release/bridge/engine_api/libengine_api.dylib"

MAX_WAIT_HOURS=8
SKIP_BUILD="no"
while [ $# -gt 0 ]; do
  case "$1" in
    --max-wait-hours) shift; [ $# -gt 0 ] || { echo '--max-wait-hours 需要一个数字' >&2; exit 2; }; MAX_WAIT_HOURS="$1" ;;
    --max-wait-hours=*) MAX_WAIT_HOURS="${1#*=}" ;;
    --skip-build) SKIP_BUILD="yes" ;;
    *) printf '未知参数：%s（可用 --max-wait-hours / --skip-build）\n' "$1" >&2; exit 2 ;;
  esac
  shift
done

mkdir -p "$LOG_DIR"

# --- 单实例锁 -----------------------------------------------------------------
if [ -f "$LOCK" ]; then
  OLD_PID="$(cat "$LOCK" 2>/dev/null || echo '')"
  if [ -n "$OLD_PID" ] && kill -0 "$OLD_PID" 2>/dev/null; then
    echo "已有无人值守流水线在运行（PID=${OLD_PID}），本次退出。"
    exit 0
  fi
  echo "发现陈旧的锁（PID=${OLD_PID:-未知} 已不在），继续。"
fi
echo $$ > "$LOCK"
trap 'rm -f "$LOCK"' EXIT

say() { printf '[%s] %s\n' "$(date '+%H:%M:%S')" "$*" | tee -a "$PIPELINE_LOG"; }
stage() { printf '\n===== %s =====\n' "$*" | tee -a "$PIPELINE_LOG"; }

# 构建是否还在跑（**统一判据**，首次判断与循环里都用它）。
# 必须包含 build_engine.sh 本身：只盯 vcpkg/cmake 会误判——它们在「依赖装完 →
# 引擎 ninja 编译」的切换间隙会瞬时不存在，那时重启会变成两个构建同操一个目录。
# 实测就因为这个漏判，同一目录上跑起了两个 ninja。
builder_alive() {
  pgrep -f "tools/build_engine.sh" >/dev/null 2>&1 \
    || pgrep -f "vcpkg install --triplet arm64-osx" >/dev/null 2>&1 \
    || pgrep -f "cmake --preset MacOS Release Config" >/dev/null 2>&1 \
    || pgrep -f "ninja" >/dev/null 2>&1
}

RESULT="未开始"
FAILURE_STAGE=""

say "无人值守流水线启动（PID=$$）"

# --- 阶段 A：等/启动 引擎构建 ---------------------------------------------------
stage '阶段 A：引擎构建'
if [ "$SKIP_BUILD" = "yes" ]; then
  say '按参数跳过构建阶段'
elif [ -f "$ARTIFACT" ]; then
  say "引擎产物已存在，跳过构建：${ARTIFACT}"
else
  # 先看有没有在跑的构建（本会话可能已经启动了一个）
  if builder_alive; then
    say '检测到已有构建在运行，转为等待它结束（不重复启动）'
  else
    say '没有在跑的构建，自己启动一次（可续跑：已编好的包不会重编）'
    nohup "$ROOT/tools/build_engine.sh" macos release >> "$BUILD_LOG" 2>&1 &
    say "已启动 build_engine.sh，PID=$!"
  fi

  DEADLINE=$(( $(date +%s) + MAX_WAIT_HOURS * 3600 ))
  POLL=0
  RESTARTS=0
  while [ ! -f "$ARTIFACT" ]; do
    NOW=$(date +%s)
    if [ "$NOW" -ge "$DEADLINE" ]; then
      say "等待超过 ${MAX_WAIT_HOURS} 小时仍未产出引擎库，停止（日志：${ENGINE_LOG}）"
      RESULT="失败"
      FAILURE_STAGE="阶段 A：等待引擎构建超时"
      break
    fi
    POLL=$((POLL + 1))

    # ★ 关键补充（实测踩到）：构建进程可能早就**死掉**了（例如 gperf 缺 autoconf、
    #   或 configure 阶段 CMake 报错），而流水线会一直空等到超时。所以每分钟确认一次
    #   “构建是否还在跑”，死了且没产物就重启（可续跑），限 3 次。
    if ! builder_alive; then
      if [ "$RESTARTS" -lt 3 ]; then
        RESTARTS=$((RESTARTS + 1))
        say "构建进程已不在且未见产物 —— 第 ${RESTARTS}/3 次重启构建（已编好的包不会重编）"
        nohup "$ROOT/tools/build_engine.sh" macos release >> "$BUILD_LOG" 2>&1 &
        sleep 30
      else
        say "已重启 3 次仍无产物，停止 —— 需人工看日志：${ENGINE_LOG}"
        RESULT="失败"
        FAILURE_STAGE="阶段 A：构建反复失败（已重启 3 次）"
        break
      fi
    fi

    # 每 10 分钟记一次心跳：包含安装计数与最新日志行，便于事后判断是否卡住
    if [ $((POLL % 10)) -eq 0 ]; then
      COUNT="$(grep -oE '^Installing [0-9]+/126' "$BUILD_LOG" 2>/dev/null | tail -1)"
      say "心跳：仍在构建（${COUNT:-未知进度}）；最后一行：$(tail -1 "$BUILD_LOG" 2>/dev/null | cut -c1-80)"
    fi
    sleep 60
  done

  if [ -f "$ARTIFACT" ]; then
    say "引擎库已产出：${ARTIFACT}"
  fi
fi

# --- 阶段 B/C/D -----------------------------------------------------------------
if [ "$RESULT" = "未开始" ] && [ -f "$ARTIFACT" ]; then
  stage '阶段 B：把资源打进 macOS App（--with-game）'
  if "$ROOT/tools/build_app.sh" macos release --with-game >> "$PIPELINE_LOG" 2>&1; then
    say 'App 构建完成'
  else
    say 'App 构建失败（见上方日志）'
    RESULT="失败"
    FAILURE_STAGE="阶段 B：build_app.sh macos --with-game"
  fi
fi

SMOKE_STATUS='未执行'
if [ "$RESULT" = "未开始" ]; then
  stage '阶段 C：macOS 冒烟（自动断言 + 截图）'
  if "$ROOT/tools/smoke_macos.sh" --wait 90 >> "$PIPELINE_LOG" 2>&1; then
    SMOKE_STATUS='全部里程碑命中'
    say '冒烟通过'
  else
    SMOKE_STATUS='有里程碑未命中（属于最需要人看的情况，见日志）'
    say '冒烟未全部通过 —— 这正是需要人判断的部分，保留证据'
  fi
  RESULT="完成"
fi

# --- 阶段 D：报告 + 备份 --------------------------------------------------------
stage '阶段 D：写报告 + git 备份'
{
  printf '# 无人值守流水线结果\n\n'
  printf -- '- 运行时间：%s\n' "$(date '+%Y-%m-%d %H:%M:%S')"
  printf -- '- 引擎库：%s\n' "$([ -f "$ARTIFACT" ] && echo '已产出' || echo '未产出')"
  printf -- '- 流水线结果：%s\n' "$RESULT"
  [ -n "$FAILURE_STAGE" ] && printf -- '- 失败阶段：%s\n' "$FAILURE_STAGE"
  printf -- '- 冒烟结果：%s\n' "$SMOKE_STATUS"
  printf '\n## 关键日志\n\n'
  printf -- '- 依赖/引擎编译：`work/logs/build_macos_outer.log`、`work/logs/engine_macos_release.log`\n'
  printf -- '- 流水线全过程：`work/logs/unattended_pipeline.log`\n'
  printf -- '- 冒烟快照：`dist/smoke/macos_smoke.log`、截图 `dist/smoke/macos_smoke.png`\n'
  printf '\n## 冒烟断言摘要（尾部 40 行）\n\n```\n'
  tail -40 "$PIPELINE_LOG" 2>/dev/null
  printf '\n```\n'
} > "$REPORT"
say "报告已写入：${REPORT}"

cp -f "$PIPELINE_LOG" "$LOG_DIR/unattended_pipeline_snapshot.log" 2>/dev/null || true
"$ROOT/tools/git_checkpoint.sh" --file "$REPORT" >/dev/null 2>&1 \
  && say '已 git 备份（提交内容为本次报告）' \
  || say 'git 备份未完成（报告文件已在磁盘上，稍后可手工提交）'

say "流水线结束：${RESULT}$([ -n "$FAILURE_STAGE" ] && echo "（${FAILURE_STAGE}）")"
