#!/usr/bin/env python3
"""
Precise census of the SYNC gate (validate_pro_plan simplified, cf. sub_140D3B7A0).
Signature: None-cmp -> status movzx(+0x32) -> past_due cmp 3 -> plan cmp [+0x30],0 -> je
All four within one tight window => essentially zero false positives.
"""
import re
from pathlib import Path

SRC = Path(__file__).resolve().parent / "piebald_unpatched.exe"
TEXT_RAW_OFF = 0x400
TEXT_RAW_END = 0x45F2600
VA_DELTA = 0x140000C00

data = SRC.read_bytes()
text = data[TEXT_RAW_OFF:TEXT_RAW_END]

def va(off): return off + VA_DELTA

# tight: optional leading mov r64,[r64]; cmp r64,2; je; movzx r32,[r+0x32]; cmp r8b,3; je; cmp byte[r+0x30],0; je
TIGHT = re.compile(
    rb"\x48\x8b.\x48\x83[\xf8-\xff]\x02\x74."
    rb"\x44\x0f\xb6[\x40-\x7f]\x32\x41\x80[\xf8-\xff]\x03\x74."
    rb"\x80[\x78-\x7f]\x30\x00\x74."
)
# loose: same minus leading mov
LOOSE = re.compile(
    rb"\x48\x83[\xf8-\xff]\x02\x74."
    rb"\x44\x0f\xb6[\x40-\x7f]\x32\x41\x80[\xf8-\xff]\x03\x74."
    rb"\x80[\x78-\x7f]\x30\x00\x74."
)

hits = []
seen = set()
for m in TIGHT.finditer(text):
    key = m.start()
    if key not in seen:
        seen.add(key); hits.append(("TIGHT", key, m.end()))
for m in LOOSE.finditer(text):
    if m.start() not in seen:
        seen.add(m.start()); hits.append(("LOOSE", m.start(), m.end()))

hits.sort(key=lambda h: h[1])
print(f"sync-gate signature sites: {len(hits)}")
for kind, s, e in hits:
    off = TEXT_RAW_OFF + s
    print(f"\n[{kind}] VA 0x{va(s):X} .. 0x{va(e):X}")
    print("     bytes:", text[s:e].hex(" "))
