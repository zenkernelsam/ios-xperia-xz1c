# -*- coding: utf-8 -*-
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\bin\Release\net10.0-windows\out_v73.png").convert("RGB")


def px(x, y):
    return "#%02X%02X%02X" % img.getpixel((x, y))


# 主按钮 LayoutGrid v7.2: ActionTop=1078, 165..534, 1078..1174
for p in [(173, 1086), (526, 1086), (173, 1166), (526, 1166), (173, 1174), (526, 1174), (350, 1126)]:
    print(p, px(*p))
