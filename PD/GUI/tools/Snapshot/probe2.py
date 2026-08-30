from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\ui_snapshot_wise_v1.png").convert("RGB")
# 探测卡片实际位置与策略按钮行
for y in (630, 640, 650, 658, 666, 680, 690, 700, 703, 710):
    print(f"y={y}:", "#%02X%02X%02X" % img.getpixel((350, y)))
print()
for y in (750, 760, 765, 770, 780):
    print(f"策略行 y={y}: x200=#%02X%02X%02X x350=#%02X%02X%02X" % (*img.getpixel((200, y)), *img.getpixel((350, y))))
