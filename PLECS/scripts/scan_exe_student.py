#!/usr/bin/env python3
"""Scan PLEBS.exe.orig for the student/academic message: plaintext, UTF-16, and AES-256-CBC blobs (same key as mex)."""
from Crypto.Cipher import AES

PATH = r"D:\Desktop\Patch\PLECS\work_blockset_win\PLEBS.exe.orig"
KEY = bytes.fromhex("14d96becee14d2a59eb6257a069ad5440c6e801db9bea1980a4cfde35b2c0cf8")
IV = KEY[:16]

data = open(PATH, "rb").read()
print(f"size {len(data):,}")

# 1) plaintext / utf16
for needle in (b"student version is licensed", b"Student Version", b"student", b"academic"):
    for enc, tag in ((needle, "ascii"), (needle.decode().encode("utf-16-le"), "utf16")):
        start, cnt, first = 0, 0, None
        while True:
            i = data.find(enc, start)
            if i < 0:
                break
            cnt += 1
            if first is None:
                first = i
            start = i + 1
        if cnt:
            print(f"{tag:5} {needle.decode():<28} x{cnt} first=0x{first:X}")

# 2) AES blob scan over whole file (16B-aligned), accept printable PKCS7 results
hits = {}
off = 0
end = len(data)
# exe section layout unknown here; just scan .rdata-ish region: search whole file aligned
while off + 32 <= end:
    for L in (16, 32, 48, 64, 96, 128, 192, 256, 384, 400, 416, 512):
        if off + L > end:
            break
        blob = data[off:off+L]
        pt = AES.new(KEY, AES.MODE_CBC, IV).decrypt(blob)
        pad = pt[-1]
        if 1 <= pad <= 16 and pt[-pad:] == bytes([pad])*pad:
            body = pt[:-pad]
            if body and all(32 <= c < 127 or c in (9,10,13) for c in body):
                s = body.decode('ascii')
                if len(s) >= 8 and ('student' in s.lower() or 'academic' in s.lower()):
                    hits.setdefault(s, off)
    off += 16

for s, o in hits.items():
    print(f"AES file 0x{o:X}: {s[:100]!r}")
print("done")
