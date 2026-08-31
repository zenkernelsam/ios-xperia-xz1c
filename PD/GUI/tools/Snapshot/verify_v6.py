# -*- coding: utf-8 -*-
"""v6 验证：窗口 836×1120、主按钮完整贴底可见、字号增大。"""
import sys
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\bin\Release\net10.0-windows\out_v6.png").convert("RGB")
W, H = img.size
print("canvas:", img.size)
assert (W, H) == (836, 1120)

ok = True


def close(p, q, tol=22):
    return max(abs(a - b) for a, b in zip(p, q)) <= tol


def expect(name, cond, detail=""):
    global ok
    print(("PASS" if cond else "FAIL"), name, detail)
    ok &= cond


ORANGE = (0xF8, 0xA0, 0x05)
GREEN = (0x46, 0xAF, 0x0D)
TRACK = (0xCF, 0xEF, 0xC1)
CARD = (0x27, 0x2C, 0x3C)
TITLE = (0x30, 0x38, 0x48)
BG = (0x20, 0x28, 0x38)

ACTION_X, ACTION_Y, ACTION_W, ACTION_H = 165, 988, 369, 88

# 1. 主按钮完整在窗口内（v5 bug：窗口 1064 裁掉按钮）——四角 + 底边下 2px 仍是背景内
corners = [(ACTION_X + 8, ACTION_Y + 8), (ACTION_X + ACTION_W - 8, ACTION_Y + 8),
           (ACTION_X + 8, ACTION_Y + ACTION_H - 8), (ACTION_X + ACTION_W - 8, ACTION_Y + ACTION_H - 8)]
expect("按钮矩形四角=橙", all(close(img.getpixel(c), ORANGE) for c in corners))
# 按钮下方到状态栏之间有背景（未被裁切）
expect("按钮下方有背景(未裁切)", close(img.getpixel((350, ACTION_Y + ACTION_H + 6)), BG, 10))

# 2. 大字号：按钮文字白像素数量（30px 字号应比 22px 多 60%+）
white_btn = sum(1 for y in range(ACTION_Y + 20, ACTION_Y + ACTION_H - 20, 2)
                for x in range(ACTION_X + 60, ACTION_X + ACTION_W - 60, 3)
                if close(img.getpixel((x, y)), (253, 253, 253), 25))
expect("按钮大字号(白像素>150)", white_btn > 150, f"白像素 {white_btn}")

# 3. 环（DFM 坐标）
gx = [x for y in range(169, 169 + 288, 3) for x in range(226, 554, 3)
      if close(img.getpixel((x, y)), GREEN) or close(img.getpixel((x, y)), TRACK, 25)]
d = max(gx) - min(gx)
expect("环直径≈288", abs(d - 288) < 25, f"{d}")
cx = (min(gx) + max(gx)) / 2
expect("环 DFM 中心 390", abs(cx - 390) < 12, f"{cx:.0f}")

# 4. 圆心白字 85%
white_ring = sum(1 for y in range(259, 359, 2) for x in range(306, 476, 3)
                 if close(img.getpixel((x, y)), (253, 253, 253), 20))
expect("圆心白字", white_ring > 80, f"{white_ring}")

# 5. 面板完整
def row_ratio(y):
    hits = sum(1 for x in range(170, 610, 6) if close(img.getpixel((x, y)), CARD, 12))
    return hits / len(range(170, 610, 6))

r1 = sum(row_ratio(y) for y in range(546, 604, 6)) / len(range(546, 604, 6))
expect("面板1", r1 >= 0.6, f"{r1 * 100:.0f}%")
r2 = sum(row_ratio(y) for y in range(654, 712, 6)) / len(range(654, 712, 6))
expect("面板2", r2 >= 0.6, f"{r2 * 100:.0f}%")

# 6. 分段按钮（184×50 @ 165/365/565）
expect("策略-标准橙", close(img.getpixel((175, 815)), ORANGE))
expect("模式-游戏橙", close(img.getpixel((375, 873)), ORANGE))

# 7. 双滑条
BLUE = (0x5F, 0x93, 0xFF)
bl = sum(1 for x in range(180, 440, 4) if close(img.getpixel((x, 955)), BLUE))
br = sum(1 for x in range(390, 640, 4) if close(img.getpixel((x, 955)), BLUE))
expect("左滑条", bl >= 20, f"{bl}")
expect("右滑条", br >= 20, f"{br}")

# 8. 状态栏贴底
expect("状态栏", close(img.getpixel((420, 1101)), TITLE, 10))

# 9. 标题栏大字（20→26px 后标题文字白像素应 >80）
white_title = sum(1 for y in range(4, 30, 1) for x in range(64, 400, 3)
                  if close(img.getpixel((x, y)), (248, 248, 248), 30))
expect("标题大字", white_title > 80, f"白像素 {white_title}")

print()
print("== 全部通过 ==" if ok else "== 存在失败 ==")
sys.exit(0 if ok else 1)
