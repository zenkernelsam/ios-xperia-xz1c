#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""recover_pd.py - 强制 EC 重新协商 PD（清除充电IC状态 + 重发指令）"""
import ctypes, struct, time, sys

kernel32 = ctypes.windll.kernel32
DEV = r"\\.\ACPIDriver"
IOCTL_R = 2621482120
IOCTL_W = 2621482124

h = kernel32.CreateFileW(DEV, 0xC0000000, 3, None, 3, 0, None)

def rd(a):
    ib = struct.pack("<II", a, 1)
    o = ctypes.c_int(0)
    r = ctypes.c_uint32()
    kernel32.DeviceIoControl(h, IOCTL_R, ib, 8, ctypes.byref(o), 4, ctypes.byref(r), None)
    return o.value & 0xFF

def wr(a, v):
    ib = struct.pack("<II", a, v & 0xFF)
    o = ctypes.c_int(0)
    r = ctypes.c_uint32()
    kernel32.DeviceIoControl(h, IOCTL_W, ib, 8, ctypes.byref(o), 4, ctypes.byref(r), None)

def rdw(a):
    return rd(a) | (rd(a+1) << 8)

def wrw(a, v):
    wr(a, v & 0xFF)
    wr(a+1, (v >> 8) & 0xFF)

def status(tag):
    cur = rdw(0x0434)
    if cur > 32767: cur -= 65536
    vol = rdw(0x0438)
    desired = rdw(0x0522)
    queued = rdw(0x0836)
    pend = rd(0x0832)
    print(f"{tag} I={cur:+d}mA V={vol}mV desired={desired}mV queued={queued}mV pend=0x{pend:02X}")

# === 步骤1: 快照当前状态 ===
print("=== 恢复前快照 ===")
status("BEFORE")

# === 步骤2: 确保 ApExistFlag 和正常状态 ===
wr(0x0741, rd(0x0741) | 0x01)  # ApExistFlag=1
print("[1] ApExistFlag 已确保 ON")

# === 步骤3: 清除 SMBus 队列错误标志 ===
wr(0x0832, 0x00)   # 清除 retry flags
wr(0x0833, 0x00)   # 清除 active flags
print("[2] SMBus 队列标志已清零")

# === 步骤4: 写入正确的充电电压和电流 ===
time.sleep(0.5)
wrw(0x0836, 16600)     # queued charge voltage = 16600 mV
wrw(0x0834, 2048)      # queued charge current = 2048 mA (EC 默认)
wr(0x0522, 16600 & 0xFF)
wr(0x0523, (16600 >> 8) & 0xFF)
print("[3] 充电电压 16600mV / 电流 2048mA 已写入")

# === 步骤5: 触发 SMBus 重发（bit0=Current, bit1=Voltage）===
time.sleep(0.3)
wr(0x0832, 0x03)       # bit0|bit1 = 同时重发两个
print("[4] SMBus 重发触发 bit0|bit1")

# === 步骤6: 等待并验证 ===
for i in range(5):
    time.sleep(1)
    cur = rdw(0x0434)
    if cur > 32767: cur -= 65536
    vol = rdw(0x0438)
    desired = rdw(0x0522)
    queued = rdw(0x0836)
    status(f"t+{i+1}s")

kernel32.CloseHandle(h)
