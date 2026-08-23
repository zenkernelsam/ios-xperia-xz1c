from pathlib import Path

data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract_49\plecs\PLECS.bin").read_bytes()
i = data.find(b"Fusion")
n = 0
while i != -1 and n < 12:
    ctx = data[max(0, i - 48):i + 56]
    asc = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
    print(f"@{hex(i)}: {asc!r}")
    n += 1
    i = data.find(b"Fusion", i + 1)
print("total:", data.count(b"Fusion"))
