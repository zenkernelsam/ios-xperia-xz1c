# -*- coding: utf-8 -*-
"""ip2726_more.py - 特性列表/保护/PPS参数段"""
import re
import html as htmllib

raw = open(r"D:\Desktop\Patch\Patch\PD\IP2726.html", "rb").read()
try:
    text = raw.decode("utf-8")
except UnicodeDecodeError:
    text = raw.decode("gbk", errors="replace")
text = re.sub(r"<(script|style)[^>]*>.*?</\1>", " ", text, flags=re.S | re.I)
text = re.sub(r"<(br|/p|/div|/tr|/h[1-6]|/li)[^>]*>", "\n", text, flags=re.I)
text = re.sub(r"</td>", "\t", text, flags=re.I)
text = re.sub(r"<[^>]+>", "", text)
text = htmllib.unescape(text)
text = re.sub(r"[ \t\xa0]+", " ", text)
text = re.sub(r"\n\s*\n+", "\n", text)
lines = [l.strip() for l in text.splitlines() if l.strip()]

def dump(a, b, title):
    print(f"\n### {title} (L{a}-{b})")
    for i in range(a, min(b, len(lines))):
        print(f"L{i}: {lines[i]}")

dump(3, 54, "特性列表")
# 找保护相关
for i, l in enumerate(lines):
    if any(k in l for k in ["保护", "过温", "OTP", "NTC", "过压", "过流"]):
        print(f"[保护相关] L{i}: {l[:120]}")
