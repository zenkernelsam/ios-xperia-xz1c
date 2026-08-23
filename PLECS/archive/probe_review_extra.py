from pathlib import Path

# 补充复核：观察1声称的「QT_QPA_PLATFORM 只是环境变量名表」+ XcbQpa 存在性
B49 = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract_49\plecs")
B50 = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs")

print("[A] 两代根目录 XcbQpa / Wayland 运行库:")
for label, base in (("4.9", B49), ("5.0", B50)):
    libs = sorted(f.name for f in base.iterdir()
                  if "Xcb" in f.name or "Wayland" in f.name)
    print(f"    {label}: {libs}")

print("\n[B] 5.0 PLECS.bin 中 QT_QPA_PLATFORM 上下文:")
d = (B50 / "PLECS.bin").read_bytes()
i = d.find(b"QT_QPA_PLATFORM")
while i != -1:
    ctx = d[max(0, i - 40):i + 60]
    asc = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
    print(f"    @{hex(i)}: {asc!r}")
    i = d.find(b"QT_QPA_PLATFORM", i + 1)

print("\n[C] 4.9 PLECS.bin 中 QT_QPA_PLATFORM 上下文:")
d49 = (B49 / "PLECS.bin").read_bytes()
j = d49.find(b"QT_QPA_PLATFORM")
while j != -1:
    ctx = d49[max(0, j - 40):j + 60]
    asc = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
    print(f"    @{hex(j)}: {asc!r}")
    j = d49.find(b"QT_QPA_PLATFORM", j + 1)
