# -*- coding: utf-8 -*-
"""ip2726_parse.py - 从 IP2726.html 提取正文并定位控制相关章节"""
import re
import html as htmllib

raw = open(r"D:\Desktop\Patch\Patch\PD\IP2726.html", "rb").read()
try:
    text = raw.decode("utf-8")
except UnicodeDecodeError:
    text = raw.decode("gbk", errors="replace")

# 去掉 script/style
text = re.sub(r"<(script|style)[^>]*>.*?</\1>", " ", text,
              flags=re.S | re.I)
# 块级标签转换行
text = re.sub(r"<(br|/p|/div|/tr|/h[1-6]|/li)[^>]*>", "\n", text, flags=re.I)
text = re.sub(r"</td>", "\t", text, flags=re.I)
# 去其余标签
text = re.sub(r"<[^>]+>", "", text)
text = htmllib.unescape(text)
text = re.sub(r"[ \t\xa0]+", " ", text)
text = re.sub(r"\n\s*\n+", "\n", text)

lines = [l.strip() for l in text.splitlines() if l.strip()]
print(f"总行数: {len(lines)}")

KEYWORDS = ["I2C", "IIC", "SCL", "SDA", "FB", "register", "寄存器",
            "PPS", "电压调节", "调压", "电流设置", "设定", "command",
            "命令", "RDO", "request", "current limit", "限流"]

hits = {}
for i, l in enumerate(lines):
    up = l.upper()
    for kw in KEYWORDS:
        if kw.upper() in up:
            hits.setdefault(kw, []).append(i)

print("\n=== 关键词命中统计 ===")
for kw in KEYWORDS:
    if kw in hits:
        print(f"{kw:<14} x{len(hits[kw])}")

print("\n=== 关键上下文(每词前3处) ===")
for kw in KEYWORDS:
    for i in hits.get(kw, [])[:3]:
        ctx = " | ".join(lines[max(0,i-1):i+2])
        print(f"\n[{kw}] L{i}: {ctx[:200]}")
