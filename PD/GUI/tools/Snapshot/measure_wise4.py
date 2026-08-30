"""Round-4 最终版：Menu.PNG 其实是『双窗截图』——左边是 Wise 主窗的一部分
(带圆环)，右边 688..1464 是 Wise 的『高级视图』窗口（776 宽）。

以右窗（完整可见）为权威：测标题栏高、圆环区、信息条、绿按钮几何。
"""
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\wise_assets\Menu.PNG").convert("RGB")
W, H = img.size


def close(p, q, tol=14):
    return max(abs(a - b) for a, b in zip(p, q)) <= tol


BG = (0x20, 0x28, 0x38)
TITLE = (0x30, 0x38, 0x48)
CARD = (0x38, 0x40, 0x50)

RX0, RX1 = 688, 1464  # 右窗 x 范围

# 右窗标题栏：x=1000 列从 y=0 向下找 TITLE 带
tt = next(y for y in range(0, 100) if close(img.getpixel((1000, y)), TITLE, 12))
tb = next(y for y in range(tt, 200) if not close(img.getpixel((1000, y)), TITLE, 12))
print(f"右窗标题栏: y {tt}..{tb} 高={tb - tt}px")

# 右窗底边：x=1000 列从底向上找 BG
yb = next(y for y in range(H - 1, 400, -1) if close(img.getpixel((1000, y)), BG, 12))
print(f"右窗底: y={yb}")
win_w, win_h = RX1 - RX0, yb - tt
print(f"右窗尺寸: ≈{win_w}x{win_h} (宽高比 {win_w / win_h:.2f})")

# 窗内 BG 行剖面：找行分隔（卡片行）
print("\n行剖面 (y: 行内 BG 占比, 若低于 0.9 说明有内容):")
content_bands = []
prev_content = False
for y in range(tb, yb, 2):
    hits = sum(1 for x in range(RX0 + 10, RX1 - 10, 8) if close(img.getpixel((x, y)), BG, 12))
    frac = hits / len(range(RX0 + 10, RX1 - 10, 8))
    is_content = frac < 0.92
    if is_content and not prev_content:
        band_start = y
    if not is_content and prev_content:
        if y - band_start > 4:
            content_bands.append((band_start, y))
    prev_content = is_content
for a, b in content_bands:
    print(f"  内容带: y {a}..{b} 高={b - a}px")

# 绿色元素（圆环弧/绿按钮）在右窗的位置
gx, gy = [], []
for y in range(tt, yb, 3):
    for x in range(RX0, RX1, 3):
        if close(img.getpixel((x, y)), (0x46, 0xAF, 0x0D), 30):
            gx.append(x)
            gy.append(y)
if gx:
    print(f"\n右窗绿色包围盒: ({min(gx)},{min(gy)})..({max(gx)},{max(gy)})")
    print(f"  => 圆环直径≈{max(gx) - min(gx)}px, 距标题栏 {min(gy) - tb}px")

# 橙色（饼图/按钮）
ox, oy = [], []
for y in range(tt, yb, 3):
    for x in range(RX0, RX1, 3):
        if close(img.getpixel((x, y)), (0xF8, 0xA0, 0x05), 30):
            ox.append(x)
            oy.append(y)
if ox:
    print(f"右窗橙色包围盒: ({min(ox)},{min(oy)})..({max(ox)},{max(oy)})  {max(ox) - min(ox)}x{max(oy) - min(oy)}")

# 浅橙/浅绿信息条
for name, col in [("浅橙信息条", (0xFC, 0xE0, 0xB0)), ("浅绿信息条", (0xDF, 0xF0, 0xC8))]:
    ys = [y for y in range(tt, yb, 2)
          if sum(1 for x in range(RX0, RX1, 8) if close(img.getpixel((x, y)), col, 30)) > (RX1 - RX0) / 8 * 0.3]
    if ys:
        print(f"{name}: y {min(ys)}..{max(ys)} 高≈{max(ys) - min(ys)}px")
