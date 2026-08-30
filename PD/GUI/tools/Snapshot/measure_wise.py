"""精测 Wise 主窗几何（综合前几轮分析，窗口区域 y≈38..957）。

Menu.PNG 是含桌面的全屏截图；Wise 主窗为左侧圆环窗（1500x971 截图中
约 x 0..745, y 38..957）。逐像素测出关键元素几何。
"""
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\wise_assets\Menu.PNG").convert("RGB")
W, H = img.size


def close(p, q, tol=14):
    return max(abs(a - b) for a, b in zip(p, q)) <= tol


def row_frac(y, color, tol=14, x0=0, x1=None):
    x1 = x1 or W
    n = 0
    hits = 0
    for x in range(x0, x1, 4):
        n += 1
        if close(img.getpixel((x, y)), color, tol):
            hits += 1
    return hits / n


# Wise 主窗 x 范围：0..~745（右侧 750+ 是第二个窗/桌面）
X0, X1 = 0, 745
TITLE = (0x30, 0x38, 0x48)
BG = (0x20, 0x28, 0x38)

# 标题栏底边：首个"主背景占多数"的行
win_top = next(y for y in range(0, 200) if row_frac(y, BG, x0=X0, x1=X1) > 0.7)
# 窗口底边：主按钮下方，从底部往上找回 BG 行
win_bottom = 957
# 标题栏顶边：从 win_top 向上找回 TITLE（桌面是灰色 C4C4C4）
t_top = win_top
while t_top > 0 and row_frac(t_top - 1, TITLE, x0=X0, x1=X1) > 0.5:
    t_top -= 1
win_h = win_bottom - t_top
print(f"Wise 主窗: x {X0}..{X1} 宽≈{X1}  y {t_top}..{win_bottom} 高≈{win_h}")
print(f"标题栏高: {win_top - t_top}px ({(win_top - t_top) / win_h * 100:.0f}%)")

# 圆环（前几轮质心 341,512；外缘 r≈115 橙色实心饼到 r≈232? menu_analysis4 的
# 12 点扫描显示 r=118..232 全是橙色——那是中心按钮+饼图整体）
# 精确边界：以 (341,512) 为心，向 12 点方向找 饼/环/背景 过渡
cx, cy = 341, 512
trans = []
prev = None
for r in range(40, 300):
    y = cy - r
    if y < t_top:
        break
    p = img.getpixel((cx, y))
    cat = ("orange" if close(p, (0xF8, 0xA0, 0x05), 35)
           else "track" if close(p, (0xCF, 0xEF, 0xC1), 25) or close(p, (0xC8, 0xE8, 0xC0), 25)
           else "bg" if close(p, BG, 20)
           else "white" if close(p, (255, 255, 255), 30)
           else "other")
    if cat != prev:
        trans.append((r, cat, p))
        prev = cat
print("12点方向色带过渡 (r: 色):")
for r, cat, p in trans:
    print(f"  r={r:3d}  {cat:7s} {'#%02X%02X%02X' % p}")

# 9点方向（向左）
trans = []
prev = None
for r in range(40, 320):
    x = cx - r
    if x < X0:
        break
    p = img.getpixel((x, cy))
    cat = ("orange" if close(p, (0xF8, 0xA0, 0x05), 35)
           else "track" if close(p, (0xCF, 0xEF, 0xC1), 25) or close(p, (0xC8, 0xE8, 0xC0), 25)
           else "bg" if close(p, BG, 20)
           else "white" if close(p, (255, 255, 255), 30)
           else "other")
    if cat != prev:
        trans.append((r, cat, p))
        prev = cat
print("9点方向(向左)色带过渡:")
for r, cat, p in trans:
    print(f"  r={r:3d}  {cat:7s} {'#%02X%02X%02X' % p}")

# 浅橙/浅绿信息条（在窗内找）
for name, col in [("浅橙条", (0xFC, 0xE0, 0xB0)), ("浅绿条", (0xDF, 0xF0, 0xC8))]:
    ys = [y for y in range(win_top, win_bottom, 2)
          if sum(1 for x in range(X0, X1, 6) if close(img.getpixel((x, y)), col, 30)) > (X1 - X0) / 6 * 0.35]
    if ys:
        print(f"{name}: y {min(ys)}..{max(ys)} 高≈{max(ys) - min(ys)}px")

# 底部绿色大按钮（立即优化）
btn_rows = []
for y in range(win_top + 200, win_bottom, 2):
    run = best = 0
    for x in range(X0, X1, 2):
        if close(img.getpixel((x, y)), (0x46, 0xAF, 0x0D), 30):
            run += 2
            best = max(best, run)
        else:
            run = 0
    if best > (X1 - X0) * 0.4:
        btn_rows.append((y, best))
if btn_rows:
    bt, bb = btn_rows[0][0], btn_rows[-1][0]
    bw = max(r[1] for r in btn_rows)
    print(f"底部绿按钮: y {bt}..{bb} 高≈{bb - bt}px 宽≈{bw}px；下边距窗底 {win_bottom - bb}px")
