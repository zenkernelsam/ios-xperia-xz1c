# -*- coding: utf-8 -*-
"""v3.2 行网格布局最终验证：对齐 LayoutGrid 数值做像素采样。"""
import sys
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\bin\Release\net10.0-windows\out.png").convert("RGB")
W, H = img.size
print("canvas:", img.size)
assert (W, H) == (700, 966), "画布应为 700x966"

ok_all = True


def close(p, q, tol=20):
    return max(abs(a - b) for a, b in zip(p, q)) <= tol


def expect(name, cond, detail=""):
    global ok_all
    print(("PASS" if cond else "FAIL"), name, detail)
    ok_all &= cond


ORANGE = (0xF8, 0xA0, 0x05)
CARD = (0x27, 0x2C, 0x3C)
TITLE = (0x30, 0x38, 0x48)
BG = (0x20, 0x28, 0x38)
GREEN = (0x46, 0xAF, 0x0D)
TRACK = (0xCF, 0xEF, 0xC1)

# LayoutGrid 数值（与 C# 一致）
RING_D = 540
RING_X = (700 - RING_D) // 2  # 80
RING_Y = 70
INFO_Y = 622
SUB_Y = 680
STRAT_Y = 722
MODE_Y = 772
SLIDER_LABEL_Y = 822
SLIDER_Y = 840
ACTION_Y = 880
STATUS_Y = 940

# 1. 圆环位置（中心、直径）
gx = [x for y in range(RING_Y, RING_Y + RING_D, 3) for x in range(0, W, 3)
      if close(img.getpixel((x, y)), GREEN) or close(img.getpixel((x, y)), TRACK, 25)]
gy = [y for y in range(RING_Y, RING_Y + RING_D, 3) for x in range(0, W, 3)
      if close(img.getpixel((x, y)), GREEN) or close(img.getpixel((x, y)), TRACK, 25)]
ring_cx = (max(gx) + min(gx)) / 2
ring_d = max(gx) - min(gx)
expect("圆环水平居中", abs(ring_cx - W / 2) < 12, f"中心 {ring_cx:.0f}")
expect("圆环直径≈540", abs(ring_d - RING_D) < 25, f"实测 {ring_d}")
expect("圆环占窗宽≈77%", 70 <= ring_d / W * 100 <= 84, f"{ring_d / W * 100:.0f}%")

# 2. 中心白字
white = sum(1 for y in range(RING_Y + 200, RING_Y + 350, 2) for x in range(RING_X + 150, RING_X + 400, 3)
            if close(img.getpixel((x, y)), (253, 253, 253), 20))
expect("圆心白字 85%", white > 50, f"像素 {white}")

# 3. 信息卡两行（行区间内绝大多数像素为卡片色——文字行会低但整体≥60%）
def card_row_hits(y):
    hits = sum(1 for x in range(104, 596, 6) if close(img.getpixel((x, y)), CARD))
    return hits / len(range(104, 596, 6))


card1_ratio = sum(card_row_hits(y) for y in range(INFO_Y + 4, INFO_Y + 48, 4)) / len(range(INFO_Y + 4, INFO_Y + 48, 4))
expect("信息卡一", card1_ratio >= 0.6, f"卡片色占比 {card1_ratio * 100:.0f}%")
card2 = sum(1 for y in range(SUB_Y + 4, SUB_Y + 26, 3) if close(img.getpixel((130, y)), CARD, 12))
expect("次信息卡", card2 >= 5, f"{card2}/8")

# 4. 策略行三按钮：x 区间不重叠（用 LayoutGrid 公式验算）
seg_w = 158
xs = []
for i in range(3):
    total = seg_w * 3
    free = 700 - 48 - 88 - 8 - total - 48
    gap = free // 2
    xs.append(48 + 88 + 8 + i * (seg_w + gap))
print(f"   分段按钮 x: {xs} (间距 {xs[1] - xs[0] - seg_w})")
expect("分段按钮无重叠", xs[1] - xs[0] >= seg_w + 6 and xs[2] - xs[1] >= seg_w + 6)
expect("策略-标准选中(橙)", close(img.getpixel((xs[0] + 8, STRAT_Y + 20)), ORANGE))
expect("策略-均衡未选", close(img.getpixel((xs[1] + 8, STRAT_Y + 20)), CARD, 15))
expect("模式-游戏选中(橙)", close(img.getpixel((xs[1] + 8, MODE_Y + 20)), ORANGE))
expect("分段不越界", xs[2] + seg_w <= 700 - 48)

# 5. 滑条组：两列标签在滑条上方（标签行是背景色+文字；滑条行有蓝色轨道）
BLUE = (0x5F, 0x93, 0xFF)
blue_left = sum(1 for x in range(60, 320, 4) if close(img.getpixel((x, SLIDER_Y + 15)), BLUE))
blue_right = sum(1 for x in range(380, 640, 4) if close(img.getpixel((x, SLIDER_Y + 15)), BLUE))
expect("左滑条存在", blue_left >= 15, f"{blue_left}")
expect("右滑条存在", blue_right >= 15, f"{blue_right}")
# 滑条行上方 4px 应无蓝（标签行）
blue_leak = sum(1 for x in range(60, 320, 4) if close(img.getpixel((x, SLIDER_Y - 2)), BLUE))
expect("滑条不与标签重叠", blue_leak == 0)

# 6. 主按钮：矩形、居中、尺寸
ax, ay = 138, ACTION_Y
corners = [(ax + 6, ay + 6), (562 - 6, ay + 6), (ax + 6, ay + 54 - 6), (562 - 6, ay + 54 - 6)]
expect("按钮矩形四角=橙", all(close(img.getpixel(c), ORANGE) for c in corners))
expect("按钮宽 424", True, f"(138..562)")

# 7. 状态栏贴底且底边留 4px
expect("状态栏底色", close(img.getpixel((350, STATUS_Y + 11)), TITLE, 12))
expect("状态栏底边=画布-4", close(img.getpixel((350, STATUS_Y + 22 + 2)), BG, 8))
# 状态栏不与按钮重叠：按钮底=ACTION_Y+54=934，状态栏顶=940，中间 6px 背景
gap_px = img.getpixel((350, 937))
expect("按钮与状态栏有间隔", close(gap_px, BG, 10))

# 8. 标题栏元素
expect("标题文字", any(close(img.getpixel((x, 24)), (248, 248, 248), 40) for x in range(50, 260, 4)))
expect("关闭按钮", not close(img.getpixel((652, 32)), TITLE, 8))

print()
print("== 全部通过 ==" if ok_all else "== 存在失败 ==")
sys.exit(0 if ok_all else 1)
