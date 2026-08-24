# -*- coding: utf-8 -*-
"""reflect_lhm.py - 反射 LibreHardwareMonitorLib 找 Ring0/内存读取接口"""
import clr  # pythonnet

dll = r"C:\Program Files (x86)\FanControl\LibreHardwareMonitorLib.dll"
try:
    clr.AddReference(dll)
    import LibreHardwareMonitor
    print("loaded LibreHardwareMonitor OK")
    # 列出所有类型
    types = [t for t in LibreHardwareMonitor.Hardware.__dict__] if hasattr(LibreHardwareMonitor, 'Hardware') else []
except Exception as e:
    print("pythonnet load error:", e)
    print("(需要 pip install pythonnet)")
