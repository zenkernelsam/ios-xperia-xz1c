# -*- coding: utf-8 -*-
"""dsdt_strings.py - 从 DSDT.aml 提取关键字符串与 UBTC 节点上下文"""
import re

data = open(r"D:\Desktop\Patch\Patch\PD\dsdt.aml", "rb").read()
print(f"DSDT size: {len(data)} bytes")

# 1) 提取所有 >=4 字符的可打印 ASCII 串
strings = [(m.start(), m.group().decode("ascii")) for m in
           re.finditer(rb"[\x20-\x7E]{4,}", data)]

keywords = ["UBTC", "USBC", "UCSI", "_DSM", "PD", "TYPEC", "PDO", "EPR",
            "INOU", "EC0", "EC_", "ITE", "NUVOTON", "ENE ", "KB90", "IT55",
            "IT85", "IT89", "NPCX", "TPS25", "CYP", "FUSB", "STUSB", "RT17",
            "CHARG", "ADPTR", "ADAP", "POWER", "BATT", "UBCS"]
hits = {}
for off, s in strings:
    up = s.upper()
    for kw in keywords:
        if kw in up:
            hits.setdefault(kw, []).append((off, s))

print("\n=== 命中的关键词 ===")
for kw in keywords:
    if kw in hits:
        items = hits[kw][:12]
        print(f"\n[{kw}] x{len(hits[kw])}")
        for off, s in items:
            print(f"  {off:#08x}  {s[:80]}")

# 2) UBTC 设备块上下文 (前后各600字节)
i = data.find(b"UBTC")
if i > 0:
    ctx = data[max(0, i-200): i+900]
    txt = re.sub(rb"[^\x20-\x7E]", b".", ctx).decode("ascii")
    print("\n=== UBTC 上下文 ===")
    print(txt)
else:
    print("\nUBTC not found!")
