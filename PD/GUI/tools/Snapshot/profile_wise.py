"""分析 Menu.PNG 的整体结构：行级颜色剖面，找出窗口边界。"""
from PIL import Image
from collections import Counter

img = Image.open(r"D:\Desktop\Patch\PD\wise_assets\Menu.PNG").convert("RGB")
W, H = img.size
print(f"尺寸: {W}x{H}")

# 每 50 行统计主色（前 3）
for y in range(0, H, 50):
    row = [img.getpixel((x, y)) for x in range(0, W, 10)]
    c = Counter(row)
    top3 = c.most_common(3)
    desc = " | ".join(f"{r:02X}{g:02X}{b:02X} x{n}" for (r, g, b), n in top3)
    print(f"y={y:4d}: {desc}")
