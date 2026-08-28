# menu_analysis4.py - 布局几何分析: 圆环位置/半径/线宽/进度角度 + 菜单文字色
from PIL import Image
import math

im = Image.open('Menu.PNG').convert('RGB')
W, H = im.size
px = im.load()

cx, cy = 341, 512   # 圆环中心(上轮质心)

# ---------- 1. 圆环几何: 内径/外径/线宽 ----------
# 12点方向扫描已显示: 110px 处从背景跳变到橙色 → 外环外缘约 r=115
# 继续测内缘: 找从橙变回背景的半径
transitions = []
prev_bg = True
for r in range(60, 260):
    x, y = int(cx), int(cy - r)
    if not (0 <= y < H): break
    rr, gg, bb = px[x, y]
    is_bg = abs(rr-39) < 25 and abs(gg-44) < 25 and abs(bb-60) < 25
    if is_bg != prev_bg:
        transitions.append((r, 'bg->fg' if prev_bg else 'fg->bg', f"#{rr:02X}{gg:02X}{bb:02X}"))
        prev_bg = not is_bg
print("=== 12点方向 明暗过渡点 ===")
for t in transitions:
    print(f"  r={t[0]:3d} {t[1]}  color={t[2]}")

# ---------- 2. 绿色弧与橙色弧的角度范围 ----------
# 沿 r=150 的圆周逐度采样, 分类颜色
print("\n=== 圆周 r=150 颜色分布(每3度) ===")
seg = []
for deg in range(0, 360, 3):
    x = int(cx + 150 * math.cos(math.radians(deg - 90)))   # -90: 0度=12点
    y = int(cy + 150 * math.sin(math.radians(deg - 90)))
    r, g, b = px[x, y]
    if g > 130 and g > r*1.4 and g > b*1.4:
        c = 'GREEN'
    elif r > 200 and g > 120 and g < 200 and b < 100:
        c = 'ORANGE'
    elif abs(r-39)<25 and abs(g-44)<25 and abs(b-60)<25:
        c = 'bg'
    elif r>200 and g>200 and b>180:
        c = 'cream'
    else:
        c = f'?#{r:02X}{g:02X}{b:02X}'
    seg.append((deg, c))

# 压缩连续段
runs = []
cur = None
for deg, c in seg:
    if cur and cur[2] == c:
        cur[1] = deg
    else:
        if cur: runs.append(cur)
        cur = [deg, deg, c]
if cur: runs.append(cur)
print("  (角度: 0=12点, 顺时针)")
for d0, d1, c in runs:
    if c != 'bg':
        print(f"  {d0:3d}°-{d1:3d}°  {c}  ({(d1-d0)+3}°)")

# ---------- 3. 文字/分隔线颜色采样: 右侧菜单行 ----------
print("\n=== 右侧菜单行文字色(采样 y=250..550, x=800..1400 中亮度>120 的像素) ===")
import collections
txt = collections.Counter()
for y in range(230, 560, 2):
    for x in range(800, 1400, 2):
        r, g, b = px[x, y]
        if r+g+b > 360 and not (r>200 and g>200 and b>200):
            txt[(r,g,b)] += 1
for (r,g,b), c in txt.most_common(10):
    print(f"  #{r:02X}{g:02X}{b:02X}  x{c}")
