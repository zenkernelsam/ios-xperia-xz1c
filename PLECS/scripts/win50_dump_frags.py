import os
p = r"D:\Desktop\Patch\PLECS\work_blockset_win\plecs.mexw64.orig"
d = open(p, "rb").read()

def dump(off, label):
    # walk to string start
    s = off
    while s > 0 and 0x20 <= d[s-1] < 0x7F:
        s -= 1
    e = off
    while e < len(d) and 0x20 <= d[e] < 0x7F:
        e += 1
    print(f"--- {label} file 0x{off:X} ---")
    print("  STR: " + d[s:e].decode())
    # print a few neighboring strings
    print("  neighbors:")
    pos = s
    for _ in range(6):
        nxt = d.find(b"\x00", pos) + 1
        ns = nxt
        while ns < len(d) and 0x20 <= d[ns] < 0x7F:
            ns += 1
        if ns > nxt:
            print("    0x%X: %s" % (nxt, d[nxt:ns].decode()))
        pos = ns + 1

# mex: "editing" @ 0x412B236, "read-only" first @ 0x40368AC
dump(0x412B236, "mex editing")
dump(0x40368AC, "mex read-only")

# exe: plecsview @ 0x3026B48, editing @ 0x30359A0, read only @ 0x36B5B68
p2 = r"D:\Desktop\Patch\PLECS\work_blockset_win\PLEBS.exe.orig"
d2 = open(p2, "rb").read()
def dump2(off, label):
    s = off
    while s > 0 and 0x20 <= d2[s-1] < 0x7F:
        s -= 1
    e = off
    while e < len(d2) and 0x20 <= d2[e] < 0x7F:
        e += 1
    print(f"--- {label} file 0x{off:X} ---")
    print("  STR: " + d2[s:e].decode())
dump2(0x3026B48, "exe plecsview")
dump2(0x30359A0, "exe editing")
dump2(0x36B5B68, "exe read only")
