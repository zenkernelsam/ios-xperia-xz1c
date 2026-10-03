#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · macOS 端到端冒烟（自动启动 + 断言 + 截图）
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：初版 —— 把「先跑 macOS 看卡在哪」这件事从手工变成一条命令。
#
# 为什么要自动化这一步
# ------------------
#   本工程唯一还没验证的大问题是「这份游戏数据能否被 krkr2 系引擎吃下」，
#   而它的表现全是静默的（黑屏/不动/方框字）。手工验证要：装应用、看界面、
#   翻 Documents 里的日志、截图对字 —— 每次改动都要重来一遍。
#
#   这里做三件事：
#     1. **启动 App 并等它自己写日志**（日志是唯一可靠的证据，界面可能只是黑着）；
#     2. **断言启动里程碑**：引擎启动状态、帧通路、资源定位、字体就绪；
#     3. **自动截图**：判定「中文是出字还是方框」——这是 P0 报告里唯一尚未实测的结论。
#
# 用法
#   ./tools/smoke_macos.sh                 # 默认启动并等 45 秒
#   ./tools/smoke_macos.sh --wait 90       # 加载慢时多等
#   ./tools/smoke_macos.sh --no-launch     # 只分析已有日志（App 已在跑）
#   ./tools/smoke_macos.sh --app /path/X.app
# 退出码：0 = 里程碑全部命中；1 = 有缺失（并打印日志尾部与截图路径）
# =============================================================================
set -uo pipefail
# 允许非 -e：这是**诊断/冒烟**脚本，要把「哪一步没走到」都查完再报，而不是一遇错就退。

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUNDLE_ID="${BUNDLE_ID:-com.local.witchontheholynight}"
APP_NAME="witchontheholynight"
WAIT_SECONDS=45
LAUNCH="yes"
APP=""
OUT_DIR="$ROOT/dist/smoke"

while [ $# -gt 0 ]; do
  case "$1" in
    --wait) shift; [ $# -gt 0 ] || { echo '--wait 需要一个秒数' >&2; exit 2; }; WAIT_SECONDS="$1" ;;
    --wait=*) WAIT_SECONDS="${1#*=}" ;;
    --no-launch) LAUNCH="no" ;;
    --app) shift; [ $# -gt 0 ] || { echo '--app 需要一个路径' >&2; exit 2; }; APP="$1" ;;
    --app=*) APP="${1#*=}" ;;
    *) printf '未知参数：%s（可用 --wait / --no-launch / --app）\n' "$1" >&2; exit 2 ;;
  esac
  shift
done

log() { printf '\033[1m==> %s\033[0m\n' "$*"; }
note() { printf '    %s\n' "$*"; }

# --- 定位 .app ----------------------------------------------------------------
if [ -z "$APP" ]; then
  APP="$(find "$ROOT/app/build/macos" -maxdepth 4 -name "*.app" -type d 2>/dev/null | head -1)"
fi
if [ -z "$APP" ] || [ ! -d "$APP" ]; then
  log '找不到 macOS 构建产物'
  note '先执行：./tools/build_engine.sh macos && ./tools/build_app.sh macos --with-game'
  exit 2
fi
log "App：${APP}"

# --- 定位日志（沙箱容器优先，其次普通 Documents）-------------------------------
CONTAINER_LOG="$HOME/Library/Containers/$BUNDLE_ID/Data/Documents/WitchOnTheHolyNight-debug.log"
PLAIN_LOG="$HOME/Documents/WitchOnTheHolyNight-debug.log"

find_log() {
  if [ -f "$CONTAINER_LOG" ]; then printf '%s' "$CONTAINER_LOG"; return; fi
  if [ -f "$PLAIN_LOG" ]; then printf '%s' "$PLAIN_LOG"; return; fi
  # 兜底：容器目录存在但日志还没建
  if [ -d "$(dirname "$CONTAINER_LOG")" ]; then printf '%s' "$CONTAINER_LOG"; return; fi
  printf '%s' "$CONTAINER_LOG"
}
LOG_PATH="$(find_log)"
log "日志：${LOG_PATH}"

