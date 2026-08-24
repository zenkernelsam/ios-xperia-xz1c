#!/usr/bin/env python3
"""Compare Standalone (patched, known-good addresses) vs Blockset PE layouts."""
import struct

def sections(path):
    data = open(path, "rb").read(4096)
    e = struct.unpack_from("<I", data, 0x3C)[0]
    coff = e + 4
    nsec, optsize = struct.unpack_from("<H", data, coff + 2)[0], struct.unpack_from("<H", data, coff + 16)[0]
    opt = coff + 20
    ib = struct.unpack_from("<Q", data, opt + 24)[0]
    out = []
    sec0 = opt + optsize
    for i in range(nsec):
        o = sec0 + i * 40
        name = data[o:o+8].rstrip(b"\0").decode()
        vsize, vaddr, rawsize, rawptr = struct.unpack_from("<IIII", data, o + 8)
        out.append((name, vaddr, vsize, rawptr, rawsize))
    return ib, out

def rva_to_off(sections, rva):
    for name, vaddr, vsize, rawptr, rawsize in sections:
        if vaddr <= rva < vaddr + max(vsize, rawsize):
            return rawptr + (rva - vaddr), name
    return None, None

SA = r"C:\Program Files\Plexim\PLECS 5.0 (64 bit)\PLECS.exe"
ib, secs = sections(SA)
print("Standalone PLECS.exe ImageBase=0x%X" % ib)
for s in secs:
    print("  %-9s va=0x%08X vs=0x%08X raw=0x%08X rs=0x%08X" % s)

# known-good Standalone patch: checkout file 0x4233C80, kill-timer file 0x14A6B7
co, cname = None, None
for name, vaddr, vsize, rawptr, rawsize in secs:
    if rawptr <= 0x4233C80 < rawptr + rawsize:
        co = 0x4233C80 - rawptr
        cname = name
print("\nStandalone checkout file 0x4233C80 -> within section %s +0x%X" % (cname, co))
for name, vaddr, vsize, rawptr, rawsize in secs:
    if rawptr <= 0x14A6B7 < rawptr + rawsize:
        print("Standalone kill-timer file 0x14A6B7 -> within section %s +0x%X" % (name, 0x14A6B7 - rawptr))

# where would .textidx + same offset land in each Blockset binary?
for path in [r"D:\Desktop\Patch\PLECS\work_blockset_win\PLEBS.exe.orig",
             r"D:\Desktop\Patch\PLECS\work_blockset_win\plecs.mexw64.orig",
             r"D:\Desktop\Patch\PLECS\work_blockset_win\plecsrsim.dll.orig"]:
    ib2, secs2 = sections(path)
    for name, vaddr, vsize, rawptr, rawsize in secs2:
        if name == ".textidx":
            off = rawptr + co
            print("\n%s .textidx raw=0x%X -> same-offset candidate file 0x%X (RVA 0x%X, VA 0x%X)" %
                  (path.split("\\")[-1], rawptr, off, vaddr + co, ib2 + vaddr + co))
            d = open(path, "rb").read()
            print("   bytes there: " + d[off:off+16].hex(" "))
