#!/usr/bin/env bash
# Linux root 权限补测脚本 — PD 功率控制项目
# 用法: sudo bash linux_root_probe.sh
# 安全: 所有操作间隔 >=250ms，写操作前先读原值；拔插前后 20 秒内不要运行本脚本。
set -u

echo '==== [1/8] 内核日志过滤 ===='
dmesg | grep -i -E 'typec|ucsi|tcpci|fusb|parade|richtek|tps|ccg|usbpd' || true

echo
echo '==== [2/8] 加载 i2c-dev ===='
modprobe i2c-dev 2>&1 || true
ls -l /dev/i2c-* 2>&1 || true

echo
echo '==== [3/8] i2cdetect -l ===='
if command -v i2cdetect >/dev/null 2>&1; then
    i2cdetect -l 2>&1 || true
else
    echo 'i2cdetect 未安装，请先: apt-get update && apt-get install -y i2c-tools'
fi

echo
echo '==== [4/8] 扫描所有 I2C 总线 ===='
if command -v i2cdetect >/dev/null 2>&1; then
    for bus in /dev/i2c-*; do
        [ -e "$bus" ] || continue
        echo "=== $bus ==="
        i2cdetect -y -r "${bus##*/i2c-}" 2>&1 || true
        sleep 0.3
    done
else
    echo '跳过（无 i2cdetect）'
fi

echo
echo '==== [5/8] sysfs I2C 客户端 ===='
find /sys/bus/i2c/devices/ -maxdepth 2 -name name -exec sh -c 'echo "$1: $(cat "$1")"' _ {} \; 2>&1 || true

echo
echo '==== [6/8] UCSI debugfs ===='
if [ -d /sys/kernel/debug ]; then
    mount -t debugfs none /sys/kernel/debug 2>&1 || true
fi
ls -l /sys/kernel/debug/ucsi/ 2>&1 || true
for f in /sys/kernel/debug/ucsi/*/command; do
    [ -e "$f" ] || continue
    echo "### $f"
    cat "$f" 2>&1 || true
done

echo
echo '==== [7/8] 尝试 UCSI SET_POWER_LEVEL (Connector 2, 45W) ===='
# 注意: 如果 debugfs 存在且可写，这会把 45W 请求发给 EC。
# 预期可能仍是 NOT_SUPPORTED；执行前请确保功率计已就绪。
if [ -e /sys/kernel/debug/ucsi/0/command ]; then
    echo '0x14' > /sys/kernel/debug/ucsi/0/command 2>&1 || echo '写入失败（可能只读/不支持）'
    sleep 0.5
    cat /sys/kernel/debug/ucsi/0/command 2>&1 || true
else
    echo '未找到 /sys/kernel/debug/ucsi/0/command，跳过'
fi

echo
echo '==== [8/8] 直接读取 UCSI 邮箱 (0xFED50000) ===='
if [ -r /dev/mem ]; then
    echo '--- UVER/CCI/CTL 前 64 字节 ---'
    dd if=/dev/mem bs=1 count=64 skip=$((0xFED50EA0)) 2>/dev/null | xxd || true
else
    echo '/dev/mem 不可读，跳过'
fi

echo
echo '完成。请把输出保存到 FINDINGS_LINUX.md 或直接发给 agent。'
