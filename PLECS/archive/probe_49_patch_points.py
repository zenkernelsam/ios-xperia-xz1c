from pathlib import Path
import struct

# 4.9 Linux: 定位样式工厂的补丁点位（对照 5.0 方法论）
# 已知：4.9 用 QApplication::setStyle(QString) 重载，"WindowsVista"/"Fusion" 是独立串
data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract_49\plecs\PLECS.bin").read_bytes()
print(f"size={len(data):,}")

# 字符串 VA（从 IDA 分析已知）
VISTA_VA, FUSION_VA = 0x5A64F30, None
# Fusion 独立串在哪？（探针说 x9，其中 LLVM 区一个；IDA 显示 light 分支引用 aLoopFusion_0+5？
# 不——4.9 的 fromUtf8 引用的是哪个？需要从 IDA 拿。先本地算文件偏移换算参数）

def parse_secs(data):
    e_shoff = struct.unpack_from("<Q", data, 0x28)[0]
    e_shentsize = struct.unpack_from("<H", data, 0x3A)[0]
    e_shnum = struct.unpack_from("<H", data, 0x3C)[0]
    secs = []
    for i in range(e_shnum):
        off = e_shoff + i * e_shentsize
        name, typ, flags, addr, offset, size, link, info, align, entsize = struct.unpack_from("<IIQQQQIIQQ", data, off)
        secs.append((addr, offset, size))
    return secs

secs = parse_secs(data)
def va2off(va):
    for addr, off, sz in secs:
        if addr and addr <= va < addr + sz:
            return off + (va - addr)
    return None

# 验证 WindowsVista 串
off = va2off(VISTA_VA)
print(f"vista VA {hex(VISTA_VA)} -> file {hex(off)}: {data[off:off+16]}")

# 找所有 \0Fusion\0 或 "Fusion\x00" 独立串（排除 Loop Fusion）
hits = []
i = data.find(b"Fusion\x00")
while i != -1:
    before = data[i-1:i]
    if before == b"\x00":
        hits.append(i)
    i = data.find(b"Fusion\x00", i + 1)
print(f"standalone 'Fusion\\0' candidates: {[hex(h) for h in hits]}")
for h in hits:
    ctx = data[h-40:h+48]
    asc = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
    print(f"  @{hex(h)}: {asc!r}")
