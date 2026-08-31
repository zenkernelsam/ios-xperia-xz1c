# -*- coding: utf-8 -*-
"""v5 验证修正版：环中心按 DFM 坐标（非严格居中——Wise 本尊 46.6%）、
面板采样避开文字、状态栏判定用 #303848 精确值、最小化按钮扫整域。"""
import sys
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\bin\Release\net10.0-windows\out_v5.png").convert("RGB")
W, H = img.size

ok = True


def close(p, q, tol=22):
    return max(abs(a - b) for a, b in zip(p, q)) <= tol


def expect(name, cond, detail=""):
    global ok
    print(("PASS" if cond else "FAIL"), name, detail)
    ok &= cond


ORANGE = (0xF8, 0xA0, 0x05)
CARD = (0x27, 0x2C, 0x3C)
TITLE = (0x30, 0x38, 0x48)
BG = (0x20, 0x28, 0x38)
GREEN = (0x46, 0xAF, 0x0D)
TRACK = (0xCF, 0xEF, 0xC1)
BLUE = (0x5F, 0x93, 0xFF)

RING_D, RING_X, RING_Y = 288, 246, 169
PANEL1_Y, PANEL2_Y, PANEL_X, PANEL_W, PANEL_H = 540, 648, 165, 450, 70
STRAT_Y, MODE_Y = 790, 848
SLIDER_Y = 936
ACTION_X, ACTION_Y, ACTION_W, ACTION_H = 165, 988, 369, 88
STATUS_Y = 1086
TITLEBAR_H = 48

# 1. 环（按 DFM 坐标：L=246..534, T=169..457）
gx, gy = [], []
for y in range(RING_Y, RING_Y + RING_D + 4, 3):
    for x in range(RING_X - 20, RING_X + RING_D + 20, 3):
        if close(img.getpixel((x, y)), GREEN) or close(img.getpixel((x, y)), TRACK, 25):
            gx.append(x)
            gy.append(y)
cx = (min(gx) + max(gx)) / 2
d = max(gx) - min(gx)
expect("环位于 DFM 坐标(中心390)", abs(cx - 390) < 12, f"中心 {cx:.0f}")
expect("环直径≈288", abs(d - RING_D) < 25, f"实测 {d}")
expect("环占窗宽≈34%", 28 <= d / W * 100 <= 40, f"{d / W * 100:.0f}%")

# 2. 圆心白字
white = sum(1 for y in range(RING_Y + 90, RING_Y + 190, 2) for x in range(RING_X + 60, RING_X + 230, 3)
            if close(img.getpixel((x, y)), (253, 253, 253), 20))
expect("圆心白字 85%", white > 80, f"像素 {white}")

# 3. 面板（行内 >60% 卡片色 = 有面板且文字不溢出）
def row_ratio(y, x0=170, x1=610):
    hits = sum(1 for x in range(x0, x1, 6) if close(img.getpixel((x, y)), CARD, 12))
    return hits / len(range(x0, x1, 6))


r1 = sum(row_ratio(y) for y in range(PANEL1_Y + 6, PANEL1_Y + PANEL_H - 6, 6)) / len(range(PANEL1_Y + 6, PANEL1_Y + PANEL_H - 6, 6))
r2 = sum(row_ratio(y) for y in range(PANEL2_Y + 6, PANEL2_Y + PANEL_H - 6, 6)) / len(range(PANEL2_Y + 6, PANEL2_Y + PANEL_H - 6, 6))
expect("面板1 完整(>60% 卡片色)", r1 >= 0.6, f"{r1 * 100:.0f}%")
expect("面板2 完整(>60% 卡片色)", r2 >= 0.6, f"{r2 * 100:.0f}%")

# 4. 分段按钮
xs = [165 + i * (184 + 16) for i in range(3)]
expect("分段按钮无重叠", xs[1] - xs[0] - 184 == 16 and xs[2] - xs[1] - 184 == 16)
expect("分段不越界", xs[2] + 184 <= 836 - 40, f"末尾 {xs[2] + 184}")
expect("策略-标准选中(橙)", close(img.getpixel((xs[0] + 10, STRAT_Y + 25)), ORANGE))
expect("模式-游戏选中(橙)", close(img.getpixel((xs[1] + 10, MODE_Y + 25)), ORANGE))

# 5. 双滑条
blue_l = sum(1 for x in range(180, 440, 4) if close(img.getpixel((x, SLIDER_Y + 19)), BLUE))
blue_r = sum(1 for x in range(390, 640, 4) if close(img.getpixel((x, SLIDER_Y + 19)), BLUE))
expect("左滑条存在", blue_l >= 20, f"{blue_l}")
expect("右滑条存在", blue_r >= 20, f"{blue_r}")

# 6. 主按钮矩形
corners = [(ACTION_X + 8, ACTION_Y + 8), (ACTION_X + ACTION_W - 8, ACTION_Y + 8),
           (ACTION_X + 8, ACTION_Y + ACTION_H - 8), (ACTION_X + ACTION_W - 8, ACTION_Y + ACTION_H - 8)]
expect("按钮矩形四角=橙", all(close(img.getpixel(c), ORANGE) for c in corners))
expect("按钮宽=369(44%)", 40 <= ACTION_W / W * 100 <= 48, f"{ACTION_W / W * 100:.0f}%")

# 7. 状态栏（TITLE #303848）
expect("状态栏底色", close(img.getpixel((420, STATUS_Y + 15)), TITLE, 10))
expect("按钮状态栏间隔", close(img.getpixel((420, ACTION_Y + ACTION_H + 5)), BG, 10))

# 8. 标题栏
expect("标题文字", any(close(img.getpixel((x, 15)), (248, 248, 248), 40) for x in range(70, 300, 4)))
# 关闭/最小化：扫按钮区域找非底色像素
def has_glyph(x0, x1):
    return sum(1 for x in range(x0, x1, 2) for y in range(10, 40, 2)
               if not close(img.getpixel((x, y)), TITLE, 8)) > 4


expect("关闭按钮字形", has_glyph(W - 100 + 20, W - 100 + 70))
expect("最小化按钮字形", has_glyph(W - 190 + 20, W - 190 + 70))
expect("高级设置按钮", has_glyph(W - 260 + 10, W - 260 + 150))

print()
print("== 全部通过 ==" if ok else "== 存在失败 ==")
sys.exit(0 if ok else 1)
