from pathlib import Path

# 4.9: Fusion 串不是独立 \0 前缀——直接搜全部 Fusion 出现点，找 light 分支引用的那个
data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract_49\plecs\PLECS.bin").read_bytes()
i = data.find(b"Fusion")
while i != -1:
    ctx = data[max(0,i-48):i+56]
    asc = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
    if "llvm" not in asc and "Loop" not in asc and "Macro" not in asc:
        print(f"@{hex(i)}: {asc!r}")
    i = data.find(b"Fusion", i + 1)
