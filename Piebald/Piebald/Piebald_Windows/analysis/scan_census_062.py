#!/usr/bin/env python3
"""
Census scanner for piebald_unpatched_0.6.2.exe (disk-based, no IDA needed).
Same methodology as 0.6.0: error-string copies, enum pools, sync-gate signatures.
"""
import re, hashlib, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "0.6.0"))
from peutil_060 import PE   # dynamic section mapping, version-agnostic

BASE = Path(__file__).resolve().parent.parent      # Piebald_Windows/
SRC = BASE / "piebald_unpatched_0.6.2.exe"
pe = PE(SRC)
data = pe.data

print("sha256:", hashlib.sha256(data).hexdigest())
print("imagebase:", hex(pe.imagebase))
for n, va, vsz, roff, rsz in pe.sections:
    print(f"  {n:10s} VA {pe.imagebase+va:#012x}  raw {roff:#010x}+{rsz:#x}")

def seg_bytes(name):
    for n, va, vsz, roff, rsz in pe.sections:
        if n == name:
            return data[roff:roff+rsz], pe.imagebase + va
    raise KeyError(name)

rd, rd_va = seg_bytes(".rdata")
ERRS = [b"subscription.errors.noSubscription", b"subscription.errors.trialExpired",
        b"subscription.errors.genericSecurity", b"subscription.errors.paymentFailed",
        b"No active subscription", b"Only available on the Pro plan"]
print("\n=== error string copies (.rdata) ===")
for t in ERRS:
    hits = [m.start() for m in re.finditer(re.escape(t), rd)]
    print(f"  {t.decode():42s} x{len(hits)}  {[hex(rd_va+h) for h in hits]}")

print("\n=== enum pools ===")
for label, t in [("Status(merged)", b"activetrialcanceledpast_duepausedtrialing"),
                 ("PlanType", b"basicproultra")]:
    hits = [m.start() for m in re.finditer(re.escape(t), rd)]
    print(f"  {label}: {[hex(rd_va+h) for h in hits]}")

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
