#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
pd_battery_query.py - 通过 Windows 电池设备 IOCTL 直读硬件级数据

能拿到（普通 WMI 拿不到的）:
  - 电池温度 (摄氏度)
  - 瞬时电压 mV
  - 充/放电速率 mW (负=放电 正=充电)
  - 相对电量 %

原理:
  \\?\Battery0 设备 -> IOCTL_BATTERY_QUERY_INFORMATION (level=Temperature)
                    -> IOCTL_BATTERY_QUERY_STATUS   (电压/速率)

用法:
    python pd_battery_query.py            # 单次读取
    python pd_battery_query.py --loop 2   # 每2秒循环读取
"""

import argparse
import ctypes
import ctypes.wintypes as wt
import sys
import time

# ---- 常量 ----
FILE_DEVICE_BATTERY = 0x00000029
FILE_READ_ACCESS    = 0x0001
METHOD_BUFFERED     = 0

def CTL_CODE(dev, func, meth, access):
    return (dev << 16) | (access << 14) | (func << 2) | meth

IOCTL_BATTERY_QUERY_TAG        = CTL_CODE(FILE_DEVICE_BATTERY, 0x10, METHOD_BUFFERED, FILE_READ_ACCESS)
IOCTL_BATTERY_QUERY_INFORMATION = CTL_CODE(FILE_DEVICE_BATTERY, 0x11, METHOD_BUFFERED, FILE_READ_ACCESS)
IOCTL_BATTERY_QUERY_STATUS      = CTL_CODE(FILE_DEVICE_BATTERY, 0x13, METHOD_BUFFERED, FILE_READ_ACCESS)

# BATTERY_QUERY_INFORMATION_LEVEL
INFO_TEMPERATURE = 3
INFO_INFORMATION = 0   # BATTERY_INFORMATION 结构

GENERIC_READ  = 0x80000000
GENERIC_WRITE = 0x40000000
OPEN_EXISTING = 3
INVALID_HANDLE_VALUE = wt.HANDLE(-1)

kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)


class BATTERY_WAIT_TAG(ctypes.Structure):
    _fields_ = [("Tag", wt.ULONG), ("Timeout", wt.ULONG)]

class _BQI_U(ctypes.Union):
    _fields_ = [("Wait", BATTERY_WAIT_TAG), ("MinimumCapacity", wt.ULONG)]

class BATTERY_QUERY_INFORMATION(ctypes.Structure):
    _fields_ = [("Waiting", _BQI_U),
                ("InformationLevel", wt.ULONG),
                ("AtRate", wt.LONG)]

class BATTERY_STATUS(ctypes.Structure):
    _fields_ = [("PowerState", wt.ULONG),     # bit4=charging bit0=discharging
                ("Capacity", wt.ULONG),       # mWh (相对设计单位)
                ("Voltage", wt.ULONG),        # mV
                ("Rate", wt.LONG)]            # mW, 负=放电

class BATTERY_WAIT_STATUS(ctypes.Structure):
    _fields_ = [("Tag", wt.ULONG), ("Timeout", wt.ULONG), ("LowCapacity", wt.ULONG)]


class _GUID(ctypes.Structure):
    _fields_ = [("Data1", wt.DWORD), ("Data2", wt.WORD), ("Data3", wt.WORD),
                ("Data4", ctypes.c_ubyte * 8)]

GUID_DEVCLASS_BATTERY = _GUID(
    0x72631E54, 0x78A4, 0x4CD0,
    (ctypes.c_ubyte * 8)(0xBC, 0xED, 0x95, 0x1F, 0xE2, 0xE9, 0xFE, 0xD3))

class SP_DEVICE_INTERFACE_DATA(ctypes.Structure):
    _fields_ = [("cbSize", wt.DWORD), ("InterfaceClassGuid", _GUID),
                ("Flags", wt.DWORD), ("Reserved", ctypes.POINTER(wt.ULONG))]

class SP_DEVICE_INTERFACE_DETAIL_DATA_W(ctypes.Structure):
    _fields_ = [("cbSize", wt.DWORD), ("DevicePath", ctypes.c_wchar * 1)]


def find_battery_device_paths():
    """枚举所有电池设备的符号路径 (通常就一个)。"""
    setupapi = ctypes.WinDLL("setupapi", use_last_error=True)
    # 显式签名: 句柄是 64 位指针, 不声明会被 ctypes 当 32 位截断
    setupapi.SetupDiGetClassDevsW.restype = ctypes.c_void_p
    setupapi.SetupDiEnumDeviceInterfaces.argtypes = [
        ctypes.c_void_p, ctypes.c_void_p, ctypes.POINTER(_GUID),
        wt.DWORD, ctypes.POINTER(SP_DEVICE_INTERFACE_DATA)]
    setupapi.SetupDiGetDeviceInterfaceDetailW.argtypes = [
        ctypes.c_void_p, ctypes.POINTER(SP_DEVICE_INTERFACE_DATA),
        ctypes.c_void_p, wt.DWORD, ctypes.POINTER(wt.DWORD), ctypes.c_void_p]

    hdev = setupapi.SetupDiGetClassDevsW(
        ctypes.byref(GUID_DEVCLASS_BATTERY), None, None,
        0x12)  # DIGCF_PRESENT | DIGCF_DEVICEINTERFACE
    if not hdev or hdev == INVALID_HANDLE_VALUE:
        raise OSError(f"SetupDiGetClassDevsW failed: {ctypes.get_last_error()}")

    paths = []
    idx = 0
    while True:
        did = SP_DEVICE_INTERFACE_DATA()
        did.cbSize = ctypes.sizeof(did)
        if not setupapi.SetupDiEnumDeviceInterfaces(
                hdev, None, ctypes.byref(GUID_DEVCLASS_BATTERY), idx, ctypes.byref(did)):
            break
        # 第一次调用取长度
        need = wt.DWORD()
        setupapi.SetupDiGetDeviceInterfaceDetailW(
            hdev, ctypes.byref(did), None, 0, ctypes.byref(need), None)
        buf = ctypes.create_string_buffer(need.value)
        # x64: cbSize 头部 8 字节, 后跟 wchar 路径
        ctypes.memset(buf, 0, need.value)
        ctypes.cast(buf, ctypes.POINTER(wt.DWORD))[0] = 8
        if setupapi.SetupDiGetDeviceInterfaceDetailW(
                hdev, ctypes.byref(did), buf, need.value, None, None):
            wpath = ctypes.wstring_at(ctypes.addressof(buf) + 8)
            paths.append(wpath)
        idx += 1
    return paths


class Battery:
    def __init__(self, path):
        self.handle = kernel32.CreateFileW(path, GENERIC_READ | GENERIC_WRITE,
                                           0, None, OPEN_EXISTING, 0, None)
        if self.handle == INVALID_HANDLE_VALUE:
            raise OSError(f"CreateFileW failed: {ctypes.get_last_error()}")

    def _query_tag(self):
        wait = BATTERY_WAIT_TAG(Tag=0, Timeout=0)  # timeout 0 = 不等待
        tag = wt.ULONG()
        ret = wt.DWORD()
        ok = kernel32.DeviceIoControl(self.handle, IOCTL_BATTERY_QUERY_TAG,
                                      ctypes.byref(wait), ctypes.sizeof(wait),
                                      ctypes.byref(tag), ctypes.sizeof(tag),
                                      ctypes.byref(ret), None)
        return tag.value if ok else None

    def read_temperature(self):
        tag = self._query_tag()
        if not tag:
            return None
        q = BATTERY_QUERY_INFORMATION()
        q.Wait.Tag = tag
        q.InformationLevel = INFO_TEMPERATURE
        out = wt.ULONG()
        ret = wt.DWORD()
        ok = kernel32.DeviceIoControl(self.handle, IOCTL_BATTERY_QUERY_INFORMATION,
                                      ctypes.byref(q), ctypes.sizeof(q),
                                      ctypes.byref(out), ctypes.sizeof(out),
                                      ctypes.byref(ret), None)
        if not ok:
            return None
        # 单位 0.1K -> 摄氏度
        return round(out.value / 10.0 - 273.15, 1)

    def read_status(self):
        tag = self._query_tag()
        if not tag:
            return None
        ws = BATTERY_WAIT_STATUS(Tag=tag, Timeout=0, LowCapacity=0xFFFFFFFF)
        st = BATTERY_STATUS()
        ret = wt.DWORD()
        ok = kernel32.DeviceIoControl(self.handle, IOCTL_BATTERY_QUERY_STATUS,
                                      ctypes.byref(ws), ctypes.sizeof(ws),
                                      ctypes.byref(st), ctypes.sizeof(st),
                                      ctypes.byref(ret), None)
        if not ok:
            return None
        charging = bool(st.PowerState & (1 << 4))
        discharging = bool(st.PowerState & (1 << 0))
        return {
            "charging": charging,
            "discharging": discharging,
            "voltage_mV": st.Voltage,
            "rate_mW": st.Rate,          # 负=放电, 正=充电
            "capacity_units": st.Capacity,
        }


def snapshot():
    out = []
    for p in find_battery_device_paths():
        try:
            b = Battery(p)
        except OSError as e:
            out.append({"path": p, "error": str(e)})
            continue
        d = {"path": p.split("\\")[-1]}
        d.update(b.read_status() or {})
        t = b.read_temperature()
        d["temp_C"] = t if t is not None else "?"
        out.append(d)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--loop", type=float, default=0, help="循环间隔秒, 0=单次")
    args = ap.parse_args()

    if not args.loop:
        import json
        print(json.dumps(snapshot(), indent=2, ensure_ascii=False))
        return

    print(f"{'time':<20}{'state':<12}{'V(mV)':>8}{'rate(mW)':>10}{'T(C)':>7}")
    while True:
        for s in snapshot():
            if s.get("charging"):
                state = "CHARGING"
            elif s.get("discharging"):
                state = "DISCHARGE"
            else:
                state = "idle/ac?"
            ts = time.strftime("%H:%M:%S")
            v = s.get("voltage_mV", "?")
            r = s.get("rate_mW", "?")
            t = s.get("temp_C", "?")
            print(f"{ts:<20}{state:<12}{str(v):>8}{str(r):>10}{str(t):>7}", flush=True)
        time.sleep(args.loop)


if __name__ == "__main__":
    main()
