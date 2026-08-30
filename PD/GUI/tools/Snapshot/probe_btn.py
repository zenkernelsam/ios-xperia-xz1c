from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\ui_snapshot_wise_v1.png").convert("RGB")
ORANGE = (0xF8, 0xA0, 0x05)
# 按钮区 (138,820)-(562,872)；采样四角内侧 6px 与外侧
pts = {
    "TL内(146,828)": (146, 828),
    "TR内(554,828)": (554, 828),
    "BL内(146,864)": (146, 864),
    "BR内(554,864)": (554, 864),
    "上外(140,816)": (140, 816),
    "下外(140,876)": (140, 876),
}
for name, p in pts.items():
    print(name, "#%02X%02X%02X" % img.getpixel(p))
