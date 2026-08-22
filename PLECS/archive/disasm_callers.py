# -*- coding: utf-8 -*-
"""
反汇编 stub 调用者, 从调用语义判断 0x614760 / 0x119AA0 是否为验证函数
"""
import struct
from capstone import Cs, CS_ARCH_X86, CS_MODE_64

PATH = r"C:\Users\Cisco He\Desktop\PLECS\Plexim PLECS Standalone 4.9.5 x64\Crack\PLECS.exe"

CALLS_614760 = [0x61176E, 0xFF8624, 0x1024F9D, 0x1025173, 0x2F58809, 0x2F58894, 0x2F58A09, 0x2F58A94]
CALLS_119AA0 = [0x36DB2E8, 0x36DB349, 0x36DB363, 0x36DB39D]

STUB_614760 = 0x614760
STUB_119AA0 = 0x119AA0


def parse_pe(data):
    e_lfanew = struct.unpack_from('<I', data, 0x3C)[0]
    coff = e_lfanew + 4
    nsec = struct.unpack_from('<H', data, coff + 2)[0]
    opt_size = struct.unpack_from('<H', data, coff + 16)[0]
    opt = coff + 20
    secs = []
    for i in range(nsec):
        off = opt + opt_size + i * 40
        name = data[off:off + 8].split(b'\0')[0].decode(errors='replace')
        vsize, vaddr, rsize, raddr = struct.unpack_from('<IIII', data, off + 8)
        secs.append((name, vaddr, vsize, raddr, rsize))
    return secs


def rva2off(secs, rva):
    for _, vaddr, vsize, raddr, rsize in secs:
        if vaddr <= rva < vaddr + max(vsize, rsize):
            return raddr + (rva - vaddr)
    return None


def disasm_range(data, secs, start_rva, end_rva, label):
    off = rva2off(secs, start_rva)
    if off is None:
        print("  [!] 0x%X 超出节区" % start_rva)
        return
    code = data[off:off + (end_rva - start_rva)]
    md = Cs(CS_ARCH_X86, CS_MODE_64)
    print("== %s (0x%X - 0x%X) ==" % (label, start_rva, end_rva))
    for insn in md.disasm(code, start_rva):
        mark = ""
        if insn.mnemonic == "call":
            tgt = insn.op_str
            if "0x%X" % STUB_614760 in tgt:
                mark = "  <<<< call 614760"
            elif "0x%X" % STUB_119AA0 in tgt:
                mark = "  <<<< call 119AA0"
        print("  0x%X:  %-8s %s%s" % (insn.address, insn.mnemonic, insn.op_str, mark))


def main():
    with open(PATH, 'rb') as f:
        data = f.read()
    secs = parse_pe(data)

    regions = [
        (0x611200, 0x611A00, "调用者1: 0x61176E 所在函数"),
        (0xFF8100, 0xFF8A00, "调用者2: 0xFF8624 所在函数"),
        (0x1024D00, 0x1025400, "调用者3: 0x1024F9D/0x1025173 所在函数"),
        (0x2F58500, 0x2F58D00, "调用者4: 0x2F58809/0x2F58894/0x2F58A09/0x2F58A94 所在函数"),
        (0x36DB100, 0x36DB800, "调用者5: 0x36DB2E8-0x36DB39D 所在函数"),
    ]
    for s, e, label in regions:
        disasm_range(data, secs, s, e, label)
        print()

    # 指针表上下文
    print("== 指针表 0x3CEC390 (指向 0x614760) 上下文 ==")
    off = rva2off(secs, 0x3CEC390)
    for i in range(-4, 8):
        p = off + i * 8
        val = struct.unpack_from('<Q', data, p)[0]
        print("  [0x%X] 0x%X  (RVA 0x%X)" % (0x3CEC390 + i * 8, val, (val - 0x140000000) & 0xFFFFFFFF))

    print("\n== 指针表 0x3AAD750 (指向 0x119AA0) 上下文 ==")
    off = rva2off(secs, 0x3AAD750)
    for i in range(-4, 8):
        p = off + i * 8
        val = struct.unpack_from('<Q', data, p)[0]
        print("  [0x%X] 0x%X  (RVA 0x%X)" % (0x3AAD750 + i * 8, val, (val - 0x140000000) & 0xFFFFFFFF))


if __name__ == '__main__':
    main()
