"""像素级验证矩形按钮（用户反馈 #1 的机器验证）。

采样点基于 Form1 96DPI 基准布局，Snapshot 画布同为 96DPI，坐标一一对应：
  主按钮 actionButton (48,866) 604x48
  策略-保养慢充 selected (478,607) 158x40
  策略-标准 unselected  (146,607) 158x40
"""
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\ui_snapshot_rect.png").convert("RGB")
print("canvas:", img.size)


def px(x, y):
    r, g, b = img.getpixel((x, y))
    return f"{r:02X}{g:02X}{b:02X}"


def expect(name, x, y, want, tol=24):
    got = img.getpixel((x, y))
    dist = max(abs(a - b) for a, b in zip(got, want))
    ok = "PASS" if dist <= tol else "FAIL"
    print(f"{ok}  {name} ({x},{y}) got={'%02X%02X%02X' % got} want={'%02X%02X%02X' % want} dist={dist}")


BG = (0x20, 0x28, 0x38)
ORANGE = (0xF8, 0xA0, 0x05)
BORDER = (0xE6, 0x97, 0x04)
CARD = (0x27, 0x2C, 0x3C)

# --- 主按钮：矩形填充验证 ---
# 胶囊按钮在 (53,871)（左上角内侧）应是背景色；矩形则应是纯橙填充。
expect("主按钮左上内侧=橙(矩形证据)", 53, 871, ORANGE)
expect("主按钮右上内侧=橙", 648, 871, ORANGE)
expect("主按钮左下内侧=橙", 53, 910, ORANGE)
expect("主按钮右下内侧=橙", 648, 910, ORANGE)
expect("主按钮中心=橙", 350, 890, ORANGE)

# --- 未选中策略按钮：暗卡片矩形 ---
expect("策略-标准内侧=卡片色", 200, 625, CARD)

# --- 背景无溢出 ---
expect("主按钮外侧=背景", 46, 864, BG)

print("\n-- 完整像素检查完毕 --")
