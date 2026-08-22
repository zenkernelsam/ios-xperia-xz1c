from pathlib import Path

# PLECS.bin: Linux 版可能把 "Fusion" 存成别的形式（QString UTF-16? 或编译器拆分）
# 全文件搜 Fusion 的所有变体
data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\PLECS.bin").read_bytes()
for pat, label in [(b"Fusion", "ascii"), b"F\x00u\x00s\x00i\x00o\x00n\x00".hex() and (b"F\x00u\x00s\x00i\x00o\x00n\x00", "utf16")]:
    cnt = data.count(pat)
    print(f"Fusion {label}: x{cnt}")
    i = data.find(pat)
    seen = 0
    while i != -1 and seen < 20:
        ctx = data[max(0, i-40):i+48]
        asc = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
        # 过滤 LLVM noise
        if not any(x in asc for x in ("llvm", "Loop", "loop", "Macro", "N12_", "$")):
            print(f"  @{hex(i)}: {asc!r}")
        seen += 1
        i = data.find(pat, i + 1)
