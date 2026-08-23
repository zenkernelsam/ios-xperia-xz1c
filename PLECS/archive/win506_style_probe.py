#!/usr/bin/env python3
"""
win506_style_probe.py — PLECS 4.9/5.0 样式插件字节级取证探针
方法论：ASCII/UTF-16 字符串检索 + 导入表比对（HANDOVER §4.2 已验证手段，无需 IDA）
输出：D:\\Desktop\\Patch\\PLECS\\archive\\win506_style_probe_result.txt
"""
import struct
import datetime
from pathlib import Path

OUT = Path(r"D:\Desktop\Patch\PLECS\archive\win506_style_probe_result.txt")

TARGETS = {
    "49_vista":  r"D:\plecs49\plugins\styles\qwindowsvistastylePlexim.dll",
    "50_modern": r"D:\plecs50\plugins\styles\qmodernwindowsstylePlexim.dll",
    "50_qtcore": r"D:\plecs50\Qt6CorePlexim.dll",
    "49_qtcore": r"D:\plecs49\Qt6CorePlexim.dll",
    "50_exe":    r"D:\plecs50\PLECS.exe",
    "49_exe":    r"D:\plecs49\PLECS.exe",
}

STYLE_KEYS = [
    b"WindowsVista", b"Windows11", b"windowsvista", b"windows11",
    b"Fusion", b"modernwindows",
]
QT_BANNER_HINTS = [b"Qt 6.", b"6.5.", b"6.8."]


def find_ascii(data: bytes, needle: bytes, max_hits=8):
    hits = []
    i = data.find(needle)
    while i != -1 and len(hits) < max_hits:
        s = max(0, i - 24)
        ctx = data[s:i + len(needle) + 40]
        printable = ''.join(chr(b) if 32 <= b < 127 else '.' for b in ctx)
        hits.append((hex(i), printable))
        i = data.find(needle, i + 1)
    return hits


def find_utf16(data: bytes, needle: str):
    nb = needle.encode("utf-16-le")
    cnt = data.count(nb)
    if not cnt:
        return None
    i = data.find(nb)
    s = max(0, i - 20)
    ctx = data[s:i + len(nb) + 30]
    printable = ''.join(chr(b) if 32 <= b < 127 else '.' for b in ctx)
    return (cnt, hex(i), printable)


def parse_imports(data: bytes):
    """极简 PE 导入表解析：返回 {dllname_lower: [symbol,...]}（仅名字表导入）"""
    pe_off = struct.unpack_from("<I", data, 0x3C)[0]
    assert data[pe_off:pe_off + 4] == b"PE\0\0", "not a PE"
    nsec = struct.unpack_from("<H", data, pe_off + 6)[0]
    opt_size = struct.unpack_from("<H", data, pe_off + 20)[0]
    opt_off = pe_off + 24
    magic = struct.unpack_from("<H", data, opt_off)[0]
    ddir_off = opt_off + (112 if magic == 0x20B else 96)
    imp_rva, _imp_sz = struct.unpack_from("<II", data, ddir_off + 8)

    sections = []
    sec_off = opt_off + opt_size
    for _ in range(nsec):
        vsize, vaddr, rawsz, rawptr = struct.unpack_from("<IIII", data, sec_off + 8)
        sections.append((vaddr, vsize, rawptr, rawsz))
        sec_off += 40

    def rva2off(rva):
        for vaddr, vsize, rawptr, rawsz in sections:
            if vaddr <= rva < vaddr + max(vsize, rawsz):
                return rawptr + (rva - vaddr)
        return None

    out = {}
    off = rva2off(imp_rva)
    if off is None:
        return out
    while True:
        ilt_rva, _ts, _fc, name_rva, iat_rva = struct.unpack_from("<IIIII", data, off)
        if name_rva == 0:
            break
        noff = rva2off(name_rva)
        dll_name = data[noff:data.find(b"\0", noff)].decode(errors="replace").lower()
        syms = []
        thunk_rva = ilt_rva or iat_rva
        toff = rva2off(thunk_rva) if thunk_rva else None
        while toff:
            val = struct.unpack_from("<Q", data, toff)[0]
            if val == 0:
                break
            if not val & (1 << 63):  # import by name
                soff = rva2off(val & 0x7FFFFFFF)
                if soff:
                    syms.append(data[soff + 2:data.find(b"\0", soff + 2)].decode(errors="replace"))
            toff += 8
        out[dll_name] = syms
        off += 20
    return out


def main():
    lines = []
    log = lines.append
    log("=" * 78)
    log("win506_style_probe — %s" % datetime.datetime.now().isoformat())
    log("=" * 78)

    caches = {}
    for key, path in TARGETS.items():
        p = Path(path)
        log("")
        log("#" * 78)
        log(f"[{key}] {path}")
        if not p.exists():
            log("  !! FILE NOT FOUND")
            continue
        data = p.read_bytes()
        caches[key] = data
        log(f"  size: {len(data):,} bytes")

        log("  -- ASCII style keys --")
        for k in STYLE_KEYS:
            for off, ctx in find_ascii(data, k, max_hits=3):
                log(f"    ASCII {k!r} @ {off}  ctx={ctx!r}")

        log("  -- UTF-16 style keys --")
        for k in ("WindowsVista", "Windows11", "windowsvista", "windows11", "Fusion"):
            r = find_utf16(data, k)
            if r:
                cnt, off, ctx = r
                log(f"    UTF16 {k!r} x{cnt} @ {off} ctx={ctx!r}")

        log("  -- Qt banner hints --")
        for h in QT_BANNER_HINTS:
            i = data.find(h)
            if i != -1:
                s = max(0, i - 8)
                ctx = data[s:i + 48]
                printable = ''.join(chr(b) if 32 <= b < 127 else '.' for b in ctx)
                log(f"    {h!r} @ {hex(i)} ctx={printable!r}")

        try:
            imps = parse_imports(data)
            qt_imports = {d: s for d, s in imps.items() if "qt6" in d}
            log("  -- Qt imports --")
            for d, syms in sorted(qt_imports.items()):
                log(f"    {d}: {len(syms)} symbols")
                interesting = [s for s in syms if "style" in s.lower() or "fusion" in s.lower()]
                for s in interesting[:10]:
                    log(f"      -> {s}")
        except Exception as e:
            log(f"  !! import parse failed: {e}")

    for key in ("50_exe", "49_exe"):
        if key not in caches:
            continue
        data = caches[key]
        log("")
        log("#" * 78)
        log(f"[{key}] style-candidate context dump")
        for pat in (b"Fusion", b"dark mode"):
            i = data.find(pat)
            while i != -1:
                s = max(0, i - 64)
                ctx = data[s:i + 80]
                printable = ''.join(chr(b) if 32 <= b < 128 else '.' for b in ctx)
                log(f"  {pat!r} @ {hex(i)}:")
                log(f"    {printable}")
                i = data.find(pat, i + 1)

    OUT.write_text("\n".join(lines), encoding="utf-8")
    print("WROTE:", OUT)


if __name__ == "__main__":
    main()
