#!/usr/bin/env python3
"""Hunt the gate message inside embedded compressed blobs (zlib/zstd/zip) of the binaries."""
import zlib, re, io, zipfile

BINS = [
    r"D:\Desktop\Patch\PLECS\work_blockset_win\plecs.mexw64.orig",
    r"D:\Desktop\Patch\PLECS\work_blockset_win\plecsrsim.dll.orig",
    r"D:\Desktop\Patch\PLECS\work_blockset_win\PLEBS.exe.orig",
]
NEEDLE = b"valid license"

def try_decompress_blob(blob, label, tag):
    # raw zlib
    for wbits in (15, -15, 31):
        try:
            out = zlib.decompress(blob, wbits)
            if NEEDLE.lower() in out.lower():
                i = out.lower().find(NEEDLE.lower())
                print(f"[HIT] {tag} {label}: zlib wbits={wbits} -> '{out[i-60:i+90]}'")
                return True
        except Exception:
            pass
    # zip
    if blob[:4] == b"PK\x03\x04":
        try:
            zf = zipfile.ZipFile(io.BytesIO(blob))
            for zi in zf.namelist():
                raw = zf.read(zi)
                if NEEDLE.lower() in raw.lower():
                    i = raw.lower().find(NEEDLE.lower())
                    print(f"[HIT] {tag} {label}: zip entry {zi} -> '{raw[i-60:i+90]}'")
                    return True
        except Exception:
            pass
    return False

for path in BINS:
    d = open(path, "rb").read()
    tag = path.split("\\")[-1][:16]
    print(f"=== {tag} ({len(d):,}B) ===")
    # zlib window scan: find 78 9C / 78 DA / 78 01
    hits = 0
    pos = 0
    while True:
        i = d.find(b"\x78\x9c", pos)
        if i < 0:
            break
        # try decompress from i with generous size limit
        try:
            blob = d[i:i+20_000_000]
            out = zlib.decompress(blob)
            if NEEDLE.lower() in out.lower():
                j = out.lower().find(NEEDLE.lower())
                print(f"[HIT] zlib stream @ file 0x{i:X}: '{out[j-60:j+90]}'")
                hits += 1
        except Exception:
            pass
        pos = i + 2
    # zip local headers
    pos = 0
    zips = 0
    while True:
        i = d.find(b"PK\x03\x04", pos)
        if i < 0 or zips > 200:
            break
        zips += 1
        pos = i + 4
    print(f"  zlib streams scanned, hits={hits}; zip local headers found={zips}")
    if hits:
        break
