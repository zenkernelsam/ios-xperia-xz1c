import sys, time, struct, ctypes
sys.path.insert(0, r'D:\Desktop\Patch\Patch\PD')
from charge_power_guard_win2 import I2EC
from uniwill_ec import EcChannel

print("=" * 60)
print("  A10 · ACPI ECRW vs I2EC IO端口 — 读写等效性验证")
print("=" * 60)

ec_i2ec = I2EC()
ec_wmi = EcChannel()

# 选测试地址: 0x04AB(RSOC, 只读安全) 和 0x0438(电压, 只读安全)
# 不做写入测试(避免改变状态), 只验证"读"的等效性
# 写入等效性推断: 如果读等效, 写大概率也等效(同一 EC RAM)
test_addrs = [(0x04AB, "RSOC%"), (0x0438, "Voltage lo"), (0x0439, "Voltage hi"),
              (0x0434, "Current lo"), (0x0435, "Current hi"),
              (0x07B9, "ChargeLimit pub"), (0x0742, "Gate indicator")]

print("\n--- 双通道读取对比 ---")
print(f"  {'Addr':>8s} | {'Name':>16s} | {'I2EC':>6s} | {'ACPI/WMI':>8s} | {'Match':>5s}")
print("  " + "-" * 55)

all_match = True
for addr, name in test_addrs:
    v1 = ec_i2ec.read(addr)
    v2 = ec_wmi.read_reg(addr)
    match = (v1 is not None and v2 is not None and v1 == v2)
    if not match: all_match = False
    s1 = f"0x{v1:02X}" if v1 is not None else "fail"
    s2 = f"0x{v2:02X}" if v2 is not None else "fail"
    print(f"  0x{addr:04X} | {name:>16s} | {s1:>6s} | {s2:>8s} | {'MATCH' if match else 'MISMATCH'}")

print(f"\n{'=' * 55}")
if all_match:
    print("  ✓ 全部一致 → ACPI ECRW 与 I2EC 读等效")
    print("  → ≤0x7FF 区域可以用任意通道; >0x7FF 只能 I2EC")
    print("  → 写入大概率也等效(同一 EC RAM 后端)")
else:
    print("  ✗ 有不一致 → 两通道可能读到不同内存区域, 需进一步排查")

# 写入等效性验证: 写一个无害的测试值到 0x07B9(发布值), 双通道分别写, 看是否都生效
# 但这会改变充电状态 → 标记为"需要插电+电量<100%的窗口期测试"
print("\n--- 写入等效性: 留待窗口期实验 ---")
print("  原理: 读等效 → 写大概率等效(同一 EC RAM)")
print("  验证方法: 分别通过 ACPI 和 I2EC 写 0x07B9 不同值, 观察回读")
print("  前提: 需要电池在充电中(非满态), 否则没有分辨力")

ec_i2ec.close()
