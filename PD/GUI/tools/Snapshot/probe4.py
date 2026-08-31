# -*- coding: utf-8 -*-
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\bin\Release\net10.0-windows\out.png").convert("RGB")


def close(p, q, tol=12):
    return max(abs(a - b) for a, b in zip(p, q)) <= tol


CARD = (0x27, 0x2C, 0x3C)
# 信息卡一 y=622..674：整行命中率
for y in range(622, 676, 4):
    hits = sum(1 for x in range(104, 596, 6) if close(img.getpixel((x, y)), CARD))
    total = len(range(104, 596, 6))
    print(f"y={y}: 卡片色 {hits}/{total}")
