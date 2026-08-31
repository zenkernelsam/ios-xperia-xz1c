# -*- coding: utf-8 -*-
"""v7.3 验证：标题栏 64px/34px 大字/高级设置按钮大/面板 604 全宽不截断。"""
import sys
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\bin\Release\net10.0-windows\out_v73.png").convert("RGB")
W, H = img.size
print("canvas:", img.size)
assert (W, H) == (836, 1260)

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

# 1. 标题栏 64px 高（y=64 以下是背景色）
expect("标题栏高度64", close(img.getpixel((420, 60)), TITLE, 10) and close(img.getpixel((420, 70)), BG, 8))

# 2. 标题大字（34px → 白像素应显著多于上一版 560）
white_title = sum(1 for y in range(2, 34) for x in range(68, 420, 2)
                  if close(img.getpixel((x, y)), (248, 248, 248), 30))
expect("标题大字(>700)", white_title > 700, f"{white_title}")

# 3. 高级设置按钮变大（210×48 @ W-340=496）：区域整体非底色像素多
adv_nonbg = sum(1 for x in range(500, 700, 2) for y in range(10, 54, 2)
                if not close(img.getpixel((x, y)), TITLE, 8))
expect("高级设置按钮大", adv_nonbg > 250, f"{adv_nonbg}")

# 4. 面板 604 全宽（x=165..769）：右缘列也应是卡片色
expect("面板右缘在 769 内", close(img.getpixel((760, 600)), CARD, 12))
# 面板1 完整
def ratio(y):
    h = sum(1 for x in range(170, 760, 6) if close(img.getpixel((x, y)), CARD, 12))
    return h / len(range(170, 760, 6))

r1 = sum(ratio(y) for y in range(566, 638, 6)) / len(range(566, 638, 6))
expect("面板1 全宽完整", r1 >= 0.6, f"{r1 * 100:.0f}%")

# 5. 主按钮（v7.2 坐标：165,1078,369×96 → 角内缩 8px 采样）
expect("按钮四角=橙", all(close(img.getpixel(c), ORANGE) for c in
                          [(173, 1086), (526, 1086), (173, 1166), (526, 1166)]))

# 6. 关闭/最小化大字形
def has_glyph(x0, x1):
    return sum(1 for x in range(x0, x1, 2) for y in range(10, 54, 2)
               if not close(img.getpixel((x, y)), TITLE, 8)) > 6


expect("关闭大字形", has_glyph(W - 115 + 25, W - 115 + 75))
expect("最小化大字形", has_glyph(W - 230 + 25, W - 230 + 75))

print()
print("== 全部通过 ==" if ok else "== 存在失败 ==")
sys.exit(0 if ok else 1)
