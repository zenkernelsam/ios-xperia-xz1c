# menu_analysis3.py - 精细提取圆环渐变结构 + 橙色按钮渐变 + 精确色值(不量化)
from PIL import Image
import collections

im = Image.open('Menu.PNG').convert('RGB')
W, H = im.size
px = im.load()

# ---------- 1. 圆环本体: 环形采样 ----------
# 圆环中心估计 (需要先粗扫绿色像素的分布中心)
green_px = []
for y in range(int(H*0.1), int(H*0.8), 3):
    for x in range(int(W*0.03), int(W*0.5), 3):
        r, g, b = px[x, y]
        if g > 100 and g > r*1.5 and g > b*1.5:   # 绿色像素
            green_px.append((x, y))

if green_px:
    cx = sum(p[0] for p in green_px) / len(green_px)
    cy = sum(p[1] for p in green_px) / len(green_px)
    print(f"绿色像素质心(圆环中心估计): ({cx:.0f}, {cy:.0f}), 绿色样本 {len(green_px)}")

    # 沿多角度射线采样圆环颜色(在质心周围 80~200px 半径范围)
    import math
    ring_colors = collections.Counter()
    for radius in range(80, 220, 4):
        for deg in range(0, 360, 3):
            x = int(cx + radius * math.cos(math.radians(deg)))
            y = int(cy + radius * math.sin(math.radians(deg)))
            if 0 <= x < W and 0 <= y < H:
                r, g, b = px[x, y]
                # 只收非背景色(背景是深蓝灰 #202838)
                if not (abs(r-32)<20 and abs(g-40)<20 and abs(b-56)<20):
                    ring_colors[(r, g, b)] += 1

    print("\n=== 圆环环带真实颜色(非量化 TOP 25) ===")
    for (r, g, b), c in ring_colors.most_common(25):
        print(f"  #{r:02X}{g:02X}{b:02X}  x{c}")

# ---------- 2. 橙色中心按钮渐变: 在中心区域精确取色 ----------
print("\n=== 圆环中心橙色按钮(精确) ===")
btn = collections.Counter()
for y in range(int(H*0.35), int(H*0.55), 2):
    for x in range(int(W*0.16), int(W*0.34), 2):
        r, g, b = px[x, y]
        if r > 150 and r > b + 60:    # 橙色系
            btn[(r, g, b)] += 1
for (r, g, b), c in btn.most_common(12):
    print(f"  #{r:02X}{g:02X}{b:02X}  x{c}")

# ---------- 3. 采样单像素: 圆环从起点到终点的渐变走向 ----------
if green_px:
    print("\n=== 圆环 12 点钟方位半径扫描 (颜色过渡) ===")
    for radius in range(70, 230, 8):
        x = int(cx)
        y = int(cy - radius)
        if 0 <= y < H:
            r, g, b = px[x, y]
            print(f"  r={radius:3d}: #{r:02X}{g:02X}{b:02X}")
