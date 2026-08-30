"""Round-5：左窗（Wise 主窗圆环窗）完整边界测量。

Round-3 显示 BG 列段 440..668 之间断开是因为圆环穿过（圆环列 BG 少），
说明左窗一直延伸到 x≈688 前的 ~686。左窗 = x 0..~686, y 4..~957。
"""
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\wise_assets\Menu.PNG").convert("RGB")


def close(p, q, tol=14):
    return max(abs(a - b) for a, b in zip(p, q)) <= tol


BG = (0x20, 0x28, 0x38)
TITLE = (0x30, 0x38, 0x48)

# 左窗右边界的精确探测：行 y=850（圆环以下）从 x=687 向左扫 BG 连续段终点
row = 850
right_edge = 0
for x in range(686, 0, -1):
    if close(img.getpixel((x, row)), BG, 12):
        right_edge = x
        break
# 左边界
left_edge = next(x for x in range(0, 100) if close(img.getpixel((x, row)), BG, 12))
print(f"左窗 (y=850): BG 从 x={left_edge}..{right_edge}")

# 列向：x=650（避开圆环）从上向下 BG 首末行
col = 650
y_start = next(y for y in range(0, 900) if close(img.getpixel((col, y)), BG, 12))
y_end = next(y for y in range(957, 400, -1) if close(img.getpixel((col, y)), BG, 12))
print(f"左窗 (x=650): BG y {y_start}..{y_end}")

# 标题栏（x=650）
tt = next(y for y in range(0, 100) if close(img.getpixel((col, y)), TITLE, 12))
tb = next((y for y in range(tt, 300) if not close(img.getpixel((col, y)), TITLE, 12)), tt + 60)
print(f"左窗标题栏: y {tt}..{tb} 高={tb - tt}")

win_w = right_edge - left_edge + 1
win_h = y_end - tt + 1
print(f"\n★ Wise 左窗(主窗): ≈{win_w}x{win_h} 宽高比 {win_w / win_h:.2f}")
print(f"   标题栏 {tb - tt}px 占 {(tb - tt) / win_h * 100:.1f}%")

# 圆环（cx=341, cy=512 中心；12点方向 r=118 橙色起 → 实心饼区到 r≈260?）
cx, cy = 341, 512
# 水平向左 9 点：r=40..199 之间全部 FEE3B1/F8A005（Round1 数据）→ 圆环半径≈199+环带
# Round1: 9点 r=40 other(FEE3B1) → r=199 bg。即中心按钮+环整体半径 ≈ 199
# 12点: r=119 orange → r=233 white → r=260 green? （上方被窗边裁?）
# 综合：饼图+环外缘 r≈230~250
# 精确：向左逐像素分类
print("\n9点方向(向左)逐带:")
prev = None
for r in range(30, 320):
    x = cx - r
    if x < left_edge:
        break
    p = img.getpixel((x, cy))
    cat = ("cream" if close(p, (0xFE, 0xE3, 0xB1), 25)
           else "orange" if close(p, (0xF8, 0xA0, 0x05), 30)
           else "track" if close(p, (0xCF, 0xEF, 0xC1), 28) or close(p, (0xC8, 0xE8, 0xC0), 28)
           else "bg" if close(p, BG, 16)
           else "green" if close(p, (0x46, 0xAF, 0x0D), 30) or close(p, (0x5E, 0xB8, 0x34), 30)
           else "other")
    if cat != prev:
        print(f"  r={r:3d} {cat:7s} {'#%02X%02X%02X' % p}")
        prev = cat

# 浅橙信息条（左窗）
for name, col_ in [("浅橙信息条", (0xFC, 0xE0, 0xB0)), ("浅绿信息条", (0xDF, 0xF0, 0xC8))]:
    ys = [y for y in range(tb, 950, 2)
          if sum(1 for x in range(left_edge, right_edge, 6) if close(img.getpixel((x, y)), col_, 30)) > (right_edge - left_edge) / 6 * 0.3]
    if ys:
        print(f"{name}: y {min(ys)}..{max(ys)} 高≈{max(ys) - min(ys)}px")

# 底部绿按钮（左窗）
btn_rows = []
for y in range(600, 950, 2):
    run = best = 0
    for x in range(left_edge, right_edge, 2):
        if close(img.getpixel((x, y)), (0x46, 0xAF, 0x0D), 30):
            run += 2
            best = max(best, run)
        else:
            run = 0
    if best > (right_edge - left_edge) * 0.4:
        btn_rows.append((y, best))
if btn_rows:
    bt2, bb2 = btn_rows[0][0], btn_rows[-1][0]
    bw = max(r[1] for r in btn_rows)
    print(f"底部绿按钮: y {bt2}..{bb2} 高≈{bb2 - bt2}px 宽≈{bw}px, 下边距 {y_end - bb2}px")
