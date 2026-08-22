from pathlib import Path

# PLECS.bin: "PLECS Colors" 附近 ±2KB 找 Fusion（开发者调色工具引用它）
data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\PLECS.bin").read_bytes()
i = data.find(b"PLECS Colors")
zone = data[i-2048:i+2048]
m = zone.find(b"Fusion")
while m != -1:
    abs_off = i - 2048 + m
    ctx = data[abs_off-64:abs_off+64]
    asc = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
    print(f"Fusion near PLECS-Colors @ {hex(abs_off)}: {asc!r}\n")
    m = zone.find(b"Fusion", m + 1)

# 全文件找 click to change（调色工具字符串群，Fusion 应在其后不远）
j = data.find(b"click to reset")
print(f"'click to reset' @ {hex(j)}")
if j != -1:
    zone2 = data[j:j+4096]
    m2 = zone2.find(b"Fusion")
    if m2 != -1:
        abs2 = j + m2
        ctx = data[abs2-64:abs2+64]
        asc = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
        print(f"Fusion after click-to-reset @ {hex(abs2)}: {asc!r}")
