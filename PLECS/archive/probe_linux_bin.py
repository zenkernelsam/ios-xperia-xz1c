from pathlib import Path

# PLECS.bin: 找样式候选区（Windows 版是 "WindowsVista\0\0Fusion" 或 5.0 的孤立 "Fusion"）
data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\PLECS.bin").read_bytes()
print(f"PLECS.bin size: {len(data):,}")

# 精确找 \0Fusion\0 形式（排除 LLVM 的 loop-fusion 等）
import re
hits = [m.start() for m in re.finditer(rb"\x00Fusion\x00", data)]
print(f"'\\0Fusion\\0' hits: {[hex(h) for h in hits]}")
for h in hits:
    ctx = data[h-64:h+72]
    asc = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
    print(f"@{hex(h)}: {asc!r}")
    print()

# dark mode / PLECS Colors 区域定位（5.0 exe 里 Fusion 就在这附近）
for pat in (b"PLECS Colors", b'dark mode is set in the'):
    i = data.find(pat)
    print(f"{pat.decode()!r} @ {hex(i) if i != -1 else 'NOT FOUND'}")
    if i != -1:
        # 在附近 ±512 找 Fusion
        zone = data[max(0,i-512):i+512]
        m = zone.find(b"Fusion")
        if m != -1:
            abs_off = max(0,i-512) + m
            ctx = data[abs_off-48:abs_off+56]
            asc = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
            print(f"  nearby 'Fusion' @ {hex(abs_off)}: {asc!r}")
