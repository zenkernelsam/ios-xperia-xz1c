# -*- coding: utf-8 -*-
"""
PLECS.exe (Crack 样本) 静态取证分析 — 定位破解者的修改痕迹
不依赖 IDA，纯 PE 静态分析，结果可回 IDA 对照。

流程:
  1) 解析 PE 节区
  2) 关键字符串定位 (ASCII + UTF-16LE 双变体), 对照报告附录 RVA
  3) .text 扫描函数级 patch 痕迹:
       P1 33 C0 C3               xor eax,eax; ret
       P2 33 C0 C2 ?? ??         xor eax,eax; ret imm16
       P3 B8 00 00 00 00 C3      mov eax,0; ret
       P4 33 C9 33 C0 C3         xor ecx,ecx; xor eax,eax; ret
       P5 31 C0 C3               xor eax,eax; ret (另一编码)
       P6 31 C0 C2 ?? ??         xor eax,eax; ret imm16
       P7 NOP 串 >= 8 字节
  4) 过滤: 函数入口启发式(前字节为 CC/C3/90/00 填充) + call-xref(E8 rel32 精确命中)
  5) 间接调用检查: .rdata 中指向候选点的函数指针 (64位指针)
  6) 关键字符串的 RIP-relative LEA xref, 并回溯所在函数近似起点
"""
import re
import struct

PATH = r"C:\Users\Cisco He\Desktop\PLECS\Plexim PLECS Standalone 4.9.5 x64\Crack\PLECS.exe"

KEY_STRINGS = [
    ("SIGN= keyword required but missing from the license file", [0x3C5B820, 0x3CCCA90]),
    ("You need to obtain a SIGN= version of this license from your vendor", [0x3CCB24A]),
    ("Checkout succeeded", []),
    ("Invalid license file", []),
    ("Missing Dongle Driver", [0x3C5B800, 0x3CCCA70]),
    ("FlexNet Licensing v11.18.3.0", [0x3AB3ED8]),
    ("No socket connection to license server manager", []),
    ("Invalid syntax for SUPERSEDE_SIGN=", []),
]


def parse_pe(data):
    e_lfanew = struct.unpack_from('<I', data, 0x3C)[0]
    assert data[e_lfanew:e_lfanew + 4] == b'PE\x00\x00'
    coff = e_lfanew + 4
    nsec = struct.unpack_from('<H', data, coff + 2)[0]
    opt_size = struct.unpack_from('<H', data, coff + 16)[0]
    opt = coff + 20
    magic = struct.unpack_from('<H', data, opt)[0]
    image_base = struct.unpack_from('<Q', data, opt + 24)[0] if magic == 0x20B \
        else struct.unpack_from('<I', data, opt + 28)[0]
    secs = []
    for i in range(nsec):
        off = opt + opt_size + i * 40
        name = data[off:off + 8].split(b'\0')[0].decode(errors='replace')
        vsize, vaddr, rsize, raddr = struct.unpack_from('<IIII', data, off + 8)
        secs.append((name, vaddr, vsize, raddr, rsize))
    return image_base, secs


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


def find_all_bytes(data, pat):
    """bytes.find 循环定位所有出现 (pat 为原始字节串)"""
    res, i = [], 0
    while True:
        i = data.find(pat, i)
        if i < 0:
            break
        res.append(i)
        i += 1
    return res


def is_func_entry(data, off):
    """启发式: 候选点前 8 字节内存在填充边界 (CC/C3/90/00 串)"""
    s = max(0, off - 8)
    tail = data[s:off]
    if not tail:
        return True
    # 结尾必须是填充字节开头, 或前面直接是 C3 (前一函数 ret 结尾)
    return tail[-1] in (0xCC, 0xC3, 0x90, 0x00)


