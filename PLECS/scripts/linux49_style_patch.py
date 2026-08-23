from pathlib import Path
import hashlib

# 4.9 Linux 样式补丁：light 分支 "WindowsVista"(12) -> "Windows"(7)
# 点位（3 处 / 12 字节）：
#   [1] file 0x5664F30 : 串内容 "WindowsVista\0" -> "Windows\0"+5x00（12B 区内改写）
#   [2] file 0xDCF695  : lea disp32 不变！（串地址没变，只改内容）→ 无需补丁
#   [3] file 0xDCF690  : mov esi, 12 -> 7（BE 0C 00 00 00 -> BE 07 00 00 00）
# 等等——[2] 不需要改！因为串物理地址没动，只是内容变短（尾部补零不影响 fromUtf8 按 len 读）
# 所以实际只有 2 处：串内容 + 长度立即数

p = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract_49\plecs\PLECS.bin")
data = bytearray(p.read_bytes())
print(f"[*] {p}  size={len(data):,}")
print(f"[*] sha256(before) = {hashlib.sha256(data).hexdigest()}")

patches = [
    # (file_off, expected_orig, new_bytes, desc)
    (0x5664F30, b"WindowsVista\x00\x00\x00\x00",
     b"Windows\x00\x00\x00\x00\x00\x00",
     "string: WindowsVista -> Windows (pad zeros)"),
    (0xDCF690, b"\xBE\x0C\x00\x00\x00",
     b"\xBE\x07\x00\x00\x00",
     "mov esi, 12 -> 7 (fromUtf8 len for 'Windows')"),
]

# 断言
for off, orig, _new, _d in patches:
    actual = bytes(data[off:off + len(orig)])
    assert actual == orig, f"mismatch @ {hex(off)}: {actual.hex(' ')}"
print("[+] all pre-write assertions passed")

for off, _orig, new, d in patches:
    data[off:off + len(new)] = new
    print(f"[+] patched @ {hex(off)}: {d}")

out = p.parent / "PLECS.bin.Windows.uipatched"
out.write_bytes(bytes(data))
chk = out.read_bytes()
for off, _orig, new, _d in patches:
    assert bytes(chk[off:off + len(new)]) == new
print(f"[OK] wrote {out}")
print(f"[*] sha256(after)  = {hashlib.sha256(chk).hexdigest()}")
