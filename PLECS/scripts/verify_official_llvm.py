# -*- coding: utf-8 -*-
"""
决定性对照: 官方 4.9.10 PLECS.exe 中 LLVM misched 选项注册的回调形态
若官方版回调也是 3 字节 stub (xor eax,eax;ret) -> 破解版 0x614760 = 合法, 100% 定案
"""
import re
import struct
import sys

from capstone import Cs, CS_ARCH_X86, CS_MODE_64

sys.stdout.reconfigure(encoding="utf-8", errors="replace")

PATH = r"C:\Users\Cisco He\Desktop\PLECS\win_setup_extract\PLECS_official_4.9.10.exe"


def parse_pe(data):
    e = struct.unpack_from("<I", data, 0x3C)[0]
    nsec = struct.unpack_from("<H", data, e + 6)[0]
    opt_size = struct.unpack_from("<H", data, e + 16)[0]
    opt = e + 4 + 20
    secs = []
    for i in range(nsec):
        off = opt + opt_size + i * 40
        nm = data[off:off + 8].split(b"\0")[0].decode(errors="replace")
        vs, va, rs, ra = struct.unpack_from("<IIII", data, off + 8)
        secs.append((nm, va, vs, ra, rs))
    return secs


def rva2off(secs, rva):
    for _, va, vs, ra, rs in secs:
        if va <= rva < va + max(vs, rs):
            return ra + (rva - va)
    return None


def off2rva(secs, off):
    for _, va, vs, ra, rs in secs:
        if ra <= off < ra + rs:
            return va + (off - ra)
    return None


def main():
    data = open(PATH, "rb").read()
    secs = parse_pe(data)
    print("官方 4.9.10 PLECS.exe: %d bytes" % len(data))

    # 1. misched 字符串位置
    mi = data.find(b"misched")
    mi_rva = off2rva(secs, mi)
    print("misched: file 0x%X, RVA 0x%X" % (mi, mi_rva))

    # 2. 扫描 .text 找 RIP-relative 引用 (48 8D / 4C 8D + rel32)
    text = next(s for s in secs if s[0] == ".text")
    _, tv, _, tra, trs = text
    tdata = data[tra:tra + trs]
    lea_rx = re.compile(b"\x48\x8D[\x05\x0D\x15\x1D\x25\x2D\x35\x3D]....")
    lea4c = re.compile(b"\x4C\x8D[\x05\x0D\x15\x1D\x25\x2D\x35\x3D]....")
    refs = []
    for rx in (lea_rx, lea4c):
        for m in rx.finditer(tdata):
            pos = tra + m.start()
            rel = struct.unpack_from("<i", tdata, m.start() + 3)[0]
            tgt = ((tv + (pos - tra) + 7 + rel) & 0xFFFFFFFF)
            if tgt == mi_rva:
                refs.append(pos)
    print("misched 的 RIP-relative 引用: %d 处" % len(refs))
    for r in refs:
        print("  指令 @ file 0x%X (RVA 0x%X)" % (r, tv + (r - tra)))

    if not refs:
        print("无引用 (可能通过其他方式)")
        return

    # 3. 反汇编引用点所在函数, 找注册的回调地址 (mov [mem], func / lea reg, func 模式)
    md = Cs(CS_ARCH_X86, CS_MODE_64)
    for r in refs[:4]:
        # 向前找函数起点 (上一个 CC 填充)
        fstart = r
        while fstart > tra:
            if data[fstart - 1] in (0xCC, 0xC3) and data[fstart - 2] in (0xCC, 0x90):
                break
            fstart -= 1
        fend = min(r + 0x600, tra + trs)
        code = data[fstart:fend]
        print("\n=== 引用点 0x%X 所在函数 (起点 0x%X) ===" % (r, fstart))
        # 收集 mov qword ptr [imm64], imm64 模式 (注册回调)
        cb_re = re.compile(b"\x48\xC7\x05....\x00\x00\x00\x00|\x48\x8D[\x05\x0D\x15\x1D\x25\x2D\x35\x3D]....")
        callbacks = []
        for insn in md.disasm(code, tv + (fstart - tra)):
            if insn.mnemonic == "mov" and "qword ptr" in insn.op_str and "0x" in insn.op_str:
                # mov qword ptr [rip+X], imm 或 mov [mem], reg
                callbacks.append((insn.address, insn.op_str))
            if insn.mnemonic == "lea" and "0x" in insn.op_str:
                callbacks.append((insn.address, insn.op_str))
            if len(callbacks) > 8:
                break
        for addr, ops in callbacks[:8]:
            print("  0x%X: %s" % (addr, ops))
            # 提取目标地址
            m = re.search(r"0x([0-9a-fA-F]+)", ops)
            if m:
                tgt = int(m.group(1), 16)
                # 检查目标处字节 (是否 33 C0 C3 stub)
                toff = rva2off(secs, tgt - 0x140000000 if tgt > 0x140000000 else tgt)
                if toff and toff < len(data):
                    b = data[toff:toff + 8]
                    print("     目标 0x%X 字节: %s %s" % (tgt, b.hex(" "),
                          "<<<< 3字节 stub (33 C0 C3)!" if b[:3] == b"\x33\xc0\xc3" else ""))


if __name__ == "__main__":
    main()
