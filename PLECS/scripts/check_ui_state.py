#!/usr/bin/env python3
"""check_ui_state3.py - UI 层终审。关键认知：
本 exe 的 .text vaddr(0x1000) != vsize(0x2F78F93)+... 但 mapping 是线性的：
  file 0x400 -> VA 0x140001000, 即 VA = IB + 0x1000 + (off - 0x400)（对 .text 内）
三处 lea 的 file offsets 0x2879D1/0x58DF9F/0x58DFFE 都在 .text 内。
style_patch_auto 的 disp32 计算用 VA=base+tva+i，其 o2r 逻辑与 PE 一致，
所以最终目标 VA 0x141019b7e 应该对应 plant 区（.text 内, file 0x1018F7E）。
验证: IB+0x1000+(0x1018F7E-0x400) = 0x141019B7E. 对！
之前 rva fail 是因为我把 IB(0x140000000) 当 rva 用了 — target_va - IB = 0x1019b7e,
而 0x1019b7e 不等于 0x1018F7E+0xC00? 0x141019b7e - 0x140000000 = 0x1019b7e;
0x1019b7e - 0x1000 + 0x400 = 0x1018F7E. 对得上！so r2o 需要用 rva 查表:
0x1019b7e 在 .text vaddr 0x1000..0x2F79000 内 -> rawptr 0x400 + (0x1019b7e-0x1000)
= 0x1018F7E. 之前 fail 是因为 secs 表元组序是 (vaddr,vsize,rawptr,rawsz) 而
r2o 用了 max(vs,rs) 且条件 va<=rva<va+max — 0x1019b7e < 0x1000+0x2F79000=0x2F7A000 满足...
除非我的 r2o 元组顺序错了。重新显式实现。"""
import struct
import sys

PATH = sys.argv[1]
data = open(PATH, "rb").read()
IB = 0x140000000

pe = struct.unpack_from("<I", data, 0x3C)[0]
nsec = struct.unpack_from("<H", data, pe+6)[0]
opt_size = struct.unpack_from("<H", data, pe+20)[0]
so = pe + 24 + opt_size
secs = []
for _ in range(nsec):
    name = data[so:so+8].rstrip(b"\0").decode()
    vsize, vaddr, rawsz, rawptr = struct.unpack_from("<IIII", data, so+8)
    secs.append((name, vaddr, vsize, rawptr, rawsz))
    so += 40

def r2o(rva):
    for name, va, vs, rp, rs in secs:
        if va <= rva < va + max(vs, rs):
            return rp + (rva - va)
    return None

def o2r(off):
    for name, va, vs, rp, rs in secs:
        if rp <= off < rp + rs:
            return va + (off - rp)
    return None

plant = data[0x1018F7E:0x1018F7E+16].split(b"\0")[0]
print("plant @0x1018F7E:", plant)

# 皮肤名白名单（非空即视为有 plant，具体 key 合法性看 lea 指向）
KNOWN = (b"windowsvista", b"windows11", b"Windows", b"Fusion")
planted = plant in KNOWN
all_ok = planted
for ins_off in (0x2879D1, 0x58DF9F, 0x58DFFE):
    got = data[ins_off:ins_off+3]
    if got != b"\x48\x8d\x15":
        print(f"  @{hex(ins_off)}: {got.hex(' ')} NOT LEA")
        all_ok = False
        continue
    disp = struct.unpack_from("<i", data, ins_off+3)[0]
    ins_va = IB + o2r(ins_off)
    target_va = ins_va + 7 + disp
    toff = r2o(target_va - IB)
    if toff is None:
        print(f"  @{hex(ins_off)} -> VA {hex(target_va)}: r2o FAIL")
        all_ok = False
        continue
    s = data[toff:toff+24].split(b"\0")[0]
    print(f"  @{hex(ins_off)} -> VA {hex(target_va)} -> {s!r}")
    if s not in KNOWN:
        all_ok = False

print()
if all_ok and planted:
    print("VERDICT: UI =", plant.decode(), "ACTIVE")
else:
    print("VERDICT: UI PATCH ABSENT/WRONG")
