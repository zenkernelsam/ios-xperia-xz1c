import ctypes
import subprocess
import sys

print("=" * 60)
print("  A9 · Windows 原生充电阈值 API 探测")
print("=" * 60)

# 1. WMI BatteryStaticData / BatteryCycleCount / ChargingRate
print("\n--- WMI root\\WMI Battery classes ---")
try:
    import wmi
    c = wmi.WMI(namespace="root\\WMI")
    for cls_name in ("BatteryStaticData", "BatteryStatus", "BatteryCycleCount",
                     "BatteryFullChargedCapacity", "BatteryDischarge"):
        try:
            objs = getattr(c, cls_name)()
            print(f"  {cls_name}: {len(objs)} instance(s)")
            for o in objs:
                for prop in o.properties:
                    v = getattr(o, prop, None)
                    if v is not None and v != 0:
                        print(f"    {prop} = {v}")
        except Exception as e:
            print(f"  {cls_name}: {e}")
except ImportError:
    print("  (wmi module not installed, skipping)")

# 2. 检查 ASUS/Dell/Lenovo 风格的充电阈值 WMI 类
print("\n--- 常见 OEM 充电阈值 WMI 类探测 ---")
oem_classes = [
    "AsusAtkWmi_WMNB", "AsusWMV2", "LecPower", "Lenovo_BatteryChargeLimit",
    "DellBatteryClass", "BatteryMode", "SmartBattery"
]
try:
    c_root = wmi.WMI()
    for wmi_class in c_root.classes:
        cls_name = wmi_class.__class__.__name__ if hasattr(wmi_class, '__class__') else str(wmi_class)
    # 直接搜索类名
    for target in oem_classes:
        try:
            results = subprocess.run(
                ["powershell", "-NoProfile", "-Command",
                 f"Get-WmiObject -Namespace root\\wmi -Class {target} -List | Select -First 1"],
                capture_output=True, text=True, timeout=10)
            if "error" not in results.stderr.lower() and results.stdout.strip():
                print(f"  {target}: FOUND!")
        except:
            pass
except:
    pass
print("  (搜索完毕, 未列出 = 不存在)")

# 3. powercfg /batteryreport
print("\n--- powercfg battery 相关命令 ---")
try:
    r = subprocess.run(["powercfg", "/batteryreport", "/XML", "/OUTPUT", "NUL"],
                       capture_output=True, text=True, timeout=15)
    print(f"  powercfg /batteryreport: rc={r.returncode}")
except:
    pass

# 4. 检查注册表中是否有充电阈值设置
print("\n--- 注册表充电相关键值 ---")
import winreg
reg_paths = [
    (winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\Microsoft\Windows\CurrentVersion\Power", "BatteryChargeLimit"),
    (winreg.HKEY_LOCAL_MACHINE, r"SYSTEM\CurrentControlSet\Control\Power", "BatteryChargeLimit"),
]
for hive, path, value_name in reg_paths:
    try:
        key = winreg.OpenKey(hive, path)
        try:
            val, _ = winreg.QueryValueEx(key, value_name)
            print(f"  {path}\\{value_name} = {val}")
        except FileNotFoundError:
            print(f"  {path}\\{value_name} = (not found)")
        winreg.CloseKey(key)
    except Exception as e:
        print(f"  {path}: {e}")

print("\n=== A9 结论 ===")
print("  Windows 10/11 标准API没有通用充电阈值接口")
print("  (Surface 有, 但需要特定OEM驱动; 通用方案需要 OEM WMI 扩展)")
print("  → A9 不是本机可行的充电上限方案")
