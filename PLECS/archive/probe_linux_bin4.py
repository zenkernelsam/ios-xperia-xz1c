from pathlib import Path

data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\PLECS.bin").read_bytes()
i = data.find(b"Fusion")
while i != -1:
    ctx = data[max(0, i-56):i+64]
    asc = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
    print(f"@{hex(i)}: {asc!r}\n")
    i = data.find(b"Fusion", i + 1)
