#!/usr/bin/env python3
"""
peutil_060.py — dynamic VA<->file-offset mapping for piebald_unpatched_0.6.0.exe
0.5.2 hard-coded formula died because 0.6.0 has a new section layout
(.idata split out, .rdata moved). This parses the actual PE section table.
"""
import struct
from pathlib import Path

class PE:
    def __init__(self, path):
        self.data = Path(path).read_bytes()
        d = self.data
        e_lfanew = struct.unpack_from("<I", d, 0x3C)[0]
        assert d[e_lfanew:e_lfanew+4] == b"PE\0\0", "not a PE"
        coff = e_lfanew + 4
        self.nsec = struct.unpack_from("<H", d, coff + 2)[0]
        opt_size = struct.unpack_from("<H", d, coff + 16)[0]
        opt = coff + 20
        self.imagebase = struct.unpack_from("<Q", d, opt + 24)[0]
        sec0 = opt + opt_size
        self.sections = []  # (name, va, vsize, rawoff, rawsize)
        for i in range(self.nsec):
            o = sec0 + i * 40
            name = d[o:o+8].rstrip(b"\0").decode(errors="replace")
            vsize, va, rsize, roff = struct.unpack_from("<IIII", d, o + 8)
            self.sections.append((name, va, vsize, roff, rsize))

    def va_to_off(self, va):
        rva = va - self.imagebase
        for name, sva, vsz, roff, rsz in self.sections:
            if sva <= rva < sva + max(vsz, rsz):
                delta = rva - sva
                if delta >= rsz:
                    raise ValueError(f"VA {va:#x} in {name} but beyond raw data (BSS?)")
                return roff + delta
        raise ValueError(f"VA {va:#x} not mapped by any section")

    def off_to_va(self, off):
        for name, sva, vsz, roff, rsz in self.sections:
            if roff <= off < roff + rsz:
                return self.imagebase + sva + (off - roff)
        raise ValueError(f"offset {off:#x} not in any raw section")

if __name__ == "__main__":
    import sys
    default = Path(__file__).resolve().parent / "piebald_unpatched_0.6.0.exe"
    pe = PE(sys.argv[1] if len(sys.argv) > 1 else default)
    print(f"imagebase: {pe.imagebase:#x}")
    for n, va, vsz, roff, rsz in pe.sections:
        print(f"  {n:10s} VA {pe.imagebase+va:#012x}  vsize {vsz:#010x}  raw {roff:#010x}+{rsz:#x}")
