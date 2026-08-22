#!/bin/bash
# ============================================================================
# PLECS Linux x86_64 — Crack Reproduction Script
# ============================================================================
# Target:  PLECS Standalone 4.9.10 / 5.0.6 Linux x86_64
# Binary:  plecs/PLECS.bin (ELF x86-64, 非 PIE 基址 0x400000)
# Method:  2-patch FlexNet checkout bypass + demo-mode kill timer disable
# Verified: 2026-08-14
#
# 与 macOS 版的关键区别：
#   1. 无代码签名机制（patch 完直接打包）
#   2. 打包用 tar.gz，不是 dmg
#   3. 主二进制是 plecs/PLECS.bin（注意 .bin 后缀，不是 plecs/PLECS 启动脚本）
#   4. 非 PIE，file_offset = VA - 0x400000
#
# Usage:
#   chmod +x plecs_linux_repro.sh
#   ./plecs_linux_repro.sh <解包目录> <版本>
#
#   解包目录：tar -xzf 后得到的目录，内含 plecs/ 子目录
#   版本：4.9.10 或 5.0.6
#
# 示例：
#   ./plecs_linux_repro.sh /path/to/PLECS_linux/4.9.10 4.9.10
#
# ⚠️ 5.0.6 checkout 入口修正记录（2026-08-21）:
#   旧地址 0x2239264 = 真实入口+20字节（prologue 中段 push rbp 被误判为入口）
#   → patch 写在函数中间导致栈不平衡 → SIGSEGV (PlecsSIGSEGVError)
#   新地址 0x2239250，证据: 与 4.9.10 已实锤入口 512 字节逐字节一致(0 diff)
#   + 全二进制 E8 扫描确认恰好 4 个应用层调用者（与 macOS arm64 同构）
# ============================================================================

set -e

WORK="$1"
VERSION="$2"

if [ -z "$WORK" ] || [ -z "$VERSION" ]; then
    echo "用法: $0 <解包目录> <4.9.10|5.0.6>"
    exit 1
fi

BIN="$WORK/plecs/PLECS.bin"

if [ ! -f "$BIN" ]; then
    echo "❌ 找不到 $BIN"
    echo "   确认解包目录正确（内含 plecs/PLECS.bin）"
    exit 1
fi

# --- Patch 地址表（file offset = VA - 0x400000）---
case "$VERSION" in
    4.9.10)
        PATCH1_OFFSET=$((0x16A7780))   # checkout 入口 sub_1AA7780
        PATCH2_OFFSET=$((0x60A7E2))     # kill timer QTimer::start
        PATCH1_ORIG="41574d89cf415645"
        PATCH2_ORIG="e83937b6ff"
        ;;
    5.0.6)
        # 2026-08-21 修正: 旧值 0x2239264 是 prologue 中段误判(+20字节), 导致 SIGSEGV
        # 正确入口 0x2239250, 经 512 字节跨版本 diff(0差异) + 4调用者扫描 + IDA 反编译三重确认
        PATCH1_OFFSET=$((0x2239250))    # checkout 入口 (push r15; mov r15,r9; ...)
        PATCH2_OFFSET=$((0x72D770))     # kill timer QTimer::start
        PATCH1_ORIG="41574d89cf415645"
        PATCH2_ORIG="e86b5ba7ff"
        ;;
    *)
        echo "❌ 未知版本: $VERSION（支持 4.9.10 或 5.0.6）"
        exit 1
        ;;
esac

# --- 工具函数 ---
verify_bytes() {
    local offset=$1 expected=$2 label=$3
    local actual
    actual=$(xxd -s $offset -l $((${#expected}/2)) -p "$BIN" | tr -d '\n')
    if [ "$actual" = "$expected" ]; then
        echo "  ✅ $label: 匹配"
    else
        echo "  ❌ $label: 不匹配"
        echo "     期望: $expected"
        echo "     实际: $actual"
        return 1
    fi
}

echo "╔══════════════════════════════════════════════════════════╗"
echo "║  PLECS Linux x86_64 — Crack Reproduction Script           ║"
echo "║  Version: $VERSION                                            ║"
echo "╚══════════════════════════════════════════════════════════╝"
echo ""
echo "目标: $BIN"
echo ""

# 1. 备份
echo "[1/5] 备份原始二进制..."
if [ -f "${BIN}.orig" ]; then
    echo "  ⚠️  .orig 已存在，跳过"
else
    cp "$BIN" "${BIN}.orig"
    echo "  ✅ 备份: ${BIN}.orig"
fi
echo ""

# 2. 验证原始字节
echo "[2/5] 验证原始字节..."
verify_bytes $PATCH1_OFFSET "$PATCH1_ORIG" "Patch1 (checkout)"
verify_bytes $PATCH2_OFFSET "$PATCH2_ORIG" "Patch2 (kill timer)"
echo ""

# 3. patch
echo "[3/5] 应用 patch..."
chmod u+w "$BIN"

echo "  Patch 1: checkout bypass (XOR EAX,EAX; RET)"
python3 -c "
BIN='$BIN'
with open(BIN, 'r+b') as f:
    f.seek($PATCH1_OFFSET)
    f.write(bytes([0x31, 0xC0, 0xC3]))
"
verify_bytes $PATCH1_OFFSET "31c0c3" "Patch1 结果"
echo ""

echo "  Patch 2: kill timer NOP×5"
python3 -c "
BIN='$BIN'
with open(BIN, 'r+b') as f:
    f.seek($PATCH2_OFFSET)
    f.write(bytes([0x90, 0x90, 0x90, 0x90, 0x90]))
"
verify_bytes $PATCH2_OFFSET "9090909090" "Patch2 结果"
echo ""

# 4. 清理
echo "[4/5] 清理分析残留..."
find "$WORK" -type f \( \
    -name "*.i64" -o -name "*.id0" -o -name "*.id1" -o -name "*.id2" \
    -o -name "*.nam" -o -name "*.til" -o -name "*.orig" -o -name ".DS_Store" \
\) -delete 2>/dev/null
echo "  ✅ 已清理（注意：PLECS.bin.orig 也被清了，如需回退请先备份到别处）"
echo ""

# 5. 打包
echo "[5/5] 打包 tar.gz..."
OUTPUT="$(dirname "$WORK")/PLECS_${VERSION}_linux64_patched.tar.gz"
cd "$WORK"
tar -czf "$OUTPUT" plecs/
echo "  ✅ 打包完成: $OUTPUT"
echo ""

echo "╔══════════════════════════════════════════════════════════╗"
echo "║  ✅ 全部完成                                             ║"
echo "╠══════════════════════════════════════════════════════════╣"
echo "║  Linux 无需签名，patch 完已直接打包。                    ║"
echo "║  部署：tar -xzf PLECS_${VERSION}_linux64_patched.tar.gz   ║"
echo "║        然后 license.lic 放到对应 licenses 目录。          ║"
echo "╚══════════════════════════════════════════════════════════╝"
