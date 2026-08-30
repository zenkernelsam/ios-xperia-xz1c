"""Round-6：浅绿信息条为何 360px 高——逐行验证；并测圆环真实外半径。"""
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\wise_assets\Menu.PNG").convert("RGB")


def close(p, q, tol=14):
    return max(abs(a - b) for a, b in zip(p, q)) <= tol


# 圆环外缘：cy=512, cx=341。9 点方向 r=30..198 全是 cream/orange（中心大按钮
# 是玻璃药丸占据圆心大部）。可见"圆环"其实是外层细环 r≈(198~260)。
# 12 点方向 Round1 显示 r=233 white → r=260 other(#69BD3F 绿) → 说明 12 点方向
# 环带在 r≈233..260 附近？重新细扫 12 点方向 r=190..300 逐像素打印。
cx, cy = 341, 512
print("12点方向 r=190..300 逐像素:")
row = []
for r in range(190, 300):
    p = img.getpixel((cx, cy - r))
    row.append((r, p))
# 压缩打印每 4px
for i in range(0, len(row), 4):
    r, p = row[i]
    print(f"  r={r:3d} {'#%02X%02X%02X' % p}")

print("\n浅绿信息条逐行验证 (y=560..700, x=100..600):")
for y in range(560, 700, 6):
    hits = sum(1 for x in range(100, 600, 8) if close(img.getpixel((x, y)), (0xDF, 0xF0, 0xC8), 30))
    frac = hits / len(range(100, 600, 8))
    if frac > 0.2:
        print(f"  y={y}: {frac * 100:.0f}%")
