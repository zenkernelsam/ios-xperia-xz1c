#!/bin/bash
# ============================================================
# MATLAB 在 Apple 虚拟机 (VM) 上的一键修复脚本
# 解决三类问题：
#   1) CEF/Chromium 渲染进程 TS_PROCESS_CRASHED 崩溃
#      -> 补丁 pthread_jit_write_protect_supported_np 检查
#   2) Live Editor / WebUI 打字空白、右键菜单不显示
#      -> 补丁 disable-gpu-shader-disk-cache 参数为 disable-gpu
#   3) Java Swing 应用（如 Control System Designer）面板渲染不全
#      -> 强制 Java 软件渲染
#
# 本脚本由 LaunchAgent 在每次登录时自动运行（幂等，可重复执行）。
# 也可手动运行： bash matlab_vm_fix.sh
# ============================================================

set -u

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
LOG_DIR="$SCRIPT_DIR/Log"
mkdir -p "$LOG_DIR"
LOG_FILE="$LOG_DIR/matlab_vm_fix.log"
JIT_PATCHER="$SCRIPT_DIR/patch_cef_jit.py"
GPU_PATCHER="$SCRIPT_DIR/patch_cef_gpu.py"
PY=/usr/bin/python3

exec >>"$LOG_FILE" 2>&1

echo "======================================================"
echo "=== MATLAB VM Fix 开始: $(date) ==="

# ------------------------------------------------------------
# 1. 设置登录会话环境变量
#    注意：USE_SWIFTSHADER 绝不全局设置（会污染 PLECS 等 Chromium 应用），
#    由 MATLAB 主程序启动器 wrapper 注入（Contents/MacOS/MATLAB → MATLAB_real）。
#    JAVA_TOOL_OPTIONS 仅 JVM 读取，对 C/C++/Qt 应用无影响，可全局设置。
# ------------------------------------------------------------
launchctl setenv JAVA_TOOL_OPTIONS "-Dsun.java2d.metal=false -Dsun.java2d.opengl=false"
echo "[env] JAVA_TOOL_OPTIONS=$(launchctl getenv JAVA_TOOL_OPTIONS)"

# ------------------------------------------------------------
# 2. 二进制补丁（幂等；MATLAB 运行中则跳过，避免修改运行中的文件）
# ------------------------------------------------------------
if pgrep -f "/Applications/MATLAB_R[0-9]*[a-z]\.app/Contents/MacOS/MATLAB" >/dev/null 2>&1; then
    echo "[patch] 检测到 MATLAB 正在运行，跳过二进制补丁（请退出 MATLAB 后手动重跑本脚本）"
else
    # ---- 2a. JIT 崩溃补丁：所有含 jit_write_protect_supported 的 CEF 副本 ----
    echo "[patch-jit] 扫描 CEF 框架副本..."
    JIT_COUNT=0
    while IFS= read -r f; do
        if ! otool -Iv "$f" 2>/dev/null | grep -q "jit_write_protect_supported"; then
            continue
        fi
        JIT_COUNT=$((JIT_COUNT + 1))
        echo "---"
        echo "[patch-jit] 处理: $f"
        chmod u+w "$f" 2>/dev/null
        "$PY" "$JIT_PATCHER" "$f" || true   # 幂等：已补丁过的返回非 0，但无副作用
    done < <(
        find /Applications -maxdepth 8 -name "Chromium Embedded Framework" -type f 2>/dev/null
        find "$HOME/Library/Application Support/MathWorks/ServiceHost" \
             -maxdepth 12 -name "Chromium Embedded Framework" -type f 2>/dev/null
    )
    echo "[patch-jit] 共处理 $JIT_COUNT 个含 JIT 检查的 CEF 副本"

    # ---- 2b. GPU 渲染补丁：MATLAB 安装目录下含 disable-gpu-shader-disk-cache 的 dylib ----
    echo "[patch-gpu] 扫描 GPU 参数库..."
    GPU_COUNT=0
    while IFS= read -r f; do
        if ! grep -q "disable-gpu-shader-disk-cache" "$f" 2>/dev/null; then
            continue
        fi
        GPU_COUNT=$((GPU_COUNT + 1))
        echo "---"
        echo "[patch-gpu] 处理: $f"
        chmod u+w "$f" 2>/dev/null
        "$PY" "$GPU_PATCHER" "$f" || true   # 幂等
    done < <(
        find /Applications -maxdepth 2 -name "MATLAB_R*.app" -type d 2>/dev/null | while IFS= read -r appdir; do
            find "$appdir/bin" -name "*.dylib" -type f 2>/dev/null
        done
    )
    echo "[patch-gpu] 共处理 $GPU_COUNT 个含 GPU 参数字符串的 dylib"

    # ---- 2c. GPU 增强补丁（地址特定，R2024a；解决 Preferences 滚动/重叠）----
    echo "[patch-gpu-extra] 应用增强补丁..."
    EXTRA_PATCHER="$SCRIPT_DIR/patch_cef_gpu_extra.py"
    if [ -f "$EXTRA_PATCHER" ]; then
        for f in \
            "/Applications/MATLAB_R2024a.app/bin/maca64/libmwcef_common.dylib" \
            "/Applications/MATLAB_R2024a.app/bin/maca64/libmwwebwindow_extprocess.dylib" \
            ; do
            if [ -f "$f" ]; then
                echo "---"
                echo "[patch-gpu-extra] 处理: $f"
                chmod u+w "$f" 2>/dev/null
                "$PY" "$EXTRA_PATCHER" "$f" || true   # 幂等
            fi
        done
    fi
    echo "[patch-gpu-extra] 完成"
fi

echo "=== MATLAB VM Fix 结束: $(date) ==="
echo
