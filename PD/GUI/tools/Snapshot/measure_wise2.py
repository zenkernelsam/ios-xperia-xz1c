"""Round-2：Wise 主窗几何补充测量（窗口真实边界 + 圆环精确半径）。"""
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\wise_assets\Menu.PNG").convert("RGB")
W, H = img.size


def close(p, q, tol=14):
    return max(abs(a - b) for a, b in zip(p, q)) <= tol


BG = (0x20, 0x28, 0x38)
TITLE = (0x30, 0x38, 0x48)

# 窗口右边界：主背景带的最右 x（在 y=700 行扫）
y_probe = 850
xr = 0
for x in range(0, 1000):
    if close(img.getpixel((x, y_probe)), BG, 12):
        xr = x
print(f"主背景最右 x = {xr} (y={y_probe})")

# 窗口底边：列向扫（x=350）
yb = 0
for y in range(H - 1, 600, -1):
    if close(img.getpixel((350, y)), BG, 12):
        yb = y
        break
print(f"主背景最底 y = {yb} (x=350)")

# 标题栏：从 y=0 向下在 x=350 列找 TITLE
tt = 0
for y in range(0, 200):
    if close(img.getpixel((350, y)), TITLE, 12):
        tt = y
        break
tb = 0
for y in range(tt, 200):
    if not close(img.getpixel((350, y)), TITLE, 12):
        tb = y
        break
print(f"标题栏: y {tt}..{tb} 高={tb - tt}")

# 窗口顶边（标题栏顶）：
print(f"=> 主窗: 宽≈{xr} 高≈{yb - tt}  宽高比={xr / (yb - tt):.2f}")

# 圆环外缘：从 (341,512) 向 12 点方向找到 track(#CFEFC1)→bg 过渡
cx, cy = 341, 512
prev_cat = None
print("12点方向（修正，含 track 细带）:")
for r in range(200, 300):
    p = img.getpixel((cx, cy - r))
    cat = ("track" if close(p, (0xCF, 0xEF, 0xC1), 30) or close(p, (0xC8, 0xE8, 0xC0), 30)
           else "bg" if close(p, BG, 18)
           else "green" if close(p, (0x46, 0xAF, 0x0D), 35)
           else "other")
    if cat != prev_cat:
        print(f"  r={r:3d} {cat:7s} {'#%02X%02X%02X' % p}")
        prev_cat = cat

# 6点方向（向下）
prev_cat = None
print("6点方向（向下）:")
for r in range(200, 320):
    p = img.getpixel((cx, cy + r))
    if cy + r >= H:
        break
    cat = ("track" if close(p, (0xCF, 0xEF, 0xC1), 30) or close(p, (0xC8, 0xE8, 0xC0), 30)
           else "bg" if close(p, BG, 18)
           else "green" if close(p, (0x46, 0xAF, 0x0D), 35)
           else "other")
    if cat != prev_cat:
        print(f"  r={r:3d} {cat:7s} {'#%02X%02X%02X' % p}")
        prev_cat = cat
