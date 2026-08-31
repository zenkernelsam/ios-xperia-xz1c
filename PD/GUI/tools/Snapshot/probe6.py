# -*- coding: utf-8 -*-
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\bin\Release\net10.0-windows\out_v7.png").convert("RGB")
# 状态栏 y=1186..1220
for y in (1184, 1188, 1195, 1205, 1215, 1219, 1222):
    print(f"y={y}: x420={'#%02X%02X%02X' % img.getpixel((420, y))} x200={'#%02X%02X%02X' % img.getpixel((200, y))}")
