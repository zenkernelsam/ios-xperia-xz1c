from pathlib import Path

# Linux Widgets: 找静态样式插件的 keys() 字符串区（"fusion" 短串聚集地）
data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\libQt6Widgets.so.6").read_bytes()
print("count 'fusion\\0':", data.count(b"fusion\x00"))
i = data.find(b"fusion\x00")
while i != -1:
    ctx = data[max(0, i-40):i+48]
    asc = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
    if "Windows" in asc or "Fusion" in asc or "FactoryInterface" in asc:
        print(f"@{hex(i)}: {asc!r}")
    i = data.find(b"fusion\x00", i + 1)

# QWindowsStyle 类名上下文
k = data.find(b"QWindowsStyle")
for off in (k, data.find(b"QWindowsStyle", k+1)):
    if off == -1:
        continue
    ctx = data[off-24:off+56]
    asc = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
    print(f"QWindowsStyle @{hex(off)}: {asc!r}")
