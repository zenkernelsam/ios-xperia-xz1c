from pathlib import Path
import struct

# 诊断：Linux Widgets 的静态样式插件 keys() 到底注册了什么 key
# 方法：QStyleFactory::keys() @ 0x258C30 (598B→750B) 会遍历静态插件实例并读 keys()
# 静态插件数据结构：QPluginLoader 静态表在 .data.rel.ro，含指向 keys 字符串数组的指针
# 更直接：找 "windowsvista"/"windows11"/"Windows" 短串在 Widgets 里的存在性

data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\libQt6Widgets.so.6").read_bytes()
print(f"Widgets size={len(data):,}")

# 1) 全部候选 key 串存在性
for k in (b"windowsvista", b"windows11", b"Windows\x00", b"fusion\x00", b"Fusion\x00",
          b"qmodernwindowsstyle", b"QWindowsVistaStylePlugin", b"QWindows11StylePlugin",
          b"QWindowsStylePlugin"):
    cnt = data.count(k)
    first = data.find(k)
    ctx = ""
    if first != -1:
        chunk = data[max(0, first-32):first+len(k)+32]
        ctx = "".join(chr(c) if 32 <= c < 127 else "." for c in chunk)
    print(f"{k.decode(errors='replace'):<26} x{cnt:<3} {ctx!r}")

# 2) 5.0 Windows 版 Widgets 对照（已知注册 fusion+Windows）
wdata = Path(r"D:\plecs50\Qt6WidgetsPlexim.dll").read_bytes()
print("\n--- Windows DLL 对照 ---")
for k in (b"windowsvista", b"windows11", b"Windows\x00", b"fusion\x00"):
    print(f"{k.decode(errors='replace'):<26} x{wdata.count(k)}")
