from pathlib import Path

# 4.9 Linux bin: WindowsVista 上下文扩展 dump（AppearanceProxyStyle 类群）
data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract_49\plecs\PLECS.bin").read_bytes()
i = data.find(b"WindowsVista")
chunk = data[i-256:i+512]
asc = "".join(chr(c) if 32 <= c < 127 else "." for c in chunk)
print("4.9 WindowsVista wide ctx:")
print(asc)
print()
# 5.0 bin: 同区域找 AppearanceProxyStyle
d5 = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\PLECS.bin").read_bytes()
for pat in (b"AppearanceProxyStyle", b"ClickableLabel", b"PlecsComboBox"):
    n = d5.count(pat)
    k = d5.find(pat)
    print(f"5.0 bin {pat.decode()}: x{n} @ {hex(k) if k != -1 else '-'}")
    if k != -1:
        ctx = d5[max(0,k-96):k+160]
        asc2 = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
        print(f"   ctx: {asc2!r}")
