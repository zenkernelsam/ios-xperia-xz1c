from pathlib import Path
import struct

data = Path(r"D:\plecs50\Qt6WidgetsPlexim.dll").read_bytes()
pe = struct.unpack_from("<I", data, 0x3C)[0]
nsec = struct.unpack_from("<H", data, pe + 6)[0]
opt_size = struct.unpack_from("<H", data, pe + 20)[0]
opt = pe + 24
magic = struct.unpack_from("<H", data, opt)[0]
base = struct.unpack_from("<Q", data, opt + 24)[0]
secs = []
so = opt + opt_size
for _ in range(nsec):
    vsize, vaddr, rawsz, rawptr = struct.unpack_from("<IIII", data, so + 8)
    secs.append((vaddr, vsize, rawptr, rawsz))
    so += 40

print(f"ImageBase = {hex(base)}")
for name, off in [("key-blob 'Windows'", 0x410728),
                  ("key-blob 'fusion'", 0x410730),
                  ("iid QStyleFactoryInterface?", 0x410700),
                  ("class-name cluster", 0x412460),
                  ("QWindowsStyle first@", 0x47E3A8),
                  ("QFusionStyle first@", 0x4125A8)]:
    va = None
    for vaddr, vsize, rawptr, rawsz in secs:
        if rawptr <= off < rawptr + rawsz:
            va = base + vaddr + (off - rawptr)
            break
    print(f"{name:<32} file {hex(off)} -> VA {hex(va) if va else '??'}")

# section names for orientation
so = opt + opt_size
for i in range(nsec):
    nm = data[so:so+8].rstrip(b"\0").decode(errors="replace")
    vsize, vaddr, rawsz, rawptr = struct.unpack_from("<IIII", data, so + 8)
    print(f"  sec {nm:<8} VA {hex(base+vaddr)} raw {hex(rawptr)} size {hex(rawsz)}")
    so += 40
