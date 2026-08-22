from pathlib import Path

# Linux Widgets: 静态插件 keys 数组通常在 .data.rel.ro，找指向 "fusion"/"Fusion" 串的指针表
# ELF64 PIE: 指针在文件里是 0（重定位填），但相对偏移常量数组可能存在
# 更直接：找 QStyleFactory::create 的 key 匹配逻辑用的字符串 "Fusion"（类名短名）
data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\libQt6Widgets.so.6").read_bytes()
print("count 'Fusion\\0':", data.count(b"Fusion\x00"))
i = data.find(b"Fusion\x00")
while i != -1:
    ctx = data[max(0, i-56):i+40]
    asc = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
    print(f"@{hex(i)}: {asc!r}")
    i = data.find(b"Fusion\x00", i + 1)
