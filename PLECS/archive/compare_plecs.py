# -*- coding: utf-8 -*-
"""
PLECS.exe 官方版 vs 破解版 字节级 diff (取证工具)
用法: python compare_plecs.py <官方PLECS.exe路径> <破解PLECS.exe路径>

- 按 RVA 对齐逐节区比对 (.text/.rdata/.data/.pdata)
- 输出差异块 + 破解侧特征标注 (stub/NOP/单字节翻转等)
- .rsrc/.reloc/.textidx 默认跳过 (版本差异干扰大)
"""
import struct
import sys

sys.stdout.reconfigure(encoding='utf-8', errors='replace')

SKIP_SECTIONS = {'.rsrc', '.reloc', '.textidx'}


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


def get_section_data(data, sec):
    name, vaddr, vsize, raddr, rsize = sec
    return data[raddr:raddr + rsize], vaddr


def describe_patch(blob):
    """对破解侧差异块做特征识别"""
    n = len(blob)
    if n >= 3 and blob[:3] == b'\x33\xC0\xC3':
        return "xor eax,eax;ret (stub)"
    if n >= 3 and blob[:3] == b'\x31\xC0\xC3':
        return "xor eax,eax;ret (stub, 31编码)"
    if n >= 6 and blob[:6] == b'\xB8\x00\x00\x00\x00\xC3':
        return "mov eax,0;ret (stub)"
    if n >= 4 and blob[:4] == b'\x33\xC9\x33\xC0':
        return "xor ecx,ecx;xor eax,eax;ret"
    if blob.count(b'\x90') == n:
        return "NOP 填充"
    if blob.count(b'\xCC') == n:
        return "CC 填充"
    if n == 1:
        return "单字节修改"
    return "代码修改"


def diff_section(data_o, data_c, sec, label):
    name, vaddr, vsize, raddr, rsize = sec
    raw_o, base = get_section_data(data_o, sec)
    # 破解侧对应节区
    sec_c = None
    e_lfanew = struct.unpack_from('<I', data_c, 0x3C)[0]
    coff = e_lfanew + 4
    nsec = struct.unpack_from('<H', data_c, coff + 2)[0]
    opt_size = struct.unpack_from('<H', data_c, coff + 16)[0]
    opt = coff + 20
    for i in range(nsec):
        off = opt + opt_size + i * 40
        nm = data_c[off:off + 8].split(b'\0')[0].decode(errors='replace')
        vs, va, rs, ra = struct.unpack_from('<IIII', data_c, off + 8)
        if nm == name:
            sec_c = (nm, va, 0, ra, rs)
            break
    if sec_c is None:
        print("[!] 破解侧无节区 %s" % name)
        return
    raw_c = data_c[sec_c[3]:sec_c[3] + sec_c[4]]
    if sec_c[1] != vaddr:
        print("[!] 节区 %s VA 不一致: 官方 0x%X vs 破解 0x%X (版本不同?)" % (name, vaddr, sec_c[1]))
        return

    m = min(len(raw_o), len(raw_c))
    print("\n########## 节区 %s (VA 0x%X, 官方 %d / 破解 %d 字节) ##########"
          % (name, vaddr, len(raw_o), len(raw_c)))
    if len(raw_o) != len(raw_c):
        print("[!] 节区大小不同: 官方 0x%X vs 破解 0x%X -> 可能是不同版本" % (len(raw_o), len(raw_c)))

    # 分块哈希快速定位差异
    BLK = 0x1000
    diffs = []
    pos = 0
    while pos < m:
        end = min(pos + BLK, m)
        if raw_o[pos:end] != raw_c[pos:end]:
            diffs.append((pos, end))
        pos = end

    # 合并相邻块, 输出差异区间
    merged = []
    for s, e in diffs:
        if merged and s <= merged[-1][1]:
            merged[-1] = (merged[-1][0], max(merged[-1][1], e))
        else:
            merged.append((s, e))

    total_bytes = 0
    for s, e in merged:
        # 精确边界收缩
        while s < e and raw_o[s] == raw_c[s]:
            s += 1
        while e > s and raw_o[e - 1] == raw_c[e - 1]:
            e -= 1
        blob_c = raw_c[s:e]
        blob_o = raw_o[s:e]
        rva = vaddr + s
        total_bytes += e - s
        desc = describe_patch(blob_c)
        print("  RVA 0x%08X  [%5d 字节]  %s" % (rva, e - s, desc))
        # 内容摘要
        print("    官方: %s" % blob_o[:24].hex(' '))
        print("    破解: %s" % blob_c[:24].hex(' '))

    print("  差异块数: %d, 差异总字节: %d" % (len(merged), total_bytes))
    return merged


def main():
    if len(sys.argv) != 3:
        print("用法: python compare_plecs.py <官方PLECS.exe> <破解PLECS.exe>")
        sys.exit(1)
    p_o, p_c = sys.argv[1], sys.argv[2]
    with open(p_o, 'rb') as f:
        data_o = f.read()
    with open(p_c, 'rb') as f:
        data_c = f.read()
    print("官方: %s (%d bytes)" % (p_o, len(data_o)))
    print("破解: %s (%d bytes)" % (p_c, len(data_c)))

    secs_o = parse_pe(data_o)
    for sec in secs_o:
        name = sec[0]
        if name in SKIP_SECTIONS:
            print("\n[跳过] %s" % name)
            continue
        diff_section(data_o, data_c, sec, name)


if __name__ == '__main__':
    main()
