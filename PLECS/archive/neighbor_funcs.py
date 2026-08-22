# -*- coding: utf-8 -*-
"""
反汇编指针表邻居函数, 检查 license 字符串引用链
若邻居函数引用 license 字符串 -> 指针表是 license 回调表 -> 5连击槽位是被替换的验证函数
"""
import re
import struct
from capstone import Cs, CS_ARCH_X86, CS_MODE_64

PATH = r"C:\Users\Cisco He\Desktop\PLECS\Plexim PLECS Standalone 4.9.5 x64\Crack\PLECS.exe"

# 指针表邻居函数 (0x3CEC390 数组其他槽位 + 0x3AAD750 数组其他槽位)
FUNCS_1 = [0xCA38B0, 0xCA3910, 0xCA8500, 0xD269E0, 0xBEE250, 0xCAC1C0, 0x60f280]
FUNCS_2 = [0x125FF0, 0xA0A9E0, 0xA0A8B0, 0xA09300, 0xA08EF0, 0xA08ED0, 0xA089C0, 0xA08B10, 0x1181A0]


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


def read_cstr(data, rva, secs, maxlen=64):
    off = rva2off(secs, rva)
    if off is None:
        return None
    s = data[off:off + maxlen]
    end = s.find(b'\0')
    if end >= 0:
        s = s[:end]
    if s and all(32 <= b < 127 for b in s):
        return s.decode('ascii')
    return None


def analyze_func(data, secs, f_rva, max_len=0x100):
    off = rva2off(secs, f_rva)
    if off is None:
        print("  [!] 0x%X 超出节区" % f_rva)
        return
    code = data[off:off + max_len]
    md = Cs(CS_ARCH_X86, CS_MODE_64)
    print("\n--- 函数 0x%X ---" % f_rva)
    n = 0
    for insn in md.disasm(code, f_rva):
        if n >= 24:
            print("   ... (截断)")
            break
        n += 1
        # 检测 RIP-relative 内存引用, 解析目标字符串
        m = re.search(r'\[rip \+ 0x([0-9a-fA-F]+)\]', insn.op_str)
        if m:
            disp = int(m.group(1), 16)
            tgt = (insn.address + insn.size + disp) & 0xFFFFFFFF
            s = read_cstr(data, tgt, secs)
            tag = ""
            if s:
                tag = "   -> \"%s\"" % s[:60]
                if any(k in s for k in ("SIGN", "license", "License", "FEATURE", "checkout", "Checkout",
                                        "vendor", "VENDOR", "flex", "Flex", "hostid", "HOSTID",
                                        "trial", "Trial", "expire", "permanent", "Serial")):
                    tag += "  <<<< LICENSE 相关"
            print("  0x%X: %-8s %s%s" % (insn.address, insn.mnemonic, insn.op_str, tag))
        else:
            print("  0x%X: %-8s %s" % (insn.address, insn.mnemonic, insn.op_str))


def main():
    with open(PATH, 'rb') as f:
        data = f.read()
    secs = parse_pe(data)
    print("########## 表1 (0x3CEC390, 含 0x614760 x5) 邻居函数 ##########")
    for f in FUNCS_1:
        analyze_func(data, secs, f)
    print("\n########## 表2 (0x3AAD750, 含 0x119AA0) 邻居函数 ##########")
    for f in FUNCS_2:
        analyze_func(data, secs, f)


if __name__ == '__main__':
    main()
