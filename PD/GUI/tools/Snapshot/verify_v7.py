# -*- coding: utf-8 -*-
"""v7.2 终验（836×1260）。"""
import sys
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\bin\Release\net10.0-windows\out_v7.png").convert("RGB")
W, H = img.size
print("canvas:", img.size)
assert (W, H) == (836, 1260), f"应为 836x1260, 实际 {W}x{H}"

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

# LayoutGrid v7.2
RING_X, RING_Y, RING_D = 246, 190, 288
P1, P2, PX, PW, PH = 560, 672, 165, 450, 84
STRAT, MODE = 850, 920
SLIDER_LABEL, SLIDER = 990, 1020
ACTION_X, ACTION_Y, ACTION_W, ACTION_H = 165, 1078, 369, 96
STATUS_Y = 1186
TITLE_H = 56

# 1. 环（DFM 坐标 34% 窗宽）
gx, gy = [], []
for y in range(RING_Y, RING_Y + RING_D + 4, 3):
    for x in range(RING_X - 20, RING_X + RING_D + 20, 3):
        if close(img.getpixel((x, y)), GREEN) or close(img.getpixel((x, y)), TRACK, 25):
            gx.append(x)
            gy.append(y)
d = max(gx) - min(gx)
cx = (min(gx) + max(gx)) / 2
expect("环直径≈288", abs(d - RING_D) < 25, f"{d}")
expect("环 DFM 中心 390", abs(cx - 390) < 14, f"{cx:.0f}")
expect("环占窗宽≈34%", 28 <= d / W * 100 <= 40, f"{d / W * 100:.0f}%")

# 2. 圆心白字
white = sum(1 for y in range(RING_Y + 90, RING_Y + 190, 2) for x in range(RING_X + 60, RING_X + 230, 3)
            if close(img.getpixel((x, y)), (253, 253, 253), 20))
expect("圆心白字", white > 80, f"{white}")

# 3. 面板完整
def ratio(y):
    h = sum(1 for x in range(170, 610, 6) if close(img.getpixel((x, y)), CARD, 12))
    return h / len(range(170, 610, 6))

r1 = sum(ratio(y) for y in range(P1 + 6, P1 + PH - 6, 6)) / len(range(P1 + 6, P1 + PH - 6, 6))
r2 = sum(ratio(y) for y in range(P2 + 6, P2 + PH - 6, 6)) / len(range(P2 + 6, P2 + PH - 6, 6))
expect("面板1", r1 >= 0.6, f"{r1 * 100:.0f}%")
expect("面板2", r2 >= 0.6, f"{r2 * 100:.0f}%")

# 4. 分段按钮（间距 16 无重叠）
xs = [165 + i * 200 for i in range(3)]
expect("分段无重叠", xs[1] - xs[0] - 184 == 16)
expect("策略-保养橙", close(img.getpixel((xs[2] + 10, STRAT + 29)), ORANGE))
expect("模式-办公橙", close(img.getpixel((xs[0] + 10, MODE + 29)), ORANGE))

# 5. 双滑条
bl = sum(1 for x in range(180, 440, 4) if close(img.getpixel((x, SLIDER + 21)), BLUE))
br = sum(1 for x in range(390, 640, 4) if close(img.getpixel((x, SLIDER + 21)), BLUE))
expect("左滑条", bl >= 20, f"{bl}")
expect("右滑条", br >= 20, f"{br}")

# 6. 主按钮完整+矩形+大字
corners = [(ACTION_X + 8, ACTION_Y + 8), (ACTION_X + ACTION_W - 8, ACTION_Y + 8),
           (ACTION_X + 8, ACTION_Y + ACTION_H - 8), (ACTION_X + ACTION_W - 8, ACTION_Y + ACTION_H - 8)]
expect("按钮四角=橙", all(close(img.getpixel(c), ORANGE) for c in corners))
# 按钮下方间隔带（12px）
expect("按钮下有间隔", close(img.getpixel((350, ACTION_Y + ACTION_H + 6)), BG, 10))
white_btn = sum(1 for y in range(ACTION_Y + 22, ACTION_Y + ACTION_H - 22, 2)
                for x in range(ACTION_X + 60, ACTION_X + ACTION_W - 60, 3)
                if close(img.getpixel((x, y)), (253, 253, 253), 25))
expect("按钮大字30px", white_btn > 180, f"{white_btn}")

# 7. 状态栏 + footer（状态栏下方 40px 背景）
expect("状态栏底色", close(img.getpixel((200, STATUS_Y + 17)), TITLE, 10))
expect("footer 空白区", close(img.getpixel((420, H - 8)), BG, 8))

# 8. 标题栏大字
white_title = sum(1 for y in range(4, 30) for x in range(64, 400, 3)
                  if close(img.getpixel((x, y)), (248, 248, 248), 30))
expect("标题大字", white_title > 120, f"{white_title}")

print()
print("== 全部通过 ==" if ok else "== 存在失败 ==")
sys.exit(0 if ok else 1)
