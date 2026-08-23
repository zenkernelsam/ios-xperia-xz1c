from pathlib import Path

# 探针 v3：白色鼠标根因二选一
#  假说 A(旧笔记): Qt 6.8 xcb 层新增光标主题感知 -> 已被 v2 探针否定(两代都有 xcb-cursor)
#  假说 B(新):     平台后端分歧 —— 5.0 带 wayland 插件且 Qt 默认 wayland 优先,
#                  Wayland 会话下 5.0 走 QWaylandCursor(wl_cursor 解析),
#                  4.9 无插件回落 xcb(xcb-cursor 走系统主题) -> 光标管线不同
BASES = [
    ("4.9", r"D:\Desktop\Patch\PLECS\archive\linux_extract_49\plecs"),
    ("5.0", r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs"),
]

WAYL_MARKERS = [
    b"wl_cursor_theme_load",
    b"wl_cursor_theme_get_cursor",
    b"XCURSOR_THEME",
    b"QWaylandCursor",
    b"cursor_shape",           # wp_cursor_shape_v1 协议痕迹
]
CORE_VERN = [b"Qt 6.5.", b"Qt 6.8.", b"6.5.", b"6.8."]

for label, base in BASES:
    print(f"===== [{label}] =====")
    # 1) WaylandClient 运行库存在性
    wc = list(Path(base).glob("**/libQt6WaylandClient.so*"))
    print(f"libQt6WaylandClient: {[f.name for f in wc] if wc else 'ABSENT'}")
    for f in wc:
        data = f.read_bytes()
        hits = [m.decode() for m in WAYL_MARKERS if m in data]
        print(f"  {f.name}: {hits}")
    # 2) 全包扫 wayland 插件本体
    wp = list(Path(base).glob("plugins/**/libqwayland*"))
    print(f"wayland platform plugins: {[f.name for f in wp] if wp else 'ABSENT'}")
    # 3) Core 版本串复核
    core = Path(base) / "libQt6Core.so.6"
    if not core.exists():
        cands = list(Path(base).glob("**/libQt6Core.so.6"))
        core = cands[0]
    data = core.read_bytes()
    ver = None
    for m in CORE_VERN:
        i = data.find(m)
        if i != -1:
            ver = data[max(0, i-2):i+14].decode(errors="replace")
            break
    print(f"Core version string: {ver}")
    print()
