from pathlib import Path

# 4.9 Linux 补丁点位侦察（纯文件侧，配合已有 IDA 分析结论）：
# light 分支 @0x11CF680: fromUtf8(&v8, 12, "WindowsVista") -> setStyle(QString)
# dark 分支  @0x11CF810: fromUtf8(&v6, 6, "Fusion") -> QProxyStyle
# 策略：light 分支 "WindowsVista"(12) -> "Windows"(7)：
#   - lea 指向 0x5A64F30 不变（串就在那，改内容+长度即可）
#   - 串内容: "WindowsVista\0" -> "Windows\0\0\0\0\0\0"（12字节区内改写，尾部补零）
#   - 长度立即数: mov esi, 12 -> 7
# dark 分支的 "Fusion" 不动（暗色下 QProxyStyle 包装 Fusion 是 4.9 的设计，
# 改成 Windows 会导致暗色调色板配复古控件，观感未知——保守起见只改亮色分支）
# 另：5.0 的教训是 fromUtf8 长度必须匹配。4.9 light 分支长度立即数在哪？
# 从 IDA 反编译看：fromUtf8(&v8, 12LL, "WindowsVista") —— 12 是第二参数（esi）

data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract_49\plecs\PLECS.bin").read_bytes()
DELTA = 0x400000  # VA - file（.text 区段，之前验证过）

# 1) 找 light 分支的 mov esi, 12（在 call fromUtf8 之前）
# fromUtf8 调用点：IDA 显示 0x11CF69F 是 call（反编译注释 0x11cf69f）
# mov esi, 12 应该在其前几个字节：模式 BE 0C 00 00 00
import re
zone_start = 0x11CF680 - 0x400000
zone = data[zone_start:zone_start + 0x80]
mov_hits = [m.start() + zone_start for m in re.finditer(b"\xbe\x0c\x00\x00\x00", zone)]
print("mov esi,12 candidates in light branch:", [hex(v + 0x400000) for v in mov_hits])
for h in mov_hits:
    ctx = data[h-8:h+13]
    print(f"  @{hex(h + 0x400000)} (file {hex(h)}): {ctx.hex(' ')}")

# 2) lea 指向 WindowsVista 串的指令（0x11CF695 附近，IDA xref 显示）
# lea rdx, [rip+disp] -> 0x5A64F30
# 搜 48 8D 15 模式并回算目标
lea_hits = []
for m in re.finditer(b"\x48\x8d\x15", zone):
    pos = m.start() + zone_start
    disp = int.from_bytes(data[pos+3:pos+7], "little", signed=True)
    tgt_va = pos + 0x400000 + 7 + disp
    if tgt_va == 0x5A64F30:
        lea_hits.append((pos + 0x400000, disp))
print(f"\nlea rdx -> WindowsVista(0x5A64F30): {[(hex(v), hex(d)) for v, d in lea_hits]}")
for va, d in lea_hits:
    off = va - 0x400000
    print(f"  @{hex(va)} (file {hex(off)}): {data[off:off+7].hex(' ')}")

# 3) 串内容确认
voff = 0x5A64F30 - 0x400000
print(f"\nWindowsVista string @ file {hex(voff)}: {data[voff:voff+16]!r}")