# --- 启动（可选）--------------------------------------------------------------
if [ "$LAUNCH" = "yes" ]; then
  # 关键（实测踩到）：`open` 遇到同 bundle id **已在运行**时，只会「激活旧实例」，
  # 并不会启动新进程。于是新日志里只会出现生命周期事件（inactive/resumed），
  # 一条启动日志都没有 —— 很容易被误判成「App 起不来」。
  # 所以先杀干净，再用 -n 强制新实例。
  # 用 `pkill -x`（按进程名精确匹配）而不是 `-f`（整条命令行）：
  # 后者会把「命令行里含该字符串的其它进程」（包括我自己的 shell）一起干掉。
  APP_NAME="$(basename "$APP" .app)"
  if pgrep -x "$APP_NAME" >/dev/null 2>&1; then
    note "发现已在运行的旧实例，先退出它（否则 open 只会激活旧实例）"
    pkill -x "$APP_NAME" >/dev/null 2>&1 || true
    sleep 2
  fi

  if [ -f "$LOG_PATH" ]; then
    mv "$LOG_PATH" "$LOG_PATH.prev" 2>/dev/null || true
    note "已把上一轮日志挪到 ${LOG_PATH##*/}.prev（保证本次判定只看新日志）"
  fi
  # [patchset 0025 增补] 不用 `open`：LaunchServices 启动的进程在本机
  # （VM + Apple Paravirtual GPU）上 eglGetDisplay 恒返回 EGL_NO_DISPLAY，
  # 而同一二进制直接 exec 则完全正常 —— VM 的 GPU 策略对 launchd 拉起的
  # 应用做了限制。冒烟只看引擎行为，直接 exec 等价且更可控。
  BIN="$APP/Contents/MacOS/$(basename "$APP" .app)"
  [ -x "$BIN" ] || { log "启动失败（找不到可执行文件 $BIN）"; exit 2; }
  log '启动 App（直接 exec，绕开 LaunchServices GPU 限制）'
  "$BIN" >/dev/null 2>&1 &
  SMOKE_PID=$!
  log "等待 ${WAIT_SECONDS} 秒，让它把日志写完"
  sleep "$WAIT_SECONDS"
  kill "$SMOKE_PID" >/dev/null 2>&1 || true
fi

if [ ! -f "$LOG_PATH" ]; then
  log '没有找到日志文件 —— App 可能没起来，或 Documents 路径与预期不同'
  note "已尝试：$CONTAINER_LOG"
  note "        $PLAIN_LOG"
  note '提示：日志写盘依赖 Info.plist 的 UIFileSharingEnabled 与 Documents 目录；'
  note '      macOS 上如果 App 带沙箱，Documents 在 ~/Library/Containers/<bundle-id>/Data/Documents'
  exit 1
fi

# --- 断言：里程碑 -------------------------------------------------------------
mkdir -p "$OUT_DIR"
SNAPSHOT="$OUT_DIR/macos_smoke.log"
cp -f "$LOG_PATH" "$SNAPSHOT" 2>/dev/null || true

FAILS=0
expect() { # 描述 模式
  local desc="$1" pattern="$2"
  if grep -q -- "$pattern" "$LOG_PATH"; then
    printf '  \033[32m✓\033[0m %s\n' "$desc"
  else
    printf '  \033[31m✗\033[0m %s（日志里没有：%s）\n' "$desc" "$pattern"
    FAILS=$((FAILS + 1))
  fi
}
forbid() { # 描述 模式
  local desc="$1" pattern="$2"
  if grep -q -- "$pattern" "$LOG_PATH"; then
    printf '  \033[31m✗\033[0m %s（日志里出现了：%s）\n' "$desc" "$pattern"
    FAILS=$((FAILS + 1))
  else
    printf '  \033[32m✓\033[0m %s\n' "$desc"
  fi
}

