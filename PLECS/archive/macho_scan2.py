# -*- coding: utf-8 -*-
"""
macOS PLECS 取证第二轮:
1) FlexNet 横幅全文 (版本号)
2) 字符串区是否双份 (SIGN=/Missing Dongle/Invalid license 出现次数)
3) __cstring 中 license 相关字符串清单
4) PLECS_server 辅助二进制快速扫描
"""
import struct
import sys

sys.stdout.reconfigure(encoding='utf-8', errors='replace')

PATH = r"C:\Users\Cisco He\Desktop\PLECS\macOS_extract\PLECS 4.9.10\PLECS 4.9.app\Contents\MacOS\PLECS"
SERVER = r"C:\Users\Cisco He\Desktop\PLECS\macOS_extract\PLECS 4.9.10\PLECS 4.9.app\Contents\MacOS\PLECS_server"


def find_all(data, pat):
    res, i = [], 0
    while True:
        i = data.find(pat, i)
        if i < 0:
            break
        res.append(i)
        i += 1
    return res


def read_cstr(data, off, maxlen=300):
    s = data[off:off + maxlen]
    end = s.find(b'\0')
    if end >= 0:
        s = s[:end]
    return s


def main():
    with open(PATH, 'rb') as f:
        data = f.read()
    VA_BASE = 0x100000000  # __TEXT 段 vmaddr (fileoff=0)

    # 1. 横幅全文
    print("== FlexNet 横幅全文 ==")
    for off in find_all(data, b"FlexNet Licensing"):
        s = read_cstr(data, off, 200)
        print("  0x%X (VA 0x%X): %s" % (off, off + VA_BASE, s.decode(errors='replace')))

    # 2. 双份字符串区检查
    print("\n== 关键字符串出现次数 ==")
    for kw in [b"SIGN= keyword required", b"Missing Dongle Driver", b"Invalid license file",
               b"You need to obtain a SIGN=", b"Checkout succeeded", b"Invalid syntax for SUPERSEDE_SIGN=",
               b"SUPERSEDE_SIGN=", b"FLEXLM_BATCH", b"lmstat", b"lmgrd", b"lmutil",
               b"@(#) FlexNet", b"lmgr.lib", b"vendor daemon", b"VENDOR plexim", b"FEATURE"]:
        hits = find_all(data, kw)
        print("  %-42s x%d -> %s" % (kw.decode(errors='replace'), len(hits),
                                      ", ".join("0x%X" % h for h in hits[:6])))

    # 3. license 相关字符串样本 (__cstring 区域内)
    print("\n== license 相关字符串样本 ==")
    cstr_start, cstr_end = 0x45B1A68, 0x45B1A68 + 0x296337
    seen = set()
    for kw in [b"license", b"License", b"trial", b"Trial", b"dongle", b"Dongle",
               b"flex", b"Flex", b"evaluation", b"Evaluation"]:
        for off in find_all(data, kw):
            if not (cstr_start <= off < cstr_end):
                continue
            s = read_cstr(data, off, 80)
            if len(s) < 5 or not all(32 <= b < 127 for b in s):
                continue
            key = s[:60]
            if key in seen:
                continue
            seen.add(key)
            print("  0x%X: %s" % (off, s.decode(errors='replace')[:60]))
            if len(seen) > 70:
                break
        if len(seen) > 70:
            break

    # 4. PLECS_server 扫描
    print("\n== PLECS_server 辅助二进制 ==")
    try:
        with open(SERVER, 'rb') as f:
            sd = f.read()
        print("大小: %d bytes" % len(sd))
        magic = struct.unpack_from('<I', sd, 0)[0]
        print("magic: 0x%08X" % magic)
        for kw in [b"FlexNet", b"SIGN=", b"license", b"License", b"lmgrd", b"checkout",
                   b"hasp", b"Sentinel", b"plecsserver", b"vendor"]:
            hits = find_all(sd, kw)
            print("  %-24s x%d -> %s" % (kw.decode(errors='replace'), len(hits),
                                          ", ".join("0x%X" % h for h in hits[:4])))
        # 它的动态库依赖
        ncmds = struct.unpack_from('<I', sd, 16)[0]
        off = 32
        print("  -- 动态库依赖 --")
        for _ in range(ncmds):
            cmd, cmdsize = struct.unpack_from('<II', sd, off)
            if cmd == 0xC:  # LC_LOAD_DYLIB
                noff = struct.unpack_from('<I', sd, off + 8)[0]
                nm = sd[off + noff:off + cmdsize].split(b'\0')[0].decode(errors='replace')
                print("    %s" % nm)
            off += cmdsize
    except FileNotFoundError:
        print("  未找到 PLECS_server")


if __name__ == '__main__':
    main()
