#!/bin/bash
# ============================================================================
# 待办3 受控动态实验: arm64 vs x86_64 patched 首启行为对照
# 每轮: 清 plist → 启动 → 等 N 秒 → 截屏 → 抓窗口列表 → 杀进程 → diff plist
# ============================================================================
set -u

ARCH="$1"          # arm 或 x86
WAIT="${2:-25}"    # 等待秒数(覆盖 57s kill timer 前观察即可)

APP_ARM="/Users/ciscohe/Downloads/PLECS/extracted/v1_4.9.10_maca64.app"
APP_X86="/Users/ciscohe/Downloads/PLECS/extracted/v1_4.9.10_maci64.app"
OUT="/Users/ciscohe/Desktop/PLECS_macOS/todo3_dynamic"
TS=$(date +%H%M%S)

if [ "$ARCH" = "arm" ]; then APP="$APP_ARM"; TAG="arm64"; else APP="$APP_X86"; TAG="x86_64"; fi

echo "═══════════════════════════════════════════"
echo " 实验: $TAG @ $(date '+%H:%M:%S')"
echo "═══════════════════════════════════════════"

# 1. 清 plist (删除让 PLECS 全新生成)
defaults delete com.plexim.PLECS4.9 2>/dev/null
rm -f ~/Library/Preferences/com.plexim.PLECS4.9.plist
killall cfprefsd 2>/dev/null   # 刷新偏好缓存守护

# 2. license 就位确认 (共享路径)
LIC="$HOME/Library/Application Support/Plexim/PLECS/licenses/license.lic"
if [ ! -f "$LIC" ]; then
    echo "❌ license.lic 不存在: $LIC"
    exit 1
fi
echo "[1] plist 已清空, license 在位"

# 3. 启动
open "$APP"
echo "[2] 已启动, 等待 ${WAIT}s ..."
sleep "$WAIT"

# 4. 抓状态
SCREENSHOT="$OUT/${TAG}_${TS}_screen.png"
screencapture -x "$SCREENSHOT" 2>/dev/null
osascript <<EOF > "$OUT/${TAG}_${TS}_windows.txt" 2>&1
tell application "System Events"
    set output to ""
    repeat with p in (every process whose name contains "PLECS")
        set output to output & "PID " & (unix id of p) & ": " & name of p & linefeed
        repeat with w in (every window of p)
            set output to output & "  window: " & (name of w) & linefeed
        end repeat
    end repeat
    return output
end tell
EOF
echo "[3] 窗口列表:"
cat "$OUT/${TAG}_${TS}_windows.txt"

# 5. 进程信息
ps aux | grep -v grep | grep "PLECS.app" | awk '{print "  PID="$2" CPU="$3"% MEM="$4"% CMD="$11}' > "$OUT/${TAG}_${TS}_proc.txt"
cat "$OUT/${TAG}_${TS}_proc.txt"

# 6. 杀进程
pkill -f "PLECS.app" 2>/dev/null
sleep 2

# 7. 导出 plist 结果
defaults export com.plexim.PLECS4.9 "$OUT/${TAG}_${TS}_after.plist" 2>/dev/null
plutil -convert xml1 "$OUT/${TAG}_${TS}_after.plist" 2>/dev/null
echo "[4] 运行后 plist 键:"
grep -oE "<key>[^<]+</key>" "$OUT/${TAG}_${TS}_after.plist" | sed 's/<[^>]*>//g' | sort > "$OUT/${TAG}_${TS}_keys.txt"
wc -l < "$OUT/${TAG}_${TS}_keys.txt" | xargs echo "    键数量:"
echo "[5] 完成: $OUT/${TAG}_${TS}_*"
