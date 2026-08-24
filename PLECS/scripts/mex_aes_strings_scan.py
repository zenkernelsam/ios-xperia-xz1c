#!/usr/bin/env python3
"""Decrypt all AES-256-CBC strings in plecs.mexw64.orig.
Key = 14d96becee14d2a59eb6257a069ad5440c6e801db9bea1980a4cfde35b2c0cf8
IV = key[:16]. Strings are PKCS#7-padded ciphertext blobs in the image.
Strategy: slide 16-byte-aligned windows over data/rdata sections, try decrypt,
accept if result is mostly-printable ASCII."""
import sys
from Crypto.Cipher import AES

PATH = r"D:\Desktop\Patch\PLECS\work_blockset_win\plecs.mexw64.orig"
KEY = bytes.fromhex("14d96becee14d2a59eb6257a069ad5440c6e801db9bea1980a4cfde35b2c0cf8")
IV = KEY[:16]

# section map (file ranges worth scanning)
RANGES = [(0x04024600, 0x04024600 + 0x013C7800), (0x053EBE00, 0x053EBE00 + 0x001F0200)]

data = open(PATH, "rb").read()
hits = {}
for lo, hi in RANGES:
    off = lo
    while off + 32 <= hi:
        ct = data[off:off + 16 * ((min(hi, off + 512) - off) // 16)]
        # try lengths 16..512 in 16B steps
        for L in range(16, 528, 16):
            if off + L > hi:
                break
            blob = data[off:off + L]
            if len(blob) % 16:
                break
            pt = AES.new(KEY, AES.MODE_CBC, IV).decrypt(blob)
            pad = pt[-1]
            if 1 <= pad <= 16 and pt[-pad:] == bytes([pad]) * pad:
                body = pt[:-pad]
                if body and all(32 <= c < 127 or c in (9, 10, 13) for c in body):
                    s = body.decode("ascii")
                    if len(s) >= 4 and s not in hits:
                        hits[s] = off
        off += 16

out = open(r"D:\Desktop\Patch\PLECS\scripts\mex_aes_strings_v5.txt", "w", encoding="utf-8")
for s, off in sorted(hits.items(), key=lambda kv: kv[1]):
    line = f"file 0x{off:X}: {s!r}"
    print(line)
    out.write(line + "\n")
out.close()
print(f"\ntotal: {len(hits)}")
