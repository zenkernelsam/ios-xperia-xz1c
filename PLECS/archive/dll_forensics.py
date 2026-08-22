# -*- coding: utf-8 -*-
"""
Qt6CorePlexim.dll 取证 + PLECS.exe 签名目录验证
"""
import re
import struct
import sys

sys.stdout.reconfigure(encoding='utf-8', errors='replace')

DLL = r"C:\Users\Cisco He\Desktop\PLECS\Plexim PLECS Standalone 4.9.5 x64\Crack\Qt6CorePlexim.dll"
EXE = r"C:\Users\Cisco He\Desktop\PLECS\Plexim PLECS Standalone 4.9.5 x64\Crack\PLECS.exe"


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


def main():
    print("########## PLECS.exe 签名目录验证 ##########")
    d = open(EXE, 'rb').read()
    fsize = len(d)
    e_lfanew = struct.unpack_from('<I', d, 0x3C)[0]
    opt = e_lfanew + 4 + 20
    dd = opt + 112 + 4 * 8
    secoff, secsize = struct.unpack_from('<II', d, dd)
    print("文件大小: 0x%X (%d)" % (fsize, fsize))
    print("SecurityDir: off=0x%X size=0x%X" % (secoff, secsize))
    print("目录偏移超出文件末尾: %s" % (secoff + secsize > fsize))
    # 检查文件尾部是否有证书残留 (WIN_CERTIFICATE: dwLength/wRevision/wCertType)
    tail = d[fsize - 0x4000:]
    # 找 PKCS7 特征 (30 82 xx xx 06 09 2a 86 48 86 f7 0d 01 07 02)
    m = re.search(b'\x30\x82....\x06\x09\x2a\x86\x48\x86\xf7\x0d\x01\x07\x02', tail)
    print("文件尾部残留 PKCS7 证书块: %s" % ("有 @%d" % (fsize - 0x4000 + m.start()) if m else "无"))
    # 检查 SizeOfImage 与文件大小的关系 (若签名被截断)
    sz_img = struct.unpack_from('<I', d, opt + 56)[0]
    print("SizeOfImage: 0x%X" % sz_img)

    print("\n########## Qt6CorePlexim.dll 取证 ##########")
    dll = open(DLL, 'rb').read()
    secs = parse_pe(dll)
    print("文件大小: %d bytes" % len(dll))
    for name, vaddr, vsize, raddr, rsize in secs:
        print("  %-10s VA=0x%08X VS=0x%X raw@0x%X RS=0x%X" % (name, vaddr, vsize, raddr, rsize))

    # 1. license 相关字符串
    print("\n-- license 相关字符串 (ASCII) --")
    kws = [b"license", b"License", b"LICENSE", b"trial", b"Trial", b"expire", b"Expire",
           b"serial", b"Serial", b"activ", b"Activate", b"authoriz", b"Authoriz",
           b"FlexNet", b"SIGN=", b"FEATURE", b"eval", b"Eval", b"checkout", b"plexlm",
           b"plecssolve", b"plecsedit", b"demo", b"Demo", b"watermark", b"registered"]
    seen = set()
    for kw in kws:
        for m in re.finditer(re.escape(kw), dll):
            off = m.start()
            # 提取周围上下文 (可打印)
            start = max(0, off - 8)
            end = min(len(dll), off + len(kw) + 32)
            ctx = dll[start:end]
            ctx = ctx.split(b'\0')[0]
            key = (kw, ctx[:64])
            if key in seen:
                continue
            seen.add(key)
            # 判断是否在字符串区 (前后可打印)
            printable = all(32 <= b < 127 for b in ctx)
            print("  0x%08X %-12s %s%s" % (off, kw.decode(), ctx.decode(errors='replace')[:60],
                                            "" if printable else " [非文本上下文]"))
            if len(seen) > 60:
                break

    # 2. patch 痕迹 (函数级 stub)
    print("\n-- patch 痕迹扫描 --")
    text = next((s for s in secs if s[0] == '.text'), None)
    if text:
        _, tvaddr, _, traddr, trsize = text
        tdata = dll[traddr:traddr + trsize]
        p1 = re.compile(b'\x33\xC0\xC3')
        p3 = re.compile(b'\xB8\x00\x00\x00\x00\xC3')
        p5 = re.compile(b'\x31\xC0\xC3')
        nops = re.compile(b'\x90{8,}')
        cands = set()
        for rx in (p1, p3, p5):
            for m in rx.finditer(tdata):
                cands.add(traddr + m.start())
        for m in nops.finditer(tdata):
            cands.add(traddr + m.start())
        # call-xref 过滤
        e8 = re.compile(b'\xE8....')
        call_hits = {}
        for m in e8.finditer(tdata):
            pos = traddr + m.start()
            rel = struct.unpack_from('<i', tdata, m.start() + 1)[0]
            tgt = (pos + 5 + rel) & 0xFFFFFFFF
            if tgt in cands:
                call_hits.setdefault(tgt, []).append(pos)
        hits = sorted(call_hits)
        print("候选 stub 总数: %d, 被 call 引用: %d" % (len(cands), len(hits)))
        for h in hits[:20]:
            print("  0x%X  <- call x%d" % (tvaddr + (h - traddr), len(call_hits[h])))
        # 无 call 引用的候选点中, 检查函数入口启发式
        entries = []
        for c in cands - set(hits):
            prev = dll[c - 1] if c > 0 else 0
            if prev in (0xCC, 0xC3, 0x90, 0x00):
                entries.append(c)
        print("无 call 引用但疑似函数入口的 stub: %d 个 (仅列出前 10)" % len(entries))
        for e in entries[:10]:
            print("  0x%X" % (tvaddr + (e - traddr)))


if __name__ == '__main__':
    main()
