from pathlib import Path

# 探针 v5（收官）：定位 "wayland 优先" 请求的来源
# 候选载体: PLECS.bin 内嵌字符串 / 启动脚本 / qt.conf / 环境变量设置代码
import re
BASES = [
    ("4.9", r"D:\Desktop\Patch\PLECS\archive\linux_extract_49\plecs"),
    ("5.0", r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs"),
]

for label, base in BASES:
    print(f"===== [{label}] =====")
    root = Path(base)
    # 1) qt.conf 与启动脚本
    for f in sorted(root.glob("*")):
        if f.is_file() and f.suffix.lower() in (".conf", ".sh") or f.name == "qt.conf":
            txt = f.read_bytes()
            hits = [m.decode() for m in (b"wayland", b"QT_QPA_PLATFORM") if m in txt]
            print(f"  {f.name}: {'HIT ' + str(hits) if hits else 'clean'}")
    # 2) PLECS.bin 内嵌串扫描（UTF-8）
    binf = root / "PLECS.bin"
    data = binf.read_bytes()
    spots = []
    for m in (b"wayland", b"QT_QPA_PLATFORM"):
        start = 0
        while True:
            i = data.find(m, start)
            if i == -1:
                break
            ctx = data[max(0, i-48):i+len(m)+48]
            printable = re.sub(rb"[^\x20-\x7e]", b".", ctx).decode()
            spots.append((m.decode(), hex(i), printable))
            start = i + 1
    print(f"  PLECS.bin ({len(data):,} B):")
    for m, off, ctx in spots[:12]:
        print(f"    [{m} @ {off}] ...{ctx}...")
    print(f"    total spots: {len(spots)}")
    # 3) libQt6Gui.so.6 的默认平台选择逻辑（XDG_SESSION_TYPE=wayland -> 默认平台名取 wayland）
    g = next(root.glob("**/libQt6Gui.so.6"))
    gdata = g.read_bytes()
    for m in (b"XDG_SESSION_TYPE", b"WAYLAND_DISPLAY", b"wayland"):
        cnt = gdata.count(m)
        i = gdata.find(m)
        extra = f" first@{hex(i)}" if i != -1 else ""
        print(f"  {g.name}: {m.decode()} x{cnt}{extra}")
    print()
