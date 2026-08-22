from pathlib import Path

# Linux 包三件套探针：PLECS.bin / libQt6Widgets.so.6 / libQt6Core.so.6
BASE = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs")
targets = {
    "bin":  BASE / "PLECS.bin",
    "widgets": BASE / "libQt6Widgets.so.6",
    "core": BASE / "libQt6Core.so.6",
}

for label, p in targets.items():
    data = p.read_bytes()
    print(f"=== [{label}] {p.name}  size={len(data):,} ===")
    # Qt 版本横幅
    i = data.find(b"Qt 6.")
    if i != -1:
        print("  banner:", repr(data[i-4:i+40]))
    # 样式 key 注册表（静态插件 iid）
    j = data.find(b"org.qt-project.Qt.QStyleFactoryInterface")
    if j != -1:
        chunk = data[j:j+72]
        asc = "".join(chr(b) if 32 <= b < 127 else "." for b in chunk)
        print(f"  QStyleFactoryInterface @ {hex(j)}: {asc!r}")
    else:
        print("  QStyleFactoryInterface: NOT FOUND")
    # 样式类名
    for cls in (b"QFusionStyle", b"QWindowsStyle", b"QWindowsVistaStyle", b"QWindows11Style"):
        n = data.count(cls)
        if n:
            k = data.find(cls)
            print(f"  {cls.decode():<20} x{n:<3} first@{hex(k)}")
    # exe/bin 内 Fusion 字符串
    if label == "bin":
        m = data.find(b"Fusion")
        while m != -1:
            ctx = data[max(0, m-48):m+56]
            asc = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
            interesting = "WindowsVista" in asc or "dark mode" in asc or "PLECS Colors" in asc
            print(f"  'Fusion' @ {hex(m)}{'  <== INTERESTING' if interesting else ''}: {asc!r}")
            m = data.find(b"Fusion", m + 1)
    print()
