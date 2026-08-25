#!/usr/bin/env bash
# charge_current_limit.sh - 通过 I2EC 限制充电电流 (不碰CPU)
# ======================================================
# 原理: EC[0x0834-35] queued_charge_current → SMBus ChargingCurrent(0x14)
#       → 主板充电IC硬件级限制给电池的电流
# 访问: IT5571 I2EC 端口 0x681-0x683 (ec_reverse/tools/i2ec_rw.py)
# 需要: root, 项目目录 src/ec_reverse
#
# 用法:
#   sudo bash charge_current_limit.sh status     # 读当前充电电流/电压/功率
#   sudo bash charge_current_limit.sh limit 1500 # 限制充电电流为1500mA
#   sudo bash charge_current_limit.sh restore    # 恢复默认(写回原值)
#
# 注意: 本脚本只封装 0x0834-37 的读/写/触发。
#       写入前请先手动确认 I2EC 读-写模式:
#         sudo python3 src/ec_reverse/tools/i2ec_rw.py read 0x200D
#       = 0x03 才可写; 0x02 只读会失败; 0x00 禁用。
#
# 安全: 所有操作间隔>=250ms, 写前读原值可回滚

set -u
DIR="$(cd "$(dirname "$0")" && pwd)"
I2EC="$DIR/src/ec_reverse/tools/i2ec_rw.py"

# 检查
if [ ! -f "$I2EC" ]; then
    echo "错误: 找不到 $I2EC"
    echo "请确认项目目录下有 src/ec_reverse (git clone https://github.com/minortex/ec_reverse.git)"
    exit 1
fi
if [ "$(id -u)" != "0" ]; then
    echo "请用 root 运行: sudo bash charge_current_limit.sh ..."
    exit 1
fi

# 提取 i2ec_rw.py 输出 "EC[0x0834] = 0xDC (220)" 中的值 0xDC
extract_val() {
    sed -n 's/.*= \(0x[0-9a-fA-F][0-9a-fA-F]*\).*/\1/p'
}

ec_read() {
    sudo python3 "$I2EC" read "$1" 2>/dev/null | extract_val
}

read_charge() {
    local lo hi
    lo=$(ec_read 0x0834)
    hi=$(ec_read 0x0835)
    if [ -z "$lo" ] || [ -z "$hi" ]; then
        echo "读取失败 - I2EC可能未开启或端口不对" >&2
        return 1
    fi
    # bash 算术展开: 0xXX 前缀按十六进制解析
    echo $(( (hi << 8) | lo ))
}

cmd_status() {
    echo "=== 当前充电电流/电压 (EC[0x0834-37]) ==="
    cur=$(read_charge)
    if [ $? -eq 0 ]; then
        echo "充电电流: ${cur} mA"
    fi
    # 电压
    vlo=$(ec_read 0x0836)
    vhi=$(ec_read 0x0837)
    if [ -n "$vlo" ] && [ -n "$vhi" ]; then
        vval=$(( (vhi << 8) | vlo ))
        echo "充电电压: ${vval} mV"
        # 估算功率
        if [ -n "${cur:-}" ] && [ "$cur" != "0" ]; then
            echo "充电功率(粗估): ~$((cur * vval / 1000000)) W"
        fi
    fi
    # 实际电池电流 (sysfs)
    if [ -f /sys/class/power_supply/BAT0/current_now ]; then
        actual=$(cat /sys/class/power_supply/BAT0/current_now)
        echo "实际电池电流(sysfs): $((actual / 1000)) mA"
    fi
}

cmd_limit() {
    local target="$1"
    if ! [[ "$target" =~ ^[0-9]+$ ]] || [ "$target" -lt 100 ] || [ "$target" -gt 4000 ]; then
        echo "目标电流须在 100-4000 mA 之间"
        exit 1
    fi
    local lo=$(( target & 0xFF ))
    local hi=$(( (target >> 8) & 0xFF ))
    local old
    old=$(read_charge) || { echo "无法读取原值, 中止"; exit 1; }
    echo "当前充电电流: ${old} mA"
    echo "目标限制: ${target} mA (0x$(printf '%04X' $target))"

    # 备份原值
    echo "$old" > /tmp/charge_limit_backup.txt

    # 写入 (uint16 LE: 先低后高)
    echo "[1] 写低字节 0x0834 = 0x$(printf '%02X' $lo)"
    sudo python3 "$I2EC" write 0x0834 "$lo" --allow-write --confirm I_UNDERSTAND_I2EC_WRITES || { echo "写低字节失败"; exit 1; }
    sleep 0.3
    echo "[2] 写高字节 0x0835 = 0x$(printf '%02X' $hi)"
    sudo python3 "$I2EC" write 0x0835 "$hi" --allow-write --confirm I_UNDERSTAND_I2EC_WRITES || { echo "写高字节失败"; exit 1; }
    sleep 0.3

    # 触发重发 (bit0 = ChargingCurrent)
    echo "[3] 触发 EC 重发充电电流命令"
    sudo python3 "$I2EC" write 0x0832 0x01 --allow-write --confirm I_UNDERSTAND_I2EC_WRITES || { echo "触发失败"; exit 1; }

    # 验证
    sleep 2
    local new
    new=$(read_charge)
    echo "[4] 回读: ${new} mA"
    if [ "$new" = "$target" ]; then
        echo "  ✓ 写入成功且保持"
    else
        echo "  ⚠ 回读=${new} 不等于目标=${target}, 可能被EC覆盖"
        echo "  应对: 常驻脚本每2秒重复写, 或用0x07C3=0x04触发技巧"
    fi
    echo ""
    echo "观察实际效果:"
    echo "  watch -n1 cat /sys/class/power_supply/BAT0/current_now"
}

cmd_restore() {
    if [ -f /tmp/charge_limit_backup.txt ]; then
        local old
        old=$(cat /tmp/charge_limit_backup.txt)
        local lo=$(( old & 0xFF ))
        local hi=$(( (old >> 8) & 0xFF ))
        echo "恢复原充电电流: ${old} mA"
        sudo python3 "$I2EC" write 0x0834 "$lo" --allow-write --confirm I_UNDERSTAND_I2EC_WRITES
        sleep 0.3
        sudo python3 "$I2EC" write 0x0835 "$hi" --allow-write --confirm I_UNDERSTAND_I2EC_WRITES
        sleep 0.3
        sudo python3 "$I2EC" write 0x0832 0x01 --allow-write --confirm I_UNDERSTAND_I2EC_WRITES
        echo "已恢复"
    else
        echo "无备份文件"
    fi
}

case "${1:-}" in
    status)  cmd_status ;;
    limit)   cmd_limit "${2:-}" ;;
    restore) cmd_restore ;;
    *)
        echo "用法: $0 {status|limit <mA>|restore}"
        echo "  status          查看当前充电电流/电压/功率"
        echo "  limit 1500      限制充电电流为1500mA"
        echo "  restore         恢复备份的原值"
        ;;
esac
