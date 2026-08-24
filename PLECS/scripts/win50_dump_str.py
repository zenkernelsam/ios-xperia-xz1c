import struct
p = r"D:\Desktop\Patch\PLECS\work_blockset_win\plecs.mexw64.orig"
d = open(p, "rb").read()

def va(off):
    # mex sections: name, vaddr, vsize, rawptr, rawsize
    secs = [
        ("text",    0x00001000, 0x00000400, 0x03F89E00),
        ("textidx", 0x03F8B000, 0x03F8A200, 0x0009A400),
        ("rdata",   0x04026000, 0x04024600, 0x013C7800),
        ("data",    0x053EE000, 0x053EBE00, 0x001F0200),
    ]
    for n, vaddr, rawptr, rawsize in secs:
        if rawptr <= off < rawptr + rawsize:
            return 0x180000000 + vaddr + (off - rawptr), n
    return None, None

for off in (0x403FE02,):
    # walk back to string start
    s = off
    while s > 0 and 0x20 <= d[s-1] < 0x7F:
        s -= 1
    e = off
    while e < len(d) and 0x20 <= d[e] < 0x7F:
        e += 1
    v, sec = va(off)
    print(f"file 0x{off:X} -> VA 0x{v:X} [{sec}]")
    print("string:", d[s:e].decode())
    print("context:", d[s-40:e+40].hex(" "))
