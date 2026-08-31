# -*- coding: utf-8 -*-
"""探测 out.png 实际渲染位置（校准 verify_grid 采样点）。"""
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\bin\Release\net10.0-windows\out.png").convert("RGB")
W, H = img.size


def px(x, y):
    return "#%02X%02X%02X" % img.getpixel((x, y))


# 策略行 y=722..762：x=152 处采样（按钮 x=144 起，158 宽）
for y in (724, 730, 742, 755):
    print(f"策略行 y={y}: x150={px(150, y)} x160={px(160, y)} x200={px(200, y)} x330={px(330, y)}")

# 模式行 y=772..812
for y in (775, 792, 810):
    print(f"模式行 y={y}: x330={px(330, y)} x400={px(400, y)}")

# 滑条区 y=840..870：蓝色轨道在哪
for y in (840, 845, 850, 855, 858, 862, 865):
    row = [1 if max(abs(a - b) for a, b in zip(img.getpixel((x, y)), (0x5F, 0x93, 0xFF))) < 40 else 0 for x in range(40, 680, 4)]
    print(f"y={y}: 蓝像素 {sum(row)}")

# 状态栏 y=940..962
for y in (938, 942, 950, 958, 962):
    print(f"状态栏 y={y}: x350={px(350, y)}")

# 信息卡 y=622..674
for y in (624, 630, 640, 650, 660, 670, 672):
    print(f"信息卡 y={y}: x120={px(120, y)} x130={px(130, y)} x560={px(560, y)}")
