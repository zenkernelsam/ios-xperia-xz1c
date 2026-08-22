# -*- coding: utf-8 -*-
"""
macOS PLECS 主二进制 (Mach-O arm64) 静态取证
1) 解析 header / load commands / segments / sections
2) 关键字符串锚点验证 (FlexNet / HASP / license)
3) 符号表分析 (FlexNet lc_/lm_ 符号, HASP hasp_ 符号)
4) 代码签名结构检查
"""
import struct
import sys

sys.stdout.reconfigure(encoding='utf-8', errors='replace')

PATH = r"C:\Users\Cisco He\Desktop\PLECS\macOS_extract\PLECS 4.9.10\PLECS 4.9.app\Contents\MacOS\PLECS"

LC_SEGMENT_64 = 0x19
LC_SYMTAB = 0x2
LC_CODE_SIGNATURE = 0x1D
LC_DYLD_INFO = 0x22
LC_DYLD_INFO_ONLY = 0x80000022
LC_LOAD_DYLIB = 0xC

KEY_STRINGS = [
    b"FlexNet Licensing v11.",
    b"SIGN= keyword required but missing from the license certificate",
    b"You need to obtain a SIGN= version of this license",
    b"Checkout succeeded",
    b"Missing Dongle Driver",
    b"No socket connection to license server manager",
    b"Invalid license file",
    b"hasp_darwin.dylib",
    b"libwkextmac.dylib",
    b"Sentinel",
    b"HASP",
    b"flexid",
]


def find_all(data, pat):
    res, i = [], 0
    while True:
        i = data.find(pat, i)
        if i < 0:
            break
        res.append(i)
        i += 1
    return res