log '断言启动里程碑'
expect '日志系统已就绪' '日志已就绪'
expect '引擎 FFI 可用' 'FFI 可用=true'
expect '资源目录已命中' '命中资源目录'
expect 'CJK 字体已就位' 'CJK 字体就位'
expect '字体偏好已生效' '字体偏好已生效'
expect 'engine_create 成功' 'engine_create 返回=0'
# 注意（审查指出）：不能只 grep 'engine_open_game_async' —— 引擎自己启动期也会往同一份
# 日志里写 'engine_open_game_async: queued startup' / 'worker started'，
# 即使我们的调用返回非 0，这条断言也会“假通过”。所以要带上返回码。
expect '打开游戏目录成功' 'engine_open_game_async.*返回=0 OK'
expect '引擎启动状态=成功' '启动状态=成功'
expect '已选定帧通路' '帧通路='
expect '启动完成' '启动完成：帧通路='

log '反例检查（这些出现就说明有问题）'
forbid '未出现「资源未找到」' '资源未找到'
forbid '未出现「引擎不可用」' '引擎不可用'
forbid '未出现「启动失败」' '启动失败'
# 注意：这里**不**再拿 'FFI 可用=false' 当反例 —— 它和上面那句 expect 是同一件事，
# 重复报会把报告弄乱（之前实测就是这个现象）。下面单独把原因打出来更有用。
if grep -q 'ffi_initialization_error\|原因=' "$LOG_PATH"; then
  note 'FFI 不可用的原因：'
  grep -o '原因=[^"]*' "$LOG_PATH" | head -1 | sed 's/^/      /'
fi

# 卡在等启动状态：说明脚本加载/资源解析阶段有问题（最常见的失败形态）
if grep -q '等待启动状态超时' "$LOG_PATH"; then
  printf '  \033[31m✗\033[0m 启动状态超时（引擎卡在资源/脚本加载）\n'
  FAILS=$((FAILS + 1))
else
  printf '  \033[32m✓\033[0m 没有启动超时\n'
fi

# --- 截图（判定中文出字的关键证据）--------------------------------------------
SHOT="$OUT_DIR/macos_smoke.png"
if command -v screencapture >/dev/null 2>&1; then
  log '截图（用于人工判定中文是否出字）'
  if screencapture -x "$SHOT" 2>/dev/null && [ -f "$SHOT" ]; then
    note "已保存：${SHOT}"
    note '看它就能判定 P0 报告里唯一未实测的结论：中文是出字，还是整屏方框。'
  else
    # 最常见原因：Qoder/终端没拿到「屏幕录制」权限，而这个权限**必须重启应用才生效**。
    # 注意：截图失败**不计入 FAILS** —— 它只是人工判定用的辅助证据，
    # 不应该把「环境没授权」误报成「移植失败」。
    note '截图未生成（未计入失败）'
    note '可能原因：系统设置 → 隐私与安全性 → 屏幕录制 里没给 Qoder/终端授权；'
    note '         且该权限**授权后需要重启 Qoder 才生效**。'
    note '备选：直接看游戏窗口里的中文是否正常（其余断言已自动完成）。'
  fi
else
  note '（无 screencapture，跳过截图）'
fi

# --- 结果 ---------------------------------------------------------------------
log '日志尾部（便于一眼定位卡在哪）'
tail -25 "$LOG_PATH"

printf '\n'
if [ "$FAILS" -eq 0 ]; then
  printf '\033[32m冒烟通过：启动里程碑全部命中 ✓\033[0m\n'
  printf '下一步：看截图 %s 确认中文出字；再看日志里 [engine:startup] 段有无脚本报错。\n' "$SHOT"
  exit 0
fi
printf '\033[31m冒烟失败：%d 项未命中 ✗\033[0m\n' "$FAILS"
printf '日志快照：%s\n截图：%s\n' "$SNAPSHOT" "$SHOT"
exit 1
