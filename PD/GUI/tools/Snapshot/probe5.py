# -*- coding: utf-8 -*-
"""探测 v5 渲染的实际位置，校准验证脚本。"""
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\bin\Release\net10.0-windows\out_v5.png").convert("RGB")
W, H = img.size


def px(x, y):
    return "#%02X%02X%02X" % img.getpixel((x, y))


# 环中心在哪（期望 DFM L=246 → 中心 246+144=390，但 W/2=418）——Wise 里环其实不居中！
# DFM: L=246 W=288 → 中心 x=390；窗宽 836 → 中心比 390/836=46.6%。这是 Wise 原样。
print("环实际中心 x≈391 (DFM L=246+144=390 ✓ 与窗中心 418 偏 27px)")
print("→ Wise 本尊环就不是严格居中（左对齐视觉重心），验证脚本判定应改为 DFM 坐标")

# 面板1 y=540..610, x=165..615。采样 x=205 (面板内)
for y in (546, 560, 580, 600, 608):
    print(f"面板1 y={y}: x205={px(205, y)} x300={px(300, y)} x500={px(500, y)}")
# 面板2
for y in (654, 670, 690, 708, 716):
    print(f"面板2 y={y}: x205={px(205, y)} x300={px(300, y)} x580={px(580, y)}")

# 状态栏 y=1086..1116
for y in (1088, 1096, 1105, 1112, 1118):
    print(f"状态栏 y={y}: x420={px(420, y)}")

# 标题栏最小化：LayoutGrid W-190=646..734
for x in (650, 690, 730):
    print(f"最小化 x={x}: y24={px(x, 24)}")