def main():
    with open(PATH, 'rb') as f:
        data = f.read()
    print("文件大小: %d bytes (%.1f MB)" % (len(data), len(data) / 1048576))

    magic = struct.unpack_from('<I', data, 0)[0]
    print("magic: 0x%08X (%s)" % (magic, "MH_MAGIC_64" if magic == 0xFEEDFACF else "?"))
    cputype = struct.unpack_from('<i', data, 4)[0]
    cpusub = struct.unpack_from('<i', data, 8)[0]
    print("cputype: 0x%X (arm64 = 0x0100000C), subtype: 0x%X" % (cputype & 0xFFFFFF, cpusub))
    ncmds, sizeofcmds = struct.unpack_from('<II', data, 16)
    flags = struct.unpack_from('<I', data, 24)[0]
    print("ncmds: %d, sizeofcmds: %d, flags: 0x%X" % (ncmds, sizeofcmds, flags))

    # ---- load commands ----
    off = 32
    segs = []
    syms_info = None
    codesig = None
    dylibs = []
    for _ in range(ncmds):
        cmd, cmdsize = struct.unpack_from('<II', data, off)
        if cmd == LC_SEGMENT_64:
            segname = data[off + 8:off + 24].split(b'\0')[0].decode()
            vmaddr, vmsize = struct.unpack_from('<QQ', data, off + 24)
            fileoff, filesize = struct.unpack_from('<QQ', data, off + 40)
            nsects = struct.unpack_from('<I', data, off + 64)[0]
            segs.append((segname, vmaddr, vmsize, fileoff, filesize, nsects))
            # sections
            so = off + 72
            for i in range(nsects):
                sname = data[so + i * 80:so + i * 80 + 16].split(b'\0')[0].decode()
                sseg = data[so + i * 80 + 16:so + i * 80 + 32].split(b'\0')[0].decode()
                saddr, ssize = struct.unpack_from('<QQ', data, so + i * 80 + 32)
                soff = struct.unpack_from('<I', data, so + i * 80 + 48)[0]
                if ssize > 0:
                    segs.append(("  .%s" % sname, saddr, ssize, soff, ssize, 0))
        elif cmd == LC_SYMTAB:
            symoff, nsyms, stroff, strsize = struct.unpack_from('<IIII', data, off + 8)
            syms_info = (symoff, nsyms, stroff, strsize)
        elif cmd == LC_CODE_SIGNATURE:
            dataoff, datasize = struct.unpack_from('<II', data, off + 8)
            codesig = (dataoff, datasize)
        elif cmd in (LC_DYLD_INFO, LC_DYLD_INFO_ONLY):
            pass  # 导出符号后续可解析 export trie
        elif cmd == LC_LOAD_DYLIB:
            name_off = struct.unpack_from('<I', data, off + 8)[0]
            nm = data[off + name_off:off + cmdsize].split(b'\0')[0].decode(errors='replace')
            dylibs.append(nm)
        off += cmdsize

    print("\n== Segments/Sections (size>0) ==")
    total_text = 0
    for name, addr, size, foff, fsize, ns in segs:
        print("  %-24s addr=0x%012X size=0x%X (%.1f MB) fileoff=0x%X"
              % (name, addr, size, size / 1048576, foff))
        if name == "__TEXT" or name.startswith("  .__text"):
            total_text += size

    print("\n== 动态库依赖 ==")
    for d in dylibs:
        print("  %s" % d)

    print("\n== 代码签名 ==")
    if codesig:
        print("  LC_CODE_SIGNATURE: off=0x%X size=0x%X" % codesig)
    else:
        print("  无 LC_CODE_SIGNATURE")

    # ---- 字符串锚点 ----
    print("\n== 关键字符串定位 ==")
    for s in KEY_STRINGS:
        hits = find_all(data, s)
        print("  [%s] %-70s -> %s" % ("+" if hits else "-", s.decode(errors='replace')[:60],
                                       ", ".join("0x%X" % h for h in hits[:6]) if hits else "未找到"))

    # HASP API 字符串 (更多)
    print("\n== HASP/Sentinel 相关字符串 ==")
    hasp_hits = set()
    for kw in [b"hasp_login", b"hasp_read", b"hasp_write", b"hasp_get_info",
               b"hasp_encrypt", b"hasp_decrypt", b"hasp_get_sessioninfo",
               b"hasp_get_size", b"hasp_update", b"Sentinel LDK", b"SentinelLM",
               b"aksusb", b"hardlock"]:
        hits = find_all(data, kw)
        if hits:
            hasp_hits.add(kw)
            print("  %-22s -> %s" % (kw.decode(), ", ".join("0x%X" % h for h in hits[:4])))
    if not hasp_hits:
        print("  无 HASP API 符号/字符串 (主二进制内)")

    # ---- 符号表 ----
    print("\n== 符号表 ==")
    if syms_info:
        symoff, nsyms, stroff, strsize = syms_info
        print("  symoff=0x%X nsyms=%d stroff=0x%X strsize=0x%X" % (symoff, nsyms, stroff, strsize))
        strtab = data[stroff:stroff + strsize]
        flexnet = []
        hasp = []
        total = 0
        for i in range(nsyms):
            e = symoff + i * 16
            n_strx, n_type = struct.unpack_from('<IB', data, e)
            n_value = struct.unpack_from('<Q', data, e + 8)[0]
            if n_strx >= strsize:
                continue
            end = strtab.find(b'\0', n_strx)
            nm = strtab[n_strx:end].decode(errors='replace')
            if not nm:
                continue
            total += 1
            if nm.startswith(('lc_', 'lm_', 'l_', 'flexlm', 'lmgr')):
                flexnet.append((n_value, nm))
            elif nm.startswith(('hasp', 'HASP')):
                hasp.append((n_value, nm))
        print("  总符号数(非空): %d" % total)
        print("  FlexNet 相关符号: %d" % len(flexnet))
        for v, nm in flexnet[:30]:
            print("    0x%012X %s" % (v, nm))
        print("  HASP 相关符号: %d" % len(hasp))
        for v, nm in hasp[:30]:
            print("    0x%012X %s" % (v, nm))
    else:
        print("  无符号表 (stripped)")


if __name__ == '__main__':
    main()
