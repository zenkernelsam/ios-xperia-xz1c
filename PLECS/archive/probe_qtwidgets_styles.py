#!/usr/bin/env python3
"""probe_qtwidgets_styles.py — 枚举 Qt6WidgetsPlexim.dll 内置样式 key 与类"""
import re
from pathlib import Path

data = Path(r"D:\plecs50\Qt6WidgetsPlexim.dll").read_bytes()
print(f"size: {len(data):,}")

# 1) 样式类名清单（ASCII）
for cls in (b"QFusionStyle", b"QWindowsStyle", b"QWindowsVistaStyle",
            b"QWindows11Style", b"QCommonStyle", b"QMacStyle",
            b"QStylePlugin", b"QProxyStyle"):
    n = data.count(cls)
    if n:
        i = data.find(cls)
        print(f"  {cls.decode():<22} x{n:<4} first@{hex(i)}")

# 2) 样式 key 字符串上下文（找 "Fusion"/"Windows" 短串注册点）
for key in (b"Fusion", b"Windows"):
    for m in re.finditer(re.escape(key) + b"\x00", data):
        i = m.start()
        ctx = data[max(0, i-40):i+48]
        printable = ''.join(chr(b) if 32 <= b < 127 else '.' for b in ctx)
        # 只打印像 key 注册表的（前后有其他短串）
        print(f"  key {key.decode():<8}@{hex(i)}  ctx={printable!r}")

# 3) 插件元数据块（QTMETADATA）
i = data.find(b"QTMETADATA")
print(f"QTMETADATA blocks: {data.count(b'QTMETADATA')}")
