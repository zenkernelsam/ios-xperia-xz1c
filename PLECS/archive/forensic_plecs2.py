# -*- coding: utf-8 -*-
"""
第二轮取证: 验证字符串改写痕迹 + 修复版 LEA xref + patch 点上下文
"""
import re
import struct

PATH = r"C:\Users\Cisco He\Desktop\PLECS\Plexim PLECS Standalone 4.9.5 x64\Crack\PLECS.exe"


def parse_pe(data):
    e_lfanew = struct.unpack_from('<I', data, 0x3C)[0]
    coff = e_lfanew + 4
    nsec = struct.unpack_from('<H', data, coff + 2)[0]
    opt_size = struct.unpack_from('<H', data, coff + 16)[0]
    opt = coff + 20
    magic = struct.unpack_from('<H', data, opt)[0]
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


def off2rva(secs, off):
    for _, vaddr, vsize, raddr, rsize in secs:
        if raddr <= off < raddr + rsize:
            return vaddr + (off - raddr)
    return None


def hexdump(data, off, n=0x80, rva_label=""):
    print("  hexdump @%s (off 0x%X):" % (rva_label, off))
    for i in range(0, n, 16):
        chunk = data[off + i:off + i + 16]
        hexs = " ".join("%02X" % b for b in chunk)
        asc = "".join(chr(b) if 32 <= b < 127 else "." for b in chunk)
        print("    %08X  %-47s  %s" % (off + i, hexs, asc))


def main():
    with open(PATH, 'rb') as f:
        data = f.read()
    secs = parse_pe(data)
    text = next(s for s in secs if s[0] == '.text')
    rdata = next(s for s in secs if s[0] == '.rdata')
    tvaddr, traddr, trsize = text[1], text[3], text[4]
    tstart, tend = traddr, traddr + trsize
    tdata = data[tstart:tend]

    # ---- 1. 报告声称的字符串地址处现状 ----
    print("== 报告附录地址处现状 ==")
    for rva, label in [(0x3C5B820, "SIGN= keyword required (第一份, 报告)"),
                       (0x3CCCA90, "SIGN= keyword required (第二份, 报告)"),
                       (0x3AB3ED8, "FlexNet banner (第一份, 报告)"),
                       (0x3CCDEC5, "FlexNet banner (实测找到)"),
                       (0x3C5B800, "Missing Dongle Driver (第一份, 一致)"),
                       (0x3CCCA70, "Missing Dongle Driver (第二份, 一致)")]:
        off = rva2off(secs, rva)
        if off is None:
            print("  [-] 0x%X 不在节区内" % rva)
            continue
        blob = data[off:off + 0x50]
        printable = all(32 <= b < 127 or b in (0, 9, 10, 13) for b in blob[:0x40])
        print("  [%s] 0x%X (%s)" % ("可打印文本" if printable else "二进制/垃圾", rva, label))
        hexdump(data, off, 0x40, "0x%X" % rva)

    # ---- 2. 部分子串搜索 (判断字符串是整体删除还是改写) ----
    print("\n== SIGN= 相关子串搜索 ==")
    for sub in [b"SIGN= keyword", b"keyword required", b"but missing from the license",
                b"SIGN=", b"obtain a SIGN=", b"SUPERSEDE_SIGN="]:
        hits = []
        i = 0
        while True:
            i = data.find(sub, i)
            if i < 0:
                break
            hits.append(off2rva(secs, i))
            i += 1
        print("  %-30s -> %s" % (sub.decode(errors='replace'), ["0x%X" % h for h in hits[:12]]))

    # ---- 3. 修复版 LEA xref (RVA 域计算) ----
    print("\n== 关键字符串 RIP-relative LEA xref (修复版) ==")
    keys = [b"Checkout succeeded", b"You need to obtain a SIGN=",
            b"Invalid license file", b"Missing Dongle Driver",
            b"FlexNet Licensing v11.18.3.0"]
    lea_rx = re.compile(b'\x48\x8D[\x05\x0D\x15\x1D\x25\x2D\x35\x3D]....')
    lea4c = re.compile(b'\x4C\x8D[\x05\x0D\x15\x1D\x25\x2D\x35\x3D]....')
    for k in keys:
        addrs = []
        i = 0
        while True:
            i = data.find(k, i)
            if i < 0:
                break
            addrs.append(off2rva(secs, i))
            i += 1
        if not addrs:
            continue
        for k_rva in addrs:
            refs = []
            for rx in (lea_rx, lea4c):
                for m in rx.finditer(tdata):
                    pos = tstart + m.start()
                    instr_rva = tvaddr + (pos - traddr)
                    rel = struct.unpack_from('<i', tdata, m.start() + 3)[0]
                    tgt = (instr_rva + 7 + rel) & 0xFFFFFFFF
                    if tgt == k_rva:
                        refs.append(instr_rva)
            if refs:
                print("  0x%X %s" % (k_rva, k.decode()))
                for r in refs:
                    print("      lea @0x%X" % r)

    # ---- 4. patch 候选点上下文 ----
    print("\n== 可疑 stub 上下文 ==")
    for rva in (0x614760, 0x119AA0):
        off = rva2off(secs, rva)
        print("  --- 0x%X ---" % rva)
        hexdump(data, off - 16, 0x30, "0x%X 前后" % rva)
        # 函数指针表内容
    for ptr_rva, target in [(0x3CEC390, 0x614760), (0x3AAD750, 0x119AA0)]:
        off = rva2off(secs, ptr_rva)
        val = struct.unpack_from('<Q', data, off)[0]
        print("  ptr表 0x%X: 0x%X  (目标 RVA 0x%X, ImageBase 0x140000000)"
              % (ptr_rva, val, val - 0x140000000))

    # ---- 5. .text 内 P1 候选总数与命中率统计 ----
    print("\n== 统计 ==")
    p1 = re.compile(b'\x33\xC0\xC3')
    total = sum(1 for _ in p1.finditer(tdata))
    print("  P1 (33 C0 C3) 在 .text 中总出现: %d 次" % total)


if __name__ == '__main__':
    main()
