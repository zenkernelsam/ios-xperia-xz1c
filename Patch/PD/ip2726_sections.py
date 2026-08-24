# -*- coding: utf-8 -*-
"""ip2726_sections.py - 输出 IP2726 文档关键章节全文"""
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
    print(f"\n{'='*60}\n### {title} (L{a}-{b})\n{'='*60}")
    for i in range(a, min(b, len(lines))):
        print(f"L{i}: {lines[i]}")

# 引脚功能表区
dump(240, 320, "引脚定义")
# 三种调压模式描述
dump(55, 200, "典型应用与调压模式")
