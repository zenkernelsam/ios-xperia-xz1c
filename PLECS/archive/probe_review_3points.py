from pathlib import Path
import struct, re

# 独立复核「用户三点观察考证」章节的二进制证据链
B49 = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract_49\plecs")
B50 = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs")

print("=" * 70)
print("[1] 4.9 包根目录 wayland 库存在性")
way49 = sorted(f.name for f in B49.iterdir() if "Wayland" in f.name)
print(f"    4.9: {way49 if way49 else 'ABSENT'}")
way50 = sorted(f.name for f in B50.iterdir() if "Wayland" in f.name)
print(f"    5.0: {way50}")

print("=" * 70)
print("[2] libqxcb.so 薄壳比对")
for label, base in (("4.9", B49), ("5.0", B50)):
    p = base / "plugins" / "platforms" / "libqxcb.so"
    d = p.read_bytes()
    has_cursor = b"libxcb-cursor" in d
    # 找 NEEDED 里的 xcb 库列表
    neededs = sorted(set(re.findall(rb"libxcb-[a-z-]+\.so", d)))
    print(f"    {label}: size={len(d)} libxcb-cursor ref: {has_cursor}")
    print(f"        xcb libs referenced: {[x.decode() for x in neededs]}")

print("=" * 70)
print("[3] 两代 XcbQpa 光标相关 dynsym 导入比对")


def dynsym_imports(path):
    data = Path(path).read_bytes()
    # 找 .dynsym 和 .dynstr 段
    e_shoff = struct.unpack_from("<Q", data, 0x28)[0]
    e_shentsize = struct.unpack_from("<H", data, 0x3A)[0]
    e_shnum = struct.unpack_from("<H", data, 0x3C)[0]
    e_shstrndx = struct.unpack_from("<H", data, 0x3E)[0]
    secs = []
    for i in range(e_shnum):
        off = e_shoff + i * e_shentsize
        name, typ, flags, addr, offset, size, link, info, align, entsize = struct.unpack_from("<IIQQQQIIQQ", data, off)
        secs.append({"name_off": name, "type": typ, "addr": addr, "offset": offset,
                     "size": size, "link": link, "entsize": entsize})
    shstr = secs[e_shstrndx]
    for s in secs:
        end = data.find(b"\0", shstr["offset"] + s["name_off"])
        s["name"] = data[shstr["offset"] + s["name_off"]:end].decode(errors="replace")
    dynsym = next(s for s in secs if s["name"] == ".dynsym")
    strtab = secs[dynsym["link"]]
    undef = []
    n = dynsym["size"] // dynsym["entsize"]
    for i in range(n):
        off = dynsym["offset"] + i * dynsym["entsize"]
        name_off, info, other, shndx, value, size = struct.unpack_from("<IBBHQQ", data, off)
        if shndx == 0:  # UND
            end = data.find(b"\0", strtab["offset"] + name_off)
            nm = data[strtab["offset"] + name_off:end].decode(errors="replace")
            undef.append(nm)
    return undef


cur49 = [s for s in dynsym_imports(B49 / "libQt6XcbQpa.so.6") if "cursor" in s.lower()]
cur50 = [s for s in dynsym_imports(B50 / "libQt6XcbQpa.so.6") if "cursor" in s.lower()]
print(f"    4.9 cursor imports ({len(cur49)}): {sorted(cur49)}")
print(f"    5.0 cursor imports ({len(cur50)}): {sorted(cur50)}")
print(f"    逐项一致: {sorted(cur49) == sorted(cur50)}")

print("=" * 70)
print("[4] 5.0 WaylandClient 光标管线符号")
w50 = (B50 / "libQt6WaylandClient.so.6").read_bytes()
for needle in (b"QWaylandCursor", b"wl_cursor_theme_load", b"wl_cursor_theme_get_cursor",
               b"cursor_shape", b"wp_cursor_shape"):
    cnt = w50.count(needle)
    print(f"    {needle.decode():<28} x{cnt}")

print("=" * 70)
print("[5] Linux qt.conf 内容")
for label, base in (("4.9", B49), ("5.0", B50)):
    qc = base / "qt.conf"
    print(f"    {label}: {qc.read_text().strip()!r}")

print("=" * 70)
print("[6] 两代 Gui 库 wayland 探测串")
for label, base in (("4.9", B49), ("5.0", B50)):
    gui = (base / "libQt6Gui.so.6").read_bytes()
    hits = {}
    for k in (b"XDG_SESSION_TYPE", b"WAYLAND_DISPLAY", b"xcb\x00"):
        hits[k.decode(errors='replace')] = gui.count(k)
    print(f"    {label}: {hits}")
