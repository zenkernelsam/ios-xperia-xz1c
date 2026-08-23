from pathlib import Path

# 验证用户三点观察的底层证据
# 1) wayland 插件：4.9 包 vs 5.0 包的 platforms 目录
for label, base in [("4.9", r"D:\Desktop\Patch\PLECS\archive\linux_extract_49\plecs"),
                    ("5.0", r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs")]:
    p = Path(base) / "plugins" / "platforms"
    files = sorted(f.name for f in p.iterdir()) if p.exists() else ["DIR NOT FOUND"]
    has_wayland = any("wayland" in f for f in files)
    print(f"[{label}] platforms/: {files}")
    print(f"      wayland plugin: {'YES' if has_wayland else 'NO'}\n")

# 2) Qt 版本（鼠标光标主题行为与 Qt 版本相关）
for label, f in [("4.9", r"D:\Desktop\Patch\PLECS\archive\linux_extract_49\plecs\libQt6Core.so.6"),
                 ("5.0", r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\libQt6Core.so.6")]:
    data = Path(f).read_bytes()
    i = data.find(b"Qt 6.")
    print(f"[{label}] {data[i:i+40].decode(errors='replace') if i != -1 else '?'}")

# 3) dark mode 机制差异已在 IDA 分析中实锤：
#    4.9: light=WindowsVista候选 / dark=QProxyStyle(Fusion)+暗色调色板 (plecs49_apply_dark_style)
#    5.0: 统一工厂，dark 只换调色板不换样式对象
print("\n[dark mode] 4.9 = QProxyStyle(Fusion)+palette (IDA 0x11CF810 实锤)")
print("[dark mode] 5.0 = 同一样式对象 + setPalette 切换 (IDA 0x1BB2C70 实锤)")
