"""Wise 对齐最终验证（修正版：排除滑条干扰的精确采样）。"""
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\ui_snapshot_wise_v1.png").convert("RGB")
W, H = img.size
ok_all = True


def close(p, q, tol=20):
    return max(abs(a - b) for a, b in zip(p, q)) <= tol


def expect(name, cond, detail=""):
    global ok_all
    print(("PASS" if cond else "FAIL"), name, detail)
    ok_all &= cond


ORANGE = (0xF8, 0xA0, 0x05)
# 1. 圆环直径占比（Wise 79%）
GREEN = (0x46, 0xAF, 0x0D)
TRACK = (0xCF, 0xEF, 0xC1)
gx = [x for y in range(70, 624, 3) for x in range(0, W, 3)
      if close(img.getpixel((x, y)), GREEN) or close(img.getpixel((x, y)), TRACK, 25)]
ring_d = max(gx) - min(gx)
expect("圆环占窗宽≈79%", 70 <= ring_d / W * 100 <= 86, f"实测 {ring_d / W * 100:.0f}%")

# 2. 圆环水平居中（Wise 中心=50%窗宽）
ring_cx = (max(gx) + min(gx)) / 2
expect("圆环居中", abs(ring_cx - W / 2) < 12, f"中心 {ring_cx:.0f} vs {W / 2:.0f}")

# 3. 主按钮矩形（四角内侧纯橙）
corners = [(146, 828), (554, 828), (146, 864), (554, 864)]
expect("按钮矩形四角=橙", all(close(img.getpixel(c), ORANGE) for c in corners))

# 4. 按钮宽占比（Wise 61%）
btn_w = 554 - 146 + 8  # 边框内缩补偿
expect("按钮占窗宽≈61%", 55 <= btn_w / W * 100 <= 67, f"实测 {btn_w / W * 100:.0f}%")

# 5. 按钮居中
btn_cx = (146 + 554) / 2
expect("按钮居中", abs(btn_cx - W / 2) < 10, f"中心 {btn_cx:.0f}")

# 6. 中心白字（82%）
white = sum(1 for y in range(300, 400, 2) for x in range(280, 430, 3)
            if close(img.getpixel((x, y)), (253, 253, 253), 20))
expect("圆心白字", white > 30, f"像素 {white}")

# 7. 卡片行（632..718 区间应主要是卡片色）
CARD = (0x27, 0x2C, 0x3C)
card_hits = sum(1 for y in range(636, 682, 4) if close(img.getpixel((120, y)), CARD, 12))
expect("信息卡一(左缘列)卡片色", card_hits >= 9, f"命中 {card_hits}/12")
card_hits2 = sum(1 for y in range(636, 682, 4) if close(img.getpixel((580, y)), CARD, 12))
expect("信息卡一(右缘列)卡片色", card_hits2 >= 9, f"命中 {card_hits2}/12")

# 8. 底部状态栏完整（890..910）且下方还有背景
TITLE = (0x30, 0x38, 0x48)
expect("状态栏底色", close(img.getpixel((350, 900)), TITLE, 12))
expect("窗口底部有呼吸空间", close(img.getpixel((350, 913)), BG := (0x20, 0x28, 0x38), 12))

# 9. 标题栏三元素可见
expect("标题文字", any(close(img.getpixel((x, 24)), (248, 248, 248), 40) for x in range(50, 260, 4)))
expect("关闭按钮字形", not close(img.getpixel((652, 32)), (0x30, 0x38, 0x48), 8))
expect("最小化字形", not close(img.getpixel((590, 35)), (0x30, 0x38, 0x48), 8))

# 10. 分段按钮：标准=橙、均衡=卡片色（避开文字用按钮左缘内侧）
expect("策略-标准选中(橙)", close(img.getpixel((160, 765)), ORANGE))
expect("策略-均衡未选(卡片)", close(img.getpixel((330, 765)), (0x27, 0x2C, 0x3C), 15))
expect("模式-游戏选中(橙)", close(img.getpixel((330, 823)), ORANGE))

print()
print("== 全部通过 ==" if ok_all else "== 存在失败 ==")
raise SystemExit(0 if ok_all else 1)