def main():
    print("== 读取样本 ==")
    with open(PATH, 'rb') as f:
        data = f.read()
    print("文件大小: %d bytes" % len(data))

    image_base, secs = parse_pe(data)
    print("ImageBase: 0x%X" % image_base)
    print("\n== 节区 ==")
    for name, vaddr, vsize, raddr, rsize in secs:
        print("  %-10s VA=0x%08X VS=0x%X  raw@0x%X RS=0x%X" % (name, vaddr, vsize, raddr, rsize))

    # ---- 1. 字符串锚点验证 ----
    print("\n== 关键字符串定位 (ASCII / UTF-16LE) ==")
    for s, expect in KEY_STRINGS:
        hits_ascii = [off2rva(secs, o) for o in find_all_bytes(data, s.encode('ascii'))]
        hits_u16 = [off2rva(secs, o) for o in find_all_bytes(data, s.encode('utf-16-le'))]
        line = "  [%s] %s" % ("+" if hits_ascii else "-", s[:60])
        if hits_ascii:
            line += "  ASCII@%s" % ", ".join("0x%X" % r for r in hits_ascii)
        if hits_u16:
            line += "  UTF16@%s" % ", ".join("0x%X" % r for r in hits_u16)
        if expect:
            ok = all(e in hits_ascii for e in expect)
            line += "   (报告附录 %s)" % ("一致" if ok else "不一致!")
        print(line)

    # ---- 2. patch 痕迹扫描 ----
    text = next((s for s in secs if s[0] == '.text'), None)
    if not text:
        print("[-] .text 未找到")
        return
    _, tvaddr, _, traddr, trsize = text
    tstart, tend = traddr, traddr + trsize
    tdata = data[tstart:tend]
    print("\n== patch 痕迹扫描 (.text, %d MB) ==" % (trsize // 1048576))

    patterns = [
        ("P1 xor eax,eax;ret         33 C0 C3", re.compile(b'\x33\xC0\xC3')),
        ("P2 xor eax,eax;ret imm16   33 C0 C2", re.compile(b'\x33\xC0\xC2..')),
        ("P3 mov eax,0;ret           B8 00000000 C3", re.compile(b'\xB8\x00\x00\x00\x00\xC3')),
        ("P4 xor ecx,eax?;ret        33 C9 33 C0 C3", re.compile(b'\x33\xC9\x33\xC0\xC3')),
        ("P5 xor eax,eax;ret         31 C0 C3", re.compile(b'\x31\xC0\xC3')),
        ("P6 xor eax,eax;ret imm16   31 C0 C2", re.compile(b'\x31\xC0\xC2..')),
        ("P7 NOP 串>=8", re.compile(b'\x90{8,}')),
    ]

    cands = {}  # off -> set(pattern names)
    for name, rx in patterns:
        for m in rx.finditer(tdata):
            off = tstart + m.start()
            cands.setdefault(off, set()).add(name)

    # 函数入口过滤
    entries = {o for o in cands if is_func_entry(data, o)}

    # ---- 3. call-xref: E8 rel32 精确命中候选点 ----
    print("\n-- 直接 call (E8 rel32) 命中候选点 --")
    call_hits = {}
    e8 = re.compile(b'\xE8....')
    for m in e8.finditer(tdata):
        pos = tstart + m.start()
        rel = struct.unpack_from('<i', tdata, m.start() + 1)[0]
        tgt = (pos + 5 + rel) & 0xFFFFFFFF
        if tgt in cands:
            call_hits.setdefault(tgt, []).append(pos)

    # ---- 4. 间接调用: .rdata 中指向候选点的指针 ----
    print("\n-- 间接调用 (.rdata 函数指针指向候选点) --")
    ptr_hits = {}
    rdata = next((s for s in secs if s[0] == '.rdata'), None)
    if rdata:
        _, rvaddr, _, rraddr, rrsize = rdata
        for tgt in cands:
            target_rva = tvaddr + (tgt - traddr)
            full = image_base + target_rva
            p = data.find(struct.pack('<Q', full), rraddr, rraddr + rrsize)
            if p >= 0:
                ptr_hits[tgt] = rvaddr + (p - rraddr)

    # ---- 输出候选 ----
    print("\n== 候选 patch 点汇总 ==")
    ranked = sorted(cands, key=lambda o: -(len(call_hits.get(o, ())) + (1 if o in ptr_hits else 0)))
    for off in ranked:
        rva = tvaddr + (off - traddr)
        marks = []
        if off in call_hits:
            marks.append("call x%d" % len(call_hits[off]))
        if off in ptr_hits:
            marks.append("ptr@0x%X" % ptr_hits[off])
        if off in entries:
            marks.append("func-entry")
        if not marks:
            continue  # 只输出有调用关系的候选
        print("  0x%X  %s  [%s]" % (rva, ", ".join(sorted(cands[off])), ", ".join(marks)))
        if off in call_hits:
            for c in call_hits[off][:8]:
                print("      <- call @0x%X" % (tvaddr + (c - traddr)))

    # ---- 5. 关键字符串 xref (LEA rip-rel) ----
    print("\n== 关键字符串 RIP-relative LEA xref ==")
    lea_rx = re.compile(b'\x48\x8D[\x05\x0D\x15\x1D\x25\x2D\x35\x3D]....')
    for s, _ in KEY_STRINGS:
        for o in find_all_bytes(data, s.encode('ascii')):
            rva = off2rva(secs, o)
            if rva is None:
                continue
            refs = []
            for m in lea_rx.finditer(tdata):
                pos = tstart + m.start()
                rel = struct.unpack_from('<i', tdata, m.start() + 3)[0]
                tgt = ((pos + 7 + rel) & 0xFFFFFFFF)
                if tgt == rva:
                    refs.append(pos)
            if refs:
                print("  0x%X \"%s\"" % (rva, s[:44]))
                for pos in refs[:10]:
                    # 所在函数近似起点: 向前找连续 CC 填充边界
                    fstart = pos
                    j = pos
                    while j > tstart:
                        b0 = data[j - 1]
                        b1 = data[j - 2] if j - 2 >= tstart else None
                        if b0 == 0xCC and b1 == 0xCC:
                            fstart = j
                            break
                        j -= 1
                    print("      lea @0x%X (func~0x%X)" % (tvaddr + (pos - traddr),
                                                            tvaddr + (fstart - traddr)))

    print("\n== 完成 ==")


if __name__ == '__main__':
    main()
