from pathlib import Path
import struct

# 独立验证：PLECS.bin 链接的 xcb 系 .so 需要哪些符号（从 dynstr 抓依赖证据）
data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\libQt6XcbQpa.so.6").read_bytes()
print(f"libQt6XcbQpa.so.6 size={len(data):,}")

# 未定义符号表里搜 xcb_* 函数名片段
for needle in (b"xcb_cursor_", b"xcb_xinerama", b"xcb_icccm", b"xcb_image_",
               b"xcb_keysyms", b"xcb_randr", b"xcb_render_", b"xcb_xkb",
               b"xkbcommon"):
    cnt = data.count(needle)
    first = data.find(needle)
    ctx = ""
    if first != -1:
        chunk = data[max(0,first-8):first+40]
        ctx = "".join(chr(c) if 32 <= c < 127 else "." for c in chunk)
    print(f"{needle.decode():<16} x{cnt:<3} {ctx!r}")

# 主程序 PLECS.bin 也查（它直接链了 X11 相关吗）
bin_data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\PLECS.bin").read_bytes()
print("\nPLECS.bin:")
for needle in (b"xcb_cursor_", b"XkbQueryExtension", b"libxcb"):
    cnt = bin_data.count(needle)
    print(f"{needle.decode():<20} x{cnt}")
