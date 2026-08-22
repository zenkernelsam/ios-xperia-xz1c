#!/usr/bin/env python3
"""
Census scanner for piebald_unpatched_0.6.0.exe (disk-based, no IDA needed).
Finds: error-string copies, enum string tables, sync-gate signature sites,
       serialize-style movzx disc reads adjacent to jump tables.
All offsets mapped to VA via peutil_060.PE.
"""
import re, struct, hashlib, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from peutil_060 import PE

SRC = Path(__file__).resolve().parent / "piebald_unpatched_0.6.0.exe"
pe = PE(SRC)
data = pe.data

print("sha256:", hashlib.sha256(data).hexdigest())
print()

def seg_bytes(name):
    for n, va, vsz, roff, rsz in pe.sections:
        if n == name:
            return data[roff:roff+rsz], va
    raise KeyError(name)

# ---- 1) error strings in .rdata ----
rd, rd_va = seg_bytes(".rdata")
ERRS = [b"subscription.errors.noSubscription", b"subscription.errors.trialExpired",
        b"subscription.errors.genericSecurity", b"subscription.errors.paymentFailed",
        b"No active subscription", b"Only available on the Pro plan"]
print("=== error string copies (.rdata) ===")
for t in ERRS:
    hits = [m.start() for m in re.finditer(re.escape(t), rd)]
    vas = ", ".join(hex(rd_va + h) for h in hits)
    print(f"  {t.decode():42s} x{len(hits)}  @ {vas}")

# ---- 2) enum tables ----
print("\n=== enum string tables ===")
for label, t in [("Status", b"activetrialcanceledpast_duepausedtrialing"),
                 ("PlanType", b"basicproultra")]:
    hits = [m.start() for m in re.finditer(re.escape(t), rd)]
    print(f"  {label}: {[hex(rd_va+h) for h in hits]}")

# ---- 3) sync-gate signature in .text ----
tx, tx_va = seg_bytes(".text")
TIGHT = re.compile(
    rb"\x48\x8b.\x48\x83[\xf8-\xff]\x02\x74."
    rb"\x44\x0f\xb6[\x40-\x7f]\x32\x41\x80[\xf8-\xff]\x03\x74."
    rb"\x80[\x78-\x7f]\x30\x00\x74.")
LOOSE = re.compile(
    rb"\x48\x83[\xf8-\xff]\x02\x74."
    rb"\x44\x0f\xb6[\x40-\x7f]\x32\x41\x80[\xf8-\xff]\x03\x74."
    rb"\x80[\x78-\x7f]\x30\x00\x74.")
seen = {}
for m in TIGHT.finditer(tx): seen[m.start()] = "TIGHT"
for m in LOOSE.finditer(tx): seen.setdefault(m.start(), "LOOSE")
print(f"\n=== sync-gate signature sites: {len(seen)} ===")
for off in sorted(seen):
    print(f"  [{seen[off]}] VA {hex(tx_va+off)}  {tx[off:off+23].hex(' ')}")

# ---- 4) async-gate hint: movzx eax,[r*+32h] followed by cmp r,3 within 4 bytes ----
ASYNC = re.compile(rb"\x0f\xb6[\x40-\x7f]\x32.{0,3}\x41?[\x80\x83][\xf8-\xff]?")
cnt = len(ASYNC.findall(tx))
print(f"\n=== loose 'movzx [r+32h]' candidates in .text: {cnt} (needs IDA attribution) ===")
